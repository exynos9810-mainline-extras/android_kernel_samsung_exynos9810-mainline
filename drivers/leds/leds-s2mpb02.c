// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung S2MPB02 flash, torch and IR LED driver
 *
 * The rear flash and torch are strobed by two GPIOs owned by the camera
 * driver; this driver only programs their currents and timeouts. The IR
 * LED of the iris scanner is driven by the PMIC itself: besides a LED class
 * device for switching it on, the pulse parameters the iris camera
 * controls are exported to the camera driver.
 *
 * Based on the Samsung 4.9 driver (drivers/leds/leds-s2mpb02.c).
 */
#include <linux/bitfield.h>
#include <linux/leds.h>
#include <linux/leds-s2mpb02.h>
#include <linux/mfd/s2mpb02.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

/* FLED_CTRL1: flash/torch #1 */
#define FLED_CTRL1_LV_EN		BIT(3)
#define FLED_CTRL1_ENABLE_MODE		GENMASK(7, 6)
/* FLED_CUR1: flash current in the high nibble, torch current in the low one */
#define FLED_CUR1_FLASH			GENMASK(7, 4)
#define FLED_CUR1_TORCH			GENMASK(3, 0)
/* FLED_TIME1: same layout, flash and torch timeouts */
#define FLED_TIME1_FLASH		GENMASK(7, 4)
#define FLED_TIME1_TORCH		GENMASK(3, 0)

/* FLED_CTRL2: IR LED (torch #2) */
#define FLED_CTRL2_TORCH_MASK		0xfb
#define FLED_CTRL2_TORCH_ON		0xf0
#define FLED_CTRL2_POWER_LED_MODE	0x38	/* remote mode off, power-LED mode on */
#define FLED_CUR2_TORCH			GENMASK(3, 0)
#define FLED_TIME2_IRMAX_TIMER_EN	BIT(0)
#define FLED_CTRL2_MAX_TIME_CLEAR	BIT(2)
#define FLED_IRON2_PULSE_LOW		GENMASK(7, 6)
#define FLED_IRON2_MAX_TIME		GENMASK(4, 0)

/* the 4.9 driver's torch current when the LED class asks for "on" */
#define IR_TORCH_ON_CURRENT		0x0e

struct s2mpb02_led {
	struct device *dev;
	struct regmap *regmap;
	struct mutex lock;
	struct led_classdev ir;
	u8 torch_movie;		/* torch current step while recording */
	u8 torch_configured;	/* torch current step from the device tree */
};

/* the camera driver has no handle on this device, there is only one PMIC */
static struct s2mpb02_led *s2mpb02_leds;

static int s2mpb02_ir_brightness_set(struct led_classdev *cdev, enum led_brightness value)
{
	struct s2mpb02_led *led = container_of(cdev, struct s2mpb02_led, ir);
	int ret;

	mutex_lock(&led->lock);
	if (value) {
		ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_TIME2,
					 FLED_TIME2_IRMAX_TIMER_EN, 0);
		if (!ret)
			ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_CUR2,
						 FLED_CUR2_TORCH, IR_TORCH_ON_CURRENT);
		if (!ret)
			ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_CTRL2,
						 FLED_CTRL2_TORCH_MASK, FLED_CTRL2_TORCH_ON);
	} else {
		ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_CTRL2,
					 FLED_CTRL2_TORCH_MASK, FLED_CTRL2_POWER_LED_MODE);
	}
	mutex_unlock(&led->lock);

	return ret;
}

int s2mpb02_ir_led_current(u32 current_value)
{
	struct s2mpb02_led *led = s2mpb02_leds;

	if (!led)
		return -ENODEV;

	return regmap_write(led->regmap, S2MPB02_REG_FLED_CUR2,
			    FIELD_PREP(GENMASK(7, 4), current_value - 1) | 0x0f);
}
EXPORT_SYMBOL_GPL(s2mpb02_ir_led_current);

int s2mpb02_ir_led_pulse_width(u32 width)
{
	struct s2mpb02_led *led = s2mpb02_leds;
	int ret;

	if (!led)
		return -ENODEV;

	ret = regmap_write(led->regmap, S2MPB02_REG_FLED_IRON1, (width >> 2) & 0xff);
	if (ret)
		return ret;

	return regmap_update_bits(led->regmap, S2MPB02_REG_FLED_IRON2, FLED_IRON2_PULSE_LOW,
				  FIELD_PREP(FLED_IRON2_PULSE_LOW, width & 3));
}
EXPORT_SYMBOL_GPL(s2mpb02_ir_led_pulse_width);

int s2mpb02_ir_led_pulse_delay(u32 delay)
{
	struct s2mpb02_led *led = s2mpb02_leds;
	int ret;

	if (!led)
		return -ENODEV;

	ret = regmap_write(led->regmap, S2MPB02_REG_FLED_IRD1, (delay >> 2) & 0xff);
	if (ret)
		return ret;

	/* 0x2c is the reserved part of the register, it must keep that value */
	return regmap_write(led->regmap, S2MPB02_REG_FLED_IRD2, ((delay & 3) << 6) | 0x2c);
}
EXPORT_SYMBOL_GPL(s2mpb02_ir_led_pulse_delay);

int s2mpb02_ir_led_max_time(u32 max_time)
{
	struct s2mpb02_led *led = s2mpb02_leds;
	int ret;

	if (!led)
		return -ENODEV;

	/*
	 * Release a tripped "IR LED max time" protection and re-arm the timer.
	 * A tripped strobe stays dark until it is told to start over, so write
	 * the clear bit even though it already reads as zero and switch the
	 * timer off before switching it on again, as the 4.9 driver does.
	 */
	ret = regmap_write_bits(led->regmap, S2MPB02_REG_FLED_CTRL2, FLED_CTRL2_MAX_TIME_CLEAR, 0);
	if (ret)
		return ret;
	ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_TIME2, FLED_TIME2_IRMAX_TIMER_EN, 0);
	if (ret || !max_time)
		return ret;
	ret = regmap_update_bits(led->regmap, S2MPB02_REG_FLED_TIME2, FLED_TIME2_IRMAX_TIMER_EN,
				 FLED_TIME2_IRMAX_TIMER_EN);
	if (ret)
		return ret;

	return regmap_update_bits(led->regmap, S2MPB02_REG_FLED_IRON2, FLED_IRON2_MAX_TIME,
				  FIELD_PREP(FLED_IRON2_MAX_TIME, max_time - 1));
}
EXPORT_SYMBOL_GPL(s2mpb02_ir_led_max_time);

int s2mpb02_set_torch_current(bool torch_mode)
{
	struct s2mpb02_led *led = s2mpb02_leds;

	if (!led)
		return -ENODEV;

	return regmap_update_bits(led->regmap, S2MPB02_REG_FLED_CUR1, FLED_CUR1_TORCH,
				  FIELD_PREP(FLED_CUR1_TORCH,
					     torch_mode ? led->torch_movie : led->torch_configured));
}
EXPORT_SYMBOL_GPL(s2mpb02_set_torch_current);

/* torch current in the PMIC's 20 mA steps, for the camera driver's torch file */
int s2mpb02_set_torch_step(u32 step)
{
	struct s2mpb02_led *led = s2mpb02_leds;

	if (!led)
		return -ENODEV;
	if (step > FIELD_MAX(FLED_CUR1_TORCH))
		return -EINVAL;

	return regmap_update_bits(led->regmap, S2MPB02_REG_FLED_CUR1, FLED_CUR1_TORCH,
				  FIELD_PREP(FLED_CUR1_TORCH, step));
}
EXPORT_SYMBOL_GPL(s2mpb02_set_torch_step);

static int s2mpb02_led_hw_init(struct s2mpb02_led *led, u32 flash_cur, u32 flash_time,
			       u32 torch_cur, u32 torch_time)
{
	struct regmap *map = led->regmap;
	int ret;

	/* flash/torch #1: low-voltage mode off, GPIO controlled, programmed currents */
	ret = regmap_update_bits(map, S2MPB02_REG_FLED_CTRL1, FLED_CTRL1_LV_EN, 0);
	if (!ret)
		ret = regmap_update_bits(map, S2MPB02_REG_FLED_CTRL1, FLED_CTRL1_ENABLE_MODE, 0);
	if (!ret)
		ret = regmap_update_bits(map, S2MPB02_REG_FLED_CUR1,
					 FLED_CUR1_FLASH | FLED_CUR1_TORCH,
					 FIELD_PREP(FLED_CUR1_FLASH, flash_cur) |
					 FIELD_PREP(FLED_CUR1_TORCH, torch_cur));
	if (!ret)
		ret = regmap_update_bits(map, S2MPB02_REG_FLED_TIME1,
					 FLED_TIME1_FLASH | FLED_TIME1_TORCH,
					 FIELD_PREP(FLED_TIME1_FLASH, flash_time) |
					 FIELD_PREP(FLED_TIME1_TORCH, torch_time));
	if (ret)
		return ret;

	/*
	 * IR LED: power-LED mode, 1050 mA, pulse width, delay and timer registers
	 * the way the vendor driver leaves them for the iris camera.
	 */
	ret = regmap_write(map, S2MPB02_REG_FLED_CTRL2, FLED_CTRL2_POWER_LED_MODE);
	if (!ret)
		ret = regmap_write(map, S2MPB02_REG_FLED_CUR2, 0xaf);
	if (!ret)
		ret = regmap_write(map, S2MPB02_REG_FLED_IRON1, 0x19);
	if (!ret)
		ret = regmap_write(map, S2MPB02_REG_FLED_IRON2, 0x0b);
	if (!ret)
		ret = regmap_write(map, S2MPB02_REG_FLED_IRD1, 0x00);
	if (!ret)
		ret = regmap_write(map, S2MPB02_REG_FLED_IRD2, 0x2c);

	return ret;
}

static int s2mpb02_led_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np = dev->of_node;
	struct s2mpb02_led *led;
	u32 flash_cur = 12, flash_time = 7, torch_cur = 12, torch_time = 15, movie = 11;
	int ret;

	led = devm_kzalloc(dev, sizeof(*led), GFP_KERNEL);
	if (!led)
		return -ENOMEM;

	led->dev = dev;
	led->regmap = dev_get_regmap(dev->parent, NULL);
	if (!led->regmap)
		return dev_err_probe(dev, -ENODEV, "no regmap\n");
	ret = devm_mutex_init(dev, &led->lock);
	if (ret)
		return ret;

	if (np) {
		of_property_read_u32(np, "samsung,flash-current-step", &flash_cur);
		of_property_read_u32(np, "samsung,flash-timeout-step", &flash_time);
		of_property_read_u32(np, "samsung,torch-current-step", &torch_cur);
		of_property_read_u32(np, "samsung,torch-timeout-step", &torch_time);
		of_property_read_u32(np, "samsung,torch-movie-current-step", &movie);
	}
	if (flash_cur > 15 || flash_time > 15 || torch_cur > 15 || torch_time > 15 || movie > 15)
		return dev_err_probe(dev, -EINVAL, "current and timeout steps are 0..15\n");
	led->torch_configured = torch_cur;
	led->torch_movie = movie;

	ret = s2mpb02_led_hw_init(led, flash_cur, flash_time, torch_cur, torch_time);
	if (ret)
		return dev_err_probe(dev, ret, "programming the LED block\n");

	led->ir.name = "s2mpb02:infrared:torch";
	led->ir.max_brightness = 1;
	led->ir.brightness_set_blocking = s2mpb02_ir_brightness_set;
	ret = devm_led_classdev_register(dev, &led->ir);
	if (ret)
		return dev_err_probe(dev, ret, "registering the IR LED\n");

	s2mpb02_leds = led;
	return 0;
}

static const struct platform_device_id s2mpb02_led_id[] = {
	{ "s2mpb02-led" },
	{ }
};
MODULE_DEVICE_TABLE(platform, s2mpb02_led_id);

static struct platform_driver s2mpb02_led_driver = {
	.driver = {
		.name = "s2mpb02-led",
	},
	.probe = s2mpb02_led_probe,
	.id_table = s2mpb02_led_id,
};
module_platform_driver(s2mpb02_led_driver);

MODULE_DESCRIPTION("Samsung S2MPB02 flash and IR LED driver");
MODULE_LICENSE("GPL");
