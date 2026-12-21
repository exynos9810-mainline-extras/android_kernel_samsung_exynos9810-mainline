// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung Exynos 9810 MIPI CSIS D-PHY driver
 *
 * The D-PHYs of the camera interfaces have no registers of their own that the
 * kernel has to program. What is left is releasing them from the power
 * isolation in the PMU and taking them out of reset in the ISP sysreg. Some of
 * the PHYs serve more than one CSIS (master/slave combinations), they stay
 * powered as long as any of its users is.
 *
 * Based on the driver of Samsung's 4.9 kernel (phy-exynos8895-mipi.c) by
 * Sewoon Park and Wooki Min.
 */

#include <linux/bits.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

#define MIPI_PHY_ISO_BYPASS	BIT(0)
#define MIPI_PHYS_MAX		4

struct exynos9810_mipi_phy;

struct exynos9810_mipi_phy_desc {
	struct exynos9810_mipi_phy *state;
	struct phy *phy;
	unsigned int iso_offset;
	unsigned int rst_bit;
};

struct exynos9810_mipi_phy {
	struct device *dev;
	bool keep_isolation;
	void __iomem *rst_regs;
	struct regmap *pmu;
	struct exynos9810_mipi_phy_desc phys[MIPI_PHYS_MAX];
};

/*
 * The isolation register and the reset bit of PHYs in the same group (the
 * two M1S2S2 ones) are shared. Keep the user count per isolation register.
 */
static DEFINE_MUTEX(exynos9810_mipi_phy_lock);
static struct {
	unsigned int iso_offset;
	unsigned int count;
} exynos9810_mipi_iso_users[8];

static unsigned int *exynos9810_mipi_iso_count(unsigned int iso_offset)
{
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(exynos9810_mipi_iso_users); i++) {
		if (exynos9810_mipi_iso_users[i].iso_offset == iso_offset)
			return &exynos9810_mipi_iso_users[i].count;
		if (!exynos9810_mipi_iso_users[i].iso_offset) {
			exynos9810_mipi_iso_users[i].iso_offset = iso_offset;
			return &exynos9810_mipi_iso_users[i].count;
		}
	}

	return NULL;
}

static void exynos9810_mipi_phy_reset(struct exynos9810_mipi_phy *state,
				      unsigned int bit, bool release)
{
	u32 val;

	if (!state->rst_regs || bit == UINT_MAX)
		return;

	/* assert the reset, release it before the PHY is used */
	val = readl(state->rst_regs);
	val &= ~BIT(bit);
	writel(val, state->rst_regs);

	if (release)
		writel(val | BIT(bit), state->rst_regs);
}

static int exynos9810_mipi_phy_power_on(struct phy *phy)
{
	struct exynos9810_mipi_phy_desc *desc = phy_get_drvdata(phy);
	struct exynos9810_mipi_phy *state = desc->state;
	unsigned int *count;
	int ret = 0;

	mutex_lock(&exynos9810_mipi_phy_lock);

	count = exynos9810_mipi_iso_count(desc->iso_offset);
	if (!count) {
		ret = -ENOSPC;
		goto out;
	}

	/* bypass the isolation for the first user of the register */
	if (!(*count)++) {
		ret = regmap_update_bits(state->pmu, desc->iso_offset,
					 MIPI_PHY_ISO_BYPASS, MIPI_PHY_ISO_BYPASS);
		if (ret) {
			(*count)--;
			goto out;
		}
	}

	exynos9810_mipi_phy_reset(state, desc->rst_bit, true);
out:
	mutex_unlock(&exynos9810_mipi_phy_lock);

	return ret;
}

static int exynos9810_mipi_phy_power_off(struct phy *phy)
{
	struct exynos9810_mipi_phy_desc *desc = phy_get_drvdata(phy);
	struct exynos9810_mipi_phy *state = desc->state;
	unsigned int *count;
	int ret = 0;

	mutex_lock(&exynos9810_mipi_phy_lock);

	count = exynos9810_mipi_iso_count(desc->iso_offset);
	if (!count || !*count) {
		ret = -EINVAL;
		goto out;
	}

	exynos9810_mipi_phy_reset(state, desc->rst_bit, false);

	/*
	 * A D-PHY that is shared with the display (DSIM) must not be isolated
	 * again, the panel link would die with it.
	 */
	if (!--(*count) && !state->keep_isolation)
		ret = regmap_update_bits(state->pmu, desc->iso_offset,
					 MIPI_PHY_ISO_BYPASS, 0);
out:
	mutex_unlock(&exynos9810_mipi_phy_lock);

	return ret;
}

static const struct phy_ops exynos9810_mipi_phy_ops = {
	.power_on	= exynos9810_mipi_phy_power_on,
	.power_off	= exynos9810_mipi_phy_power_off,
	.owner		= THIS_MODULE,
};

static struct phy *exynos9810_mipi_phy_xlate(struct device *dev,
					     const struct of_phandle_args *args)
{
	struct exynos9810_mipi_phy *state = dev_get_drvdata(dev);

	if (args->args_count < 1 || args->args[0] >= MIPI_PHYS_MAX ||
	    !state->phys[args->args[0]].phy)
		return ERR_PTR(-ENODEV);

	return state->phys[args->args[0]].phy;
}

static int exynos9810_mipi_phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct exynos9810_mipi_phy *state;
	struct phy_provider *provider;
	unsigned int iso[MIPI_PHYS_MAX], rst[MIPI_PHYS_MAX];
	struct resource res;
	int i, count, ret;

	state = devm_kzalloc(dev, sizeof(*state), GFP_KERNEL);
	if (!state)
		return -ENOMEM;

	state->dev = dev;
	dev_set_drvdata(dev, state);

	state->pmu = syscon_regmap_lookup_by_phandle(np, "samsung,pmu-syscon");
	if (IS_ERR(state->pmu))
		return dev_err_probe(dev, PTR_ERR(state->pmu), "no PMU regmap\n");

	state->keep_isolation = of_property_read_bool(np, "samsung,shared-with-display");

	count = of_property_count_u32_elems(np, "isolation");
	if (count <= 0 || count > MIPI_PHYS_MAX)
		return dev_err_probe(dev, -EINVAL, "bad isolation property\n");

	ret = of_property_read_u32_array(np, "isolation", iso, count);
	if (ret)
		return ret;

	for (i = 0; i < MIPI_PHYS_MAX; i++)
		rst[i] = UINT_MAX;
	of_property_read_u32_array(np, "reset", rst, count);

	/*
	 * The reset register is shared by all the PHY nodes, which is why it is
	 * only mapped and not claimed.
	 */
	ret = of_address_to_resource(np, 0, &res);
	if (ret)
		return dev_err_probe(dev, ret, "no reset register\n");

	state->rst_regs = devm_ioremap(dev, res.start, resource_size(&res));
	if (!state->rst_regs)
		return dev_err_probe(dev, -ENOMEM, "cannot map the reset register\n");

	for (i = 0; i < count; i++) {
		struct exynos9810_mipi_phy_desc *desc = &state->phys[i];

		desc->state = state;
		desc->iso_offset = iso[i];
		desc->rst_bit = rst[i];
		desc->phy = devm_phy_create(dev, NULL, &exynos9810_mipi_phy_ops);
		if (IS_ERR(desc->phy))
			return PTR_ERR(desc->phy);

		phy_set_drvdata(desc->phy, desc);
	}

	provider = devm_of_phy_provider_register(dev, exynos9810_mipi_phy_xlate);

	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id exynos9810_mipi_phy_of_match[] = {
	{ .compatible = "samsung,exynos9810-mipi-phy-m4s4-top" },
	{ .compatible = "samsung,exynos9810-mipi-phy-m4s4-mod" },
	{ .compatible = "samsung,exynos9810-mipi-phy-m1s2s2" },
	{ }
};
MODULE_DEVICE_TABLE(of, exynos9810_mipi_phy_of_match);

static struct platform_driver exynos9810_mipi_phy_driver = {
	.probe = exynos9810_mipi_phy_probe,
	.driver = {
		.name = "exynos9810-mipi-phy",
		.of_match_table = exynos9810_mipi_phy_of_match,
		.suppress_bind_attrs = true,
	},
};
module_platform_driver(exynos9810_mipi_phy_driver);

MODULE_DESCRIPTION("Samsung Exynos 9810 MIPI CSIS D-PHY driver");
MODULE_LICENSE("GPL");
