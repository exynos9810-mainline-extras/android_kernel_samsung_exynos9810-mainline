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
#include <linux/reboot.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

#include <dt-bindings/clock/samsung,exynos9810-acpm.h>

struct acpm_dvfs_clk {
	struct clk_hw hw;
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	unsigned int domain;
	unsigned long rate;
	struct acpm_dvfs_clk *mif;	/* the MIF clock, for G3D */
	/* MIF only */
	unsigned long gpu_rate;		/* what the GPU's speed needs */
	unsigned long sent_rate;	/* last one the firmware was given */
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
 * MIF scales between the ends of the chip's table. The tables also list
 * 2093 MHz, above this chip's limit: switching to it freezes the whole SoC.
 *
 * MIF always runs at the highest minimum its users ask for with
 * clk_set_min_rate(), and clk_set_rate() has no effect on it. Following the
 * requested rate would not work: the clock framework remembers a minimum it
 * had to apply as the requested rate, so MIF could never come down again.
 * A minimum above the ceiling would make every later change fail.
 */
static const struct {
	unsigned long min, max;
} acpm_dvfs_limits[CLK_ACPM_DVFS_NR] = {
	[CLK_ACPM_DVFS_MIF] = { 421000000, 1794000000 },
	[CLK_ACPM_DVFS_INT] = { 534000000 },
	[CLK_ACPM_DVFS_INTCAM] = { 630000000 },
	[CLK_ACPM_DVFS_CAM] = { 590000000 },
};

static int acpm_dvfs_determine_rate(struct clk_hw *hw, struct clk_rate_request *req)
{
	struct acpm_dvfs_clk *c = to_acpm_dvfs_clk(hw);
	unsigned long min = acpm_dvfs_limits[c->domain].min;
	unsigned long max = acpm_dvfs_limits[c->domain].max;

	/* req->min_rate is the highest of all users' minimums */
	if (c->domain == CLK_ACPM_DVFS_MIF)
		req->rate = req->min_rate;

	/* The firmware snaps to its own table; do not round here. */
	req->rate = DIV_ROUND_CLOSEST(req->rate, 1000) * 1000;
	req->rate = max(req->rate, min);
	if (max)
		req->rate = min(req->rate, max);
	return 0;
}

/* MIF level the vendor kernel asks for at each GPU speed; none when idling */
static unsigned long acpm_mif_for_gpu(unsigned long rate)
{
	if (rate >= 546000000)
		return 1794000000;
	if (rate >= 455000000)
		return 1539000000;
	if (rate >= 338000000)
		return 1352000000;
	if (rate >= 299000000)
		return 1014000000;
	return 0;
}

static int acpm_dvfs_send(struct acpm_dvfs_clk *c, unsigned long rate)
{
	return exynos9810_acpm_dvfs_set(c->acpm, c->channel, c->domain, rate / 1000);
}

/* MIF runs at the higher of what its users ask and what the GPU needs */
static int acpm_mif_apply(struct acpm_dvfs_clk *mif)
{
	unsigned long rate = max(mif->rate, mif->gpu_rate);
	int ret;

	if (!rate || rate == mif->sent_rate)
		return 0;

	ret = acpm_dvfs_send(mif, rate);
	if (!ret)
		mif->sent_rate = rate;
	return ret;
}

/* The clock framework's prepare lock serialises all of these */
static int acpm_dvfs_set_rate(struct clk_hw *hw, unsigned long rate, unsigned long parent_rate)
{
	struct acpm_dvfs_clk *c = to_acpm_dvfs_clk(hw);
	unsigned long old = c->rate;
	int ret;

	if (c->domain == CLK_ACPM_DVFS_MIF) {
		c->rate = rate;
		ret = acpm_mif_apply(c);
		if (ret)
			c->rate = old;
		return ret;
	}

	ret = acpm_dvfs_send(c, rate);
	if (ret)
		return ret;
	c->rate = rate;

	if (c->domain == CLK_ACPM_DVFS_G3D) {
		c->mif->gpu_rate = acpm_mif_for_gpu(rate);
		ret = acpm_mif_apply(c->mif);
		if (ret)
			pr_warn_ratelimited("exynos9810-acpm-dvfs: MIF for the GPU: %d\n", ret);
	}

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

/*
 * Before it changes the memory clock, the firmware wants to know the levels
 * and the lowest INT clock each one needs, as the vendor kernel's MIF devfreq
 * driver sends them. The values are those of the chip's tables. 2093 MHz is
 * in the tables too, but their limit for MIF is 1794 MHz.
 */
#define ACPM_MIF_TABLE_CHANNEL	1
#define ACPM_MIF_DATA_INIT	5
#define ACPM_MIF_SET_CONST	1
#define ACPM_MIF_BOOT_KHZ	1794000

static const struct {
	u32 mif_khz, int_khz;
} acpm_mif_levels[] = {
	{ 1794000, 400000 },
	{ 1539000, 336000 },
	{ 1352000, 336000 },
	{ 1014000, 107000 },
	{  845000, 107000 },
	{  676000, 107000 },
	{  546000, 107000 },
	{  421000, 107000 },
};

static int acpm_mif_send_table(struct exynos9810_acpm *acpm)
{
	u32 cmd[4];
	int i, ret;

	for (i = 0; i <= ARRAY_SIZE(acpm_mif_levels); i++) {
		bool last = i == ARRAY_SIZE(acpm_mif_levels);

		cmd[0] = i;
		cmd[1] = last ? ACPM_MIF_BOOT_KHZ : acpm_mif_levels[i].mif_khz;
		cmd[2] = ACPM_MIF_DATA_INIT;
		cmd[3] = last ? ACPM_MIF_SET_CONST : acpm_mif_levels[i].int_khz;

		ret = exynos9810_acpm_xfer(acpm, ACPM_MIF_TABLE_CHANNEL, cmd);
		if (ret)
			return ret;
	}

	return 0;
}

/*
 * A reset leaves the memory as it was, and the boot loader expects the level
 * it left behind. The vendor MIF driver raises the clock before restarting.
 */
static int acpm_mif_restart(struct sys_off_data *data)
{
	struct acpm_dvfs_clk *mif = data->cb_data;

	if (exynos9810_acpm_dvfs_set_atomic(mif->acpm, mif->channel, ACPM_DVFS_MIF,
					    ACPM_MIF_BOOT_KHZ))
		pr_emerg("exynos9810-acpm-dvfs: cannot raise MIF for the restart\n");

	return NOTIFY_DONE;
}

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

	ret = acpm_mif_send_table(acpm);
	if (ret)
		dev_warn(dev, "cannot send the MIF table: %d\n", ret);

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
		clks[i].mif = &clks[CLK_ACPM_DVFS_MIF];
		ret = devm_clk_hw_register(dev, &clks[i].hw);
		if (ret)
			return dev_err_probe(dev, ret, "cannot register %s\n", init.name);
		data->hws[i] = &clks[i].hw;
	}

	ret = devm_register_sys_off_handler(dev, SYS_OFF_MODE_RESTART, SYS_OFF_PRIO_FIRMWARE + 1,
					    acpm_mif_restart, &clks[CLK_ACPM_DVFS_MIF]);
	if (ret)
		return dev_err_probe(dev, ret, "cannot register the restart handler\n");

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
