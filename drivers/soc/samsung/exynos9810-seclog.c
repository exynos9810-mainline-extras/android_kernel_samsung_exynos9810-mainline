// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 (Galaxy S9) kernel log into Samsung's debug-snapshot log ring.
 *
 * S-Boot and the vendor 4.9 kernel share a 2 MiB text ring at 0xfda10000
 * (the "log_kernel" slot of the exynos-ss area at 0xfda00000). The physical
 * address of the next free byte lives in the area header at +0x200. The 4.9
 * kernel exposes the ring as /proc/last_kmsg after the next boot. By writing
 * our printk output into the same ring in the same way, a 7.3 boot that
 * never reaches userspace can be read back from the recovery (4.9) kernel
 * with "adb shell cat /proc/last_kmsg".
 *
 * Layout facts come from reading the vendor driver (drivers/trace/exynos-ss.c
 * and drivers/staging/samsung/sec_debug_last_kmsg.c); unverified on hardware.
 */

#include <linux/console.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/proc_fs.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/string.h>
#include <linux/mfd/syscon.h>
#include <linux/moduleparam.h>
#include <linux/notifier.h>
#include <linux/panic_notifier.h>
#include <linux/hrtimer.h>
#include <linux/fs.h>
#include <linux/reboot.h>
#include <linux/reboot.h>
#include <linux/regmap.h>
#include <linux/timekeeping.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/workqueue.h>


#define SECLOG_HDR_PHYS		0xfda00000UL
#define SECLOG_HDR_SIZE		0x1000
#define SECLOG_LAST_LOGBUF	0x200	/* u32 physical address of the next free byte */
#define SECLOG_RING_PHYS	0xfda10000UL
#define SECLOG_RING_SIZE	0x200000UL
#define SECLOG_FULL_MAGIC	0x0000000a6c6c7546ULL	/* "Full\n", stored in the last 8 bytes */

static void __iomem *seclog_hdr;
static void __iomem *seclog_ring;
static size_t seclog_pos;
static DEFINE_RAW_SPINLOCK(seclog_lock);

/*
 * Device (uncached, strictly ordered) mapping on purpose: the ring is shared with
 * S-Boot and another kernel across resets, and cacheable aliases of it broke SMP
 * bring-up in an earlier try. Writes are small, so the speed does not matter.
 */
static void seclog_put(const char *s, unsigned int n)
{
	while (n) {
		size_t room = SECLOG_RING_SIZE - 8 - seclog_pos;
		size_t chunk = min_t(size_t, n, room);

		memcpy_toio(seclog_ring + seclog_pos, s, chunk);
		seclog_pos += chunk;
		s += chunk;
		n -= chunk;

		if (seclog_pos >= SECLOG_RING_SIZE - 8) {
			/* wrapped: tell last_kmsg that the whole ring is valid */
			writeq(SECLOG_FULL_MAGIC, seclog_ring + SECLOG_RING_SIZE - 8);
			seclog_pos = 0;
		}
	}
	writel(SECLOG_RING_PHYS + seclog_pos, seclog_hdr + SECLOG_LAST_LOGBUF);
}

static void seclog_write(struct console *con, const char *s, unsigned int n)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&seclog_lock, flags);
	seclog_put(s, n);
	raw_spin_unlock_irqrestore(&seclog_lock, flags);
}

static struct console seclog_console = {
	.name	= "seclog",
	.write	= seclog_write,
	.flags	= CON_PRINTBUFFER | CON_ENABLED,
	.index	= -1,
};

static int __init seclog_console_init(void)
{
	u32 cur;

	seclog_hdr = ioremap(SECLOG_HDR_PHYS, SECLOG_HDR_SIZE);
	seclog_ring = ioremap(SECLOG_RING_PHYS, SECLOG_RING_SIZE);
	if (!seclog_hdr || !seclog_ring)
		return 0;

	cur = readl(seclog_hdr + SECLOG_LAST_LOGBUF);
	if (cur >= SECLOG_RING_PHYS && cur < SECLOG_RING_PHYS + SECLOG_RING_SIZE - 8)
		seclog_pos = cur - SECLOG_RING_PHYS;
	else
		seclog_pos = 0;

	seclog_put("\n=== star2lte 7.3 kernel log starts ===\n", 39);
	register_console(&seclog_console);
	return 0;
}
console_initcall(seclog_console_init);

/*
 * /proc/last_kmsg, under the name the vendor kernel uses: the whole ring, oldest
 * byte first. It holds the last few boots, this one included.
 */
static int seclog_proc_open(struct inode *inode, struct file *file)
{
	file->private_data = (void *)READ_ONCE(seclog_pos);
	return 0;
}

static ssize_t seclog_proc_read(struct file *file, char __user *buf, size_t count, loff_t *ppos)
{
	const size_t size = SECLOG_RING_SIZE - 8;
	size_t start = (size_t)file->private_data;
	size_t pos, n;
	void *tmp;

	if (*ppos < 0 || *ppos >= size)
		return 0;

	pos = (start + *ppos) % size;
	n = min3(count, size - (size_t)*ppos, size - pos);
	n = min_t(size_t, n, PAGE_SIZE);

	tmp = kmalloc(n, GFP_KERNEL);
	if (!tmp)
		return -ENOMEM;
	memcpy_fromio(tmp, seclog_ring + pos, n);
	if (copy_to_user(buf, tmp, n)) {
		kfree(tmp);
		return -EFAULT;
	}
	kfree(tmp);
	*ppos += n;

	return n;
}

static const struct proc_ops seclog_proc_ops = {
	.proc_open	= seclog_proc_open,
	.proc_read	= seclog_proc_read,
	.proc_lseek	= default_llseek,
};

static int __init seclog_proc_init(void)
{
	if (seclog_hdr && seclog_ring)
		proc_create("last_kmsg", 0400, NULL, &seclog_proc_ops);
	return 0;
}
fs_initcall(seclog_proc_init);


/*
 * Reboot reasons for S-Boot. The vendor kernel (drivers/staging/samsung/sec_reboot.c)
 * stores them in PMU INFORM3 before the reset and keeps INFORM2 at "power reset"
 * so S-Boot does not enter low-power charging mode. Same values here, so
 * "reboot recovery" and "reboot bootloader" work with the stock S-Boot.
 */
#define PMU_INFORM2		0x0808
#define PMU_INFORM3		0x080c
#define PMU_RST_STAT		0x0404
#define PMU_RST_STAT_WDT_CL0	BIT(24)
#define SEC_POWER_RESET		0x12345678
#define SEC_RESET_REASON_BASE	0x12345670
/*
 * S-Boot keeps the reason in its parameter partition and only updates it for a
 * value with this prefix. After "reboot recovery" a plain 0 would leave recovery
 * selected for good, a normal boot has to be asked for.
 */
#define SEC_RESET_REASON_NORMAL	(SEC_RESET_REASON_BASE | 0x0)

static struct regmap *seclog_pmu;

/* Bring-up aid: "exynos9810_seclog.recovery_after=30" reboots into the 4.9 recovery at that uptime. */
static unsigned int recovery_after;
module_param(recovery_after, uint, 0444);
MODULE_PARM_DESC(recovery_after, "reboot to recovery when uptime reaches this many seconds (0 = never)");



/*
 * Bring-up aid: "exynos9810_seclog.arm_recovery=1" leaves the recovery reboot reason
 * in INFORM3 for the whole run. A reset the kernel never got to announce (hardware
 * watchdog bite after a bus lock-up) then lands in the recovery by itself; every
 * orderly reboot or power off overwrites it with its own reason below.
 */
static bool arm_recovery;
module_param(arm_recovery, bool, 0444);
MODULE_PARM_DESC(arm_recovery, "boot the recovery after any reset the kernel did not announce");

static int seclog_reboot_notify(struct notifier_block *nb, unsigned long action, void *data)
{
	const char *cmd = data;
	u32 reason = SEC_RESET_REASON_NORMAL;

	if (!seclog_pmu)
		return NOTIFY_DONE;

	if (action == SYS_POWER_OFF || action == SYS_HALT) {
		if (arm_recovery)
			regmap_write(seclog_pmu, PMU_INFORM3, SEC_RESET_REASON_NORMAL);
		return NOTIFY_DONE;
	}

	if (cmd) {
		if (!strcmp(cmd, "recovery"))
			reason = SEC_RESET_REASON_BASE | 0x4;
		else if (!strcmp(cmd, "download") || !strcmp(cmd, "bootloader"))
			reason = SEC_RESET_REASON_BASE | 0xd;
	}

	/* Debug mode: any other restart (init's "reboot,xxx-fail" etc.) lands in recovery too. */
	if (reason == SEC_RESET_REASON_NORMAL && recovery_after && action == SYS_RESTART)
		reason = SEC_RESET_REASON_BASE | 0x4;

	regmap_write(seclog_pmu, PMU_INFORM2, SEC_POWER_RESET);
	regmap_write(seclog_pmu, PMU_INFORM3, reason);
	return NOTIFY_DONE;
}

static struct notifier_block seclog_reboot_nb = {
	.notifier_call = seclog_reboot_notify,
	.priority = INT_MAX,
};

/*
 * Fires from hardirq context so it still works when workqueues or the
 * shutdown path are wedged; it writes the recovery reboot reason and resets.
 */
static struct hrtimer seclog_recovery_timer;

static enum hrtimer_restart seclog_recovery_fn(struct hrtimer *t)
{
	static bool synced;

	/* flush dirty data first, otherwise files written just before the reset end up empty */
	if (!synced) {
		synced = true;
		emergency_sync();
		hrtimer_forward_now(t, ns_to_ktime(3 * NSEC_PER_SEC));
		return HRTIMER_RESTART;
	}
	pr_emerg("seclog: uptime limit reached, rebooting to recovery\n");
	if (seclog_pmu) {
		regmap_write(seclog_pmu, PMU_INFORM2, SEC_POWER_RESET);
		regmap_write(seclog_pmu, PMU_INFORM3, SEC_RESET_REASON_BASE | 0x4);
	}
	emergency_restart();
	return HRTIMER_NORESTART;
}

/* A panic always lands in recovery, so the log can be read straight away. */
static int seclog_panic_notify(struct notifier_block *nb, unsigned long action, void *data)
{
	if (seclog_pmu) {
		regmap_write(seclog_pmu, PMU_INFORM2, SEC_POWER_RESET);
		regmap_write(seclog_pmu, PMU_INFORM3, SEC_RESET_REASON_BASE | 0x4);
	}
	return NOTIFY_DONE;
}

static struct notifier_block seclog_panic_nb = {
	.notifier_call = seclog_panic_notify,
	.priority = INT_MAX,
};

static int __init seclog_reboot_init(void)
{
	seclog_pmu = syscon_regmap_lookup_by_compatible("samsung,exynos9810-pmu");
	if (IS_ERR(seclog_pmu)) {
		pr_warn("seclog: no PMU syscon, reboot reasons disabled\n");
		seclog_pmu = NULL;
		return 0;
	}
	register_reboot_notifier(&seclog_reboot_nb);
	if (arm_recovery) {
		unsigned int rst_stat = 0;

		regmap_write(seclog_pmu, PMU_INFORM2, SEC_POWER_RESET);
		regmap_write(seclog_pmu, PMU_INFORM3, SEC_RESET_REASON_BASE | 0x4);

		/*
		 * S-Boot starts the normal image after a watchdog reset whatever INFORM3 says,
		 * so come back up once more, announced, to land in the recovery.
		 */
		regmap_read(seclog_pmu, PMU_RST_STAT, &rst_stat);
		pr_info("seclog: reset status 0x%08x\n", rst_stat);
		if (rst_stat & PMU_RST_STAT_WDT_CL0) {
			pr_emerg("seclog: previous reset was a watchdog bite, rebooting to recovery\n");
			kernel_restart("recovery");
		}
	}
	atomic_notifier_chain_register(&panic_notifier_list, &seclog_panic_nb);

	if (recovery_after) {
		s64 up = ktime_divns(ktime_get_boottime(), NSEC_PER_SEC);
		unsigned long delay = up + 3 >= recovery_after ? 1 : recovery_after - up - 3;

		pr_info("seclog: rebooting to recovery in %lu s\n", delay);
		hrtimer_setup(&seclog_recovery_timer, seclog_recovery_fn, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
		hrtimer_start(&seclog_recovery_timer, ns_to_ktime(delay * NSEC_PER_SEC),
			      HRTIMER_MODE_REL);
	}
	return 0;
}
late_initcall(seclog_reboot_init);
