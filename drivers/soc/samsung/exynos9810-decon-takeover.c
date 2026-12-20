// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 DECON command-mode "takeover" (bring-up aid)
 *
 * The bootloader leaves DECON_F -> DSIM -> S6E3HA8 running in command mode with
 * the splash buffer (the simple-framebuffer) as DMA source. A command mode panel
 * only shows a new frame when DECON is told to push one (HW trigger on the panel's
 * TE signal). Until the real DECON/DPP/DSIM DRM driver exists this driver keeps
 * re-arming the trigger so what simpledrm draws into the framebuffer reaches the
 * panel. It also dumps the DECON registers to help writing that driver.
 */
#include <linux/hrtimer.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>

#define DECON_GLOBAL_CONTROL		0x0000
#define DECON_INTERRUPT_PENDING		0x004c
#define DECON_HW_SW_TRIG_CONTROL	0x0070
#define  HW_TRIG_MASK_DECON		BIT(4)
#define  HW_TRIG_EN			BIT(0)

struct decon_takeover {
	struct device *dev;
	void __iomem *regs;
	struct hrtimer timer;
	ktime_t period;
	unsigned long ticks;
};

static enum hrtimer_restart decon_tick(struct hrtimer *t)
{
	struct decon_takeover *d = container_of(t, struct decon_takeover, timer);
	u32 v = readl(d->regs + DECON_HW_SW_TRIG_CONTROL);

	v &= ~HW_TRIG_MASK_DECON;
	v |= HW_TRIG_EN;
	writel(v, d->regs + DECON_HW_SW_TRIG_CONTROL);
	/* acknowledge frame start/done so the status stays readable */
	writel(readl(d->regs + DECON_INTERRUPT_PENDING), d->regs + DECON_INTERRUPT_PENDING);

	d->ticks++;
	hrtimer_forward_now(t, d->period);
	return HRTIMER_RESTART;
}

static int decon_takeover_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct decon_takeover *d;
	u32 hz = 30;

	d = devm_kzalloc(dev, sizeof(*d), GFP_KERNEL);
	if (!d)
		return -ENOMEM;
	d->dev = dev;
	d->regs = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(d->regs))
		return PTR_ERR(d->regs);

	of_property_read_u32(dev->of_node, "samsung,trigger-hz", &hz);
	d->period = ktime_set(0, NSEC_PER_SEC / hz);

	/* the pinctrl core has selected "default" (panel TE routed to DECON) already */
	hrtimer_setup(&d->timer, decon_tick, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
	hrtimer_start(&d->timer, d->period, HRTIMER_MODE_REL);
	platform_set_drvdata(pdev, d);
	dev_info(dev, "re-arming the HW trigger at %u Hz\n", hz);
	return 0;
}

static const struct of_device_id decon_takeover_of_match[] = {
	{ .compatible = "samsung,exynos9810-decon-takeover" },
	{ }
};

static struct platform_driver decon_takeover_driver = {
	.probe = decon_takeover_probe,
	.driver = {
		.name = "exynos9810-decon-takeover",
		.of_match_table = decon_takeover_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(decon_takeover_driver);
