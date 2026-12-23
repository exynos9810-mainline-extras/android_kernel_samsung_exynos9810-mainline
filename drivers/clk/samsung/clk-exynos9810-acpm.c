// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos 9810 ACPM DVFS clocks.
 *
 * The APM firmware owns the PLLs, dividers and rail voltages of the DVFS
 * domains (MIF, INT, G3D, DISP, ...). The AP only sends it a target
 * frequency, so every domain is exposed as a clock with set_rate() and no
 * parent. The firmware answers a rate query with 0, hence the rate seen by
 * the clock framework is the last one requested (0 until the first request,
 * so that the first vote always reaches the firmware).
 */

#include <linux/clk-provider.h>
#include <linux/device.h>
#include <linux/minmax.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

#include <dt-bindings/clock/samsung,exynos9810-acpm.h>

struct acpm_dvfs_clk {
	struct clk_hw hw;
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	unsigned int domain;
	unsigned long rate;
};

#define to_acpm_dvfs_clk(_hw) container_of(_hw, struct acpm_dvfs_clk, hw)

static unsigned long acpm_dvfs_recalc_rate(struct clk_hw *hw, unsigned long parent_rate)
{
	return to_acpm_dvfs_clk(hw)->rate;
}

/*
 * Limits for the domains that several drivers share, or that the boot chain
 * expects to stay up. Each driver sets these clocks directly, so without a
 * floor the last one to drop its request would starve all the others. The
 * floors are the levels S-Boot leaves.
 *
 * MIF also has a ceiling: a switch to its top level, 2093 MHz, freezes the
 * whole SoC.
 */
static const struct {
	unsigned long min, max;
} acpm_dvfs_limits[CLK_ACPM_DVFS_NR] = {
	[CLK_ACPM_DVFS_MIF] = { 1794000000, 1794000000 },
	[CLK_ACPM_DVFS_INT] = { 534000000 },
	[CLK_ACPM_DVFS_INTCAM] = { 630000000 },
	[CLK_ACPM_DVFS_CAM] = { 590000000 },
};

static int acpm_dvfs_determine_rate(struct clk_hw *hw, struct clk_rate_request *req)
{
	struct acpm_dvfs_clk *c = to_acpm_dvfs_clk(hw);
	unsigned long min = acpm_dvfs_limits[c->domain].min;
	unsigned long max = acpm_dvfs_limits[c->domain].max;

	/* The firmware snaps to its own table; do not round here. */
	req->rate = DIV_ROUND_CLOSEST(req->rate, 1000) * 1000;
	req->rate = max(req->rate, min);
	if (max)
		req->rate = min(req->rate, max);
	return 0;
}

static int acpm_dvfs_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
	struct acpm_dvfs_clk *c = to_acpm_dvfs_clk(hw);
	int ret;

	ret = exynos9810_acpm_dvfs_set(c->acpm, c->channel, c->domain, rate / 1000);
	if (ret)
		return ret;
	c->rate = rate;
	return 0;
}

static const struct clk_ops acpm_dvfs_ops = {
	.recalc_rate = acpm_dvfs_recalc_rate,
	.determine_rate = acpm_dvfs_determine_rate,
	.set_rate = acpm_dvfs_set_rate,
};

static const char *const acpm_dvfs_names[CLK_ACPM_DVFS_NR] = {
	[CLK_ACPM_DVFS_MIF] = "acpm_dvfs_mif",
	[CLK_ACPM_DVFS_INT] = "acpm_dvfs_int",
	[CLK_ACPM_DVFS_CPUCL0] = "acpm_dvfs_cpucl0",
	[CLK_ACPM_DVFS_CPUCL1] = "acpm_dvfs_cpucl1",
	[CLK_ACPM_DVFS_G3D] = "acpm_dvfs_g3d",
	[CLK_ACPM_DVFS_INTCAM] = "acpm_dvfs_intcam",
	[CLK_ACPM_DVFS_FSYS0] = "acpm_dvfs_fsys0",
	[CLK_ACPM_DVFS_CAM] = "acpm_dvfs_cam",
	[CLK_ACPM_DVFS_DISP] = "acpm_dvfs_disp",
	[CLK_ACPM_DVFS_AUD] = "acpm_dvfs_aud",
	[CLK_ACPM_DVFS_IVA] = "acpm_dvfs_iva",
	[CLK_ACPM_DVFS_SCORE] = "acpm_dvfs_score",
	[CLK_ACPM_DVFS_CP] = "acpm_dvfs_cp",
};

static int acpm_dvfs_clk_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct clk_hw_onecell_data *data;
	struct exynos9810_acpm *acpm;
	struct acpm_dvfs_clk *clks;
	unsigned int ch, i;
	int ret;

	acpm = exynos9810_acpm_get(dev->of_node, &ch);
	if (IS_ERR(acpm))
		return dev_err_probe(dev, PTR_ERR(acpm), "ACPM not available\n");

	data = devm_kzalloc(dev, struct_size(data, hws, CLK_ACPM_DVFS_NR), GFP_KERNEL);
	clks = devm_kcalloc(dev, CLK_ACPM_DVFS_NR, sizeof(*clks), GFP_KERNEL);
	if (!data || !clks)
		return -ENOMEM;

	data->num = CLK_ACPM_DVFS_NR;
	for (i = 0; i < CLK_ACPM_DVFS_NR; i++) {
		struct clk_init_data init = {
			.name = acpm_dvfs_names[i],
			.ops = &acpm_dvfs_ops,
		};

		clks[i].acpm = acpm;
		clks[i].channel = ch;
		clks[i].domain = i;
		clks[i].hw.init = &init;
		ret = devm_clk_hw_register(dev, &clks[i].hw);
		if (ret)
			return dev_err_probe(dev, ret, "cannot register %s\n", init.name);
		data->hws[i] = &clks[i].hw;
	}

	return devm_of_clk_add_hw_provider(dev, of_clk_hw_onecell_get, data);
}

static const struct of_device_id acpm_dvfs_clk_of_match[] = {
	{ .compatible = "samsung,exynos9810-acpm-dvfs" },
	{ }
};
MODULE_DEVICE_TABLE(of, acpm_dvfs_clk_of_match);

static struct platform_driver acpm_dvfs_clk_driver = {
	.probe = acpm_dvfs_clk_probe,
	.driver = {
		.name = "exynos9810-acpm-dvfs-clk",
		.of_match_table = acpm_dvfs_clk_of_match,
	},
};
module_platform_driver(acpm_dvfs_clk_driver);

MODULE_DESCRIPTION("Exynos 9810 ACPM DVFS clock provider");
MODULE_LICENSE("GPL");
