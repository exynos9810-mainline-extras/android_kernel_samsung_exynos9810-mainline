// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos USI v2 (Universal Serial Interface) protocol selector
 *
 * Each USI block can be an I2C, SPI or UART controller; the choice is a one-word
 * "SW_CONF" register. S-Boot configures the ones it uses, the kernel re-asserts the
 * mode from the device tree (and again on resume, the block loses it in LPA).
 * Ported from the Samsung 4.9 driver (drivers/soc/samsung/usi_v2.c).
 */
#include <linux/clk.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm.h>
#include <linux/string.h>

#define USI_V2_UART	BIT(0)
#define USI_V2_SPI	BIT(1)
#define USI_V2_I2C	BIT(2)

struct usi_v2 {
	void __iomem *base;
	u32 mode;
};

static int usi_v2_mode(const char *name)
{
	if (!strcmp(name, "i2c"))
		return USI_V2_I2C;
	if (!strcmp(name, "spi"))
		return USI_V2_SPI;
	if (!strcmp(name, "uart"))
		return USI_V2_UART;
	return -EINVAL;
}

static int usi_v2_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	const char *name;
	struct usi_v2 *u;
	struct clk_bulk_data *clks;
	int mode, ret;

	u = devm_kzalloc(dev, sizeof(*u), GFP_KERNEL);
	if (!u)
		return -ENOMEM;

	u->base = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(u->base))
		return PTR_ERR(u->base);

	/* the wrapper's own clocks (bus clock, reset synchroniser) must run for the block to exist */
	ret = devm_clk_bulk_get_all_enabled(dev, &clks);
	if (ret < 0)
		return dev_err_probe(dev, ret, "clocks\n");

	if (of_property_read_string(dev->of_node, "usi_v2_mode", &name))
		return dev_err_probe(dev, -EINVAL, "missing usi_v2_mode\n");
	mode = usi_v2_mode(name);
	if (mode < 0)
		return dev_err_probe(dev, mode, "bad usi_v2_mode %s\n", name);
	u->mode = mode;

	platform_set_drvdata(pdev, u);
	writel(u->mode, u->base);
	dev_info(dev, "USI v2 mode %s (readback %#x)\n", name, readl(u->base));
	return 0;
}

static int usi_v2_resume(struct device *dev)
{
	struct usi_v2 *u = dev_get_drvdata(dev);

	writel(u->mode, u->base);
	return 0;
}

static DEFINE_NOIRQ_DEV_PM_OPS(usi_v2_pm, NULL, usi_v2_resume);

static const struct of_device_id usi_v2_of_match[] = {
	{ .compatible = "samsung,exynos-usi-v2" },
	{ }
};

static struct platform_driver usi_v2_driver = {
	.driver = {
		.name = "exynos-usi-v2",
		.of_match_table = usi_v2_of_match,
		.pm = pm_sleep_ptr(&usi_v2_pm),
	},
	.probe = usi_v2_probe,
};
builtin_platform_driver(usi_v2_driver);

MODULE_DESCRIPTION("Exynos USI v2 protocol selector");
MODULE_LICENSE("GPL");
