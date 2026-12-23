// SPDX-License-Identifier: GPL-2.0
/*
 * Broadcom BCM477x GNSS receiver on SPI, as wired on Samsung phones.
 *
 * The receiver is driven entirely by the vendor daemon (lhd). This driver
 * carries its byte stream over Broadcom's SSI framing (/dev/ttyBCM), serves
 * the patch firmware the daemon downloads into the chip (/dev/bbd_patch),
 * relays the daemon's control messages (/dev/bbd_control) and lets it switch
 * the receiver's supply and power-enable line.
 *
 * The chip can also run as a sensor hub. Requests of the sensor driver reach
 * the daemon through /dev/bbd_sensor, the replies are taken out of the byte
 * stream on the way to the daemon (bcm477x-hub.c).
 *
 * Based on the Broadcom/Samsung "BBD" driver,
 * Copyright (C) 2015 Broadcom Corporation
 */

#include <linux/bitfield.h>
#include <linux/cleanup.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/firmware.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/kfifo.h>
#include <linux/kobject.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/pid.h>
#include <linux/pm_wakeup.h>
#include <linux/poll.h>
#include <linux/regulator/consumer.h>
#include <linux/sched.h>
#include <linux/sched/signal.h>
#include <linux/sizes.h>
#include <linux/slab.h>
#include <linux/spi/spi.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>
#include <linux/unaligned.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <linux/bcm477x_bbd.h>

#include "bcm477x-hub.h"

#define BCM477X_FIRMWARE	"bcm47752.patch"

/* SSI control byte */
#define SSI_FULL_DUPLEX		0x40
#define SSI_LEN_2BYTES		0x10
#define SSI_FLOW_CONTROL	0x08
#define SSI_TX_CTRL		(SSI_FULL_DUPLEX | SSI_LEN_2BYTES | SSI_FLOW_CONTROL)
#define SSI_RX_CTRL		(SSI_FULL_DUPLEX | SSI_LEN_2BYTES)

/* SSI status byte: room left in the receiver, as count * block size */
#define SSI_STATUS_CNT		GENMASK(2, 0)
#define SSI_STATUS_SZE		GENMASK(4, 3)

/*
 * Frames are: control or status byte, 16-bit payload length, payload and,
 * when transmitting with flow control, the 16-bit count the chip accepted.
 */
#define SSI_HDR_LEN		3
#define SSI_FC_LEN		2
#define SSI_FRAME_LEN		8192
#define SSI_MAX_PAYLOAD		(SSI_FRAME_LEN - SSI_HDR_LEN - SSI_FC_LEN)
#define SSI_MIN_RX_LEN		254
#define SSI_TX_RETRIES		3

#define BCM477X_STREAM_SIZE	SZ_32K
#define BCM477X_MSG_SIZE	SZ_8K
#define BCM477X_LHD_TIMEOUT_S	10
#define BCM477X_HELLO_TRIES	100

struct bcm477x {
	struct spi_device *spi;

	struct gpio_desc *host_wake;	/* chip: I have data */
	struct gpio_desc *mcu_req;	/* host: wake up, I want to talk */
	struct gpio_desc *mcu_resp;	/* chip: awake */
	struct gpio_desc *power;
	struct regulator *vdd;
	struct mutex vdd_lock;		/* vdd_on */
	bool vdd_on;

	struct miscdevice tty;
	struct miscdevice control;
	struct miscdevice sensor;
	struct miscdevice patch;

	/* the SPI exchange */
	struct workqueue_struct *wq;
	struct work_struct work;
	u8 *tx_frame;
	u8 *rx_frame;
	unsigned int chip_room;

	spinlock_t irq_lock;		/* protects irq_armed */
	bool irq_armed;
	bool suspended;

	/* /dev/ttyBCM */
	struct mutex tty_lock;		/* open state and the two readers/writers */
	bool tty_open;
	DECLARE_KFIFO_PTR(rx_fifo, u8);
	DECLARE_KFIFO_PTR(tx_fifo, u8);
	wait_queue_head_t tty_wait;

	/* /dev/bbd_control */
	struct mutex control_lock;	/* control_fifo */
	DECLARE_KFIFO_PTR(control_fifo, u8);
	wait_queue_head_t control_wait;

	/* takes the sensor data out of the chip's stream, used by the work */
	struct bcm477x_deframer *deframer;

	/* restarting a wedged daemon */
	struct mutex lhd_lock;		/* lhd, lhd_resetting */
	struct pid *lhd;
	bool lhd_resetting;
	bool killer_enabled;
	unsigned int killer_timeout;
	struct delayed_work killer_work;

	struct kobject *kobj;		/* /sys/bbd */
	struct class *sec_class;
	struct device *gps_dev;		/* /sys/class/sec/gps */
	struct device *hub_dev;		/* /sys/class/sec/sensorhub */
};

/* /sys/bbd has no device to hang the pointer on */
static struct bcm477x *bcm477x_instance;

/* control messages */

static void bcm477x_control_send(struct bcm477x *gps, const char *msg)
{
	scoped_guard(mutex, &gps->control_lock)
		kfifo_in(&gps->control_fifo, msg, strlen(msg) + 1);

	wake_up_interruptible(&gps->control_wait);
}

static void bcm477x_reset_daemon(struct bcm477x *gps)
{
	if (!gps->killer_enabled) {
		bcm477x_control_send(gps, "BBD:RESET_REQ");
		return;
	}

	guard(mutex)(&gps->lhd_lock);
	if (gps->lhd && !gps->lhd_resetting) {
		dev_warn(&gps->spi->dev, "restarting the GNSS daemon\n");
		gps->lhd_resetting = true;
		kill_pid(gps->lhd, SIGKILL, 1);
	}
}

static void bcm477x_killer_work(struct work_struct *work)
{
	struct bcm477x *gps = container_of(to_delayed_work(work), struct bcm477x,
					   killer_work);

	bcm477x_reset_daemon(gps);
}

static void bcm477x_control_command(struct bcm477x *gps, const char *cmd)
{
	struct device *dev = &gps->spi->dev;

	if (strstr(cmd, "ESW:READY") || strstr(cmd, "ESW:NOTREADY") ||
	    strstr(cmd, "ESW:CRASHED")) {
		/* the firmware download is over, one way or the other */
		pm_relax(dev);
	} else if (strstr(cmd, "SSI:PassThru=1")) {
		pm_stay_awake(dev);
	} else if (strstr(cmd, "BBD:PassThru=1")) {
		mod_delayed_work(system_wq, &gps->killer_work,
				 secs_to_jiffies(gps->killer_timeout));
	} else if (strstr(cmd, "BBD:PassThru=0")) {
		cancel_delayed_work_sync(&gps->killer_work);
	}

	bcm477x_hub_control(cmd);
}

static void bcm477x_hub_send_control(void *chip, const char *msg)
{
	bcm477x_control_send(chip, msg);
}

static void bcm477x_hub_reset(void *chip)
{
	bcm477x_reset_daemon(chip);
}

/* SSI transport */

static int bcm477x_xfer(struct bcm477x *gps, size_t len)
{
	struct spi_transfer xfer = {
		.tx_buf = gps->tx_frame,
		.rx_buf = gps->rx_frame,
		.len = len,
	};
	int ret;

	ret = spi_sync_transfer(gps->spi, &xfer, 1);
	if (ret)
		dev_err_ratelimited(&gps->spi->dev, "SPI transfer failed: %d\n", ret);

	return ret;
}

static void bcm477x_queue_rx(void *ctx, const u8 *data, size_t len)
{
	struct bcm477x *gps = ctx;

	if (kfifo_in(&gps->rx_fifo, data, len) != len)
		dev_err_ratelimited(&gps->spi->dev, "receive overrun\n");

	wake_up_interruptible(&gps->tty_wait);
}

static void bcm477x_push_rx(struct bcm477x *gps, const u8 *data, size_t len)
{
	if (len)
		bcm477x_hub_rx(gps->deframer, data, len, bcm477x_queue_rx, gps);
}

/* Returns -ENOSPC when the reader has to catch up first */
static int bcm477x_ssi_rx(struct bcm477x *gps)
{
	u8 *tx = gps->tx_frame, *rx = gps->rx_frame;
	size_t len, room;
	int ret;

	/* ask how much the chip has */
	tx[0] = SSI_RX_CTRL;
	put_unaligned_le16(0, tx + 1);
	rx[0] = 0;
	ret = bcm477x_xfer(gps, SSI_HDR_LEN);
	if (ret)
		return ret;

	/* a frame being held back still has to fit */
	room = kfifo_avail(&gps->rx_fifo);
	room -= min(room, gps->deframer->raw_len);
	if (!room)
		return -ENOSPC;

	len = min_t(size_t, get_unaligned_le16(rx + 1), room);
	if (!len)
		len = SSI_MIN_RX_LEN;
	len = min_t(size_t, len, SSI_FRAME_LEN - SSI_HDR_LEN);

	memset(tx + 1, 0, len + SSI_HDR_LEN - 1);
	ret = bcm477x_xfer(gps, len + SSI_HDR_LEN);
	if (ret)
		return ret;

	len = min_t(size_t, len, get_unaligned_le16(rx + 1));
	bcm477x_push_rx(gps, rx + SSI_HDR_LEN, len);

	return 0;
}

/*
 * Send what userspace queued. The link is full duplex: the chip returns its
 * own data while it takes ours, with the accepted count at the offset where
 * our payload ends.
 */
static int bcm477x_ssi_tx(struct bcm477x *gps)
{
	static const unsigned int block_size[] = { 32, 256, SZ_2K, SZ_16K };
	u8 *tx = gps->tx_frame, *rx = gps->rx_frame;
	unsigned int retries = SSI_TX_RETRIES;
	size_t todo, chip_len = 0;
	int ret;

	todo = min_t(size_t, kfifo_len(&gps->tx_fifo), SSI_MAX_PAYLOAD);
	if (todo > gps->chip_room)
		usleep_range(1000, 1500);
	todo = kfifo_out(&gps->tx_fifo, tx + SSI_HDR_LEN, todo);
	wake_up_interruptible(&gps->tty_wait);

	do {
		size_t len = max(todo, chip_len);
		const u8 *data = rx + SSI_HDR_LEN;
		size_t accepted;

		tx[0] = SSI_TX_CTRL;
		put_unaligned_le16(todo, tx + 1);
		put_unaligned_le16(0, tx + SSI_HDR_LEN + len);
		ret = bcm477x_xfer(gps, SSI_HDR_LEN + len + SSI_FC_LEN);
		if (ret)
			return ret;

		chip_len = min_t(size_t, get_unaligned_le16(rx + 1),
				 SSI_MAX_PAYLOAD);
		if (todo < chip_len) {
			/* the chip's data continues behind the count */
			bcm477x_push_rx(gps, data, todo);
			chip_len -= todo;
			len -= todo;
			data += todo + SSI_FC_LEN;
		} else {
			len = chip_len;
			chip_len = 0;
		}
		bcm477x_push_rx(gps, data, len);

		accepted = get_unaligned_le16(rx + SSI_HDR_LEN + todo);
		if (accepted >= todo) {
			if (accepted > todo)
				dev_err_ratelimited(&gps->spi->dev,
						    "chip took %zu of %zu bytes\n",
						    accepted, todo);
			break;
		}
		todo -= accepted;
		memmove(tx + SSI_HDR_LEN, tx + SSI_HDR_LEN + accepted, todo);
	} while (--retries);

	gps->chip_room = block_size[FIELD_GET(SSI_STATUS_SZE, rx[0])] *
			 FIELD_GET(SSI_STATUS_CNT, rx[0]);

	return 0;
}

/* Wake the chip's SPI block; it may need the request to be repeated */
static bool bcm477x_hello(struct bcm477x *gps)
{
	unsigned int tries;

	gpiod_set_value_cansleep(gps->mcu_req, 1);

	for (tries = 1; tries <= BCM477X_HELLO_TRIES; tries++) {
		if (gpiod_get_value_cansleep(gps->mcu_resp))
			return true;

		usleep_range(1000, 1200);

		if (!(tries % 20)) {
			gpiod_set_value_cansleep(gps->mcu_req, 0);
			usleep_range(1000, 1200);
			gpiod_set_value_cansleep(gps->mcu_req, 1);
			usleep_range(1000, 1200);
		}
	}

	gpiod_set_value_cansleep(gps->mcu_req, 0);

	return false;
}

static void bcm477x_arm_irq(struct bcm477x *gps)
{
	guard(spinlock_irqsave)(&gps->irq_lock);
	if (!gps->irq_armed) {
		gps->irq_armed = true;
		enable_irq(gps->spi->irq);
	}
}

static void bcm477x_disarm_irq(struct bcm477x *gps)
{
	guard(spinlock_irqsave)(&gps->irq_lock);
	if (gps->irq_armed) {
		gps->irq_armed = false;
		disable_irq_nosync(gps->spi->irq);
	}
}

static void bcm477x_work(struct work_struct *work)
{
	struct bcm477x *gps = container_of(work, struct bcm477x, work);
	bool rx_full = false;

	if (!bcm477x_hello(gps)) {
		dev_err(&gps->spi->dev, "receiver does not answer\n");
		/* the interrupt stays off until the daemon reopens the port */
		bcm477x_reset_daemon(gps);
		return;
	}

	do {
		if (gpiod_get_value_cansleep(gps->host_wake) && !rx_full) {
			int ret = bcm477x_ssi_rx(gps);

			if (ret == -ENOSPC)
				rx_full = true;
			else if (ret)
				break;
		}

		if (!kfifo_is_empty(&gps->tx_fifo) && bcm477x_ssi_tx(gps))
			break;
	} while (!READ_ONCE(gps->suspended) &&
		 ((!rx_full && gpiod_get_value_cansleep(gps->host_wake)) ||
		  !kfifo_is_empty(&gps->tx_fifo)));

	gpiod_set_value_cansleep(gps->mcu_req, 0);

	/*
	 * With the receive buffer full the interrupt line stays high; read()
	 * restarts the exchange once there is room again.
	 */
	if (!rx_full && !READ_ONCE(gps->suspended))
		bcm477x_arm_irq(gps);
}

static irqreturn_t bcm477x_irq(int irq, void *data)
{
	struct bcm477x *gps = data;

	bcm477x_disarm_irq(gps);
	if (!READ_ONCE(gps->suspended))
		queue_work(gps->wq, &gps->work);

	return IRQ_HANDLED;
}

/* /dev/ttyBCM */

static int bcm477x_tty_open(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = container_of(file->private_data, struct bcm477x, tty);

	guard(mutex)(&gps->tty_lock);
	if (gps->tty_open)
		return -EBUSY;
	gps->tty_open = true;

	cancel_work_sync(&gps->work);
	kfifo_reset(&gps->rx_fifo);
	kfifo_reset(&gps->tx_fifo);
	memset(gps->deframer, 0, sizeof(*gps->deframer));
	gps->chip_room = SZ_64K;
	file->private_data = gps;

	bcm477x_arm_irq(gps);
	enable_irq_wake(gps->spi->irq);

	return nonseekable_open(inode, file);
}

static int bcm477x_tty_release(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = file->private_data;

	guard(mutex)(&gps->tty_lock);
	disable_irq_wake(gps->spi->irq);
	bcm477x_disarm_irq(gps);
	cancel_work_sync(&gps->work);
	/* the work may have armed it again before it finished */
	bcm477x_disarm_irq(gps);
	gpiod_set_value_cansleep(gps->mcu_req, 0);
	gps->tty_open = false;

	return 0;
}

/* The daemon polls before reading, so an empty buffer is not waited on */
static ssize_t bcm477x_tty_read(struct file *file, char __user *buf,
				size_t count, loff_t *ppos)
{
	struct bcm477x *gps = file->private_data;
	unsigned int copied;
	int ret;

	scoped_guard(mutex, &gps->tty_lock) {
		ret = kfifo_to_user(&gps->rx_fifo, buf, count, &copied);
		if (ret)
			return ret;
	}

	if (copied && gpiod_get_value_cansleep(gps->host_wake) &&
	    !READ_ONCE(gps->suspended))
		queue_work(gps->wq, &gps->work);

	return copied;
}

static ssize_t bcm477x_tty_write(struct file *file, const char __user *buf,
				 size_t count, loff_t *ppos)
{
	struct bcm477x *gps = file->private_data;
	unsigned int copied;
	int ret;

	scoped_guard(mutex, &gps->tty_lock) {
		ret = kfifo_from_user(&gps->tx_fifo, buf, count, &copied);
		if (ret)
			return ret;
	}

	if (!READ_ONCE(gps->suspended))
		queue_work(gps->wq, &gps->work);

	return copied;
}

static __poll_t bcm477x_tty_poll(struct file *file, poll_table *wait)
{
	struct bcm477x *gps = file->private_data;
	__poll_t mask = 0;

	poll_wait(file, &gps->tty_wait, wait);
	if (!kfifo_is_empty(&gps->rx_fifo))
		mask |= EPOLLIN | EPOLLRDNORM;
	if (!kfifo_is_full(&gps->tx_fifo))
		mask |= EPOLLOUT | EPOLLWRNORM;

	return mask;
}

static const struct file_operations bcm477x_tty_fops = {
	.owner		= THIS_MODULE,
	.open		= bcm477x_tty_open,
	.release	= bcm477x_tty_release,
	.read		= bcm477x_tty_read,
	.write		= bcm477x_tty_write,
	.poll		= bcm477x_tty_poll,
};

/* /dev/bbd_control */

static int bcm477x_control_open(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = container_of(file->private_data, struct bcm477x,
					   control);

	scoped_guard(mutex, &gps->control_lock)
		kfifo_reset(&gps->control_fifo);
	file->private_data = gps;

	return nonseekable_open(inode, file);
}

static ssize_t bcm477x_control_read(struct file *file, char __user *buf,
				    size_t count, loff_t *ppos)
{
	struct bcm477x *gps = file->private_data;
	unsigned int copied;
	int ret;

	guard(mutex)(&gps->control_lock);
	ret = kfifo_to_user(&gps->control_fifo, buf, count, &copied);

	return ret ? ret : copied;
}

static ssize_t bcm477x_control_write(struct file *file, const char __user *buf,
				     size_t count, loff_t *ppos)
{
	struct bcm477x *gps = file->private_data;

	if (count >= BCM477X_MSG_SIZE)
		return -EINVAL;

	char *cmd __free(kfree) = memdup_user_nul(buf, count);

	if (IS_ERR(cmd))
		return PTR_ERR(cmd);

	bcm477x_control_command(gps, cmd);

	return count;
}

static __poll_t bcm477x_control_poll(struct file *file, poll_table *wait)
{
	struct bcm477x *gps = file->private_data;

	poll_wait(file, &gps->control_wait, wait);

	return kfifo_is_empty(&gps->control_fifo) ? 0 : EPOLLIN | EPOLLRDNORM;
}

static const struct file_operations bcm477x_control_fops = {
	.owner		= THIS_MODULE,
	.open		= bcm477x_control_open,
	.read		= bcm477x_control_read,
	.write		= bcm477x_control_write,
	.poll		= bcm477x_control_poll,
};

/* /dev/bbd_sensor: whoever holds it open is the daemon to restart */

static int bcm477x_sensor_open(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = container_of(file->private_data, struct bcm477x,
					   sensor);

	guard(mutex)(&gps->lhd_lock);
	if (gps->lhd)
		return -EBUSY;
	gps->lhd = get_task_pid(current, PIDTYPE_TGID);
	gps->lhd_resetting = false;
	file->private_data = gps;

	return nonseekable_open(inode, file);
}

static int bcm477x_sensor_release(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = file->private_data;

	cancel_delayed_work_sync(&gps->killer_work);
	pm_relax(&gps->spi->dev);

	guard(mutex)(&gps->lhd_lock);
	put_pid(gps->lhd);
	gps->lhd = NULL;

	return 0;
}

static ssize_t bcm477x_sensor_read(struct file *file, char __user *buf,
				   size_t count, loff_t *ppos)
{
	return bcm477x_hub_read(buf, count);
}

static __poll_t bcm477x_sensor_poll(struct file *file, poll_table *wait)
{
	return bcm477x_hub_poll(file, wait);
}

static const struct file_operations bcm477x_sensor_fops = {
	.owner		= THIS_MODULE,
	.open		= bcm477x_sensor_open,
	.release	= bcm477x_sensor_release,
	.read		= bcm477x_sensor_read,
	.poll		= bcm477x_sensor_poll,
};

/* /dev/bbd_patch */

struct bcm477x_patch_file {
	const struct firmware *fw;
};

static int bcm477x_patch_open(struct inode *inode, struct file *file)
{
	struct bcm477x *gps = container_of(file->private_data, struct bcm477x,
					   patch);
	struct bcm477x_patch_file *patch __free(kfree) = NULL;
	int ret;

	patch = kzalloc_obj(*patch);
	if (!patch)
		return -ENOMEM;

	ret = request_firmware(&patch->fw, BCM477X_FIRMWARE, &gps->spi->dev);
	if (ret)
		return ret;

	file->private_data = no_free_ptr(patch);

	return 0;
}

static int bcm477x_patch_release(struct inode *inode, struct file *file)
{
	struct bcm477x_patch_file *patch = file->private_data;

	release_firmware(patch->fw);
	kfree(patch);

	return 0;
}

static ssize_t bcm477x_patch_read(struct file *file, char __user *buf,
				  size_t count, loff_t *ppos)
{
	struct bcm477x_patch_file *patch = file->private_data;

	/* the daemon reads the patch again without seeking back */
	if (*ppos >= patch->fw->size) {
		*ppos = 0;
		return 0;
	}

	return simple_read_from_buffer(buf, count, ppos, patch->fw->data,
				       patch->fw->size);
}

static const struct file_operations bcm477x_patch_fops = {
	.owner		= THIS_MODULE,
	.open		= bcm477x_patch_open,
	.release	= bcm477x_patch_release,
	.read		= bcm477x_patch_read,
	.llseek		= default_llseek,
};

/* /sys/bbd */

static ssize_t lk_enable_show(struct kobject *kobj, struct kobj_attribute *attr,
			      char *buf)
{
	return sysfs_emit(buf, "lhd killer %s\n",
			  bcm477x_instance->killer_enabled ? "enabled" : "disabled");
}

static ssize_t lk_enable_store(struct kobject *kobj, struct kobj_attribute *attr,
			       const char *buf, size_t len)
{
	if (len)
		bcm477x_instance->killer_enabled = buf[0] != '0';

	return len;
}

static ssize_t lk_timeout_show(struct kobject *kobj, struct kobj_attribute *attr,
			       char *buf)
{
	return sysfs_emit(buf, "timeout for lhd killer : %u sec\n",
			  bcm477x_instance->killer_timeout);
}

static ssize_t lk_timeout_store(struct kobject *kobj, struct kobj_attribute *attr,
				const char *buf, size_t len)
{
	unsigned int timeout;
	int ret;

	ret = kstrtouint(buf, 0, &timeout);
	if (ret)
		return ret;
	bcm477x_instance->killer_timeout = max(timeout, BCM477X_LHD_TIMEOUT_S);

	return len;
}

/* the daemon writes these as a member of the owning group */
static struct kobj_attribute lk_enable_attr =
	__ATTR(lk_enable, 0660, lk_enable_show, lk_enable_store);
static struct kobj_attribute lk_timeout_attr =
	__ATTR(lk_timeout, 0660, lk_timeout_show, lk_timeout_store);

static struct attribute *bcm477x_bbd_attrs[] = {
	&lk_enable_attr.attr,
	&lk_timeout_attr.attr,
	NULL
};
ATTRIBUTE_GROUPS(bcm477x_bbd);

/*
 * The two power switches, at the paths the daemon is configured with:
 * /sys/class/sec/sensorhub/mcu_power for the supply and
 * /sys/class/sec/gps/GPS_PWR_EN/value for the enable line.
 */
static ssize_t value_show(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	struct bcm477x *gps = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", gpiod_get_value_cansleep(gps->power));
}

static ssize_t value_store(struct device *dev, struct device_attribute *attr,
			   const char *buf, size_t len)
{
	struct bcm477x *gps = dev_get_drvdata(dev);
	bool on;
	int ret;

	ret = kstrtobool(buf, &on);
	if (ret)
		return ret;
	gpiod_set_value_cansleep(gps->power, on);

	return len;
}
static DEVICE_ATTR_RW(value);

static struct attribute *bcm477x_power_attrs[] = {
	&dev_attr_value.attr,
	NULL
};

static const struct attribute_group bcm477x_power_group = {
	.name = "GPS_PWR_EN",
	.attrs = bcm477x_power_attrs,
};

static const struct attribute_group *bcm477x_gps_groups[] = {
	&bcm477x_power_group,
	NULL
};

static ssize_t mcu_power_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	struct bcm477x *gps = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", gps->vdd_on);
}

static ssize_t mcu_power_store(struct device *dev, struct device_attribute *attr,
			       const char *buf, size_t len)
{
	struct bcm477x *gps = dev_get_drvdata(dev);
	bool on;
	int ret;

	ret = kstrtobool(buf, &on);
	if (ret)
		return ret;

	scoped_guard(mutex, &gps->vdd_lock) {
		if (on == gps->vdd_on)
			return len;
		ret = on ? regulator_enable(gps->vdd) : regulator_disable(gps->vdd);
		if (ret)
			return ret;
		gps->vdd_on = on;
	}
	msleep(20);

	return len;
}
/* init hands the node to the daemon's group without changing its mode */
static DEVICE_ATTR(mcu_power, 0664, mcu_power_show, mcu_power_store);

static struct attribute *bcm477x_hub_attrs[] = {
	&dev_attr_mcu_power.attr,
	NULL
};
ATTRIBUTE_GROUPS(bcm477x_hub);

/* setup */

static void bcm477x_remove_misc(void *misc)
{
	misc_deregister(misc);
}

static int bcm477x_add_misc(struct device *dev, struct miscdevice *misc,
			    const char *name,
			    const struct file_operations *fops)
{
	int ret;

	misc->minor = MISC_DYNAMIC_MINOR;
	misc->name = name;
	misc->fops = fops;
	misc->parent = dev;

	ret = misc_register(misc);
	if (ret)
		return ret;

	return devm_add_action_or_reset(dev, bcm477x_remove_misc, misc);
}

static void bcm477x_destroy_workqueue(void *wq)
{
	destroy_workqueue(wq);
}

static void bcm477x_free_fifos(void *data)
{
	struct bcm477x *gps = data;

	kfifo_free(&gps->rx_fifo);
	kfifo_free(&gps->tx_fifo);
	kfifo_free(&gps->control_fifo);
}

static void bcm477x_remove_sysfs(void *data)
{
	struct bcm477x *gps = data;

	if (gps->hub_dev)
		device_unregister(gps->hub_dev);
	if (gps->gps_dev)
		device_unregister(gps->gps_dev);
	if (gps->sec_class)
		class_destroy(gps->sec_class);
	kobject_put(gps->kobj);
	bcm477x_instance = NULL;
}

static int bcm477x_add_sysfs(struct bcm477x *gps)
{
	struct device *dev = &gps->spi->dev;
	struct class *class;
	struct device *sec;
	int ret;

	bcm477x_instance = gps;
	gps->kobj = kobject_create_and_add("bbd", NULL);
	if (!gps->kobj)
		return -ENOMEM;

	ret = devm_add_action_or_reset(dev, bcm477x_remove_sysfs, gps);
	if (ret)
		return ret;

	ret = sysfs_create_groups(gps->kobj, bcm477x_bbd_groups);
	if (ret)
		return ret;

	class = class_create("sec");
	if (IS_ERR(class))
		return PTR_ERR(class);
	gps->sec_class = class;

	sec = device_create_with_groups(class, NULL, MKDEV(0, 0), gps,
					bcm477x_gps_groups, "gps");
	if (IS_ERR(sec))
		return PTR_ERR(sec);
	gps->gps_dev = sec;

	sec = device_create_with_groups(class, NULL, MKDEV(0, 0), gps,
					bcm477x_hub_groups, "sensorhub");
	if (IS_ERR(sec))
		return PTR_ERR(sec);
	gps->hub_dev = sec;

	return 0;
}

/* whether the sensor side can create its devices and talk to the chip */
bool bcm477x_ready(void)
{
	struct bcm477x *gps = READ_ONCE(bcm477x_instance);

	return gps && gps->hub_dev;
}
EXPORT_SYMBOL_GPL(bcm477x_ready);

/* further devices of the sensor side of the chip in the same class */
struct device *bcm477x_sec_device_create(void *drvdata, const char *name)
{
	struct bcm477x *gps = READ_ONCE(bcm477x_instance);

	if (!gps || !gps->hub_dev)
		return ERR_PTR(-EPROBE_DEFER);

	return device_create(gps->sec_class, NULL, MKDEV(0, 0), drvdata, "%s",
			     name);
}
EXPORT_SYMBOL_GPL(bcm477x_sec_device_create);

static int bcm477x_probe(struct spi_device *spi)
{
	struct device *dev = &spi->dev;
	struct bcm477x *gps;
	int ret;

	gps = devm_kzalloc(dev, sizeof(*gps), GFP_KERNEL);
	if (!gps)
		return -ENOMEM;
	gps->spi = spi;
	spi_set_drvdata(spi, gps);

	gps->host_wake = devm_gpiod_get(dev, "host-wake", GPIOD_IN);
	if (IS_ERR(gps->host_wake))
		return dev_err_probe(dev, PTR_ERR(gps->host_wake), "host-wake\n");
	gps->mcu_req = devm_gpiod_get(dev, "mcu-req", GPIOD_OUT_LOW);
	if (IS_ERR(gps->mcu_req))
		return dev_err_probe(dev, PTR_ERR(gps->mcu_req), "mcu-req\n");
	gps->mcu_resp = devm_gpiod_get(dev, "mcu-resp", GPIOD_IN);
	if (IS_ERR(gps->mcu_resp))
		return dev_err_probe(dev, PTR_ERR(gps->mcu_resp), "mcu-resp\n");
	gps->power = devm_gpiod_get(dev, "power", GPIOD_OUT_LOW);
	if (IS_ERR(gps->power))
		return dev_err_probe(dev, PTR_ERR(gps->power), "power\n");
	gps->vdd = devm_regulator_get(dev, "vdd");
	if (IS_ERR(gps->vdd))
		return dev_err_probe(dev, PTR_ERR(gps->vdd), "vdd\n");

	gps->tx_frame = devm_kzalloc(dev, SSI_FRAME_LEN, GFP_KERNEL);
	gps->rx_frame = devm_kzalloc(dev, SSI_FRAME_LEN, GFP_KERNEL);
	gps->deframer = devm_kzalloc(dev, sizeof(*gps->deframer), GFP_KERNEL);
	if (!gps->tx_frame || !gps->rx_frame || !gps->deframer)
		return -ENOMEM;

	spin_lock_init(&gps->irq_lock);
	mutex_init(&gps->tty_lock);
	mutex_init(&gps->control_lock);
	mutex_init(&gps->lhd_lock);
	mutex_init(&gps->vdd_lock);
	init_waitqueue_head(&gps->tty_wait);
	init_waitqueue_head(&gps->control_wait);
	INIT_WORK(&gps->work, bcm477x_work);
	INIT_DELAYED_WORK(&gps->killer_work, bcm477x_killer_work);
	gps->killer_enabled = true;
	gps->killer_timeout = BCM477X_LHD_TIMEOUT_S;

	ret = devm_add_action_or_reset(dev, bcm477x_free_fifos, gps);
	if (ret)
		return ret;
	if (kfifo_alloc(&gps->rx_fifo, BCM477X_STREAM_SIZE, GFP_KERNEL) ||
	    kfifo_alloc(&gps->tx_fifo, BCM477X_STREAM_SIZE, GFP_KERNEL) ||
	    kfifo_alloc(&gps->control_fifo, BCM477X_MSG_SIZE, GFP_KERNEL))
		return -ENOMEM;

	gps->wq = alloc_ordered_workqueue("bcm477x", WQ_HIGHPRI | WQ_MEM_RECLAIM);
	if (!gps->wq)
		return -ENOMEM;
	ret = devm_add_action_or_reset(dev, bcm477x_destroy_workqueue, gps->wq);
	if (ret)
		return ret;

	spi->irq = gpiod_to_irq(gps->host_wake);
	if (spi->irq < 0)
		return dev_err_probe(dev, spi->irq, "host-wake interrupt\n");
	ret = devm_request_irq(dev, spi->irq, bcm477x_irq,
			       IRQF_TRIGGER_HIGH | IRQF_NO_AUTOEN, "ttyBCM", gps);
	if (ret)
		return dev_err_probe(dev, ret, "interrupt\n");

	ret = devm_device_init_wakeup(dev);
	if (ret)
		return ret;

	ret = bcm477x_add_sysfs(gps);
	if (ret)
		return dev_err_probe(dev, ret, "sysfs\n");

	ret = bcm477x_add_misc(dev, &gps->tty, "ttyBCM", &bcm477x_tty_fops);
	if (!ret)
		ret = bcm477x_add_misc(dev, &gps->control, "bbd_control",
				       &bcm477x_control_fops);
	if (!ret)
		ret = bcm477x_add_misc(dev, &gps->sensor, "bbd_sensor",
				       &bcm477x_sensor_fops);
	if (!ret)
		ret = bcm477x_add_misc(dev, &gps->patch, "bbd_patch",
				       &bcm477x_patch_fops);
	if (!ret)
		bcm477x_hub_attach(gps, bcm477x_hub_send_control,
				   bcm477x_hub_reset);

	return ret;
}

static int bcm477x_suspend(struct device *dev)
{
	struct bcm477x *gps = dev_get_drvdata(dev);

	WRITE_ONCE(gps->suspended, true);
	bcm477x_disarm_irq(gps);
	cancel_work_sync(&gps->work);
	bcm477x_disarm_irq(gps);

	return 0;
}

static int bcm477x_resume(struct device *dev)
{
	struct bcm477x *gps = dev_get_drvdata(dev);

	WRITE_ONCE(gps->suspended, false);

	guard(mutex)(&gps->tty_lock);
	if (gps->tty_open) {
		bcm477x_arm_irq(gps);
		if (!kfifo_is_empty(&gps->tx_fifo))
			queue_work(gps->wq, &gps->work);
	}

	return 0;
}

static DEFINE_SIMPLE_DEV_PM_OPS(bcm477x_pm_ops, bcm477x_suspend, bcm477x_resume);

static const struct of_device_id bcm477x_of_match[] = {
	{ .compatible = "brcm,bcm47752" },
	{ }
};
MODULE_DEVICE_TABLE(of, bcm477x_of_match);

static const struct spi_device_id bcm477x_id[] = {
	{ "bcm47752" },
	{ }
};
MODULE_DEVICE_TABLE(spi, bcm477x_id);

static struct spi_driver bcm477x_driver = {
	.driver = {
		.name = "bcm477x-gnss",
		.of_match_table = bcm477x_of_match,
		.pm = pm_sleep_ptr(&bcm477x_pm_ops),
		/* /sys/bbd and the class are set up once */
		.suppress_bind_attrs = true,
	},
	.probe = bcm477x_probe,
	.id_table = bcm477x_id,
};
module_spi_driver(bcm477x_driver);

MODULE_DESCRIPTION("Broadcom BCM477x GNSS receiver on SPI");
MODULE_FIRMWARE(BCM477X_FIRMWARE);
MODULE_LICENSE("GPL");
