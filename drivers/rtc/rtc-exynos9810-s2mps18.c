// SPDX-License-Identifier: GPL-2.0
/*
 * RTC of the Samsung S2MPS18 PMIC on the Exynos 9810
 *
 * The PMIC is reached through the APM firmware (see exynos9810-acpm.c). The
 * register layout follows the Samsung 4.9 driver (drivers/rtc/rtc-s2mps18.c):
 * binary counters in 24 hour mode, latched for reading and committed after
 * writing through the update register, so single register accesses are enough.
 *
 * Nothing else uses the PMIC's interrupt, so it is handled here for alarm 0
 * with every other source masked.
 */
#include <linux/bitops.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeirq.h>
#include <linux/rtc.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

/* ACPM "pmic" selector (the vendor driver's I2C_ADDR_*) */
#define S2MPS18_TOP			0
#define S2MPS18_PMIC			1
#define S2MPS18_RTC			2

#define S2MPS18_TOP_INTSRC_MASK		0x02
#define S2MPS18_INTSRC_PMIC		BIT(0)

#define S2MPS18_PMIC_INT1		0x00
#define S2MPS18_PMIC_INT1M		0x07
#define S2MPS18_PMIC_STATUS2		0x0f
#define S2MPS18_NUM_INT			7
#define S2MPS18_INT2			1	/* index of the register with the alarm */
#define S2MPS18_INT2_RTCA0		BIT(2)

#define S2MPS18_RTC_CTRL		0x00
#define S2MPS18_RTC_UPDATE		0x02
#define S2MPS18_RTC_CAPSEL		0x03
#define S2MPS18_RTC_SEC			0x05
#define S2MPS18_RTC_A0SEC		0x0c

#define S2MPS18_CTRL_24HOUR		BIT(1)
#define S2MPS18_CAPSEL_ON		0xf0
#define S2MPS18_UPDATE_READ		BIT(0)	/* RUDR */
#define S2MPS18_UPDATE_TIME		BIT(1)	/* WUDR */
#define S2MPS18_UPDATE_FREEZE		BIT(2)
#define S2MPS18_UPDATE_ALARM		BIT(4)	/* AUDR */
#define S2MPS18_HOUR_PM			BIT(6)
#define S2MPS18_ALARM_ENABLE		BIT(7)	/* in every alarm register */

/* counter and alarm registers, in order */
enum {
	RTC_SEC,
	RTC_MIN,
	RTC_HOUR,
	RTC_WEEKDAY,
	RTC_DATE,
	RTC_MONTH,
	RTC_YEAR,
	RTC_NUM_REGS
};

struct s2mps18_rtc {
	struct device *dev;
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	struct rtc_device *rtc;
	struct mutex lock;	/* register sequences */
	u8 update;		/* bits of the update register to keep */
};

static int s2mps18_rtc_read(struct s2mps18_rtc *info, u8 chip, u8 reg, u8 *val)
{
	return exynos9810_acpm_pmic_read(info->acpm, info->channel, chip, reg, val);
}

static int s2mps18_rtc_write(struct s2mps18_rtc *info, u8 chip, u8 reg, u8 val)
{
	return exynos9810_acpm_pmic_write(info->acpm, info->channel, chip, reg, val);
}

/* latch the counters for reading, or commit what was just written */
static int s2mps18_rtc_update(struct s2mps18_rtc *info, u8 op)
{
	int ret;

	ret = s2mps18_rtc_write(info, S2MPS18_RTC, S2MPS18_RTC_UPDATE,
				info->update | op);
	if (!ret)
		usleep_range(1000, 2000);

	return ret;
}

static int s2mps18_rtc_read_regs(struct s2mps18_rtc *info, u8 reg, u8 *data)
{
	int i, ret;

	ret = s2mps18_rtc_update(info, S2MPS18_UPDATE_READ);
	for (i = 0; !ret && i < RTC_NUM_REGS; i++)
		ret = s2mps18_rtc_read(info, S2MPS18_RTC, reg + i, &data[i]);

	return ret;
}

static int s2mps18_rtc_write_regs(struct s2mps18_rtc *info, u8 reg,
				  const u8 *data, u8 op)
{
	int i, ret = 0;

	for (i = 0; !ret && i < RTC_NUM_REGS; i++)
		ret = s2mps18_rtc_write(info, S2MPS18_RTC, reg + i, data[i]);

	return ret ? ret : s2mps18_rtc_update(info, op);
}

static void s2mps18_data_to_tm(const u8 *data, struct rtc_time *tm)
{
	tm->tm_sec = data[RTC_SEC] & 0x7f;
	tm->tm_min = data[RTC_MIN] & 0x7f;
	tm->tm_hour = data[RTC_HOUR] & 0x1f;
	tm->tm_wday = data[RTC_WEEKDAY] & 0x7f ?
		      __fls(data[RTC_WEEKDAY] & 0x7f) : 0;
	tm->tm_mday = data[RTC_DATE] & 0x3f;
	tm->tm_mon = (data[RTC_MONTH] & 0x1f) - 1;
	tm->tm_year = (data[RTC_YEAR] & 0x7f) + 100;
}

static void s2mps18_tm_to_data(const struct rtc_time *tm, u8 *data)
{
	data[RTC_SEC] = tm->tm_sec;
	data[RTC_MIN] = tm->tm_min;
	data[RTC_HOUR] = tm->tm_hour;
	if (tm->tm_hour >= 12)
		data[RTC_HOUR] |= S2MPS18_HOUR_PM;
	data[RTC_WEEKDAY] = BIT(tm->tm_wday);
	data[RTC_DATE] = tm->tm_mday;
	data[RTC_MONTH] = tm->tm_mon + 1;
	data[RTC_YEAR] = tm->tm_year - 100;
}

static int s2mps18_rtc_read_time(struct device *dev, struct rtc_time *tm)
{
	struct s2mps18_rtc *info = dev_get_drvdata(dev);
	u8 data[RTC_NUM_REGS];
	int ret;

	scoped_guard(mutex, &info->lock)
		ret = s2mps18_rtc_read_regs(info, S2MPS18_RTC_SEC, data);
	if (ret)
		return ret;
	s2mps18_data_to_tm(data, tm);

	return 0;
}

static int s2mps18_rtc_set_time(struct device *dev, struct rtc_time *tm)
{
	struct s2mps18_rtc *info = dev_get_drvdata(dev);
	u8 data[RTC_NUM_REGS];

	s2mps18_tm_to_data(tm, data);

	guard(mutex)(&info->lock);
	return s2mps18_rtc_write_regs(info, S2MPS18_RTC_SEC, data,
				      S2MPS18_UPDATE_TIME);
}

static int s2mps18_rtc_read_alarm(struct device *dev, struct rtc_wkalrm *alarm)
{
	struct s2mps18_rtc *info = dev_get_drvdata(dev);
	u8 data[RTC_NUM_REGS];
	u8 status;
	int i, ret;

	guard(mutex)(&info->lock);
	ret = s2mps18_rtc_read_regs(info, S2MPS18_RTC_A0SEC, data);
	if (ret)
		return ret;
	ret = s2mps18_rtc_read(info, S2MPS18_PMIC, S2MPS18_PMIC_STATUS2, &status);
	if (ret)
		return ret;

	alarm->enabled = !!(data[RTC_SEC] & S2MPS18_ALARM_ENABLE);
	alarm->pending = !!(status & S2MPS18_INT2_RTCA0);
	for (i = 0; i < RTC_NUM_REGS; i++)
		data[i] &= ~S2MPS18_ALARM_ENABLE;
	s2mps18_data_to_tm(data, &alarm->time);

	return 0;
}

/* The match is switched per register; called with the lock held */
static int s2mps18_rtc_arm(struct s2mps18_rtc *info, u8 *data, bool enable)
{
	int i;

	for (i = 0; i < RTC_NUM_REGS; i++) {
		if (enable)
			data[i] |= S2MPS18_ALARM_ENABLE;
		else
			data[i] &= ~S2MPS18_ALARM_ENABLE;
	}

	return s2mps18_rtc_write_regs(info, S2MPS18_RTC_A0SEC, data,
				      S2MPS18_UPDATE_ALARM);
}

static int s2mps18_rtc_set_alarm(struct device *dev, struct rtc_wkalrm *alarm)
{
	struct s2mps18_rtc *info = dev_get_drvdata(dev);
	u8 data[RTC_NUM_REGS];

	s2mps18_tm_to_data(&alarm->time, data);

	guard(mutex)(&info->lock);
	return s2mps18_rtc_arm(info, data, alarm->enabled);
}

static int s2mps18_rtc_alarm_irq_enable(struct device *dev, unsigned int enabled)
{
	struct s2mps18_rtc *info = dev_get_drvdata(dev);
	u8 data[RTC_NUM_REGS];
	int ret;

	guard(mutex)(&info->lock);
	ret = s2mps18_rtc_read_regs(info, S2MPS18_RTC_A0SEC, data);
	if (ret)
		return ret;

	return s2mps18_rtc_arm(info, data, enabled);
}

static const struct rtc_class_ops s2mps18_rtc_ops = {
	.read_time	  = s2mps18_rtc_read_time,
	.set_time	  = s2mps18_rtc_set_time,
	.read_alarm	  = s2mps18_rtc_read_alarm,
	.set_alarm	  = s2mps18_rtc_set_alarm,
	.alarm_irq_enable = s2mps18_rtc_alarm_irq_enable,
};

/* reading the interrupt registers clears them */
static int s2mps18_rtc_ack(struct s2mps18_rtc *info, u8 *pending)
{
	int i, ret = 0;

	for (i = 0; !ret && i < S2MPS18_NUM_INT; i++)
		ret = s2mps18_rtc_read(info, S2MPS18_PMIC,
				       S2MPS18_PMIC_INT1 + i, &pending[i]);

	return ret;
}

static irqreturn_t s2mps18_rtc_irq(int irq, void *data)
{
	struct s2mps18_rtc *info = data;
	u8 pending[S2MPS18_NUM_INT];

	if (s2mps18_rtc_ack(info, pending))
		return IRQ_NONE;
	if (!(pending[S2MPS18_INT2] & S2MPS18_INT2_RTCA0))
		return IRQ_NONE;

	rtc_update_irq(info->rtc, 1, RTC_IRQF | RTC_AF);

	return IRQ_HANDLED;
}

static int s2mps18_rtc_init_irq(struct s2mps18_rtc *info)
{
	u8 pending[S2MPS18_NUM_INT];
	int i, ret;

	for (i = 0; i < S2MPS18_NUM_INT; i++) {
		u8 mask = i == S2MPS18_INT2 ? (u8)~S2MPS18_INT2_RTCA0 : 0xff;

		ret = s2mps18_rtc_write(info, S2MPS18_PMIC,
					S2MPS18_PMIC_INT1M + i, mask);
		if (ret)
			return ret;
	}
	ret = s2mps18_rtc_write(info, S2MPS18_TOP, S2MPS18_TOP_INTSRC_MASK,
				(u8)~S2MPS18_INTSRC_PMIC);
	if (ret)
		return ret;

	return s2mps18_rtc_ack(info, pending);
}

static int s2mps18_rtc_init_regs(struct s2mps18_rtc *info)
{
	u8 ctrl, capsel, update;
	int ret;

	ret = s2mps18_rtc_read(info, S2MPS18_RTC, S2MPS18_RTC_UPDATE, &update);
	if (ret)
		return ret;
	info->update = update & ~(S2MPS18_UPDATE_READ | S2MPS18_UPDATE_TIME |
				  S2MPS18_UPDATE_FREEZE | S2MPS18_UPDATE_ALARM);
	ret = s2mps18_rtc_write(info, S2MPS18_RTC, S2MPS18_RTC_UPDATE,
				info->update);
	if (ret)
		return ret;

	ret = s2mps18_rtc_read(info, S2MPS18_RTC, S2MPS18_RTC_CTRL, &ctrl);
	if (ret)
		return ret;
	ret = s2mps18_rtc_read(info, S2MPS18_RTC, S2MPS18_RTC_CAPSEL, &capsel);
	if (ret)
		return ret;
	if ((ctrl & S2MPS18_CTRL_24HOUR) &&
	    (capsel & S2MPS18_CAPSEL_ON) == S2MPS18_CAPSEL_ON)
		return 0;

	/* the registers have lost power: binary, 24 hour mode */
	dev_info(info->dev, "initialising the RTC\n");
	ret = s2mps18_rtc_write(info, S2MPS18_RTC, S2MPS18_RTC_CTRL,
				S2MPS18_CTRL_24HOUR);
	if (ret)
		return ret;
	ret = s2mps18_rtc_update(info, S2MPS18_UPDATE_ALARM);
	if (ret)
		return ret;

	return s2mps18_rtc_write(info, S2MPS18_RTC, S2MPS18_RTC_CAPSEL,
				 capsel | S2MPS18_CAPSEL_ON);
}

static int s2mps18_rtc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct s2mps18_rtc *info;
	int irq, ret;

	info = devm_kzalloc(dev, sizeof(*info), GFP_KERNEL);
	if (!info)
		return -ENOMEM;
	info->dev = dev;
	info->acpm = exynos9810_acpm_get(dev->of_node, &info->channel);
	if (IS_ERR(info->acpm))
		return dev_err_probe(dev, PTR_ERR(info->acpm), "ACPM\n");
	ret = devm_mutex_init(dev, &info->lock);
	if (ret)
		return ret;
	platform_set_drvdata(pdev, info);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	ret = s2mps18_rtc_init_regs(info);
	if (!ret)
		ret = s2mps18_rtc_init_irq(info);
	if (ret)
		return dev_err_probe(dev, ret, "cannot set up the PMIC\n");

	info->rtc = devm_rtc_allocate_device(dev);
	if (IS_ERR(info->rtc))
		return PTR_ERR(info->rtc);
	info->rtc->ops = &s2mps18_rtc_ops;
	info->rtc->range_min = RTC_TIMESTAMP_BEGIN_2000;
	info->rtc->range_max = RTC_TIMESTAMP_END_2099;

	ret = devm_request_threaded_irq(dev, irq, NULL, s2mps18_rtc_irq,
					IRQF_ONESHOT, "s2mps18-rtc", info);
	if (ret)
		return ret;
	ret = devm_device_init_wakeup(dev);
	if (ret)
		return ret;
	ret = devm_pm_set_wake_irq(dev, irq);
	if (ret)
		return ret;

	return devm_rtc_register_device(info->rtc);
}

static const struct of_device_id s2mps18_rtc_of_match[] = {
	{ .compatible = "samsung,exynos9810-s2mps18-rtc" },
	{ }
};
MODULE_DEVICE_TABLE(of, s2mps18_rtc_of_match);

static struct platform_driver s2mps18_rtc_driver = {
	.driver = {
		.name = "exynos9810-s2mps18-rtc",
		.of_match_table = s2mps18_rtc_of_match,
	},
	.probe = s2mps18_rtc_probe,
};
module_platform_driver(s2mps18_rtc_driver);

MODULE_DESCRIPTION("Samsung S2MPS18 RTC on the Exynos 9810");
MODULE_LICENSE("GPL");
