// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung S2MPS18 PMIC regulators on the Exynos 9810 (Galaxy S9 family)
 *
 * The PMIC hangs off the SoC's "speedy" serial bus, which is owned by the APM firmware:
 * the AP reads and writes PMIC registers by sending requests over an ACPM IPC channel
 * (see exynos9810-acpm.c). The regulator model is taken from the Samsung 4.9 driver
 * (drivers/regulator/s2mps18.c): every LDO/BUCK has one control register holding the
 * operating mode in [7:6] and, for LDOs, the voltage in [5:0]; BUCKs have a separate
 * 8 bit output voltage register.
 */
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/regulator/driver.h>
#include <linux/regulator/machine.h>
#include <linux/regulator/of_regulator.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

/* ACPM "pmic" selector (the vendor driver's I2C_ADDR_*) */
#define S2MPS18_TOP		0
#define S2MPS18_PMIC		1

#define S2MPS18_TOP_PMICID	0x00

#define S2MPS18_REG_RTCBUF	0x13
#define S2MPS18_REG_B1OUT2	0x1e
#define S2MPS18_REG_B2OUT2	0x21
#define S2MPS18_REG_B3OUT2	0x24
#define S2MPS18_REG_B4OUT2	0x27
#define S2MPS18_REG_B6CTRL	0x2a
#define S2MPS18_REG_L7CTRL	0x50
#define S2MPS18_REG_PWREN_SEL2	0xc9

#define S2MPS18_MODE_SHIFT	6
#define S2MPS18_MODE_MASK	(0x3 << S2MPS18_MODE_SHIFT)
#define S2MPS18_MODE_ON		(0x3 << S2MPS18_MODE_SHIFT)

#define S2MPS18_LDO_VSEL_MASK	0x3f
#define S2MPS18_BUCK_VSEL_MASK	0xff

enum { S2MPS18_LDO_VOLT, S2MPS18_BUCK_VOLT };

struct s2mps18_reg_info {
	const char *name;
	u8 id;			/* LDO number, BUCK number */
	bool buck;
	u8 enable_reg;		/* control (mode) register */
	u8 vsel_reg;		/* output voltage register */
	u32 min_uV;
	u32 step_uV;
};

#define LDO_MIN1	700000
#define LDO_MIN2	400000
#define LDO_MIN3	1800000
#define LDO_MIN4	300000
#define LDO_STEP1	12500
#define LDO_STEP2	25000
#define BUCK_MIN1	300000
#define BUCK_MIN2	600000
#define BUCK_STEP1	6250
#define BUCK_STEP2	12500

#define LDO(n, reg, min, step) \
	{ "LDO" #n, n, false, reg, reg, min, step }
#define BUCK(n, ctrl, out, min, step) \
	{ "BUCK" #n, n, true, ctrl, out, min, step }

static const struct s2mps18_reg_info s2mps18_regs[] = {
	LDO(1, 0x49, LDO_MIN1, LDO_STEP1),
	LDO(2, 0x4a, LDO_MIN3, LDO_STEP2),
	LDO(3, 0x4c, LDO_MIN1, LDO_STEP2),
	LDO(4, 0x4d, LDO_MIN1, LDO_STEP1),
	LDO(5, 0x4e, LDO_MIN1, LDO_STEP2),
	LDO(6, 0x4f, LDO_MIN4, LDO_STEP2),
	LDO(7, 0x50, LDO_MIN4, LDO_STEP2),
	LDO(8, 0x51, LDO_MIN1, LDO_STEP1),
	LDO(9, 0x52, LDO_MIN1, LDO_STEP2),
	LDO(10, 0x53, LDO_MIN4, LDO_STEP2),
	LDO(11, 0x54, LDO_MIN4, LDO_STEP2),
	LDO(12, 0x55, LDO_MIN1, LDO_STEP1),
	LDO(13, 0x56, LDO_MIN1, LDO_STEP2),
	LDO(14, 0x57, LDO_MIN3, LDO_STEP2),
	LDO(22, 0x5f, LDO_MIN1, LDO_STEP1),
	LDO(30, 0x67, LDO_MIN2, LDO_STEP1),
	LDO(31, 0x68, LDO_MIN3, LDO_STEP2),
	LDO(32, 0x69, LDO_MIN3, LDO_STEP2),
	LDO(33, 0x6a, LDO_MIN1, LDO_STEP2),
	LDO(34, 0x6b, LDO_MIN1, LDO_STEP1),
	LDO(35, 0x6c, LDO_MIN1, LDO_STEP2),
	LDO(36, 0x6d, LDO_MIN3, LDO_STEP2),
	LDO(37, 0x6e, LDO_MIN1, LDO_STEP2),
	LDO(38, 0x6f, LDO_MIN1, LDO_STEP2),
	LDO(39, 0x70, LDO_MIN1, LDO_STEP1),
	LDO(40, 0x71, LDO_MIN3, LDO_STEP2),
	LDO(41, 0x72, LDO_MIN1, LDO_STEP2),
	LDO(42, 0x73, LDO_MIN3, LDO_STEP2),
	LDO(43, 0x74, LDO_MIN3, LDO_STEP2),
	LDO(44, 0x75, LDO_MIN1, LDO_STEP2),
	LDO(45, 0x76, LDO_MIN3, LDO_STEP2),
	BUCK(1, 0x1c, 0x1d, BUCK_MIN1, BUCK_STEP1),
	BUCK(2, 0x1f, 0x20, BUCK_MIN1, BUCK_STEP1),
	BUCK(3, 0x22, 0x23, BUCK_MIN1, BUCK_STEP1),
	BUCK(4, 0x25, 0x26, BUCK_MIN1, BUCK_STEP1),
	BUCK(5, 0x28, 0x29, BUCK_MIN1, BUCK_STEP1),
	BUCK(6, 0x2a, 0x2b, BUCK_MIN1, BUCK_STEP1),
	BUCK(7, 0x2c, 0x2d, BUCK_MIN1, BUCK_STEP1),
	BUCK(8, 0x2e, 0x2f, BUCK_MIN1, BUCK_STEP1),
	BUCK(9, 0x30, 0x31, BUCK_MIN1, BUCK_STEP1),
	BUCK(10, 0x32, 0x33, BUCK_MIN1, BUCK_STEP1),
	BUCK(11, 0x34, 0x35, BUCK_MIN1, BUCK_STEP1),
	BUCK(12, 0x37, 0x38, BUCK_MIN1, BUCK_STEP1),
	BUCK(13, 0x39, 0x3a, BUCK_MIN2, BUCK_STEP2),
};

struct s2mps18 {
	struct device *dev;
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	struct regmap *regmap;
	bool g3d_en;

	struct regulator_desc desc[ARRAY_SIZE(s2mps18_regs)];
	/* the "on" mode written by enable(): normal unless the board asks for another */
	u8 opmode[ARRAY_SIZE(s2mps18_regs)];
};

/* regmap over the ACPM PMIC channel */
static int s2mps18_bus_read(void *ctx, unsigned int reg, unsigned int *val)
{
	struct s2mps18 *p = ctx;
	u8 v;
	int ret = exynos9810_acpm_pmic_read(p->acpm, p->channel, S2MPS18_PMIC, reg, &v);

	if (!ret)
		*val = v;
	return ret;
}

static int s2mps18_bus_write(void *ctx, unsigned int reg, unsigned int val)
{
	struct s2mps18 *p = ctx;

	return exynos9810_acpm_pmic_write(p->acpm, p->channel, S2MPS18_PMIC, reg, val);
}

static int s2mps18_bus_update(void *ctx, unsigned int reg, unsigned int mask, unsigned int val)
{
	struct s2mps18 *p = ctx;

	return exynos9810_acpm_pmic_update(p->acpm, p->channel, S2MPS18_PMIC, reg, val, mask);
}

static const struct regmap_bus s2mps18_bus = {
	.reg_read = s2mps18_bus_read,
	.reg_write = s2mps18_bus_write,
	.reg_update_bits = s2mps18_bus_update,
};

static const struct regmap_config s2mps18_regmap_config = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0xff,
	.cache_type = REGCACHE_NONE,
};

/* The G3D rail (BUCK6) is switched by the GPU power domain through a GPIO when g3d_en is set */
static bool s2mps18_gpio_controlled(struct s2mps18 *p, struct regulator_dev *rdev)
{
	const struct s2mps18_reg_info *info = &s2mps18_regs[rdev->desc->id];

	return p->g3d_en && info->buck && info->id == 6;
}

static int s2mps18_enable(struct regulator_dev *rdev)
{
	struct s2mps18 *p = rdev_get_drvdata(rdev);

	if (s2mps18_gpio_controlled(p, rdev))
		return 0;
	return regmap_update_bits(rdev->regmap, rdev->desc->enable_reg, S2MPS18_MODE_MASK,
				  p->opmode[rdev->desc->id]);
}

static int s2mps18_disable(struct regulator_dev *rdev)
{
	struct s2mps18 *p = rdev_get_drvdata(rdev);

	if (s2mps18_gpio_controlled(p, rdev))
		return 0;
	return regmap_update_bits(rdev->regmap, rdev->desc->enable_reg, S2MPS18_MODE_MASK, 0);
}

static int s2mps18_is_enabled(struct regulator_dev *rdev)
{
	struct s2mps18 *p = rdev_get_drvdata(rdev);
	unsigned int val;
	int ret;

	if (s2mps18_gpio_controlled(p, rdev))
		return 0;
	ret = regmap_read(rdev->regmap, rdev->desc->enable_reg, &val);
	if (ret)
		return ret;
	return !!(val & S2MPS18_MODE_MASK);
}

static int s2mps18_set_mode(struct regulator_dev *rdev, unsigned int mode)
{
	struct s2mps18 *p = rdev_get_drvdata(rdev);

	p->opmode[rdev->desc->id] = mode << S2MPS18_MODE_SHIFT;
	return 0;
}

/* DT regulator-initial-mode: 1 on only with the standby line, 2 with the MIF line, 3 on */
static unsigned int s2mps18_of_map_mode(unsigned int val)
{
	switch (val) {
	case 1:
	case 2:
	case 3:
		return val;
	default:
		return 3;
	}
}

static const struct regulator_ops s2mps18_ops = {
	.list_voltage		= regulator_list_voltage_linear,
	.map_voltage		= regulator_map_voltage_linear,
	.is_enabled		= s2mps18_is_enabled,
	.enable			= s2mps18_enable,
	.disable		= s2mps18_disable,
	.get_voltage_sel	= regulator_get_voltage_sel_regmap,
	.set_voltage_sel	= regulator_set_voltage_sel_regmap,
	.set_voltage_time_sel	= regulator_set_voltage_time_sel,
	.set_mode		= s2mps18_set_mode,
};

static void s2mps18_init_desc(struct s2mps18 *p, int i)
{
	const struct s2mps18_reg_info *info = &s2mps18_regs[i];
	struct regulator_desc *d = &p->desc[i];

	d->name = info->name;
	d->of_match = info->name;
	d->regulators_node = "regulators";
	d->id = i;			/* index into s2mps18_regs[], used for opmode[] */
	d->type = REGULATOR_VOLTAGE;
	d->owner = THIS_MODULE;
	d->ops = &s2mps18_ops;
	d->min_uV = info->min_uV;
	d->uV_step = info->step_uV;
	d->n_voltages = info->buck ? S2MPS18_BUCK_VSEL_MASK + 1 : S2MPS18_LDO_VSEL_MASK + 1;
	d->vsel_reg = info->vsel_reg;
	d->vsel_mask = info->buck ? S2MPS18_BUCK_VSEL_MASK : S2MPS18_LDO_VSEL_MASK;
	d->enable_reg = info->enable_reg;
	d->enable_mask = S2MPS18_MODE_MASK;
	d->enable_time = info->buck ? 130 : 128;
	d->of_map_mode = s2mps18_of_map_mode;
	p->opmode[i] = S2MPS18_MODE_ON;
}

static int s2mps18_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct regulator_config config = { .dev = dev };
	struct s2mps18 *p;
	u8 id;
	int i, ret;

	p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;
	p->dev = dev;

	p->acpm = exynos9810_acpm_get(dev->of_node, &p->channel);
	if (IS_ERR(p->acpm))
		return dev_err_probe(dev, PTR_ERR(p->acpm), "ACPM\n");

	ret = exynos9810_acpm_pmic_read(p->acpm, p->channel, S2MPS18_TOP, S2MPS18_TOP_PMICID, &id);
	if (ret)
		return dev_err_probe(dev, ret, "no answer from the PMIC\n");
	dev_info(dev, "S2MPS18 PMIC, id/revision %#x (ACPM channel %u)\n", id, p->channel);

	p->regmap = devm_regmap_init(dev, &s2mps18_bus, p, &s2mps18_regmap_config);
	if (IS_ERR(p->regmap))
		return PTR_ERR(p->regmap);

	p->g3d_en = of_property_read_bool(dev->of_node, "samsung,g3d-en");
	if (p->g3d_en) {
		/* BUCK6 follows the G3D power domain's GPIO instead of the register interface */
		regmap_update_bits(p->regmap, S2MPS18_REG_B6CTRL, S2MPS18_MODE_MASK, 0x80);
		regmap_update_bits(p->regmap, S2MPS18_REG_L7CTRL, S2MPS18_MODE_MASK, 0x40);
	}

	/* Boot-time PMIC setup of the vendor driver */
	regmap_update_bits(p->regmap, S2MPS18_REG_RTCBUF, 0x4, 0x4);
	regmap_write(p->regmap, S2MPS18_REG_B1OUT2, 0x20);	/* BUCK1-4 second output: 0.5 V */
	regmap_write(p->regmap, S2MPS18_REG_B2OUT2, 0x20);
	regmap_write(p->regmap, S2MPS18_REG_B3OUT2, 0x20);
	regmap_write(p->regmap, S2MPS18_REG_B4OUT2, 0x20);
	regmap_write(p->regmap, S2MPS18_REG_PWREN_SEL2, 0xff);

	config.regmap = p->regmap;
	config.driver_data = p;
	for (i = 0; i < ARRAY_SIZE(s2mps18_regs); i++) {
		struct regulator_dev *rdev;

		s2mps18_init_desc(p, i);
		rdev = devm_regulator_register(dev, &p->desc[i], &config);
		if (IS_ERR(rdev)) {
			/* not described by the board: fine */
			if (PTR_ERR(rdev) == -ENODEV)
				continue;
			return dev_err_probe(dev, PTR_ERR(rdev), "%s\n", p->desc[i].name);
		}
	}
	return 0;
}

static const struct of_device_id s2mps18_of_match[] = {
	{ .compatible = "samsung,exynos9810-s2mps18" },
	{ }
};
MODULE_DEVICE_TABLE(of, s2mps18_of_match);

static struct platform_driver s2mps18_driver = {
	.driver = {
		.name = "exynos9810-s2mps18",
		.of_match_table = s2mps18_of_match,
		.suppress_bind_attrs = true,
	},
	.probe = s2mps18_probe,
};
module_platform_driver(s2mps18_driver);

MODULE_DESCRIPTION("Samsung S2MPS18 PMIC regulators (Exynos 9810, via ACPM)");
MODULE_LICENSE("GPL");
