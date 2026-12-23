// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung S2MPB02 camera PMIC (18 LDOs, 2 bucks, a buck-boost and the
 * flash / IR LED driver), on an I2C bus.
 *
 * Based on the Samsung 4.9 driver (drivers/mfd/s2mpb02-core.c).
 */
#include <linux/i2c.h>
#include <linux/mfd/core.h>
#include <linux/mfd/s2mpb02.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regmap.h>

static const struct regmap_config s2mpb02_regmap_config = {
	.reg_bits	= 8,
	.val_bits	= 8,
	.max_register	= S2MPB02_REG_MAX,
	/* the LED block and the interrupt registers change under us */
	.cache_type	= REGCACHE_NONE,
};

static const struct mfd_cell s2mpb02_cells[] = {
	{ .name = "s2mpb02-regulator" },
	{ .name = "s2mpb02-led", .of_compatible = "samsung,s2mpb02-leds" },
};

static int s2mpb02_probe(struct i2c_client *i2c)
{
	struct regmap *regmap;
	unsigned int id;
	int ret;

	regmap = devm_regmap_init_i2c(i2c, &s2mpb02_regmap_config);
	if (IS_ERR(regmap))
		return dev_err_probe(&i2c->dev, PTR_ERR(regmap), "regmap\n");

	ret = regmap_read(regmap, S2MPB02_REG_ID, &id);
	if (ret)
		return dev_err_probe(&i2c->dev, ret, "the PMIC does not answer\n");
	dev_info(&i2c->dev, "S2MPB02 found (ID register %#x)\n", id);

	return devm_mfd_add_devices(&i2c->dev, PLATFORM_DEVID_NONE, s2mpb02_cells,
				    ARRAY_SIZE(s2mpb02_cells), NULL, 0, NULL);
}

static const struct of_device_id s2mpb02_of_match[] = {
	{ .compatible = "samsung,s2mpb02" },
	{ }
};
MODULE_DEVICE_TABLE(of, s2mpb02_of_match);

static struct i2c_driver s2mpb02_driver = {
	.driver = {
		.name = "s2mpb02",
		.of_match_table = s2mpb02_of_match,
	},
	.probe = s2mpb02_probe,
};
module_i2c_driver(s2mpb02_driver);

MODULE_DESCRIPTION("Samsung S2MPB02 camera PMIC core driver");
MODULE_LICENSE("GPL");
