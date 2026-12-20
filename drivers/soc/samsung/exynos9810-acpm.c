// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 ACPM IPC transport.
 *
 * Port of the 4.9 vendor drivers/soc/samsung/acpm/{acpm_ipc.c,acpm_mfd.c} and
 * the DVFS request part of cal-if/acpm_dvfs.c. The firmware was loaded by
 * S-Boot; it publishes a descriptor ("initdata") in the APM SRAM that lists
 * the IPC channels. Each channel has a TX and an RX queue of fixed-size
 * elements (four 32-bit words). The AP rings the firmware by writing the
 * channel bit to INTGR0 and is notified through INTSR1 / the mailbox IRQ.
 *
 * The TYPE_BUFFER handling of the DVFS channel (fire-and-forget requests that
 * only touch slot 0 of the TX queue) and the reconciliation of the clock state
 * the bootloader left behind follow the Exynos 9810 7.1 port by Mathias
 * Gluszczynski (kraZey) <admin@krazey.de>.
 *
 * Dynamic plugins (the TMU plugin) are loaded with request_firmware() and
 * attached over the plugin channel. Not ported: SRAM dump, indirection buffers,
 * the S2D client.
 */

#include <linux/bits.h>
#include <linux/completion.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/firmware.h>
#include <linux/ktime.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

/* Mailbox registers (resource "mailbox") */
#define ACPM_INTGR0		0x08
#define ACPM_INTCR1		0x20
#define ACPM_INTMR1		0x24
#define ACPM_INTSR1		0x28

/* Protocol word 0 */
#define ACPM_SEQ_SHIFT		16
#define ACPM_SEQ_MASK		0x3f

#define ACPM_TIMEOUT_MS		50
#define ACPM_ELEM_WORDS		4

/* Layout of the firmware descriptor, see vendor fw_header/framework.h */
struct acpm_channel_info {
	u32 rx_rear;
	u32 rx_front;
	u32 rx_base;
	u32 rx_indr_buf;
	u32 rx_indr_buf_base;
	u32 rx_indr_buf_size;
	u32 tx_rear;
	u32 tx_front;
	u32 tx_base;
	u32 q_len;
	u32 q_elem_size;
	u32 credit;
	u32 mbox_addr;
};

struct acpm_ipc_channel {
	u32 id;
	u32 field;
	s32 owner;
	u32 type;
	struct acpm_channel_info ch;
	u32 ap_poll;
};

struct acpm_framework {
	u32 plugins;
	u32 num_plugins;
	u32 ipc_channels;
	u32 num_ipc_channels;
	u32 pid_framework;
	u32 pid_max;
	u32 ipc_ap_max;
	u32 ipc_cp_max;
	u32 ipc_gnss_max;
	u32 ipc_wlbt_max;
	u32 ipc_max;
	u32 irq_max;
	u32 ktime_index;
	u32 log_buf_rear;
	u32 log_buf_front;
	u32 log_data;
	u32 log_entry_size;
	u32 log_entry_len;
	/* more fields follow that we do not use */
};

#define ACPM_TYPE_QUEUE		1
#define ACPM_TYPE_BUFFER	2	/* single-slot request/response buffers (DVFS) */

struct acpm_queue {
	void __iomem *rear;
	void __iomem *front;
	void __iomem *base;
	unsigned int len;
	unsigned int size;
};

struct acpm_chan {
	unsigned int id;
	unsigned int type;
	bool polling;
	struct acpm_queue rx;	/* firmware -> AP */
	struct acpm_queue tx;	/* AP -> firmware */
	unsigned int seq;
	u32 resp[ACPM_ELEM_WORDS];
	bool resp_valid;
	struct mutex lock;	/* one request in flight per channel */
	spinlock_t rx_lock;
	struct completion done;
};

struct exynos9810_acpm {
	struct device *dev;
	void __iomem *mbox;
	void __iomem *sram;
	struct acpm_chan *chans;
	unsigned int nchans;
	u32 irq_status;
	/* firmware descriptor tables (SRAM offsets) */
	u32 plugins, num_plugins, ipc_channels, num_ipc_channels;
	/* firmware log ring (SRAM offsets) */
	u32 log_rear, log_front, log_data, log_size, log_len;
};

static void acpm_copy_from(u32 *dst, void __iomem *src, unsigned int bytes)
{
	unsigned int i;

	for (i = 0; i < bytes / 4; i++)
		dst[i] = readl_relaxed(src + 4 * i);
}

static void acpm_copy_to(void __iomem *dst, const u32 *src, unsigned int bytes)
{
	unsigned int i;

	for (i = 0; i < bytes / 4; i++)
		writel_relaxed(src[i], dst + 4 * i);
}

static struct acpm_chan *acpm_find_chan(struct exynos9810_acpm *a, unsigned int id)
{
	unsigned int i;

	for (i = 0; i < a->nchans; i++)
		if (a->chans[i].id == id)
			return &a->chans[i];
	return NULL;
}

/*
 * Pull our response out of the RX queue. Anything else in there is an
 * unsolicited message from the firmware (not used by DVFS/PMIC): drop it.
 * Caller holds chan->rx_lock. Returns true if the response was found.
 */
static bool acpm_take_response(struct exynos9810_acpm *a, struct acpm_chan *c)
{
	u32 front = readl(c->rx.front);
	u32 rear = readl(c->rx.rear);
	bool found = false;
	u32 w[ACPM_ELEM_WORDS];

	if (c->type == ACPM_TYPE_BUFFER) {
		/* one shared slot, no queue pointers: the interrupt itself means "reply is there" */
		acpm_copy_from(c->resp, c->rx.base, min_t(unsigned int, c->rx.size, sizeof(w)));
		writel(BIT(c->id), a->mbox + ACPM_INTCR1);
		return true;
	}

	while (rear != front) {
		acpm_copy_from(w, c->rx.base + c->rx.size * rear,
			       min_t(unsigned int, c->rx.size, sizeof(w)));
		if (((w[0] >> ACPM_SEQ_SHIFT) & ACPM_SEQ_MASK) == c->seq) {
			memcpy(c->resp, w, sizeof(w));
			found = true;
		} else {
			dev_dbg(a->dev, "ch%u: dropping unsolicited message %08x\n",
				c->id, w[0]);
		}
		rear = (rear + 1) % c->rx.len;
		writel(rear, c->rx.rear);
		front = readl(c->rx.front);
	}

	if (rear == front) {
		writel(BIT(c->id), a->mbox + ACPM_INTCR1);
		/* a message may have raced in between the compare and the clear */
		if (rear != readl(c->rx.front))
			writel(BIT(c->id), a->mbox + 0x1c /* INTGR1 */);
	}

	return found;
}

static irqreturn_t acpm_irq(int irq, void *data)
{
	struct exynos9810_acpm *a = data;
	u32 status = readl(a->mbox + ACPM_INTSR1);
	unsigned int i;

	for (i = 0; i < a->nchans; i++)
		if (!a->chans[i].polling && (status & BIT(a->chans[i].id)))
			writel(BIT(a->chans[i].id), a->mbox + ACPM_INTCR1);

	a->irq_status = status;
	return IRQ_WAKE_THREAD;
}

static irqreturn_t acpm_irq_thread(int irq, void *data)
{
	struct exynos9810_acpm *a = data;
	unsigned int i;

	for (i = 0; i < a->nchans; i++) {
		struct acpm_chan *c = &a->chans[i];
		unsigned long flags;
		bool found;

		if (c->polling || !(a->irq_status & BIT(c->id)))
			continue;

		spin_lock_irqsave(&c->rx_lock, flags);
		found = acpm_take_response(a, c);
		spin_unlock_irqrestore(&c->rx_lock, flags);
		if (found) {
			c->resp_valid = true;
			complete(&c->done);
		}
	}

	return IRQ_HANDLED;
}

/* Print (and consume) the firmware's own log ring: invaluable when a channel stays silent. */
static void acpm_drain_log(struct exynos9810_acpm *a, bool print)
{
	u32 rear, front;
	int budget = a->log_len + 1;

	if (!a->log_len || !a->log_size || a->log_size > 64)
		return;
	rear = readl(a->sram + a->log_rear);
	front = readl(a->sram + a->log_front);
	while (rear != front && budget--) {
		u32 w[16] = { 0 };
		char str[64];
		u32 hdr, val;

		acpm_copy_from(w, a->sram + a->log_data + a->log_size * rear, a->log_size);
		hdr = w[0];
		val = w[a->log_size / 4 - 1];
		memcpy(str, &w[1], a->log_size - 8);
		str[a->log_size - 8] = 0;
		if (print)
			dev_dbg(a->dev, "fw log: id %u cnt %u '%s' %#x\n", hdr >> 28, hdr & 0xffff, str, val);
		rear = (rear + 1) % a->log_len;
		writel(rear, a->sram + a->log_rear);
		front = readl(a->sram + a->log_front);
	}
}

void exynos9810_acpm_dump_log(struct exynos9810_acpm *a)
{
	acpm_drain_log(a, true);
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_dump_log);

int exynos9810_acpm_xfer(struct exynos9810_acpm *a, unsigned int id, u32 cmd[4])
{
	struct acpm_chan *c = acpm_find_chan(a, id);
	u32 front, rear, next;
	unsigned long flags;
	ktime_t end;
	int ret = 0;

	if (!c || (c->type != ACPM_TYPE_QUEUE && c->type != ACPM_TYPE_BUFFER))
		return -ENODEV;

	mutex_lock(&c->lock);

	if (c->type == ACPM_TYPE_BUFFER) {
		/* fixed single-slot buffer: always slot 0, no queue indices involved */
		front = next = 0;
	} else {
		front = readl(c->tx.front);
		rear = readl(c->tx.rear);
		next = (front + 1) % c->tx.len;
		if (next == rear) {
			ret = -EBUSY;
			goto out;
		}
	}

	if (++c->seq == 64)
		c->seq = 1;
	/* the firmware ORs the sequence number in, ids with bits there must stay intact */
	cmd[0] |= c->seq << ACPM_SEQ_SHIFT;

	c->resp_valid = false;
	reinit_completion(&c->done);

	acpm_copy_to(c->tx.base + c->tx.size * front, cmd,
		     min_t(unsigned int, c->tx.size, ACPM_ELEM_WORDS * 4));
	if (c->type != ACPM_TYPE_BUFFER)
		writel(next, c->tx.front);
	wmb();
	/* APM NVIC interrupt generate */
	writel(BIT(c->id) << 16, a->mbox + ACPM_INTGR0);

	if (c->polling) {
		end = ktime_add_ms(ktime_get(), ACPM_TIMEOUT_MS);
		ret = -ETIMEDOUT;
		while (ktime_before(ktime_get(), end)) {
			if (readl(a->mbox + ACPM_INTSR1) & BIT(c->id)) {
				spin_lock_irqsave(&c->rx_lock, flags);
				if (acpm_take_response(a, c))
					c->resp_valid = true;
				spin_unlock_irqrestore(&c->rx_lock, flags);
				if (c->resp_valid) {
					ret = 0;
					break;
				}
			}
			usleep_range(20, 50);
		}
	} else if (c->type == ACPM_TYPE_BUFFER) {
		/*
		 * Single-slot IRQ channels (DVFS) are fire-and-forget: the firmware applies the
		 * request and only uses the channel to send notifications back (stock kernel
		 * does not wait either).
		 */
		goto out;
	} else if (!wait_for_completion_timeout(&c->done, msecs_to_jiffies(ACPM_TIMEOUT_MS))) {
		ret = -ETIMEDOUT;
	}

	if (ret) {
		dev_err(a->dev, "ch%u: timeout (tx %u/%u rx %u/%u)\n", c->id,
			readl(c->tx.rear), readl(c->tx.front),
			readl(c->rx.rear), readl(c->rx.front));
		goto out;
	}
	memcpy(cmd, c->resp, sizeof(c->resp));
out:
	mutex_unlock(&c->lock);
	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_xfer);

/* DVFS: word0 domain, word1 rate in kHz, word2 request type */
#define ACPM_DVFS_FREQ_REQ	0
#define ACPM_DVFS_FREQ_GET	1

int exynos9810_acpm_dvfs_set(struct exynos9810_acpm *a, unsigned int ch,
			     unsigned int domain, unsigned long khz)
{
	u32 cmd[4] = { domain, khz, ACPM_DVFS_FREQ_REQ, 0 };
	int ret = exynos9810_acpm_xfer(a, ch, cmd);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_dvfs_set);

int exynos9810_acpm_dvfs_get(struct exynos9810_acpm *a, unsigned int ch,
			     unsigned int domain, unsigned long *khz)
{
	u32 cmd[4] = { domain, 0, ACPM_DVFS_FREQ_GET, 0 };
	int ret = exynos9810_acpm_xfer(a, ch, cmd);

	dev_dbg(a->dev, "dvfs get ch%u dom %#x: ret %d reply %08x %08x %08x %08x\n", ch, domain, ret,
		 cmd[0], cmd[1], cmd[2], cmd[3]);
	if (!ret)
		*khz = cmd[1];
	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_dvfs_get);

/*
 * PMIC access: word0 = (pmic << 8) | reg, word1 = func | args.
 * Reply word1: return code in [31:24], read data in [15:8].
 */
#define ACPM_PMIC_FUNC_READ	0
#define ACPM_PMIC_FUNC_WRITE	1
#define ACPM_PMIC_FUNC_UPDATE	2

static int acpm_pmic_xfer(struct exynos9810_acpm *a, unsigned int ch, u8 pmic, u8 reg,
			  u32 word1, u8 *rdata)
{
	u32 cmd[4] = { ((pmic & 0xf) << 8) | reg, word1, 0, 0 };
	int ret = exynos9810_acpm_xfer(a, ch, cmd);

	if (ret)
		return ret;
	if ((cmd[1] >> 24) & 0xff)
		return -EIO;
	if (rdata)
		*rdata = (cmd[1] >> 8) & 0xff;
	return 0;
}

int exynos9810_acpm_pmic_read(struct exynos9810_acpm *a, unsigned int ch, u8 pmic, u8 reg,
			      u8 *val)
{
	return acpm_pmic_xfer(a, ch, pmic, reg, ACPM_PMIC_FUNC_READ, val);
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_pmic_read);

int exynos9810_acpm_pmic_write(struct exynos9810_acpm *a, unsigned int ch, u8 pmic, u8 reg,
			       u8 val)
{
	return acpm_pmic_xfer(a, ch, pmic, reg, ACPM_PMIC_FUNC_WRITE | (val << 8), NULL);
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_pmic_write);

int exynos9810_acpm_pmic_update(struct exynos9810_acpm *a, unsigned int ch, u8 pmic, u8 reg,
				u8 val, u8 mask)
{
	return acpm_pmic_xfer(a, ch, pmic, reg,
			      ACPM_PMIC_FUNC_UPDATE | (val << 8) | (mask << 16), NULL);
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_pmic_update);

static LIST_HEAD(acpm_list);
static DEFINE_MUTEX(acpm_list_lock);

struct acpm_entry {
	struct list_head node;
	struct device_node *np;
	struct exynos9810_acpm *acpm;
};

struct exynos9810_acpm *exynos9810_acpm_get(struct device_node *np, unsigned int *channel)
{
	struct of_phandle_args args;
	struct acpm_entry *e;
	struct exynos9810_acpm *ret = ERR_PTR(-EPROBE_DEFER);
	int err;

	err = of_parse_phandle_with_fixed_args(np, "samsung,acpm", 1, 0, &args);
	if (err)
		return ERR_PTR(err);

	mutex_lock(&acpm_list_lock);
	list_for_each_entry(e, &acpm_list, node) {
		if (e->np == args.np) {
			ret = e->acpm;
			*channel = args.args[0];
			break;
		}
	}
	mutex_unlock(&acpm_list_lock);
	of_node_put(args.np);
	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_acpm_get);


/* Layout of struct plugin in the firmware descriptor (fw_header/common.h, CONFIG_EXYNOS_ACPM) */
struct acpm_plugin {
	u32 id;
	u32 base_addr;
	u32 acpm_ops;
	u32 plugin_ops;
	u32 secure_func_mask;
	u32 extern_func_mask;
	u32 timer_period;
	u32 timer_multiplier;
	u8 is_attached;
	u8 pad0[3];
	u32 size;
	u8 stay_attached;
	u8 pad1[3];
	u32 fw_name;
};

#define ACPM_PROTO_ID_SHIFT	26
#define ACPM_PROTO_DP_A		25	/* attach dynamic plugin */
#define ACPM_PROTO_DP_D		24	/* detach dynamic plugin */

/*
 * S-Boot only starts the APM framework; the plugins that are not statically linked
 * (for example the TMU one) must be loaded into APM SRAM by the kernel and then
 * attached with a framework command, exactly like the 4.9 kernel does.
 */
static void acpm_plugins_init(struct exynos9810_acpm *a, const struct acpm_framework *hdr)
{
	struct device *dev = a->dev;
	unsigned int ch = 4;
	unsigned int i;

	of_property_read_u32(dev->of_node, "samsung,plugin-channel", &ch);

	for (i = 0; i < hdr->num_plugins; i++) {
		struct acpm_plugin p;
		char name[64];
		const struct firmware *fw;
		u32 cmd[ACPM_ELEM_WORDS] = { 0 };
		unsigned int n;
		int ret;

		acpm_copy_from((u32 *)&p, a->sram + hdr->plugins + i * sizeof(p), sizeof(p));
		dev_dbg(dev, "plugin %u: id %u base %#x size %#x attached %u stay %u fw %#x '%.40s'\n", i, p.id,
			p.base_addr, p.size, p.is_attached, p.stay_attached, p.fw_name,
			p.fw_name ? (const char __force *)(a->sram + p.fw_name) : "");

		if (p.is_attached || !p.stay_attached)
			continue;	/* static plugin, or one we do not need */

		if (!p.fw_name || !p.base_addr) {
			dev_err(dev, "plugin %u: missing firmware name/base\n", p.id);
			continue;
		}
		for (n = 0; n < sizeof(name) - 1; n++) {
			name[n] = readb(a->sram + p.fw_name + n);
			if (!name[n])
				break;
		}
		name[n] = 0;

		ret = request_firmware(&fw, name, dev);
		if (ret) {
			dev_err(dev, "plugin %u: firmware %s not available (%d)\n", p.id, name, ret);
			continue;
		}
		if (fw->size > 0x30000 || (p.base_addr & ~1u) + fw->size > 0x30000) {
			dev_err(dev, "plugin %u: firmware %s does not fit APM SRAM\n", p.id, name);
			release_firmware(fw);
			continue;
		}
		memcpy_toio(a->sram + (p.base_addr & ~1u), fw->data, round_up(fw->size, 4));
		release_firmware(fw);

		cmd[0] = BIT(ACPM_PROTO_DP_A) | (p.id << ACPM_PROTO_ID_SHIFT);
		ret = exynos9810_acpm_xfer(a, ch, cmd);
		if (ret)
			dev_err(dev, "plugin %u (%s): attach failed: %d\n", p.id, name, ret);
		else
			dev_info(dev, "plugin %u (%s) loaded and attached\n", p.id, name);
	}
}

static void acpm_plugin_name(struct exynos9810_acpm *a, const struct acpm_plugin *p, char *name,
			     size_t size)
{
	size_t n;

	if (!p->fw_name) {
		strscpy(name, "built-in", size);
		return;
	}
	for (n = 0; n < size - 1; n++) {
		name[n] = readb(a->sram + p->fw_name + n);
		if (!name[n])
			break;
	}
	name[n] = 0;
}

static int acpm_read_channel_desc(struct exynos9810_acpm *a, unsigned int id,
				  struct acpm_ipc_channel *d)
{
	unsigned int i;

	for (i = 0; i < a->num_ipc_channels; i++) {
		acpm_copy_from((u32 *)d, a->sram + a->ipc_channels + i * sizeof(*d), sizeof(*d));
		if (d->id == id)
			return 0;
	}
	return -ENOENT;
}

/*
 * The firmware only publishes the real DVFS channel (type, queue geometry) once its dynamic
 * DVFS plugin has settled, which is after the early probe: the descriptor we cached then is
 * a one-entry placeholder and every request vanished. Like the vendor framework (and the
 * working ~/common port) reconcile the service later: find the plugin by name, attach its
 * resident image if the firmware asks for it, then re-read the channel descriptor.
 */
static void acpm_dvfs_reconcile(struct exynos9810_acpm *a, struct device_node *np)
{
	struct device *dev = a->dev;
	unsigned int dvfs_ch = 5, ctl_ch = 4, i;
	struct acpm_ipc_channel d;
	struct acpm_chan *c = NULL;
	struct acpm_plugin p, dvfs;
	char name[48];
	bool found = false;
	int ret;

	of_property_read_u32(np, "samsung,dvfs-channel", &dvfs_ch);
	of_property_read_u32(np, "samsung,plugin-channel", &ctl_ch);

	if (acpm_read_channel_desc(a, dvfs_ch, &d)) {
		dev_warn(dev, "DVFS channel %u is missing\n", dvfs_ch);
		return;
	}
	dev_info(dev, "DVFS ch%u owner %d type %u poll %u len %u size %u\n", d.id, d.owner, d.type,
		 d.ap_poll, d.ch.q_len, d.ch.q_elem_size);

	for (i = 0; i < a->num_plugins; i++) {
		acpm_copy_from((u32 *)&p, a->sram + a->plugins + i * sizeof(p), sizeof(p));
		acpm_plugin_name(a, &p, name, sizeof(name));
		dev_dbg(dev, "plugin[%u] id %u '%s' attached %u stay %u base %#x size %#x\n", i, p.id,
			 name, p.is_attached, p.stay_attached, p.base_addr, p.size);
		if (!found && (strnstr(name, "DVFS", sizeof(name)) || strnstr(name, "dvfs", sizeof(name)))) {
			dvfs = p;
			found = true;
		}
	}
	if (!found) {
		dev_warn(dev, "no DVFS plugin in the firmware table\n");
		return;
	}

	if (dvfs.stay_attached && !dvfs.is_attached && dvfs.base_addr) {
		u32 cmd[ACPM_ELEM_WORDS] = { BIT(ACPM_PROTO_DP_A) | (dvfs.id << ACPM_PROTO_ID_SHIFT) };

		ret = exynos9810_acpm_xfer(a, ctl_ch, cmd);
		if (ret)
			dev_err(dev, "DVFS plugin %u attach failed: %d\n", dvfs.id, ret);
		else
			dev_info(dev, "DVFS plugin %u attached\n", dvfs.id);
	}

	if (acpm_read_channel_desc(a, dvfs_ch, &d))
		return;
	for (i = 0; i < a->nchans; i++)
		if (a->chans[i].id == dvfs_ch)
			c = &a->chans[i];
	if (!c || c->tx.size != d.ch.q_elem_size) {
		dev_warn(dev, "DVFS channel %u cannot be refreshed\n", dvfs_ch);
		return;
	}
	mutex_lock(&c->lock);
	c->type = d.type;
	c->polling = d.ap_poll;
	c->rx.len = c->tx.len = d.ch.q_len;
	c->rx.rear = a->sram + d.ch.tx_rear;
	c->rx.front = a->sram + d.ch.tx_front;
	c->rx.base = a->sram + d.ch.tx_base;
	c->tx.rear = a->sram + d.ch.rx_rear;
	c->tx.front = a->sram + d.ch.rx_front;
	c->tx.base = a->sram + d.ch.rx_base;
	mutex_unlock(&c->lock);
	dev_info(dev, "DVFS ch%u ready: type %u poll %u len %u size %u\n", d.id, d.type, d.ap_poll,
		 d.ch.q_len, d.ch.q_elem_size);
}

static int __init acpm_dvfs_late(void)
{
	struct acpm_entry *e;

	mutex_lock(&acpm_list_lock);
	list_for_each_entry(e, &acpm_list, node)
		acpm_dvfs_reconcile(e->acpm, e->np);
	mutex_unlock(&acpm_list_lock);
	return 0;
}
fs_initcall_sync(acpm_dvfs_late);

static int acpm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct exynos9810_acpm *a;
	struct acpm_framework __iomem *fw;
	struct acpm_framework hdr;
	struct acpm_entry *e;
	u32 initdata;
	u32 mask = 0;
	unsigned int i;
	int irq, ret;

	a = devm_kzalloc(dev, sizeof(*a), GFP_KERNEL);
	if (!a)
		return -ENOMEM;
	a->dev = dev;

	a->mbox = devm_platform_ioremap_resource_byname(pdev, "mailbox");
	if (IS_ERR(a->mbox))
		return PTR_ERR(a->mbox);
	a->sram = devm_platform_ioremap_resource_byname(pdev, "sram");
	if (IS_ERR(a->sram))
		return PTR_ERR(a->sram);

	ret = of_property_read_u32(dev->of_node, "samsung,initdata-offset", &initdata);
	if (ret)
		return ret;

	fw = a->sram + initdata;
	acpm_copy_from((u32 *)&hdr, fw, sizeof(hdr));
	if (!hdr.ipc_ap_max || hdr.ipc_ap_max > 32 || !hdr.ipc_channels) {
		dev_err(dev, "no valid ACPM descriptor at SRAM+%#x (channels %u): firmware not running?\n",
			initdata, hdr.ipc_ap_max);
		return -ENODEV;
	}

	a->nchans = hdr.ipc_ap_max;
	a->plugins = hdr.plugins;
	a->num_plugins = hdr.num_plugins;
	a->ipc_channels = hdr.ipc_channels;
	a->num_ipc_channels = hdr.num_ipc_channels;
	a->log_rear = hdr.log_buf_rear;
	a->log_front = hdr.log_buf_front;
	a->log_data = hdr.log_data;
	a->log_size = hdr.log_entry_size;
	a->log_len = hdr.log_entry_len;
	a->chans = devm_kcalloc(dev, a->nchans, sizeof(*a->chans), GFP_KERNEL);
	if (!a->chans)
		return -ENOMEM;

	for (i = 0; i < a->nchans; i++) {
		struct acpm_ipc_channel d;
		struct acpm_chan *c = &a->chans[i];

		acpm_copy_from((u32 *)&d, a->sram + hdr.ipc_channels + i * sizeof(d), sizeof(d));

		c->id = d.id;
		c->type = d.type;
		c->polling = d.ap_poll;
		/* firmware's "tx" queue is what we receive, and vice versa */
		c->rx.size = d.ch.q_elem_size;
		c->rx.len = d.ch.q_len;
		c->rx.rear = a->sram + d.ch.tx_rear;
		c->rx.front = a->sram + d.ch.tx_front;
		c->rx.base = a->sram + d.ch.tx_base;
		c->tx.size = d.ch.q_elem_size;
		c->tx.len = d.ch.q_len;
		c->tx.rear = a->sram + d.ch.rx_rear;
		c->tx.front = a->sram + d.ch.rx_front;
		c->tx.base = a->sram + d.ch.rx_base;

		if (c->id >= 32 || !c->rx.len || !c->tx.len)
			c->type = 0;	/* unusable */

		mutex_init(&c->lock);
		spin_lock_init(&c->rx_lock);
		init_completion(&c->done);
		if (c->polling && c->id < 32)
			mask |= BIT(c->id);

		dev_dbg(dev, "ch%u type %u %s elem %u len %u field %u owner %d credit %u mbox %#x indr %#x/%#x\n", c->id, c->type,
			c->polling ? "poll" : "irq", c->tx.size, c->tx.len, d.field, d.owner, d.ch.credit,
			d.ch.mbox_addr, d.ch.rx_indr_buf, d.ch.rx_indr_buf_size);
	}

	/* Polled channels must not raise the AP interrupt */
	writel(mask, a->mbox + ACPM_INTMR1);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;
	ret = devm_request_threaded_irq(dev, irq, acpm_irq, acpm_irq_thread, IRQF_ONESHOT,
					dev_name(dev), a);
	if (ret)
		return ret;

	e = devm_kzalloc(dev, sizeof(*e), GFP_KERNEL);
	if (!e)
		return -ENOMEM;
	e->np = dev->of_node;
	e->acpm = a;
	mutex_lock(&acpm_list_lock);
	list_add(&e->node, &acpm_list);
	mutex_unlock(&acpm_list_lock);

	dev_info(dev, "%u IPC channels\n", a->nchans);
	acpm_plugins_init(a, &hdr);
	acpm_drain_log(a, false);
	return 0;
}

static const struct of_device_id acpm_of_match[] = {
	{ .compatible = "samsung,exynos9810-acpm" },
	{ }
};

static struct platform_driver acpm_driver = {
	.probe = acpm_probe,
	.driver = {
		.name = "exynos9810-acpm",
		.of_match_table = acpm_of_match,
		.suppress_bind_attrs = true,
	},
};

static int __init acpm_driver_register(void)
{
	return platform_driver_register(&acpm_driver);
}
/* before cpufreq (device_initcall) and the PMIC regulators */
postcore_initcall(acpm_driver_register);
