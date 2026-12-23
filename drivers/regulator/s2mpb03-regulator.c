// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung S2MPB03 camera PMIC: seven LDOs, the rails of the rear main camera
 * on the Galaxy S9+.
 *
 * Based on the Samsung 4.9 driver (drivers/regulator/s2mpb03.c).
 */
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>

#define S2MPB03_REG_L1CTRL		0x03
#define S2MPB03_REG_LDO_SLEW1		0x0a
#define S2MPB03_REG_LDO_SLEW2		0x0b

#define S2MPB03_SLEW1_LDO2_REMOTE_SENSE	BIT(0)
#define S2MPB03_SLEW2_DRAM_DSCH1	BIT(0)
#define S2MPB03_SLEW2_DRAM_DSCH2	BIT(1)
#define S2MPB03_SLEW2_L6_SLEW		GENMASK(5, 4)
#define S2MPB03_SLEW2_L5_SLEW		GENMASK(7, 6)

#define S2MPB03_LDO_VSEL_MASK		0x3f
#define S2MPB03_LDO_ENABLE_MASK		0x80

#define S2MPB03_ENABLE_TIME_LDO		150

static const struct regulator_ops s2mpb03_ops = {
	.list_voltage		= regulator_list_voltage_linear,
	.map_voltage		= regulator_map_voltage_linear,
	.is_enabled		= regulator_is_enabled_regmap,
	.enable			= regulator_enable_regmap,
	.disable		= regulator_disable_regmap,
	.get_voltage_sel	= regulator_get_voltage_sel_regmap,
	.set_voltage_sel	= regulator_set_voltage_sel_regmap,
};

#define S2MPB03_LDO(n, min, step)					\
	{								\
		.name		= "s2mpb03-ldo" #n,			\
		.of_match	= of_match_ptr("s2mpb03-ldo" #n),	\
		.regulators_node = of_match_ptr("regulators"),		\
		.id		= n,					\
		.ops		= &s2mpb03_ops,				\
		.type		= REGULATOR_VOLTAGE,			\
		.owner		= THIS_MODULE,				\
		.min_uV		= min,					\
		.uV_step	= step,					\
		.n_voltages	= S2MPB03_LDO_VSEL_MASK + 1,		\
		.vsel_reg	= S2MPB03_REG_L1CTRL + (n) - 1,		\
		.vsel_mask	= S2MPB03_LDO_VSEL_MASK,		\
		.enable_reg	= S2MPB03_REG_L1CTRL + (n) - 1,		\
		.enable_mask	= S2MPB03_LDO_ENABLE_MASK,		\
		.enable_time	= S2MPB03_ENABLE_TIME_LDO,		\
	}

static const struct regulator_desc s2mpb03_regulators[] = {
	S2MPB03_LDO(1, 700000, 12500),
	S2MPB03_LDO(2, 700000, 12500),
	S2MPB03_LDO(3, 700000, 25000),
	S2MPB03_LDO(4, 700000, 12500),
	S2MPB03_LDO(5, 1800000, 25000),
	S2MPB03_LDO(6, 1800000, 25000),
	S2MPB03_LDO(7, 1800000, 25000),
};

static const struct regmap_config s2mpb03_regmap_config = {
	.reg_bits	= 8,
	.val_bits	= 8,
	.max_register	= S2MPB03_REG_LDO_SLEW2,
};

static int s2mpb03_probe(struct i2c_client *i2c)
{
	struct regulator_config config = { };
	struct device *dev = &i2c->dev;
	unsigned int slew = 0;
	struct regmap *regmap;
	int i, ret;
	u8 val;

	regmap = devm_regmap_init_i2c(i2c, &s2mpb03_regmap_config);
	if (IS_ERR(regmap))
		return PTR_ERR(regmap);

	/* board settings of the remote sensing and the slew rates */
	ret = regmap_update_bits(regmap, S2MPB03_REG_LDO_SLEW1,
				 S2MPB03_SLEW1_LDO2_REMOTE_SENSE,
				 of_property_read_bool(dev->of_node,
					"samsung,disable-ldo2-remote-sense") ?
					0 : S2MPB03_SLEW1_LDO2_REMOTE_SENSE);
	if (ret)
		return dev_err_probe(dev, ret, "no answer from the PMIC\n");

	if (!of_property_read_u8(dev->of_node, "samsung,ldo-slew2", &val))
		slew = val;
	ret = regmap_update_bits(regmap, S2MPB03_REG_LDO_SLEW2,
				 S2MPB03_SLEW2_DRAM_DSCH1 | S2MPB03_SLEW2_DRAM_DSCH2 |
				 S2MPB03_SLEW2_L5_SLEW | S2MPB03_SLEW2_L6_SLEW,
				 slew);
	if (ret)
		return ret;

	config.dev = dev;
	config.regmap = regmap;

	for (i = 0; i < ARRAY_SIZE(s2mpb03_regulators); i++) {
		struct regulator_dev *rdev;

		rdev = devm_regulator_register(dev, &s2mpb03_regulators[i], &config);
		if (IS_ERR(rdev))
			return dev_err_probe(dev, PTR_ERR(rdev), "%s\n",
					     s2mpb03_regulators[i].name);
	}

	return 0;
}

static const struct of_device_id s2mpb03_of_match[] = {
	{ .compatible = "samsung,s2mpb03" },
	{ }
};
MODULE_DEVICE_TABLE(of, s2mpb03_of_match);

static struct i2c_driver s2mpb03_driver = {
	.driver = {
		.name = "s2mpb03",
		.probe_type = PROBE_PREFER_ASYNCHRONOUS,
		.of_match_table = s2mpb03_of_match,
	},
	.probe = s2mpb03_probe,
};
module_i2c_driver(s2mpb03_driver);

MODULE_DESCRIPTION("Samsung S2MPB03 camera PMIC regulator driver");
MODULE_LICENSE("GPL");
