// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * MAXIM MAX77693/MAX77843 Haptic device driver
 *
 * Copyright (C) 2014,2015 Samsung Electronics
 * Jaewon Kim <jaewon02.kim@samsung.com>
 * Krzysztof Kozlowski <krzk@kernel.org>
 *
 * This program is not provided / owned by Maxim Integrated Products.
 */

#include <linux/err.h>
#include <linux/hrtimer.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/regmap.h>
#include <linux/input.h>
#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/property.h>
#include <linux/pwm.h>
#include <linux/slab.h>
#include <linux/string_choices.h>
#include <linux/workqueue.h>
#include <linux/regulator/consumer.h>
#include <linux/mfd/max77693.h>
#include <linux/mfd/max77693-common.h>
#include <linux/mfd/max77693-private.h>
#include <linux/mfd/max77705-private.h>
#include <linux/mfd/max77843-private.h>

#define MAX_MAGNITUDE_SHIFT	16
#define MAX77693_HAPTIC_MAX_EFFECTS	16

enum max77693_haptic_motor_type {
	MAX77693_HAPTIC_ERM = 0,
	MAX77693_HAPTIC_LRA,
};

enum max77693_haptic_pulse_mode {
	MAX77693_HAPTIC_EXTERNAL_MODE = 0,
	MAX77693_HAPTIC_INTERNAL_MODE,
};

enum max77693_haptic_pwm_divisor {
	MAX77693_HAPTIC_PWM_DIVISOR_32 = 0,
	MAX77693_HAPTIC_PWM_DIVISOR_64,
	MAX77693_HAPTIC_PWM_DIVISOR_128,
	MAX77693_HAPTIC_PWM_DIVISOR_256,
};

struct max77693_haptic {
	enum max77693_types dev_type;

	struct regmap *regmap_pmic;
	struct regmap *regmap_haptic;
	struct device *dev;
	struct input_dev *input_dev;
	struct pwm_device *pwm_dev;
	struct regulator *motor_reg;

	bool enabled;
	bool suspend_state;
	unsigned int magnitude;
	unsigned int pwm_duty;
	u32 max_duty_percent;
	enum max77693_haptic_motor_type type;
	enum max77693_haptic_pulse_mode mode;

	struct work_struct work;

	/* Playback state, protected by the input device's event_lock */
	struct hrtimer timer;
	int effect_id;
	u32 level;
	u32 gain;
	u64 length_ms;
	bool start;
};

static int max77693_haptic_set_duty_cycle(struct max77693_haptic *haptic)
{
	struct pwm_state state;
	int error;

	pwm_init_state(haptic->pwm_dev, &state);
	state.duty_cycle = (state.period + haptic->pwm_duty) / 2;

	error = pwm_apply_might_sleep(haptic->pwm_dev, &state);
	if (error) {
		dev_err(haptic->dev,
			"failed to set pwm duty cycle: %d\n", error);
		return error;
	}

	return 0;
}

static int max77843_haptic_bias(struct max77693_haptic *haptic, bool on)
{
	int error;

	if (haptic->dev_type != TYPE_MAX77843)
		return 0;

	error = regmap_update_bits(haptic->regmap_haptic,
				   MAX77843_SYS_REG_MAINCTRL1,
				   MAX77843_MAINCTRL1_BIASEN_MASK,
				   on << MAINCTRL1_BIASEN_SHIFT);
	if (error) {
		dev_err(haptic->dev, "failed to %s bias: %d\n",
			str_enable_disable(on), error);
		return error;
	}

	return 0;
}

static int max77693_haptic_configure(struct max77693_haptic *haptic,
				     bool enable)
{
	unsigned int value, config_reg;
	int error;

	switch (haptic->dev_type) {
	case TYPE_MAX77693:
		value = ((haptic->type << MAX77693_CONFIG2_MODE) |
			(enable << MAX77693_CONFIG2_MEN) |
			(haptic->mode << MAX77693_CONFIG2_HTYP) |
			MAX77693_HAPTIC_PWM_DIVISOR_128);
		config_reg = MAX77693_HAPTIC_REG_CONFIG2;
		break;
	case TYPE_MAX77705:
		value = ((haptic->type << MAX77693_CONFIG2_MODE) |
			(enable << MAX77693_CONFIG2_MEN) |
			(haptic->mode << MAX77693_CONFIG2_HTYP) |
			MAX77693_HAPTIC_PWM_DIVISOR_128);
		config_reg = MAX77705_PMIC_REG_MCONFIG;
		break;
	case TYPE_MAX77843:
		value = (haptic->type << MCONFIG_MODE_SHIFT) |
			(enable << MCONFIG_MEN_SHIFT) |
			MAX77693_HAPTIC_PWM_DIVISOR_128;
		config_reg = MAX77843_HAP_REG_MCONFIG;
		break;
	default:
		return -EINVAL;
	}

	error = regmap_write(haptic->regmap_haptic,
			     config_reg, value);
	if (error) {
		dev_err(haptic->dev,
			"failed to update haptic config: %d\n", error);
		return error;
	}

	return 0;
}

static int max77693_haptic_lowsys(struct max77693_haptic *haptic, bool enable)
{
	int error;

	if (haptic->dev_type != TYPE_MAX77693)
		return 0;

	error = regmap_update_bits(haptic->regmap_pmic,
				   MAX77693_PMIC_REG_LSCNFG,
				   MAX77693_PMIC_LOW_SYS_MASK,
				   enable << MAX77693_PMIC_LOW_SYS_SHIFT);
	if (error) {
		dev_err(haptic->dev, "cannot update pmic regmap: %d\n", error);
		return error;
	}

	return 0;
}

static void max77693_haptic_enable(struct max77693_haptic *haptic)
{
	struct pwm_state state;
	int error;

	if (haptic->enabled)
		return;

	pwm_init_state(haptic->pwm_dev, &state);
	state.duty_cycle = (state.period + haptic->pwm_duty) / 2;
	state.enabled = true;

	error = pwm_apply_might_sleep(haptic->pwm_dev, &state);
	if (error) {
		dev_err(haptic->dev,
			"failed to enable haptic pwm device: %d\n", error);
		return;
	}

	error = max77693_haptic_lowsys(haptic, true);
	if (error)
		goto err_enable_lowsys;

	error = max77693_haptic_configure(haptic, true);
	if (error)
		goto err_enable_config;

	haptic->enabled = true;

	return;

err_enable_config:
	max77693_haptic_lowsys(haptic, false);
err_enable_lowsys:
	pwm_disable(haptic->pwm_dev);
}

static void max77693_haptic_disable(struct max77693_haptic *haptic)
{
	int error;

	if (!haptic->enabled)
		return;

	error = max77693_haptic_configure(haptic, false);
	if (error)
		return;

	error = max77693_haptic_lowsys(haptic, false);
	if (error)
		goto err_disable_lowsys;

	pwm_disable(haptic->pwm_dev);
	haptic->enabled = false;

	return;

err_disable_lowsys:
	max77693_haptic_configure(haptic, true);
}

static void max77693_haptic_play_work(struct work_struct *work)
{
	struct max77693_haptic *haptic =
			container_of(work, struct max77693_haptic, work);
	unsigned int magnitude;
	u64 length_ms;
	bool start;

	scoped_guard(spinlock_irq, &haptic->input_dev->event_lock) {
		magnitude = haptic->magnitude;
		length_ms = haptic->length_ms;
		start = haptic->start;
		haptic->start = false;
	}

	if (!magnitude)
		max77693_haptic_disable(haptic);
	else if (haptic->enabled)
		max77693_haptic_set_duty_cycle(haptic);
	else
		max77693_haptic_enable(haptic);

	/* Count the length from here, when the motor is really being driven */
	if (magnitude && start && length_ms)
		hrtimer_start(&haptic->timer, ms_to_ktime(length_ms),
			      HRTIMER_MODE_REL);
}

/* Called with the input device's event_lock held */
static void max77693_haptic_update(struct max77693_haptic *haptic)
{
	struct pwm_args pargs;
	u64 range;

	haptic->magnitude = haptic->level * haptic->gain / 0xffff;

	/*
	 * The magnitude comes from force-feedback interface.
	 * The formula to convert magnitude to pwm_duty as follows:
	 * - pwm_duty = (magnitude * range) / MAX_MAGNITUDE(0xFFFF)
	 * The duty cycle programmed later is (pwm_period + pwm_duty) / 2, so
	 * range is the whole period unless the motor's maximum is below 100%.
	 */
	pwm_get_args(haptic->pwm_dev, &pargs);
	range = div_u64(pargs.period * (2 * haptic->max_duty_percent - 100),
			100);
	haptic->pwm_duty = (range * haptic->magnitude) >> MAX_MAGNITUDE_SHIFT;

	queue_work(system_highpri_wq, &haptic->work);
}

static enum hrtimer_restart max77693_haptic_timer(struct hrtimer *timer)
{
	struct max77693_haptic *haptic =
			container_of(timer, struct max77693_haptic, timer);

	guard(spinlock_irqsave)(&haptic->input_dev->event_lock);

	/* An effect that has not started yet gets its own timeout */
	if (!haptic->start) {
		haptic->level = 0;
		max77693_haptic_update(haptic);
	}

	return HRTIMER_NORESTART;
}

/*
 * Vibration clicks last only a few milliseconds, about one cycle of the motor,
 * so they are timed here with an hrtimer. The jiffies based ff-memless helper
 * would make their length vary by a large part. One effect plays at a time.
 */
static int max77693_haptic_playback(struct input_dev *dev, int effect_id,
				    int value)
{
	struct max77693_haptic *haptic = input_get_drvdata(dev);
	const struct ff_effect *effect = &dev->ff->effects[effect_id];

	if (value > 0) {
		haptic->effect_id = effect_id;
		haptic->level = effect->u.rumble.strong_magnitude ?:
				effect->u.rumble.weak_magnitude;
		haptic->length_ms = (u64)effect->replay.length * value;
		haptic->start = true;
	} else if (haptic->level && haptic->effect_id == effect_id) {
		haptic->level = 0;
		haptic->start = false;
	} else {
		return 0;
	}

	hrtimer_try_to_cancel(&haptic->timer);
	max77693_haptic_update(haptic);

	return 0;
}

static int max77693_haptic_upload(struct input_dev *dev,
				  struct ff_effect *effect,
				  struct ff_effect *old)
{
	/* The input core keeps the effect, playback reads it from there */
	return 0;
}

static void max77693_haptic_set_gain(struct input_dev *dev, u16 gain)
{
	struct max77693_haptic *haptic = input_get_drvdata(dev);

	haptic->gain = gain;
	if (haptic->level)
		max77693_haptic_update(haptic);
}

static int max77693_haptic_open(struct input_dev *dev)
{
	struct max77693_haptic *haptic = input_get_drvdata(dev);
	int error;

	error = max77843_haptic_bias(haptic, true);
	if (error)
		return error;

	error = regulator_enable(haptic->motor_reg);
	if (error) {
		dev_err(haptic->dev,
			"failed to enable regulator: %d\n", error);
		return error;
	}

	return 0;
}

static void max77693_haptic_close(struct input_dev *dev)
{
	struct max77693_haptic *haptic = input_get_drvdata(dev);
	int error;

	hrtimer_cancel(&haptic->timer);
	cancel_work_sync(&haptic->work);
	max77693_haptic_disable(haptic);

	error = regulator_disable(haptic->motor_reg);
	if (error)
		dev_err(haptic->dev,
			"failed to disable regulator: %d\n", error);

	max77843_haptic_bias(haptic, false);
}

static int max77693_haptic_probe(struct platform_device *pdev)
{
	struct max77693_dev *max77693 = dev_get_drvdata(pdev->dev.parent);
	struct max77693_haptic *haptic;
	int error;

	haptic = devm_kzalloc(&pdev->dev, sizeof(*haptic), GFP_KERNEL);
	if (!haptic)
		return -ENOMEM;

	haptic->regmap_pmic = max77693->regmap;
	haptic->dev = &pdev->dev;
	haptic->type = MAX77693_HAPTIC_LRA;
	haptic->mode = MAX77693_HAPTIC_EXTERNAL_MODE;
	haptic->suspend_state = false;

	/* Variant-specific init */
	haptic->dev_type = max77693->type;
	switch (haptic->dev_type) {
	case TYPE_MAX77693:
		haptic->regmap_haptic = max77693->regmap_haptic;
		break;
	case TYPE_MAX77705:
	case TYPE_MAX77843:
		haptic->regmap_haptic = max77693->regmap;
		break;
	default:
		dev_err(&pdev->dev, "unsupported device type: %u\n",
			haptic->dev_type);
		return -EINVAL;
	}

	INIT_WORK(&haptic->work, max77693_haptic_play_work);
	hrtimer_setup(&haptic->timer, max77693_haptic_timer, CLOCK_MONOTONIC,
		      HRTIMER_MODE_REL);
	haptic->gain = 0xffff;

	haptic->max_duty_percent = 100;
	device_property_read_u32(&pdev->dev, "maxim,max-duty-cycle-percent",
				 &haptic->max_duty_percent);
	if (haptic->max_duty_percent <= 50 || haptic->max_duty_percent > 100)
		return dev_err_probe(&pdev->dev, -EINVAL,
				     "invalid maximum duty cycle\n");

	/* Get pwm and regulatot for haptic device */
	haptic->pwm_dev = devm_pwm_get(&pdev->dev, NULL);
	if (IS_ERR(haptic->pwm_dev)) {
		dev_err(&pdev->dev, "failed to get pwm device\n");
		return PTR_ERR(haptic->pwm_dev);
	}

	haptic->motor_reg = devm_regulator_get(&pdev->dev, "haptic");
	if (IS_ERR(haptic->motor_reg)) {
		dev_err(&pdev->dev, "failed to get regulator\n");
		return PTR_ERR(haptic->motor_reg);
	}

	/* Initialize input device for haptic device */
	haptic->input_dev = devm_input_allocate_device(&pdev->dev);
	if (!haptic->input_dev) {
		dev_err(&pdev->dev, "failed to allocate input device\n");
		return -ENOMEM;
	}

	haptic->input_dev->name = "max77693-haptic";
	haptic->input_dev->id.version = 1;
	haptic->input_dev->dev.parent = &pdev->dev;
	haptic->input_dev->open = max77693_haptic_open;
	haptic->input_dev->close = max77693_haptic_close;
	input_set_drvdata(haptic->input_dev, haptic);
	input_set_capability(haptic->input_dev, EV_FF, FF_RUMBLE);
	input_set_capability(haptic->input_dev, EV_FF, FF_GAIN);

	error = input_ff_create(haptic->input_dev, MAX77693_HAPTIC_MAX_EFFECTS);
	if (error) {
		dev_err(&pdev->dev, "failed to create force-feedback\n");
		return error;
	}
	haptic->input_dev->ff->upload = max77693_haptic_upload;
	haptic->input_dev->ff->playback = max77693_haptic_playback;
	haptic->input_dev->ff->set_gain = max77693_haptic_set_gain;

	error = input_register_device(haptic->input_dev);
	if (error) {
		dev_err(&pdev->dev, "failed to register input device\n");
		return error;
	}

	platform_set_drvdata(pdev, haptic);

	return 0;
}

static int max77693_haptic_suspend(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct max77693_haptic *haptic = platform_get_drvdata(pdev);

	if (haptic->enabled) {
		max77693_haptic_disable(haptic);
		haptic->suspend_state = true;
	}

	return 0;
}

static int max77693_haptic_resume(struct device *dev)
{
	struct platform_device *pdev = to_platform_device(dev);
	struct max77693_haptic *haptic = platform_get_drvdata(pdev);

	if (haptic->suspend_state) {
		queue_work(system_highpri_wq, &haptic->work);
		haptic->suspend_state = false;
	}

	return 0;
}

static DEFINE_SIMPLE_DEV_PM_OPS(max77693_haptic_pm_ops,
				max77693_haptic_suspend,
				max77693_haptic_resume);

static const struct platform_device_id max77693_haptic_id[] = {
	{ "max77693-haptic", },
	{ "max77705-haptic", },
	{ "max77843-haptic", },
	{},
};
MODULE_DEVICE_TABLE(platform, max77693_haptic_id);

static const struct of_device_id of_max77693_haptic_dt_match[] = {
	{ .compatible = "maxim,max77693-haptic", },
	{ .compatible = "maxim,max77705-haptic", },
	{ .compatible = "maxim,max77843-haptic", },
	{ /* sentinel */ },
};
MODULE_DEVICE_TABLE(of, of_max77693_haptic_dt_match);

static struct platform_driver max77693_haptic_driver = {
	.driver		= {
		.name	= "max77693-haptic",
		.pm	= pm_sleep_ptr(&max77693_haptic_pm_ops),
		.of_match_table = of_max77693_haptic_dt_match,
	},
	.probe		= max77693_haptic_probe,
	.id_table	= max77693_haptic_id,
};
module_platform_driver(max77693_haptic_driver);

MODULE_AUTHOR("Jaewon Kim <jaewon02.kim@samsung.com>");
MODULE_AUTHOR("Krzysztof Kozlowski <krzk@kernel.org>");
MODULE_DESCRIPTION("MAXIM 77693/77705/77843 Haptic driver");
MODULE_LICENSE("GPL");
