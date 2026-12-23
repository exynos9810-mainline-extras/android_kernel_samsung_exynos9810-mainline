// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung S2MPB02 camera PMIC regulators
 *
 * Based on the Samsung 4.9 driver (drivers/regulator/s2mpb02-regulator.c).
 */
#include <linux/mfd/s2mpb02.h>
#include <linux/of.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>

#define S2MPB02_LDO_VSEL_MASK		0x7f
#define S2MPB02_LDO_ENABLE_MASK		0x80
#define S2MPB02_BUCK_VSEL_MASK		0xff
#define S2MPB02_BUCK_ENABLE_MASK	0xc0

/* the output slews at 12 mV/us */
#define S2MPB02_RAMP_DELAY		12000

#define S2MPB02_ENABLE_TIME_LDO		180
#define S2MPB02_ENABLE_TIME_BUCK	100
#define S2MPB02_ENABLE_TIME_BB		210

static const struct regulator_ops s2mpb02_ops = {
	.list_voltage		= regulator_list_voltage_linear,
	.map_voltage		= regulator_map_voltage_linear,
	.is_enabled		= regulator_is_enabled_regmap,
	.enable			= regulator_enable_regmap,
	.disable		= regulator_disable_regmap,
	.get_voltage_sel	= regulator_get_voltage_sel_regmap,
	.set_voltage_sel	= regulator_set_voltage_sel_regmap,
	.set_voltage_time_sel	= regulator_set_voltage_time_sel,
};

#define S2MPB02_LDO(n, step)						\
	{								\
		.name		= "s2mpb02-ldo" #n,			\
		.of_match	= of_match_ptr("s2mpb02-ldo" #n),	\
		.regulators_node = of_match_ptr("regulators"),		\
		.id		= n,					\
		.ops		= &s2mpb02_ops,				\
		.type		= REGULATOR_VOLTAGE,			\
		.owner		= THIS_MODULE,				\
		.min_uV		= 600000,				\
		.uV_step	= step,					\
		.n_voltages	= S2MPB02_LDO_VSEL_MASK + 1,		\
		.vsel_reg	= S2MPB02_REG_L1CTRL + (n) - 1,		\
		.vsel_mask	= S2MPB02_LDO_VSEL_MASK,		\
		.enable_reg	= S2MPB02_REG_L1CTRL + (n) - 1,		\
		.enable_mask	= S2MPB02_LDO_ENABLE_MASK,		\
		.enable_time	= S2MPB02_ENABLE_TIME_LDO,		\
		.ramp_delay	= S2MPB02_RAMP_DELAY,			\
	}

#define S2MPB02_BUCK(n, sname, min, step, vreg, ereg, etime)		\
	{								\
		.name		= sname,				\
		.of_match	= of_match_ptr(sname),			\
		.regulators_node = of_match_ptr("regulators"),		\
		.id		= n,					\
		.ops		= &s2mpb02_ops,				\
		.type		= REGULATOR_VOLTAGE,			\
		.owner		= THIS_MODULE,				\
		.min_uV		= min,					\
		.uV_step	= step,					\
		.n_voltages	= S2MPB02_BUCK_VSEL_MASK + 1,		\
		.vsel_reg	= vreg,					\
		.vsel_mask	= S2MPB02_BUCK_VSEL_MASK,		\
		.enable_reg	= ereg,					\
		.enable_mask	= S2MPB02_BUCK_ENABLE_MASK,		\
		.enable_time	= etime,				\
		.ramp_delay	= S2MPB02_RAMP_DELAY,			\
	}

/* LDO1-5 step 12.5 mV, LDO6-18 step 25 mV */
static const struct regulator_desc s2mpb02_regulators[] = {
	S2MPB02_LDO(1, 12500), S2MPB02_LDO(2, 12500), S2MPB02_LDO(3, 12500),
	S2MPB02_LDO(4, 12500), S2MPB02_LDO(5, 12500), S2MPB02_LDO(6, 25000),
	S2MPB02_LDO(7, 25000), S2MPB02_LDO(8, 25000), S2MPB02_LDO(9, 25000),
	S2MPB02_LDO(10, 25000), S2MPB02_LDO(11, 25000), S2MPB02_LDO(12, 25000),
	S2MPB02_LDO(13, 25000), S2MPB02_LDO(14, 25000), S2MPB02_LDO(15, 25000),
	S2MPB02_LDO(16, 25000), S2MPB02_LDO(17, 25000), S2MPB02_LDO(18, 25000),
	S2MPB02_BUCK(19, "s2mpb02-buck1", 400000, 6250,
		     S2MPB02_REG_B1CTRL2, S2MPB02_REG_B1CTRL1, S2MPB02_ENABLE_TIME_BUCK),
	S2MPB02_BUCK(20, "s2mpb02-buck2", 400000, 6250,
		     S2MPB02_REG_B2CTRL2, S2MPB02_REG_B2CTRL1, S2MPB02_ENABLE_TIME_BUCK),
	S2MPB02_BUCK(21, "s2mpb02-bb", 2600000, 12500,
		     S2MPB02_REG_BB1CTRL2, S2MPB02_REG_BB1CTRL1, S2MPB02_ENABLE_TIME_BB),
};

static int s2mpb02_regulator_probe(struct platform_device *pdev)
{
	struct device *parent = pdev->dev.parent;
	struct regulator_config config = { };
	int i;

	config.dev = parent;
	config.regmap = dev_get_regmap(parent, NULL);
	if (!config.regmap)
		return dev_err_probe(&pdev->dev, -ENODEV, "no regmap\n");

	for (i = 0; i < ARRAY_SIZE(s2mpb02_regulators); i++) {
		struct regulator_dev *rdev;

		rdev = devm_regulator_register(&pdev->dev, &s2mpb02_regulators[i], &config);
		if (IS_ERR(rdev))
			return dev_err_probe(&pdev->dev, PTR_ERR(rdev), "%s\n",
					     s2mpb02_regulators[i].name);
	}

	return 0;
}

static const struct platform_device_id s2mpb02_regulator_id[] = {
	{ "s2mpb02-regulator" },
	{ }
};
MODULE_DEVICE_TABLE(platform, s2mpb02_regulator_id);

static struct platform_driver s2mpb02_regulator_driver = {
	.driver = {
		.name = "s2mpb02-regulator",
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
	},
	.probe = s2mpb02_regulator_probe,
	.id_table = s2mpb02_regulator_id,
};
module_platform_driver(s2mpb02_regulator_driver);

MODULE_DESCRIPTION("Samsung S2MPB02 camera PMIC regulator driver");
MODULE_LICENSE("GPL");
