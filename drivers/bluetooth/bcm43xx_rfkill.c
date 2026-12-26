// SPDX-License-Identifier: GPL-2.0-only
/*
 * Power switch and sleep mode of the Broadcom BCM43xx Bluetooth chips on
 * Samsung phones, where user space drives the chip through a tty.
 *
 * The chip sleeps while the device wake line is low. The line goes up when the
 * serial port starts to send and down again after a second without traffic. The
 * chip raises the host wake line before it sends, which also wakes the system.
 *
 * Based on drivers/bluetooth/bcm43xx.c of the vendor kernel.
 */

#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/hrtimer.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include <linux/rfkill.h>
#include <linux/serial_s3c.h>
#include <linux/spinlock.h>

#define BCM43XX_IDLE_MS		1000	/* without traffic until the chip may sleep */
#define BCM43XX_SETTLE_MS	500	/* until the system may sleep after that */
#define BCM43XX_RX_MS		1000	/* for user space to pick up what came in */

struct bcm43xx_bt {
	struct gpio_desc *enable;
	struct gpio_desc *device_wake;
	struct gpio_desc *host_wake;
	struct device_node *uart;
	struct rfkill *rfkill;
	struct wakeup_source *tx_ws;
	struct wakeup_source *rx_ws;
	struct hrtimer idle_timer;
	spinlock_t lock;		/* device wake line and powered */
	bool powered;
	int irq;
};

/* the serial port has something to send, called with interrupts off */
static void bcm43xx_bt_tx(void *data)
{
	struct bcm43xx_bt *bt = data;

	guard(spinlock_irqsave)(&bt->lock);
	if (!bt->powered)
		return;

	__pm_stay_awake(bt->tx_ws);
	gpiod_set_value(bt->device_wake, 1);
	hrtimer_start(&bt->idle_timer, ms_to_ktime(BCM43XX_IDLE_MS), HRTIMER_MODE_REL);
}

static enum hrtimer_restart bcm43xx_bt_idle(struct hrtimer *timer)
{
	struct bcm43xx_bt *bt = container_of(timer, struct bcm43xx_bt, idle_timer);

	guard(spinlock_irqsave)(&bt->lock);
	/* bcm43xx_bt_tx() started the timer again while this waited for the lock */
	if (hrtimer_is_queued(timer))
		return HRTIMER_NORESTART;

	gpiod_set_value(bt->device_wake, 0);
	__pm_wakeup_event(bt->tx_ws, BCM43XX_SETTLE_MS);
	return HRTIMER_NORESTART;
}

static irqreturn_t bcm43xx_bt_host_wake(int irq, void *data)
{
	struct bcm43xx_bt *bt = data;

	if (gpiod_get_value(bt->host_wake))
		__pm_stay_awake(bt->rx_ws);
	else
		__pm_wakeup_event(bt->rx_ws, BCM43XX_RX_MS);
	return IRQ_HANDLED;
}

static int bcm43xx_bt_set_block(void *data, bool blocked)
{
	struct bcm43xx_bt *bt = data;

	if (blocked == !bt->powered)
		return 0;

	if (blocked) {
		disable_irq_wake(bt->irq);
		disable_irq(bt->irq);
		scoped_guard(spinlock_irqsave, &bt->lock)
			bt->powered = false;
		hrtimer_cancel(&bt->idle_timer);
		gpiod_set_value(bt->device_wake, 0);
		gpiod_set_value_cansleep(bt->enable, 0);
		__pm_relax(bt->tx_ws);
		__pm_relax(bt->rx_ws);
		return 0;
	}

	gpiod_set_value_cansleep(bt->enable, 1);
	msleep(100);
	scoped_guard(spinlock_irqsave, &bt->lock)
		bt->powered = true;
	enable_irq(bt->irq);
	enable_irq_wake(bt->irq);
	return 0;
}

static const struct rfkill_ops bcm43xx_bt_rfkill_ops = {
	.set_block = bcm43xx_bt_set_block,
};

/* a forced suspend does not wait for the timer */
static int bcm43xx_bt_suspend(struct device *dev)
{
	struct bcm43xx_bt *bt = dev_get_drvdata(dev);

	hrtimer_cancel(&bt->idle_timer);
	gpiod_set_value(bt->device_wake, 0);
	__pm_relax(bt->tx_ws);
	return 0;
}

static DEFINE_SIMPLE_DEV_PM_OPS(bcm43xx_bt_pm_ops, bcm43xx_bt_suspend, NULL);

static void bcm43xx_bt_put_uart(void *data)
{
	struct bcm43xx_bt *bt = data;

	of_node_put(bt->uart);
}

static void bcm43xx_bt_unregister_ws(void *data)
{
	wakeup_source_unregister(data);
}

static int bcm43xx_bt_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct bcm43xx_bt *bt;
	int ret;

	bt = devm_kzalloc(dev, sizeof(*bt), GFP_KERNEL);
	if (!bt)
		return -ENOMEM;

	spin_lock_init(&bt->lock);
	hrtimer_setup(&bt->idle_timer, bcm43xx_bt_idle, CLOCK_MONOTONIC, HRTIMER_MODE_REL);

	bt->enable = devm_gpiod_get(dev, "shutdown", GPIOD_OUT_LOW);
	if (IS_ERR(bt->enable))
		return dev_err_probe(dev, PTR_ERR(bt->enable), "shutdown gpio\n");
	bt->device_wake = devm_gpiod_get(dev, "device-wakeup", GPIOD_OUT_LOW);
	if (IS_ERR(bt->device_wake))
		return dev_err_probe(dev, PTR_ERR(bt->device_wake), "device wake gpio\n");
	bt->host_wake = devm_gpiod_get(dev, "host-wakeup", GPIOD_IN);
	if (IS_ERR(bt->host_wake))
		return dev_err_probe(dev, PTR_ERR(bt->host_wake), "host wake gpio\n");

	bt->uart = of_parse_phandle(dev->of_node, "samsung,uart", 0);
	if (!bt->uart)
		return dev_err_probe(dev, -EINVAL, "no serial port\n");
	ret = devm_add_action_or_reset(dev, bcm43xx_bt_put_uart, bt);
	if (ret)
		return ret;

	bt->tx_ws = wakeup_source_register(dev, "bt_device_wake");
	if (!bt->tx_ws)
		return -ENOMEM;
	ret = devm_add_action_or_reset(dev, bcm43xx_bt_unregister_ws, bt->tx_ws);
	if (ret)
		return ret;
	bt->rx_ws = wakeup_source_register(dev, "bt_host_wake");
	if (!bt->rx_ws)
		return -ENOMEM;
	ret = devm_add_action_or_reset(dev, bcm43xx_bt_unregister_ws, bt->rx_ws);
	if (ret)
		return ret;

	bt->irq = gpiod_to_irq(bt->host_wake);
	if (bt->irq < 0)
		return bt->irq;
	ret = devm_request_irq(dev, bt->irq, bcm43xx_bt_host_wake,
			       IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING | IRQF_NO_AUTOEN,
			       "bt_host_wake", bt);
	if (ret)
		return dev_err_probe(dev, ret, "host wake interrupt\n");

	platform_set_drvdata(pdev, bt);

	ret = s3c24xx_serial_set_tx_hook(bt->uart, bcm43xx_bt_tx, bt);
	if (ret)
		return dev_err_probe(dev, ret, "serial port\n");

	bt->rfkill = rfkill_alloc("bcm43xx Bluetooth", dev, RFKILL_TYPE_BLUETOOTH,
				  &bcm43xx_bt_rfkill_ops, bt);
	if (!bt->rfkill) {
		ret = -ENOMEM;
		goto err_hook;
	}
	rfkill_init_sw_state(bt->rfkill, true);
	ret = rfkill_register(bt->rfkill);
	if (ret)
		goto err_rfkill;

	return 0;

err_rfkill:
	rfkill_destroy(bt->rfkill);
err_hook:
	s3c24xx_serial_set_tx_hook(bt->uart, NULL, NULL);
	return ret;
}

static void bcm43xx_bt_remove(struct platform_device *pdev)
{
	struct bcm43xx_bt *bt = platform_get_drvdata(pdev);

	rfkill_unregister(bt->rfkill);
	rfkill_destroy(bt->rfkill);
	s3c24xx_serial_set_tx_hook(bt->uart, NULL, NULL);
	bcm43xx_bt_set_block(bt, true);
}

static const struct of_device_id bcm43xx_bt_of_match[] = {
	{ .compatible = "samsung,bcm43xx-bt" },
	{ }
};
MODULE_DEVICE_TABLE(of, bcm43xx_bt_of_match);

static struct platform_driver bcm43xx_bt_driver = {
	.probe = bcm43xx_bt_probe,
	.remove = bcm43xx_bt_remove,
	.driver = {
		.name = "bcm43xx-bt",
		.of_match_table = bcm43xx_bt_of_match,
		.pm = pm_sleep_ptr(&bcm43xx_bt_pm_ops),
	},
};
module_platform_driver(bcm43xx_bt_driver);

MODULE_DESCRIPTION("Broadcom BCM43xx Bluetooth power switch and sleep mode");
MODULE_LICENSE("GPL");
