// SPDX-License-Identifier: GPL-2.0-only
/*
 * Egis ET510 fingerprint sensor behind a secure world SPI bus
 *
 * A trusted application owns the SPI controller and talks to the sensor.
 * Linux powers and resets the chip, runs the SPI clocks on its behalf and
 * passes on the data ready interrupt. The character device and the sysfs
 * class keep the interface of the vendor driver, which the Samsung
 * fingerprint HAL uses.
 *
 * Derived from the Samsung 4.9 et5xx driver:
 * Copyright (C) 2016 Samsung Electronics
 * Author: Wang YuWei <robert.wang@egistec.com>
 */

#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/cpufreq.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/miscdevice.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/pinctrl/consumer.h>
#include <linux/platform_device.h>
#include <linux/pm_qos.h>
#include <linux/pm_wakeup.h>
#include <linux/poll.h>
#include <linux/property.h>
#include <linux/regulator/consumer.h>
#include <linux/sched/topology.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>

/* Secure monitor calls that hand the bus pins over around system sleep */
#define ET510_SMC_PM_SUSPEND		0x83000021
#define ET510_SMC_PM_RESUME		0x83000022
#define ET510_SMC_CS_SET		0x83000027
#define ET510_SMC_PM_SUSPEND_CS_HIGH	0x83000028

/* The controller divides its source clock by four */
#define ET510_CLK_PER_BIT		4
#define ET510_MAX_SPI_HZ		26000000

struct egis_ioc_transfer {
	__u64 tx_buf;
	__u64 rx_buf;
	__u32 len;
	__u32 speed_hz;
	__u16 delay_usecs;
	__u8 bits_per_word;
	__u8 cs_change;
	__u8 opcode;
	__u8 pad[3];
};

#define EGIS_IOC_MAGIC			'k'

/* egis_ioc_transfer.opcode, the register accesses are done by the TA */
#define FP_SENSOR_RESET			0x04
#define FP_POWER_CONTROL		0x05
#define FP_SET_SPI_CLOCK		0x06
#define FP_RESET_SET			0x07
#define FP_DISABLE_SPI_CLOCK		0x10
#define FP_CPU_SPEEDUP			0x11
#define FP_SET_SENSOR_TYPE		0x14
#define FP_SET_LOCKSCREEN		0x16
#define FP_SET_WAKE_UP_SIGNAL		0x17
#define FP_POWER_CONTROL_ET5XX		0x18
#define FP_SENSOR_ORIENT		0x19
#define FP_SPI_VALUE			0x1a
#define FP_IOCTL_RESERVED_01		0x1b
#define FP_IOCTL_RESERVED_02		0x1c
#define INT_TRIGGER_INIT		0xa4
#define INT_TRIGGER_CLOSE		0xa5
#define INT_TRIGGER_ABORT		0xa8

/* Values of the type_check attribute, set by the HAL */
#define ET510_TYPE_OUT_OF_ORDER		(-2)
#define ET510_TYPE_UNKNOWN		(-1)
#define ET510_TYPE_FAILED		0
#define ET510_TYPE_MAX			5

struct et510 {
	struct device *dev;
	struct miscdevice misc;
	struct device *sysfs;
	struct gpio_desc *reset;
	struct regulator *vdd;
	struct clk_bulk_data clks[2];
	/* serializes the ioctls */
	struct mutex lock;
	wait_queue_head_t wait;
	struct wakeup_source *clk_ws;
	struct cpufreq_policy *boost_policy;
	struct freq_qos_request boost;
	int irq;
	bool irq_requested;
	bool finger;
	bool powered;
	bool clocked;
	u32 speed_hz;
	u32 orient;
	int type;
	unsigned int int_count;
	unsigned int reset_count;
};

static void et510_smc(unsigned long function)
{
	struct arm_smccc_res res;

	arm_smccc_smc(function, 0, 0, 0, 0, 0, 0, 0, &res);
}

static irqreturn_t et510_interrupt(int irq, void *data)
{
	struct et510 *et = data;

	/* level triggered until the TA has read the frame */
	disable_irq_nosync(irq);
	pm_wakeup_event(et->dev, MSEC_PER_SEC);
	et->int_count++;
	WRITE_ONCE(et->finger, true);
	wake_up_interruptible(&et->wait);

	return IRQ_HANDLED;
}

static int et510_irq_init(struct et510 *et, unsigned long flags)
{
	int ret;

	WRITE_ONCE(et->finger, false);
	if (et->irq_requested)
		return 0;

	ret = request_irq(et->irq, et510_interrupt, flags & IRQF_TRIGGER_MASK,
			  dev_name(et->dev), et);
	if (ret)
		return ret;

	enable_irq_wake(et->irq);
	et->irq_requested = true;

	return 0;
}

static void et510_irq_free(struct et510 *et)
{
	if (!et->irq_requested)
		return;

	disable_irq_wake(et->irq);
	free_irq(et->irq, et);
	et->irq_requested = false;
	WRITE_ONCE(et->finger, false);
}

static int et510_power(struct et510 *et, bool on)
{
	int ret;

	if (on == et->powered)
		return 0;

	if (on) {
		pinctrl_pm_select_default_state(et->dev);
		ret = regulator_enable(et->vdd);
		if (ret)
			return ret;
		usleep_range(1100, 1150);
		gpiod_set_value_cansleep(et->reset, 0);
		usleep_range(10000, 10050);
	} else {
		et510_smc(ET510_SMC_CS_SET);
		gpiod_set_value_cansleep(et->reset, 1);
		ret = regulator_disable(et->vdd);
		if (ret)
			return ret;
		pinctrl_pm_select_sleep_state(et->dev);
	}
	et->powered = on;

	return 0;
}

static void et510_clock_off(struct et510 *et)
{
	if (!et->clocked)
		return;

	clk_bulk_disable_unprepare(ARRAY_SIZE(et->clks), et->clks);
	__pm_relax(et->clk_ws);
	et->clocked = false;
}

static int et510_clock_on(struct et510 *et, u32 speed_hz)
{
	int ret;

	if (!speed_hz || speed_hz > ET510_MAX_SPI_HZ)
		return -EINVAL;

	if (et->clocked && speed_hz == et->speed_hz)
		return 0;

	et510_clock_off(et);

	ret = clk_set_rate(et->clks[1].clk,
			   (unsigned long)speed_hz * ET510_CLK_PER_BIT);
	if (ret)
		return ret;

	ret = clk_bulk_prepare_enable(ARRAY_SIZE(et->clks), et->clks);
	if (ret)
		return ret;

	/* a transfer by the TA must not be cut off by system sleep */
	__pm_stay_awake(et->clk_ws);
	et->speed_hz = speed_hz;
	et->clocked = true;

	return 0;
}

/* The TA is computing while the user waits: run the fastest cluster flat out */
static int et510_boost(struct et510 *et, bool on)
{
	unsigned int cpu, fastest = 0;
	s32 min;
	int ret;

	if (!et->boost_policy) {
		if (!on)
			return 0;

		for_each_possible_cpu(cpu)
			if (arch_scale_cpu_capacity(cpu) >
			    arch_scale_cpu_capacity(fastest))
				fastest = cpu;

		et->boost_policy = cpufreq_cpu_get(fastest);
		if (!et->boost_policy)
			return 0;

		ret = freq_qos_add_request(&et->boost_policy->constraints,
					   &et->boost, FREQ_QOS_MIN,
					   FREQ_QOS_MIN_DEFAULT_VALUE);
		if (ret < 0) {
			cpufreq_cpu_put(et->boost_policy);
			et->boost_policy = NULL;
			return ret;
		}
	}

	min = on ? et->boost_policy->cpuinfo.max_freq :
		   FREQ_QOS_MIN_DEFAULT_VALUE;
	ret = freq_qos_update_request(&et->boost, min);

	return ret < 0 ? ret : 0;
}

static int et510_command(struct et510 *et, const struct egis_ioc_transfer *xfer)
{
	int type;

	switch (xfer->opcode) {
	case FP_SENSOR_RESET:
		gpiod_set_value_cansleep(et->reset, 1);
		usleep_range(1050, 1100);
		gpiod_set_value_cansleep(et->reset, 0);
		et->reset_count++;
		return 0;
	case FP_POWER_CONTROL:
	case FP_POWER_CONTROL_ET5XX:
		if (xfer->len > 1)
			return -EINVAL;
		return et510_power(et, xfer->len);
	case FP_SET_SPI_CLOCK:
		return et510_clock_on(et, xfer->speed_hz);
	case FP_DISABLE_SPI_CLOCK:
		et510_clock_off(et);
		return 0;
	case FP_CPU_SPEEDUP:
		return et510_boost(et, xfer->len);
	case INT_TRIGGER_INIT:
		return et510_irq_init(et, xfer->pad[0]);
	case INT_TRIGGER_CLOSE:
		et510_irq_free(et);
		return 0;
	case INT_TRIGGER_ABORT:
		wake_up_interruptible(&et->wait);
		return 0;
	case FP_SET_SENSOR_TYPE:
		type = (int)xfer->len;
		if (type < ET510_TYPE_OUT_OF_ORDER || type > ET510_TYPE_MAX)
			return -EINVAL;
		/* a failed type check is not overridden by "out of order" */
		if (type != ET510_TYPE_OUT_OF_ORDER ||
		    et->type != ET510_TYPE_FAILED)
			et->type = type;
		return 0;
	case FP_SENSOR_ORIENT:
		return put_user((u8)et->orient,
				(u8 __user *)u64_to_user_ptr(xfer->rx_buf));
	case FP_RESET_SET:
	case FP_SET_LOCKSCREEN:
	case FP_SET_WAKE_UP_SIGNAL:
	case FP_SPI_VALUE:
	case FP_IOCTL_RESERVED_01:
	case FP_IOCTL_RESERVED_02:
		return 0;
	default:
		return -EOPNOTSUPP;
	}
}

static struct et510 *to_et510(struct file *file)
{
	return container_of(file->private_data, struct et510, misc);
}

static long et510_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct et510 *et = to_et510(file);
	struct egis_ioc_transfer xfer;
	int ret;

	if (_IOC_TYPE(cmd) != EGIS_IOC_MAGIC || _IOC_NR(cmd) != 0 ||
	    _IOC_DIR(cmd) != _IOC_WRITE || _IOC_SIZE(cmd) < sizeof(xfer))
		return -ENOTTY;

	if (copy_from_user(&xfer, (void __user *)arg, sizeof(xfer)))
		return -EFAULT;

	mutex_lock(&et->lock);
	ret = et510_command(et, &xfer);
	mutex_unlock(&et->lock);

	return ret;
}

static __poll_t et510_poll(struct file *file, poll_table *wait)
{
	struct et510 *et = to_et510(file);

	poll_wait(file, &et->wait, wait);

	if (!READ_ONCE(et->finger))
		return 0;

	WRITE_ONCE(et->finger, false);

	return EPOLLIN | EPOLLRDNORM;
}

static const struct file_operations et510_fops = {
	.owner = THIS_MODULE,
	.unlocked_ioctl = et510_ioctl,
	.poll = et510_poll,
	.llseek = noop_llseek,
};

static ssize_t bfs_values_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	struct et510 *et = dev_get_drvdata(dev);

	return sysfs_emit(buf, "\"FP_SPICLK\":\"%u\"\n", et->speed_hz);
}
static DEVICE_ATTR_RO(bfs_values);

static ssize_t type_check_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	struct et510 *et = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", et->type);
}
static DEVICE_ATTR_RO(type_check);

static ssize_t vendor_show(struct device *dev,
			   struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "EGISTEC\n");
}
static DEVICE_ATTR_RO(vendor);

static ssize_t name_show(struct device *dev,
			 struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "ET510\n");
}
static DEVICE_ATTR_RO(name);

/* the finger detection of the sensor is always on */
static ssize_t adm_show(struct device *dev,
			struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "1\n");
}
static DEVICE_ATTR_RO(adm);

static ssize_t intcnt_show(struct device *dev,
			   struct device_attribute *attr, char *buf)
{
	struct et510 *et = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%u\n", et->int_count);
}

static ssize_t intcnt_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	struct et510 *et = dev_get_drvdata(dev);

	if (sysfs_streq(buf, "c"))
		et->int_count = 0;

	return count;
}
static DEVICE_ATTR_RW(intcnt);

static ssize_t resetcnt_show(struct device *dev,
			     struct device_attribute *attr, char *buf)
{
	struct et510 *et = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%u\n", et->reset_count);
}

static ssize_t resetcnt_store(struct device *dev, struct device_attribute *attr,
			      const char *buf, size_t count)
{
	struct et510 *et = dev_get_drvdata(dev);

	if (sysfs_streq(buf, "c"))
		et->reset_count = 0;

	return count;
}
static DEVICE_ATTR_RW(resetcnt);

static struct attribute *et510_attrs[] = {
	&dev_attr_bfs_values.attr,
	&dev_attr_type_check.attr,
	&dev_attr_vendor.attr,
	&dev_attr_name.attr,
	&dev_attr_adm.attr,
	&dev_attr_intcnt.attr,
	&dev_attr_resetcnt.attr,
	NULL
};
ATTRIBUTE_GROUPS(et510);

static const struct class fingerprint_class = {
	.name = "fingerprint",
};

static void et510_release_hardware(void *data)
{
	struct et510 *et = data;

	et510_irq_free(et);
	et510_clock_off(et);
	et510_power(et, false);
	if (et->boost_policy) {
		freq_qos_remove_request(&et->boost);
		cpufreq_cpu_put(et->boost_policy);
	}
	wakeup_source_unregister(et->clk_ws);
}

static int et510_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct et510 *et;
	u32 rotation = 0;
	int ret;

	et = devm_kzalloc(dev, sizeof(*et), GFP_KERNEL);
	if (!et)
		return -ENOMEM;
	et->dev = dev;
	et->type = ET510_TYPE_UNKNOWN;
	init_waitqueue_head(&et->wait);
	ret = devm_mutex_init(dev, &et->lock);
	if (ret)
		return ret;
	platform_set_drvdata(pdev, et);

	et->irq = platform_get_irq(pdev, 0);
	if (et->irq < 0)
		return et->irq;

	et->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(et->reset))
		return dev_err_probe(dev, PTR_ERR(et->reset), "reset GPIO\n");

	et->vdd = devm_regulator_get(dev, "vdd");
	if (IS_ERR(et->vdd))
		return dev_err_probe(dev, PTR_ERR(et->vdd), "vdd supply\n");

	et->clks[0].id = "pclk";
	et->clks[1].id = "spi";
	ret = devm_clk_bulk_get(dev, ARRAY_SIZE(et->clks), et->clks);
	if (ret)
		return dev_err_probe(dev, ret, "clocks\n");

	device_property_read_u32(dev, "rotation", &rotation);
	et->orient = rotation == 180;

	et->clk_ws = wakeup_source_register(dev, "et510-spi");
	if (!et->clk_ws)
		return -ENOMEM;
	ret = devm_add_action_or_reset(dev, et510_release_hardware, et);
	if (ret)
		return ret;

	ret = devm_device_init_wakeup(dev);
	if (ret)
		return ret;

	/* stays off until the HAL asks for it */
	pinctrl_pm_select_sleep_state(dev);

	et->sysfs = device_create_with_groups(&fingerprint_class, NULL, 0, et,
					      et510_groups, "fingerprint");
	if (IS_ERR(et->sysfs))
		return PTR_ERR(et->sysfs);

	et->misc.minor = MISC_DYNAMIC_MINOR;
	et->misc.name = "esfp0";
	et->misc.fops = &et510_fops;
	et->misc.parent = dev;
	ret = misc_register(&et->misc);
	if (ret)
		device_unregister(et->sysfs);

	return ret;
}

static void et510_remove(struct platform_device *pdev)
{
	struct et510 *et = platform_get_drvdata(pdev);

	misc_deregister(&et->misc);
	device_unregister(et->sysfs);
}

static int et510_suspend(struct device *dev)
{
	struct et510 *et = dev_get_drvdata(dev);

	/* chip select has to stay up for the sensor to report a finger */
	et510_smc(et->irq_requested ? ET510_SMC_PM_SUSPEND_CS_HIGH :
				      ET510_SMC_PM_SUSPEND);

	return 0;
}

static int et510_resume_noirq(struct device *dev)
{
	et510_smc(ET510_SMC_PM_RESUME);

	return 0;
}

static const struct dev_pm_ops et510_pm_ops = {
	SYSTEM_SLEEP_PM_OPS(et510_suspend, NULL)
	NOIRQ_SYSTEM_SLEEP_PM_OPS(NULL, et510_resume_noirq)
};

static const struct of_device_id et510_of_match[] = {
	{ .compatible = "egistec,et510" },
	{ }
};
MODULE_DEVICE_TABLE(of, et510_of_match);

static struct platform_driver et510_driver = {
	.probe = et510_probe,
	.remove = et510_remove,
	.driver = {
		.name = "egis-et510",
		.of_match_table = et510_of_match,
		/* the HAL may be waiting on the device when it goes away */
		.suppress_bind_attrs = true,
		.pm = pm_sleep_ptr(&et510_pm_ops),
	},
};

static int __init et510_init(void)
{
	int ret;

	ret = class_register(&fingerprint_class);
	if (ret)
		return ret;

	ret = platform_driver_register(&et510_driver);
	if (ret)
		class_unregister(&fingerprint_class);

	return ret;
}
module_init(et510_init);

static void __exit et510_exit(void)
{
	platform_driver_unregister(&et510_driver);
	class_unregister(&fingerprint_class);
}
module_exit(et510_exit);

MODULE_DESCRIPTION("Egis ET510 fingerprint sensor with a secure SPI bus");
MODULE_LICENSE("GPL");
