// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos MCU IPC mailbox (AP <-> CP)
 *
 * Copyright (C) 2014 Samsung Electronics Co.Ltd
 * http://www.samsung.com
 *
 * 16 interrupts in each direction plus 64 shared 32 bit registers used to
 * exchange the status words of the modem interface. Ported from the Samsung
 * 4.9 driver (drivers/misc/mcu_ipc/mcu_ipc.c); the Argos IRQ affinity hooks
 * and the self test are gone, the affinity mask of the device tree is applied
 * directly.
 */

#include <linux/bitops.h>
#include <linux/cpumask.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/mcu_ipc.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/spinlock.h>

#include "regs-mcu_ipc.h"

struct mcu_ipc_handler {
	void *data;
	void (*handler)(void *data);
};

struct mcu_ipc_drv_data {
	u32 id;
	void __iomem *ioaddr;
	u32 registered_irq;
	unsigned long unmasked_irq;
	struct device *dev;
	struct mcu_ipc_handler hd[16];
	spinlock_t lock;	/* read-modify-write of the shared registers */
	spinlock_t reg_lock;	/* interrupt mask / status registers */
};

static struct mcu_ipc_drv_data mcu_dat[MCU_MAX];

static inline void mcu_ipc_writel(enum mcu_ipc_region id, u32 val, long reg)
{
	writel(val, mcu_dat[id].ioaddr + reg);
}

static inline u32 mcu_ipc_readl(enum mcu_ipc_region id, long reg)
{
	return readl(mcu_dat[id].ioaddr + reg);
}

bool mcu_ipc_is_ready(enum mcu_ipc_region id)
{
	return id < MCU_MAX && mcu_dat[id].ioaddr;
}
EXPORT_SYMBOL(mcu_ipc_is_ready);

void mcu_ipc_reg_dump(enum mcu_ipc_region id)
{
	unsigned long flags;
	u32 i;

	if (id >= MCU_MAX || !mcu_dat[id].ioaddr)
		return;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);
	for (i = 0; i < 4; i++)
		dev_err(mcu_dat[id].dev, "mbox dump: 0x%02x: 0x%04x\n", i,
			mcu_ipc_readl(id, EXYNOS_MCU_IPC_ISSR0 + 4 * i));
	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);
}
EXPORT_SYMBOL(mcu_ipc_reg_dump);

static irqreturn_t mcu_ipc_handler(int irq, void *data)
{
	struct mcu_ipc_drv_data *d = data;
	u32 id = d->id;
	u32 irq_stat, i;

	spin_lock(&d->reg_lock);

	/* raised interrupts, only those that are unmasked */
	irq_stat = mcu_ipc_readl(id, EXYNOS_MCU_IPC_INTSR0) & 0xFFFF0000;
	irq_stat &= d->unmasked_irq << 16;
	mcu_ipc_writel(id, irq_stat, EXYNOS_MCU_IPC_INTCR0);

	spin_unlock(&d->reg_lock);

	for (i = 0; i < 16 && irq_stat; i++) {
		if (!(irq_stat & BIT(i + 16)))
			continue;

		if ((BIT(i + 16) & d->registered_irq) && d->hd[i].handler)
			d->hd[i].handler(d->hd[i].data);
		else
			dev_err(d->dev, "Unregistered INT received.\n");

		irq_stat &= ~BIT(i + 16);
	}

	return IRQ_HANDLED;
}

int mbox_request_irq(enum mcu_ipc_region id, u32 int_num,
		     void (*handler)(void *), void *data)
{
	unsigned long flags;

	if (id >= MCU_MAX || !handler || int_num > 15)
		return -EINVAL;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);

	mcu_dat[id].hd[int_num].data = data;
	mcu_dat[id].hd[int_num].handler = handler;
	mcu_dat[id].registered_irq |= BIT(int_num + 16);
	set_bit(int_num, &mcu_dat[id].unmasked_irq);

	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);

	return 0;
}
EXPORT_SYMBOL(mbox_request_irq);

/* Unmask a single mailbox interrupt. */
int mbox_enable_irq(enum mcu_ipc_region id, u32 int_num)
{
	unsigned long flags;
	unsigned long tmp;

	if (id >= MCU_MAX || int_num > 15 ||
	    !(mcu_dat[id].registered_irq & BIT(int_num + 16)))
		return -EINVAL;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);

	tmp = mcu_ipc_readl(id, EXYNOS_MCU_IPC_INTMR0);
	if (test_and_clear_bit(int_num + 16, &tmp))
		mcu_ipc_writel(id, tmp, EXYNOS_MCU_IPC_INTMR0);

	set_bit(int_num, &mcu_dat[id].unmasked_irq);

	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);

	return 0;
}
EXPORT_SYMBOL(mbox_enable_irq);

/*
 * Check, and clear, the status of a masked interrupt: a masked interrupt has
 * its status bit set but raises no hard interrupt, so this tells whether a
 * new one arrived while it was masked.
 */
int mbox_check_irq(enum mcu_ipc_region id, u32 int_num)
{
	unsigned long flags;
	u32 irq_stat;

	if (id >= MCU_MAX || int_num > 15 ||
	    !(mcu_dat[id].registered_irq & BIT(int_num + 16)))
		return -EINVAL;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);

	if (test_bit(int_num, &mcu_dat[id].unmasked_irq)) {
		spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);
		return -EINVAL;
	}

	irq_stat = mcu_ipc_readl(id, EXYNOS_MCU_IPC_INTSR0) & BIT(int_num + 16);
	if (irq_stat)
		mcu_ipc_writel(id, irq_stat, EXYNOS_MCU_IPC_INTCR0);

	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);

	return irq_stat != 0;
}
EXPORT_SYMBOL(mbox_check_irq);

/* Mask a single mailbox interrupt. */
int mbox_disable_irq(enum mcu_ipc_region id, u32 int_num)
{
	unsigned long flags;
	unsigned long irq_mask;

	if (id >= MCU_MAX || int_num > 15 ||
	    !(mcu_dat[id].registered_irq & BIT(int_num + 16)))
		return -EINVAL;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);

	irq_mask = mcu_ipc_readl(id, EXYNOS_MCU_IPC_INTMR0);
	if (!test_and_set_bit(int_num + 16, &irq_mask)) {
		mcu_ipc_writel(id, irq_mask, EXYNOS_MCU_IPC_INTMR0);
		udelay(5);

		/* Re-raise the status bit so that check_irq() sees new events */
		mcu_ipc_writel(id, BIT(int_num + 16), EXYNOS_MCU_IPC_INTGR0);
		udelay(5);
	}

	clear_bit(int_num, &mcu_dat[id].unmasked_irq);

	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);

	return 0;
}
EXPORT_SYMBOL(mbox_disable_irq);

int mcu_ipc_unregister_handler(enum mcu_ipc_region id, u32 int_num,
			       void (*handler)(void *))
{
	unsigned long flags;

	if (id >= MCU_MAX || int_num > 15 || !handler ||
	    mcu_dat[id].hd[int_num].handler != handler)
		return -EINVAL;

	spin_lock_irqsave(&mcu_dat[id].reg_lock, flags);

	mcu_dat[id].hd[int_num].data = NULL;
	mcu_dat[id].hd[int_num].handler = NULL;
	mcu_dat[id].registered_irq &= ~BIT(int_num + 16);
	clear_bit(int_num, &mcu_dat[id].unmasked_irq);

	spin_unlock_irqrestore(&mcu_dat[id].reg_lock, flags);

	return 0;
}
EXPORT_SYMBOL(mcu_ipc_unregister_handler);

void mbox_set_interrupt(enum mcu_ipc_region id, u32 int_num)
{
	if (id < MCU_MAX && mcu_dat[id].ioaddr && int_num < 16)
		mcu_ipc_writel(id, BIT(int_num), EXYNOS_MCU_IPC_INTGR1);
}
EXPORT_SYMBOL(mbox_set_interrupt);

void mcu_ipc_send_command(enum mcu_ipc_region id, u32 int_num, u16 cmd)
{
	if (id >= MCU_MAX || !mcu_dat[id].ioaddr)
		return;

	if (int_num < 16)
		mcu_ipc_writel(id, cmd, EXYNOS_MCU_IPC_ISSR0 + 8 * int_num);

	mbox_set_interrupt(id, int_num);
}
EXPORT_SYMBOL(mcu_ipc_send_command);

u32 mbox_get_value(enum mcu_ipc_region id, u32 mbx_num)
{
	if (id < MCU_MAX && mcu_dat[id].ioaddr && mbx_num < MAX_MBOX_NUM)
		return mcu_ipc_readl(id, EXYNOS_MCU_IPC_ISSR0 + 4 * mbx_num);

	return 0;
}
EXPORT_SYMBOL(mbox_get_value);

void mbox_set_value(enum mcu_ipc_region id, u32 mbx_num, u32 msg)
{
	if (id < MCU_MAX && mcu_dat[id].ioaddr && mbx_num < MAX_MBOX_NUM)
		mcu_ipc_writel(id, msg, EXYNOS_MCU_IPC_ISSR0 + 4 * mbx_num);
}
EXPORT_SYMBOL(mbox_set_value);

u32 mbox_extract_value(enum mcu_ipc_region id, u32 mbx_num, u32 mask, u32 pos)
{
	return (mbox_get_value(id, mbx_num) >> pos) & mask;
}
EXPORT_SYMBOL(mbox_extract_value);

void mbox_update_value(enum mcu_ipc_region id, u32 mbx_num, u32 msg, u32 mask,
		       u32 pos)
{
	unsigned long flags;
	u32 val;

	if (id >= MCU_MAX || !mcu_dat[id].ioaddr)
		return;

	spin_lock_irqsave(&mcu_dat[id].lock, flags);

	val = mbox_get_value(id, mbx_num);
	val &= ~(mask << pos);
	val |= (msg & mask) << pos;
	mbox_set_value(id, mbx_num, val);

	spin_unlock_irqrestore(&mcu_dat[id].lock, flags);
}
EXPORT_SYMBOL(mbox_update_value);

void mbox_sw_reset(enum mcu_ipc_region id)
{
	u32 reg_val;

	if (id >= MCU_MAX || !mcu_dat[id].ioaddr)
		return;

	dev_info(mcu_dat[id].dev, "Reset Mailbox registers\n");

	reg_val = mcu_ipc_readl(id, EXYNOS_MCU_IPC_MCUCTLR);
	reg_val |= BIT(MCU_IPC_MCUCTLR_MSWRST);
	mcu_ipc_writel(id, reg_val, EXYNOS_MCU_IPC_MCUCTLR);

	udelay(5);
}
EXPORT_SYMBOL(mbox_sw_reset);

static int mcu_ipc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cpumask mask;
	u32 id, affinity;
	int irq, ret, cpu;

	ret = of_property_read_u32(dev->of_node, "mcu,id", &id);
	if (ret)
		return dev_err_probe(dev, ret, "missing mcu,id\n");
	if (id >= MCU_MAX)
		return dev_err_probe(dev, -EINVAL, "invalid mcu,id %u\n", id);

	mcu_dat[id].id = id;
	mcu_dat[id].dev = dev;
	spin_lock_init(&mcu_dat[id].lock);
	spin_lock_init(&mcu_dat[id].reg_lock);

	mcu_dat[id].ioaddr = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(mcu_dat[id].ioaddr)) {
		ret = PTR_ERR(mcu_dat[id].ioaddr);
		mcu_dat[id].ioaddr = NULL;
		return ret;
	}

	/* start from a clean mailbox: all pending interrupts cleared */
	mcu_ipc_writel(id, 0xFFFF, EXYNOS_MCU_IPC_INTCR1);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	ret = devm_request_irq(dev, irq, mcu_ipc_handler, 0, dev_name(dev),
			       &mcu_dat[id]);
	if (ret)
		return dev_err_probe(dev, ret, "can't request the mailbox IRQ\n");

	if (!of_property_read_u32(dev->of_node, "mcu,irq_affinity_mask",
				  &affinity)) {
		cpumask_clear(&mask);
		for_each_possible_cpu(cpu)
			if (affinity & BIT(cpu))
				cpumask_set_cpu(cpu, &mask);
		if (!cpumask_empty(&mask))
			irq_set_affinity(irq, &mask);
	}

	dev_info(dev, "mailbox %u ready\n", id);

	return 0;
}

static const struct of_device_id exynos_mcu_ipc_dt_match[] = {
	{ .compatible = "samsung,exynos-shd-ipc-mailbox", },
	{ }
};
MODULE_DEVICE_TABLE(of, exynos_mcu_ipc_dt_match);

static struct platform_driver mcu_ipc_driver = {
	.probe = mcu_ipc_probe,
	.driver = {
		.name = "mcu_ipc",
		.of_match_table = exynos_mcu_ipc_dt_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(mcu_ipc_driver);

MODULE_DESCRIPTION("Exynos MCU IPC mailbox");
MODULE_AUTHOR("<hy50.seo@samsung.com>");
MODULE_LICENSE("GPL");
