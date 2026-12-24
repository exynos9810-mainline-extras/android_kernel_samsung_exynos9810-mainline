// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * Samsung S3NRN8x NFC controller, as driven by the vendor NFC HAL through
 * /dev/sec-nfc. The HAL speaks NCI (and the bootloader protocol for firmware
 * updates) itself; the kernel only moves frames over I2C, switches the chip's
 * enable and firmware lines and feeds it the reference clock on request.
 *
 * Ported from Samsung's Exynos9810 sec_nfc driver.
 *
 * Copyright (C) 2013 Samsung Electronics Co.Ltd
 * Author: Woonki Lee <woonki84.lee@samsung.com>
 *         Heejae Kim <heejae12.kim@samsung.com>
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/pm_wakeup.h>
#include <linux/poll.h>
#include <linux/regulator/consumer.h>
#include <linux/uaccess.h>

#define SEC_NFC_MAGIC		'S'
#define SEC_NFC_SET_MODE	_IOW(SEC_NFC_MAGIC, 1, unsigned int)
#define SEC_NFC_SLEEP		_IOW(SEC_NFC_MAGIC, 2, unsigned int)
#define SEC_NFC_WAKEUP		_IOW(SEC_NFC_MAGIC, 3, unsigned int)
#define SEC_NFC_SET_NPT_MODE	_IOW(SEC_NFC_MAGIC, 4, unsigned int)

/* largest NCI frame: 3 byte header and 255 bytes of payload, plus one */
#define SEC_NFC_MSG_MAX_SIZE	(256 + 4)

#define SEC_NFC_VEN_WAIT_MS	20

/* each interrupt announces a frame the HAL fetches in two reads */
#define SEC_NFC_READS_PER_IRQ	2

enum sec_nfc_mode {
	SEC_NFC_MODE_OFF,
	SEC_NFC_MODE_FIRMWARE,
	SEC_NFC_MODE_BOOTLOADER,
	SEC_NFC_MODE_COUNT,
};

enum {
	SEC_NFC_NPT_CMD_ON = 0x7e,
	SEC_NFC_NPT_CMD_OFF,
};

struct sec_nfc {
	struct miscdevice misc;
	struct i2c_client *client;
	struct gpio_desc *ven;		/* chip enable */
	struct gpio_desc *firm;		/* bootloader select, wake-up line */
	struct gpio_desc *irq_gpio;
	struct gpio_desc *clk_req;
	struct clk *clk;
	int irq;
	int clk_irq;

	struct mutex lock;		/* mode and file operations */
	enum sec_nfc_mode mode;
	bool clk_ctl;
	bool clk_on;

	struct mutex read_lock;		/* pending reads and I2C transfers */
	int reads_pending;		/* -1: ignore interrupts */
	wait_queue_head_t read_wait;

	u8 buf[SEC_NFC_MSG_MAX_SIZE];
};

static struct sec_nfc *to_sec_nfc(struct file *file)
{
	return container_of(file->private_data, struct sec_nfc, misc);
}

static irqreturn_t sec_nfc_irq_thread(int irq, void *data)
{
	struct sec_nfc *nfc = data;

	if (!gpiod_get_value_cansleep(nfc->irq_gpio))
		return IRQ_HANDLED;

	mutex_lock(&nfc->read_lock);
	if (nfc->reads_pending < 0) {
		/* power is being switched; released by the next write */
		mutex_unlock(&nfc->read_lock);
		return IRQ_HANDLED;
	}
	nfc->reads_pending += SEC_NFC_READS_PER_IRQ;
	mutex_unlock(&nfc->read_lock);

	wake_up_interruptible(&nfc->read_wait);
	pm_wakeup_event(&nfc->client->dev, 2 * MSEC_PER_SEC);

	return IRQ_HANDLED;
}

static irqreturn_t sec_nfc_clk_req_thread(int irq, void *data)
{
	struct sec_nfc *nfc = data;
	bool on = gpiod_get_value_cansleep(nfc->clk_req) > 0;

	if (on == nfc->clk_on)
		return IRQ_HANDLED;

	if (on) {
		if (clk_prepare_enable(nfc->clk)) {
			dev_err(&nfc->client->dev, "cannot enable the clock\n");
			return IRQ_HANDLED;
		}
	} else {
		clk_disable_unprepare(nfc->clk);
	}
	nfc->clk_on = on;

	return IRQ_HANDLED;
}

static void sec_nfc_clk_ctl_enable(struct sec_nfc *nfc)
{
	if (nfc->clk_ctl)
		return;

	nfc->clk_ctl = true;
	enable_irq(nfc->clk_irq);
	/* the request line may already be high */
	irq_wake_thread(nfc->clk_irq, nfc);
}

static void sec_nfc_clk_ctl_disable(struct sec_nfc *nfc)
{
	if (!nfc->clk_ctl)
		return;

	disable_irq(nfc->clk_irq);
	if (nfc->clk_on)
		clk_disable_unprepare(nfc->clk);
	nfc->clk_on = false;
	nfc->clk_ctl = false;
}

static void sec_nfc_ignore_irqs(struct sec_nfc *nfc)
{
	mutex_lock(&nfc->read_lock);
	nfc->reads_pending = -1;
	mutex_unlock(&nfc->read_lock);
}

static void sec_nfc_power_on(struct sec_nfc *nfc)
{
	gpiod_set_value_cansleep(nfc->ven, 1);
	sec_nfc_clk_ctl_enable(nfc);
	enable_irq_wake(nfc->irq);
}

static void sec_nfc_power_off(struct sec_nfc *nfc)
{
	gpiod_set_value_cansleep(nfc->ven, 0);
	sec_nfc_clk_ctl_disable(nfc);
}

/* Called with nfc->lock held. */
static void sec_nfc_set_mode(struct sec_nfc *nfc, enum sec_nfc_mode mode)
{
	bool was_on = nfc->mode != SEC_NFC_MODE_OFF;

	if (nfc->mode == mode)
		return;
	nfc->mode = mode;

	sec_nfc_ignore_irqs(nfc);

	gpiod_set_value_cansleep(nfc->ven, 0);
	gpiod_set_value_cansleep(nfc->firm,
				 mode == SEC_NFC_MODE_BOOTLOADER);
	if (was_on)
		disable_irq_wake(nfc->irq);

	if (mode == SEC_NFC_MODE_OFF) {
		sec_nfc_power_off(nfc);
	} else {
		msleep(SEC_NFC_VEN_WAIT_MS);
		sec_nfc_power_on(nfc);
		msleep(SEC_NFC_VEN_WAIT_MS / 2);
	}

	pm_relax(&nfc->client->dev);
}

static ssize_t sec_nfc_read(struct file *file, char __user *buf, size_t count,
			    loff_t *ppos)
{
	struct sec_nfc *nfc = to_sec_nfc(file);
	ssize_t ret = 0;

	mutex_lock(&nfc->lock);

	if (nfc->mode == SEC_NFC_MODE_OFF) {
		ret = -ENODEV;
		goto out;
	}

	mutex_lock(&nfc->read_lock);
	if (!count) {
		if (nfc->reads_pending > 0)
			nfc->reads_pending--;
		goto out_read;
	}
	if (!nfc->reads_pending && (file->f_flags & O_NONBLOCK)) {
		ret = -EAGAIN;
		goto out_read;
	}
	if (count > sizeof(nfc->buf)) {
		ret = -EINVAL;
		goto out_read;
	}

	ret = i2c_master_recv(nfc->client, nfc->buf, count);
	if (ret != count) {
		dev_err(&nfc->client->dev, "read of %zu bytes failed: %zd\n",
			count, ret);
		if (ret == -EREMOTEIO)
			ret = -ERESTART;
		else if (ret >= 0)
			ret = -EIO;
		nfc->reads_pending = 0;
		goto out_read;
	}

	if (nfc->reads_pending > 0)
		nfc->reads_pending--;
	if (nfc->reads_pending == SEC_NFC_READS_PER_IRQ)
		wake_up_interruptible(&nfc->read_wait);

	if (copy_to_user(buf, nfc->buf, ret))
		ret = -EFAULT;
out_read:
	mutex_unlock(&nfc->read_lock);
out:
	mutex_unlock(&nfc->lock);
	return ret;
}

static ssize_t sec_nfc_write(struct file *file, const char __user *buf,
			     size_t count, loff_t *ppos)
{
	struct sec_nfc *nfc = to_sec_nfc(file);
	ssize_t ret;

	if (count > sizeof(nfc->buf))
		return -EINVAL;

	mutex_lock(&nfc->lock);

	if (nfc->mode == SEC_NFC_MODE_OFF) {
		ret = -ENODEV;
		goto out;
	}

	mutex_lock(&nfc->read_lock);
	if (copy_from_user(nfc->buf, buf, count)) {
		mutex_unlock(&nfc->read_lock);
		ret = -EFAULT;
		goto out;
	}
	ret = i2c_master_send(nfc->client, nfc->buf, count);
	if (nfc->reads_pending < 0)
		nfc->reads_pending = 0;
	mutex_unlock(&nfc->read_lock);

	if (ret != count) {
		dev_err(&nfc->client->dev, "write of %zu bytes failed: %zd\n",
			count, ret);
		if (ret == -EREMOTEIO)
			ret = -ERESTART;
		else if (ret >= 0)
			ret = -EREMOTEIO;
	}
out:
	mutex_unlock(&nfc->lock);
	return ret;
}

static __poll_t sec_nfc_poll(struct file *file, poll_table *wait)
{
	struct sec_nfc *nfc = to_sec_nfc(file);
	__poll_t mask = 0;

	poll_wait(file, &nfc->read_wait, wait);

	mutex_lock(&nfc->lock);
	if (nfc->mode == SEC_NFC_MODE_OFF) {
		mask = EPOLLERR;
	} else {
		mutex_lock(&nfc->read_lock);
		if (nfc->reads_pending == SEC_NFC_READS_PER_IRQ)
			mask = EPOLLIN | EPOLLRDNORM;
		mutex_unlock(&nfc->read_lock);
	}
	mutex_unlock(&nfc->lock);

	return mask;
}

static long sec_nfc_ioctl(struct file *file, unsigned int cmd,
			  unsigned long arg)
{
	struct sec_nfc *nfc = to_sec_nfc(file);
	long ret = 0;

	mutex_lock(&nfc->lock);

	switch (cmd) {
	case SEC_NFC_SET_MODE:
		if (arg >= SEC_NFC_MODE_COUNT)
			ret = -EINVAL;
		else
			sec_nfc_set_mode(nfc, arg);
		break;

	case SEC_NFC_SLEEP:
		if (nfc->mode != SEC_NFC_MODE_BOOTLOADER) {
			pm_relax(&nfc->client->dev);
			gpiod_set_value_cansleep(nfc->firm, 0);
		}
		break;

	case SEC_NFC_WAKEUP:
		if (nfc->mode != SEC_NFC_MODE_BOOTLOADER) {
			gpiod_set_value_cansleep(nfc->firm, 1);
			pm_stay_awake(&nfc->client->dev);
		}
		break;

	/* keep the chip powered and in NPT mode while NFC is off */
	case SEC_NFC_SET_NPT_MODE:
		if (arg == SEC_NFC_NPT_CMD_ON &&
		    nfc->mode == SEC_NFC_MODE_OFF) {
			nfc->mode = SEC_NFC_MODE_FIRMWARE;
			sec_nfc_ignore_irqs(nfc);
			sec_nfc_power_on(nfc);
			msleep(SEC_NFC_VEN_WAIT_MS);
			gpiod_set_value_cansleep(nfc->firm, 1);
		} else if (arg == SEC_NFC_NPT_CMD_OFF &&
			   nfc->mode != SEC_NFC_MODE_OFF) {
			nfc->mode = SEC_NFC_MODE_OFF;
			gpiod_set_value_cansleep(nfc->firm, 0);
			disable_irq_wake(nfc->irq);
			sec_nfc_power_off(nfc);
		}
		break;

	default:
		ret = -ENOIOCTLCMD;
		break;
	}

	mutex_unlock(&nfc->lock);
	return ret;
}

static int sec_nfc_open(struct inode *inode, struct file *file)
{
	struct sec_nfc *nfc = to_sec_nfc(file);
	int ret = 0;

	mutex_lock(&nfc->lock);
	if (nfc->mode != SEC_NFC_MODE_OFF)
		ret = -EBUSY;
	mutex_unlock(&nfc->lock);

	return ret;
}

static int sec_nfc_release(struct inode *inode, struct file *file)
{
	struct sec_nfc *nfc = to_sec_nfc(file);

	mutex_lock(&nfc->lock);
	sec_nfc_set_mode(nfc, SEC_NFC_MODE_OFF);
	mutex_unlock(&nfc->lock);

	return 0;
}

static const struct file_operations sec_nfc_fops = {
	.owner		= THIS_MODULE,
	.open		= sec_nfc_open,
	.release	= sec_nfc_release,
	.read		= sec_nfc_read,
	.write		= sec_nfc_write,
	.poll		= sec_nfc_poll,
	.unlocked_ioctl	= sec_nfc_ioctl,
	.compat_ioctl	= compat_ptr_ioctl,
};

static void sec_nfc_deregister(void *data)
{
	struct sec_nfc *nfc = data;

	misc_deregister(&nfc->misc);
	mutex_lock(&nfc->lock);
	sec_nfc_set_mode(nfc, SEC_NFC_MODE_OFF);
	mutex_unlock(&nfc->lock);
}

static int sec_nfc_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct sec_nfc *nfc;
	int ret;

	nfc = devm_kzalloc(dev, sizeof(*nfc), GFP_KERNEL);
	if (!nfc)
		return -ENOMEM;

	nfc->client = client;
	nfc->mode = SEC_NFC_MODE_OFF;
	mutex_init(&nfc->lock);
	mutex_init(&nfc->read_lock);
	init_waitqueue_head(&nfc->read_wait);
	i2c_set_clientdata(client, nfc);

	ret = devm_regulator_get_enable(dev, "pvdd");
	if (ret)
		return dev_err_probe(dev, ret, "cannot enable pvdd\n");

	nfc->ven = devm_gpiod_get(dev, "enable", GPIOD_OUT_LOW);
	if (IS_ERR(nfc->ven))
		return dev_err_probe(dev, PTR_ERR(nfc->ven), "enable GPIO\n");
	nfc->firm = devm_gpiod_get(dev, "firmware", GPIOD_OUT_LOW);
	if (IS_ERR(nfc->firm))
		return dev_err_probe(dev, PTR_ERR(nfc->firm), "firmware GPIO\n");
	nfc->irq_gpio = devm_gpiod_get(dev, "irq", GPIOD_IN);
	if (IS_ERR(nfc->irq_gpio))
		return dev_err_probe(dev, PTR_ERR(nfc->irq_gpio), "irq GPIO\n");
	nfc->clk_req = devm_gpiod_get(dev, "clock-request", GPIOD_IN);
	if (IS_ERR(nfc->clk_req))
		return dev_err_probe(dev, PTR_ERR(nfc->clk_req),
				     "clock request GPIO\n");
	nfc->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(nfc->clk))
		return dev_err_probe(dev, PTR_ERR(nfc->clk), "clock\n");

	nfc->irq = gpiod_to_irq(nfc->irq_gpio);
	if (nfc->irq < 0)
		return nfc->irq;
	nfc->clk_irq = gpiod_to_irq(nfc->clk_req);
	if (nfc->clk_irq < 0)
		return nfc->clk_irq;

	ret = devm_request_threaded_irq(dev, nfc->irq, NULL, sec_nfc_irq_thread,
					IRQF_TRIGGER_RISING | IRQF_ONESHOT,
					"sec-nfc", nfc);
	if (ret)
		return ret;
	ret = devm_request_threaded_irq(dev, nfc->clk_irq, NULL,
					sec_nfc_clk_req_thread,
					IRQF_TRIGGER_RISING |
					IRQF_TRIGGER_FALLING |
					IRQF_ONESHOT | IRQF_NO_AUTOEN,
					"sec-nfc-clk", nfc);
	if (ret)
		return ret;

	device_init_wakeup(dev, true);

	nfc->misc.minor = MISC_DYNAMIC_MINOR;
	nfc->misc.name = "sec-nfc";
	nfc->misc.fops = &sec_nfc_fops;
	nfc->misc.parent = dev;
	ret = misc_register(&nfc->misc);
	if (ret)
		return ret;

	return devm_add_action_or_reset(dev, sec_nfc_deregister, nfc);
}

static int sec_nfc_suspend(struct device *dev)
{
	struct sec_nfc *nfc = dev_get_drvdata(dev);
	int ret = 0;

	/* a firmware update must not be interrupted */
	mutex_lock(&nfc->lock);
	if (nfc->mode == SEC_NFC_MODE_BOOTLOADER)
		ret = -EBUSY;
	mutex_unlock(&nfc->lock);

	return ret;
}

static DEFINE_SIMPLE_DEV_PM_OPS(sec_nfc_pm_ops, sec_nfc_suspend, NULL);

static const struct of_device_id sec_nfc_of_match[] = {
	{ .compatible = "samsung,s3nrn82-hal" },
	{ }
};
MODULE_DEVICE_TABLE(of, sec_nfc_of_match);

static struct i2c_driver sec_nfc_driver = {
	.probe = sec_nfc_probe,
	.driver = {
		.name = "sec-nfc",
		.of_match_table = sec_nfc_of_match,
		/* the HAL may be waiting on the device when it goes away */
		.suppress_bind_attrs = true,
		.pm = pm_sleep_ptr(&sec_nfc_pm_ops),
	},
};
module_i2c_driver(sec_nfc_driver);

MODULE_DESCRIPTION("Samsung S3NRN8x NFC transport for the vendor HAL");
MODULE_LICENSE("GPL");
