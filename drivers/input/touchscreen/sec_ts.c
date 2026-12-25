// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung Electronics "sec_ts" (Y761 / STM FingerTip class) I2C touchscreen controller
 *
 * Ported from the Samsung 4.9 vendor driver (drivers/input/touchscreen/sec_ts/): the
 * wire protocol, the event decoding and the (re)initialisation sequence are the vendor's,
 * the plumbing (input core, regulators, pinctrl, PM) is rewritten for current kernels.
 * The factory/self-test command interface (/sys/class/sec/tsp/cmd) and the firmware flasher
 * of the vendor driver are separate pieces and not part of this file.
 *
 * On panels with a pressure sensor under the display, the controller's gesture
 * firmware ("sponge") detects a hard press on the home button area. It is
 * reported as KEY_HOMEPAGE. As a wakeup source the controller stays in its low
 * power mode across system suspend and only watches for that press.
 *
 * Event stream: command 0x60 reads one 8 byte event, 0x61 the remaining ones (the count is
 * in the last byte of the first event).
 */
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/input.h>
#include <linux/input/mt.h>
#include <linux/interrupt.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>
#include <drm/drm_panel.h>

#define SEC_TS_CMD_SENSE_ON		0x10
#define SEC_TS_CMD_SENSE_OFF		0x11
#define SEC_TS_CMD_SW_RESET		0x12
#define SEC_TS_READ_FIRMWARE_INTEGRITY	0x21
#define SEC_TS_READ_DEVICE_ID		0x22
#define SEC_TS_READ_PANEL_INFO		0x23
#define SEC_TS_CMD_SET_TOUCHFUNCTION	0x30
#define SEC_TS_READ_ID			0x52
#define SEC_TS_READ_BOOT_STATUS		0x55
#define SEC_TS_CMD_WAKEUP_GESTURE_MODE	0x39
#define SEC_TS_READ_ONE_EVENT		0x60
#define SEC_TS_READ_ALL_EVENT		0x61
#define SEC_TS_CMD_CLEAR_EVENT_STACK	0x62
#define SEC_TS_READ_FW_VERSION		0xa3
#define SEC_TS_CMD_SPONGE_WRITE_PARAM	0x91
#define SEC_TS_CMD_SPONGE_READ_PARAM	0x92
#define SEC_TS_CMD_SPONGE_NOTIFY	0x93
#define SEC_TS_READ_TS_STATUS		0xaf
#define SEC_TS_CMD_SET_POWER_MODE	0xe4

#define SEC_TS_SPONGE_MODE_DOUBLE_TAP	BIT(2)
#define SEC_TS_SPONGE_MODE_FORCE_KEY	BIT(6)
/* the area in which a double tap counts: width, height, x, y */
#define SEC_TS_SPONGE_TAP_AREA		0x02
/* offsets of the gesture firmware's parameters */
#define SEC_TS_SPONGE_PRESSURE_LEVEL	0x5e
#define SEC_TS_SPONGE_PRESSURE_THD_HIGH	0x84
#define SEC_TS_SPONGE_PRESSURE_THD_LOW	0x86

#define SEC_TS_PRESSURE_LEVELS		5

#define SEC_TS_POWER_TOUCH		0
#define SEC_TS_POWER_LOW		1

#define SEC_TS_STATUS_BOOT_MODE		0x10
#define SEC_TS_STATUS_APP_MODE		0x20

#define SEC_TS_COORDINATE_EVENT		0
#define SEC_TS_STATUS_EVENT		1
#define SEC_TS_GESTURE_EVENT		2

#define SEC_TS_GESTURE_CODE_DOUBLE_TAP	1
#define SEC_TS_GESTURE_CODE_FORCE	2
#define SEC_TS_GESTURE_FORCE_RELEASED	1

#define TYPE_STATUS_EVENT_ERR		1
#define TYPE_STATUS_EVENT_INFO		2
#define TYPE_STATUS_EVENT_VENDOR_INFO	7

#define SEC_TS_ACK_BOOT_COMPLETE	0x00
#define SEC_TS_ERR_EVENT_QUEUE_FULL	0x03
#define SEC_TS_ERR_EVENT_ESD		0x01

#define SEC_TS_ACTION_PRESS		1
#define SEC_TS_ACTION_MOVE		2
#define SEC_TS_ACTION_RELEASE		3

#define SEC_TS_TOUCHTYPE_NORMAL		0
#define SEC_TS_TOUCHTYPE_GLOVE		3
#define SEC_TS_TOUCHTYPE_PALM		5
#define SEC_TS_TOUCHTYPE_WET		6

#define SEC_TS_BIT_SETFUNC_TOUCH	BIT(0)
#define SEC_TS_BIT_SETFUNC_GLOVE	BIT(3)
#define SEC_TS_BIT_SETFUNC_PALM		BIT(5)
#define SEC_TS_BIT_SETFUNC_WET		BIT(6)
#define SEC_TS_DEFAULT_FUNCTIONS \
	(SEC_TS_BIT_SETFUNC_TOUCH | SEC_TS_BIT_SETFUNC_PALM | SEC_TS_BIT_SETFUNC_WET)

#define SEC_TS_EVENT_SIZE		8
#define SEC_TS_MAX_EVENTS		32
#define SEC_TS_MAX_TOUCHES		10
/* in low power mode the controller does not answer until it has woken up */
#define SEC_TS_I2C_RETRIES		10
#define SEC_TS_I2C_RETRY_MS		20
#define SEC_TS_READY_RETRIES		100
/* the event is already queued if the bootloader has just powered the controller */
#define SEC_TS_PROBE_READY_RETRIES	10
#define SEC_TS_RESET_MS			100

struct sec_ts_event_status {
	u8 eid:2;
	u8 stype:4;
	u8 sf:2;
	u8 status_id;
	u8 status_data_1;
	u8 status_data_2;
	u8 status_data_3;
	u8 status_data_4;
	u8 status_data_5;
	u8 left_event_5_0:6;
	u8 reserved_2:2;
} __packed;

struct sec_ts_event_gesture {
	u8 eid:2;
	u8 stype:4;
	u8 sf:2;
	u8 gesture_id;
	u8 gesture_data_1;
	u8 gesture_data_2;
	u8 gesture_data_3;
	u8 gesture_data_4;
	u8 reserved_1;
	u8 left_event_5_0:6;
	u8 reserved_2:2;
} __packed;

struct sec_ts_event_coordinate {
	u8 eid:2;
	u8 tid:4;
	u8 tchsta:2;
	u8 x_11_4;
	u8 y_11_4;
	u8 y_3_0:4;
	u8 x_3_0:4;
	u8 major;
	u8 minor;
	u8 z:6;
	u8 ttype_3_2:2;
	u8 left_event:6;
	u8 ttype_1_0:2;
} __packed;

struct sec_ts {
	struct i2c_client *client;
	struct input_dev *input;
	struct regulator_bulk_data supplies[2];
	struct mutex lock;		/* serialises bus access and state changes */

	u16 max_x, max_y;
	u16 touch_functions;
	unsigned long active;		/* bitmap of touches that are down */
	bool home_key;			/* pressure sensing home button */
	bool low_power;			/* only watching for the wake gestures */
	bool suspended;
	bool sense_off;			/* suspended without a way to wake */
	bool screen_off;
	bool double_tap;		/* wake on a double tap */
	struct drm_panel_follower follower;
	u8 pressure_level;		/* 1..5, 0 leaves the firmware's own */
};

/* Register read: command byte, repeated start, data */
static int sec_ts_read(struct sec_ts *ts, u8 reg, void *data, int len)
{
	struct i2c_msg msg[2] = {
		{ .addr = ts->client->addr, .len = 1, .buf = &reg },
		{ .addr = ts->client->addr, .flags = I2C_M_RD, .len = len, .buf = data },
	};
	int ret = -EIO, i;

	for (i = 0; i < SEC_TS_I2C_RETRIES; i++) {
		ret = i2c_transfer(ts->client->adapter, msg, 2);
		if (ret == 2)
			return 0;
		msleep(SEC_TS_I2C_RETRY_MS);
	}
	return ret < 0 ? ret : -EIO;
}

static int sec_ts_write(struct sec_ts *ts, u8 reg, const void *data, int len)
{
	u8 buf[16];
	struct i2c_msg msg = { .addr = ts->client->addr, .len = len + 1, .buf = buf };
	int ret = -EIO, i;

	if (len >= sizeof(buf))
		return -EINVAL;
	buf[0] = reg;
	if (len)
		memcpy(buf + 1, data, len);

	for (i = 0; i < SEC_TS_I2C_RETRIES; i++) {
		ret = i2c_transfer(ts->client->adapter, &msg, 1);
		if (ret == 1)
			return 0;
		msleep(SEC_TS_I2C_RETRY_MS);
	}
	return ret < 0 ? ret : -EIO;
}

static void sec_ts_release_all(struct sec_ts *ts)
{
	int i;

	for_each_set_bit(i, &ts->active, SEC_TS_MAX_TOUCHES) {
		input_mt_slot(ts->input, i);
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, false);
	}
	ts->active = 0;
	if (ts->home_key)
		input_report_key(ts->input, KEY_HOMEPAGE, 0);
	input_report_key(ts->input, BTN_TOUCH, 0);
	input_report_key(ts->input, BTN_TOOL_FINGER, 0);
	input_sync(ts->input);
}

/* Wait for the controller to report that it finished booting (status event 0x00) */
static int sec_ts_wait_for_ready(struct sec_ts *ts, int retries)
{
	u8 ev[SEC_TS_EVENT_SIZE];
	int i;

	for (i = 0; i < retries; i++) {
		if (!sec_ts_read(ts, SEC_TS_READ_ONE_EVENT, ev, sizeof(ev))) {
			u8 stype = (ev[0] >> 2) & 0xf;

			if ((stype == TYPE_STATUS_EVENT_INFO ||
			     stype == TYPE_STATUS_EVENT_VENDOR_INFO) &&
			    ev[1] == SEC_TS_ACK_BOOT_COMPLETE)
				return 0;
		}
		msleep(20);
	}
	return -ETIMEDOUT;
}

/* Restart the controller's firmware, sensing is off afterwards */
static int sec_ts_sw_reset(struct sec_ts *ts)
{
	int ret;

	ret = sec_ts_write(ts, SEC_TS_CMD_SW_RESET, NULL, 0);
	if (ret)
		return ret;
	msleep(SEC_TS_RESET_MS);
	return sec_ts_wait_for_ready(ts, SEC_TS_READY_RETRIES);
}

static u8 sec_ts_gestures(struct sec_ts *ts)
{
	return (ts->home_key ? SEC_TS_SPONGE_MODE_FORCE_KEY : 0) |
	       (ts->double_tap ? SEC_TS_SPONGE_MODE_DOUBLE_TAP : 0);
}

/* Tell the gesture firmware what to watch for */
static int sec_ts_set_gestures(struct sec_ts *ts)
{
	/* 16 bit parameter offset, then the value */
	const u8 mode[] = { 0x00, 0x00, sec_ts_gestures(ts) };
	int ret;

	ret = sec_ts_write(ts, SEC_TS_CMD_SPONGE_WRITE_PARAM, mode, sizeof(mode));
	if (ret)
		return ret;
	if (ts->double_tap) {
		/* anywhere on the screen */
		const u16 w = ts->max_x + 1, h = ts->max_y + 1;
		const u8 area[] = { SEC_TS_SPONGE_TAP_AREA, 0x00, w & 0xff, w >> 8,
				    h & 0xff, h >> 8, 0, 0, 0, 0 };

		ret = sec_ts_write(ts, SEC_TS_CMD_SPONGE_WRITE_PARAM, area,
				   sizeof(area));
		if (ret)
			return ret;
	}
	return sec_ts_write(ts, SEC_TS_CMD_SPONGE_NOTIFY, NULL, 0);
}

static int sec_ts_set_power_mode(struct sec_ts *ts, u8 mode)
{
	u8 current_mode;
	int ret;

	ret = sec_ts_write(ts, SEC_TS_CMD_SET_POWER_MODE, &mode, 1);
	if (ret)
		return ret;
	msleep(50);
	ret = sec_ts_read(ts, SEC_TS_CMD_SET_POWER_MODE, &current_mode, 1);
	if (ret)
		return ret;
	return current_mode == mode ? 0 : -EIO;
}

/* Only watch for the wake gestures */
static int sec_ts_enter_low_power(struct sec_ts *ts)
{
	/* this register takes the sponge mode bits shifted down */
	const u8 gesture = sec_ts_gestures(ts) >> 1;
	int ret;

	ret = sec_ts_set_gestures(ts);
	if (ret)
		return ret;
	ret = sec_ts_write(ts, SEC_TS_CMD_WAKEUP_GESTURE_MODE, &gesture, 1);
	if (ret)
		return ret;
	ret = sec_ts_set_power_mode(ts, SEC_TS_POWER_LOW);
	if (ret)
		return ret;
	return sec_ts_write(ts, SEC_TS_CMD_CLEAR_EVENT_STACK, NULL, 0);
}

static int sec_ts_set_pressure_level(struct sec_ts *ts, u8 level)
{
	const u8 param[] = { SEC_TS_SPONGE_PRESSURE_LEVEL, 0x00, level };
	int ret;

	ret = sec_ts_write(ts, SEC_TS_CMD_SPONGE_WRITE_PARAM, param, sizeof(param));
	if (ret)
		return ret;
	return sec_ts_write(ts, SEC_TS_CMD_SPONGE_NOTIFY, NULL, 0);
}

/* Everything the controller forgets on a reset */
static int sec_ts_configure(struct sec_ts *ts)
{
	int ret;

	ret = sec_ts_write(ts, SEC_TS_CMD_SET_TOUCHFUNCTION, &ts->touch_functions, 2);
	if (ret)
		return ret;
	if (ts->home_key) {
		ret = sec_ts_set_gestures(ts);
		if (ret)
			dev_warn(&ts->client->dev,
				 "cannot enable the home button (%d)\n", ret);
		if (ts->pressure_level &&
		    sec_ts_set_pressure_level(ts, ts->pressure_level))
			dev_warn(&ts->client->dev,
				 "cannot set the home button pressure\n");
	}
	return sec_ts_write(ts, SEC_TS_CMD_SENSE_ON, NULL, 0);
}

static void sec_ts_handle_coordinate(struct sec_ts *ts, const u8 *buf)
{
	const struct sec_ts_event_coordinate *c = (const void *)buf;
	int slot = c->tid - 1;
	int x, y, z, ttype;

	if (slot < 0 || slot >= SEC_TS_MAX_TOUCHES)
		return;

	x = (c->x_11_4 << 4) | c->x_3_0;
	y = (c->y_11_4 << 4) | c->y_3_0;
	z = c->z ? c->z : 1;
	ttype = (c->ttype_3_2 << 2) | c->ttype_1_0;

	if (ttype != SEC_TS_TOUCHTYPE_NORMAL && ttype != SEC_TS_TOUCHTYPE_GLOVE &&
	    ttype != SEC_TS_TOUCHTYPE_PALM && ttype != SEC_TS_TOUCHTYPE_WET)
		return;

	input_mt_slot(ts->input, slot);
	if (c->tchsta == SEC_TS_ACTION_RELEASE) {
		input_mt_report_slot_state(ts->input, MT_TOOL_FINGER, false);
		__clear_bit(slot, &ts->active);
	} else if (c->tchsta == SEC_TS_ACTION_PRESS || c->tchsta == SEC_TS_ACTION_MOVE) {
		input_mt_report_slot_state(ts->input,
					   ttype == SEC_TS_TOUCHTYPE_PALM ? MT_TOOL_PALM :
									    MT_TOOL_FINGER, true);
		__set_bit(slot, &ts->active);
		input_report_abs(ts->input, ABS_MT_POSITION_X, x);
		input_report_abs(ts->input, ABS_MT_POSITION_Y, y);
		input_report_abs(ts->input, ABS_MT_TOUCH_MAJOR, c->major);
		input_report_abs(ts->input, ABS_MT_TOUCH_MINOR, c->minor);
		input_report_abs(ts->input, ABS_MT_PRESSURE, z);
	} else {
		return;
	}

	input_report_key(ts->input, BTN_TOUCH, ts->active != 0);
	input_report_key(ts->input, BTN_TOOL_FINGER, ts->active != 0);
}

static void sec_ts_handle_gesture(struct sec_ts *ts, const u8 *buf)
{
	const struct sec_ts_event_gesture *g = (const void *)buf;

	dev_dbg(&ts->client->dev, "gesture %8ph\n", buf);

	if (ts->home_key && g->stype == SEC_TS_GESTURE_CODE_FORCE)
		input_report_key(ts->input, KEY_HOMEPAGE,
				 g->gesture_id != SEC_TS_GESTURE_FORCE_RELEASED);
	else if (ts->double_tap && g->stype == SEC_TS_GESTURE_CODE_DOUBLE_TAP) {
		input_report_key(ts->input, KEY_WAKEUP, 1);
		input_sync(ts->input);
		input_report_key(ts->input, KEY_WAKEUP, 0);
	}
}

static void sec_ts_handle_status(struct sec_ts *ts, const u8 *buf)
{
	const struct sec_ts_event_status *s = (const void *)buf;
	struct device *dev = &ts->client->dev;

	/* The controller's watchdog fired and it restarted: it needs configuring again */
	if (s->stype == TYPE_STATUS_EVENT_INFO && s->status_id == SEC_TS_ACK_BOOT_COMPLETE &&
	    s->status_data_1 == 0x20) {
		dev_warn(dev, "controller reset, reconfiguring\n");
		sec_ts_release_all(ts);
		sec_ts_configure(ts);
	} else if (s->stype == TYPE_STATUS_EVENT_ERR &&
		   (s->status_id == SEC_TS_ERR_EVENT_QUEUE_FULL ||
		    s->status_id == SEC_TS_ERR_EVENT_ESD)) {
		dev_warn(dev, "controller error %#x\n", s->status_id);
		sec_ts_release_all(ts);
	}
}

static irqreturn_t sec_ts_irq(int irq, void *data)
{
	struct sec_ts *ts = data;
	u8 events[SEC_TS_MAX_EVENTS][SEC_TS_EVENT_SIZE];
	int left, i;

	mutex_lock(&ts->lock);

	if (sec_ts_read(ts, SEC_TS_READ_ONE_EVENT, events[0], SEC_TS_EVENT_SIZE))
		goto out;
	if (!events[0][0])
		goto out;		/* empty */

	left = events[0][7] & 0x3f;
	if (left > SEC_TS_MAX_EVENTS - 1) {
		dev_warn(&ts->client->dev, "event buffer overflow\n");
		sec_ts_write(ts, SEC_TS_CMD_CLEAR_EVENT_STACK, NULL, 0);
		sec_ts_release_all(ts);
		goto out;
	}
	if (left && sec_ts_read(ts, SEC_TS_READ_ALL_EVENT, events[1], left * SEC_TS_EVENT_SIZE))
		goto out;

	for (i = 0; i <= left; i++) {
		switch (events[i][0] & 3) {
		case SEC_TS_COORDINATE_EVENT:
			sec_ts_handle_coordinate(ts, events[i]);
			break;
		case SEC_TS_STATUS_EVENT:
			sec_ts_handle_status(ts, events[i]);
			break;
		case SEC_TS_GESTURE_EVENT:
			sec_ts_handle_gesture(ts, events[i]);
			break;
		}
	}
	input_sync(ts->input);
out:
	mutex_unlock(&ts->lock);
	return IRQ_HANDLED;
}

static int sec_ts_read_information(struct sec_ts *ts)
{
	struct device *dev = &ts->client->dev;
	u8 id[5], info[11], fw[4], status[4], boot, integrity;
	int ret;

	ret = sec_ts_read(ts, SEC_TS_READ_DEVICE_ID, id, sizeof(id));
	if (ret)
		return ret;
	ret = sec_ts_read(ts, SEC_TS_READ_PANEL_INFO, info, sizeof(info));
	if (ret)
		return ret;
	ret = sec_ts_read(ts, SEC_TS_READ_BOOT_STATUS, &boot, 1);
	if (ret)
		return ret;
	ret = sec_ts_read(ts, SEC_TS_READ_TS_STATUS, status, sizeof(status));
	if (ret)
		return ret;
	ret = sec_ts_read(ts, SEC_TS_READ_FIRMWARE_INTEGRITY, &integrity, 1);
	if (ret)
		return ret;
	if (sec_ts_read(ts, SEC_TS_READ_FW_VERSION, fw, sizeof(fw)))
		memset(fw, 0, sizeof(fw));

	dev_info(dev, "device id %5ph, panel %ux%u (tx %u rx %u), firmware %4ph\n", id,
		 (info[0] << 8) | info[1], (info[2] << 8) | info[3], info[8], info[9], fw);
	dev_info(dev, "boot status %#x, touch status %4ph, integrity %#x\n", boot, status,
		 integrity);

	if (boot != SEC_TS_STATUS_APP_MODE)
		dev_warn(dev, "controller is not in application mode (needs firmware flashing)\n");
	if (!(integrity & 0x80))
		dev_warn(dev, "firmware integrity check failed\n");

	/* The controller reports the real panel resolution */
	if ((info[0] << 8 | info[1]) > 0)
		ts->max_x = ((info[0] << 8) | info[1]) - 1;
	if ((info[2] << 8 | info[3]) > 0)
		ts->max_y = ((info[2] << 8) | info[3]) - 1;
	return 0;
}

static int sec_ts_power_on(struct sec_ts *ts)
{
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(ts->supplies), ts->supplies);
	if (ret)
		return ret;
	msleep(70);
	return 0;
}

static ssize_t home_button_pressure_show(struct device *dev,
					 struct device_attribute *attr, char *buf)
{
	static const u8 param[] = { SEC_TS_SPONGE_PRESSURE_LEVEL, 0x00 };
	struct sec_ts *ts = dev_get_drvdata(dev);
	u8 level;
	int ret;

	/* ask the controller, it has a level of its own until one is written */
	mutex_lock(&ts->lock);
	ret = sec_ts_write(ts, SEC_TS_CMD_SPONGE_READ_PARAM, param, sizeof(param));
	if (!ret) {
		msleep(20);
		ret = sec_ts_read(ts, SEC_TS_CMD_SPONGE_READ_PARAM, &level, 1);
	}
	mutex_unlock(&ts->lock);
	if (ret)
		return ret;

	return sysfs_emit(buf, "%u\n", level);
}

static ssize_t home_button_pressure_store(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	struct sec_ts *ts = dev_get_drvdata(dev);
	u8 level;
	int ret;

	ret = kstrtou8(buf, 10, &level);
	if (ret)
		return ret;
	if (level < 1 || level > SEC_TS_PRESSURE_LEVELS)
		return -EINVAL;

	mutex_lock(&ts->lock);
	ret = sec_ts_set_pressure_level(ts, level);
	if (!ret)
		ts->pressure_level = level;
	mutex_unlock(&ts->lock);
	return ret ? ret : count;
}
static DEVICE_ATTR_RW(home_button_pressure);

static ssize_t double_tap_to_wake_show(struct device *dev,
				       struct device_attribute *attr, char *buf)
{
	struct sec_ts *ts = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n", ts->double_tap);
}

/* takes effect the next time the screen goes off */
static ssize_t double_tap_to_wake_store(struct device *dev,
					struct device_attribute *attr,
					const char *buf, size_t count)
{
	struct sec_ts *ts = dev_get_drvdata(dev);
	bool enable;
	int ret;

	ret = kstrtobool(buf, &enable);
	if (ret)
		return ret;

	mutex_lock(&ts->lock);
	ts->double_tap = enable;
	mutex_unlock(&ts->lock);
	return count;
}
static DEVICE_ATTR_RW(double_tap_to_wake);

static ssize_t glove_mode_show(struct device *dev,
			       struct device_attribute *attr, char *buf)
{
	struct sec_ts *ts = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%d\n",
			  !!(ts->touch_functions & SEC_TS_BIT_SETFUNC_GLOVE));
}

static ssize_t glove_mode_store(struct device *dev,
				struct device_attribute *attr,
				const char *buf, size_t count)
{
	struct sec_ts *ts = dev_get_drvdata(dev);
	bool enable;
	int ret;

	ret = kstrtobool(buf, &enable);
	if (ret)
		return ret;

	mutex_lock(&ts->lock);
	if (enable)
		ts->touch_functions |= SEC_TS_BIT_SETFUNC_GLOVE;
	else
		ts->touch_functions &= ~SEC_TS_BIT_SETFUNC_GLOVE;
	/* a sleeping controller gets it when it is configured again */
	if (!ts->low_power && !ts->suspended)
		ret = sec_ts_write(ts, SEC_TS_CMD_SET_TOUCHFUNCTION,
				   &ts->touch_functions, 2);
	mutex_unlock(&ts->lock);
	return ret ? ret : count;
}
static DEVICE_ATTR_RW(glove_mode);

static struct attribute *sec_ts_attrs[] = {
	&dev_attr_home_button_pressure.attr,
	&dev_attr_double_tap_to_wake.attr,
	&dev_attr_glove_mode.attr,
	NULL
};

static umode_t sec_ts_attr_is_visible(struct kobject *kobj, struct attribute *attr,
				      int n)
{
	struct sec_ts *ts = dev_get_drvdata(kobj_to_dev(kobj));

	if (!ts)
		return 0;
	/* the other two belong to the pressure sensitive home button */
	return ts->home_key || attr == &dev_attr_glove_mode.attr ?
	       attr->mode : 0;
}

static const struct attribute_group sec_ts_group = {
	.attrs = sec_ts_attrs,
	.is_visible = sec_ts_attr_is_visible,
};
__ATTRIBUTE_GROUPS(sec_ts);

/* With ts->lock held */
static void sec_ts_low_power_on(struct sec_ts *ts)
{
	int ret;

	sec_ts_release_all(ts);
	ret = sec_ts_enter_low_power(ts);
	ts->low_power = !ret;
	if (ret)
		dev_warn(&ts->client->dev, "cannot enter low power mode (%d)\n", ret);
}

/* With ts->lock held */
static void sec_ts_low_power_off(struct sec_ts *ts)
{
	int ret;

	ts->low_power = false;
	ret = sec_ts_set_power_mode(ts, SEC_TS_POWER_TOUCH);
	if (ret)
		dev_err(&ts->client->dev, "cannot leave low power mode (%d)\n", ret);
}

static int sec_ts_panel_prepared(struct drm_panel_follower *follower)
{
	struct sec_ts *ts = container_of(follower, struct sec_ts, follower);

	mutex_lock(&ts->lock);
	ts->screen_off = false;
	if (!ts->suspended && ts->low_power) {
		sec_ts_low_power_off(ts);
		sec_ts_configure(ts);
	}
	mutex_unlock(&ts->lock);
	return 0;
}

static int sec_ts_panel_unpreparing(struct drm_panel_follower *follower)
{
	struct sec_ts *ts = container_of(follower, struct sec_ts, follower);

	mutex_lock(&ts->lock);
	ts->screen_off = true;
	if (ts->double_tap && !ts->suspended && !ts->low_power)
		sec_ts_low_power_on(ts);
	mutex_unlock(&ts->lock);
	return 0;
}

static const struct drm_panel_follower_funcs sec_ts_follower_funcs = {
	.panel_prepared = sec_ts_panel_prepared,
	.panel_unpreparing = sec_ts_panel_unpreparing,
};

static int sec_ts_probe(struct i2c_client *client)
{
	struct device *dev = &client->dev;
	struct sec_ts *ts;
	u32 size[2];
	int ret;

	if (!client->irq)
		return dev_err_probe(dev, -EINVAL, "no interrupt\n");

	ts = devm_kzalloc(dev, sizeof(*ts), GFP_KERNEL);
	if (!ts)
		return -ENOMEM;
	ts->client = client;
	mutex_init(&ts->lock);
	i2c_set_clientdata(client, ts);

	ts->max_x = ts->max_y = 4095;
	if (!of_property_read_u32_array(dev->of_node, "sec,max_coords", size, 2)) {
		ts->max_x = size[0] - 1;
		ts->max_y = size[1] - 1;
	}
	ts->touch_functions = SEC_TS_DEFAULT_FUNCTIONS;
	ts->home_key = of_property_read_bool(dev->of_node, "sec,pressure-home-key");

	/* The supplies are optional until the PMIC (S2MPS18) is ported: S-Boot leaves them on */
	ts->supplies[0].supply = "vdd";
	ts->supplies[1].supply = "avdd";
	ret = devm_regulator_bulk_get(dev, ARRAY_SIZE(ts->supplies), ts->supplies);
	if (ret)
		return dev_err_probe(dev, ret, "supplies\n");
	ret = sec_ts_power_on(ts);
	if (ret)
		return dev_err_probe(dev, ret, "power on\n");

	/*
	 * A controller that kept its power over a reboot is still in whatever
	 * state the previous kernel left it in, and has no event to report.
	 */
	if (sec_ts_wait_for_ready(ts, SEC_TS_PROBE_READY_RETRIES)) {
		ret = sec_ts_sw_reset(ts);
		if (ret)
			dev_warn(dev, "cannot restart the controller (%d), continuing\n", ret);
		else
			dev_info(dev, "controller was already running, restarted it\n");
	}

	ret = sec_ts_read_information(ts);
	if (ret) {
		dev_err(dev, "controller does not answer (%d)\n", ret);
		goto err_power;
	}

	ret = sec_ts_configure(ts);
	if (ret) {
		dev_err(dev, "cannot start sensing (%d)\n", ret);
		goto err_power;
	}

	ts->input = devm_input_allocate_device(dev);
	if (!ts->input) {
		ret = -ENOMEM;
		goto err_power;
	}
	ts->input->name = "sec_touchscreen";
	ts->input->phys = "sec_touchscreen/input1";
	ts->input->id.bustype = BUS_I2C;
	input_set_drvdata(ts->input, ts);

	__set_bit(INPUT_PROP_DIRECT, ts->input->propbit);
	input_set_capability(ts->input, EV_KEY, BTN_TOUCH);
	input_set_capability(ts->input, EV_KEY, BTN_TOOL_FINGER);
	if (ts->home_key) {
		input_set_capability(ts->input, EV_KEY, KEY_HOMEPAGE);
		input_set_capability(ts->input, EV_KEY, KEY_WAKEUP);
	}
	input_set_abs_params(ts->input, ABS_MT_POSITION_X, 0, ts->max_x, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_POSITION_Y, 0, ts->max_y, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_TOUCH_MINOR, 0, 255, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_PRESSURE, 0, 63, 0, 0);
	input_set_abs_params(ts->input, ABS_MT_TOOL_TYPE, MT_TOOL_FINGER, MT_TOOL_PALM, 0, 0);
	ret = input_mt_init_slots(ts->input, SEC_TS_MAX_TOUCHES, INPUT_MT_DIRECT);
	if (ret)
		goto err_power;

	ret = input_register_device(ts->input);
	if (ret)
		goto err_power;

	ret = devm_request_threaded_irq(dev, client->irq, NULL, sec_ts_irq,
					IRQF_ONESHOT | IRQF_NO_AUTOEN, "sec_ts", ts);
	if (ret) {
		dev_err(dev, "irq %d: %d\n", client->irq, ret);
		goto err_power;
	}
	/* drain whatever the controller queued while we were configuring, then listen */
	sec_ts_write(ts, SEC_TS_CMD_CLEAR_EVENT_STACK, NULL, 0);
	enable_irq(client->irq);

	if (drm_is_panel_follower(dev)) {
		ts->follower.funcs = &sec_ts_follower_funcs;
		ret = devm_drm_panel_add_follower(dev, &ts->follower);
		if (ret == -EPROBE_DEFER)
			goto err_power;
		if (ret)
			dev_warn(dev, "cannot follow the display (%d)\n", ret);
	}

	dev_info(dev, "touchscreen ready (%ux%u)\n", ts->max_x + 1, ts->max_y + 1);
	return 0;

err_power:
	regulator_bulk_disable(ARRAY_SIZE(ts->supplies), ts->supplies);
	return ret;
}

static void sec_ts_remove(struct i2c_client *client)
{
	struct sec_ts *ts = i2c_get_clientdata(client);

	disable_irq(client->irq);
	sec_ts_write(ts, SEC_TS_CMD_SENSE_OFF, NULL, 0);
	regulator_bulk_disable(ARRAY_SIZE(ts->supplies), ts->supplies);
}

static int sec_ts_suspend(struct device *dev)
{
	struct sec_ts *ts = dev_get_drvdata(dev);

	mutex_lock(&ts->lock);
	ts->suspended = true;
	if ((ts->home_key || ts->double_tap) && device_may_wakeup(dev)) {
		/* the interrupt stays enabled, it is what wakes the system */
		if (!ts->low_power)
			sec_ts_low_power_on(ts);
		if (ts->low_power) {
			mutex_unlock(&ts->lock);
			return 0;
		}
	}
	mutex_unlock(&ts->lock);

	disable_irq(ts->client->irq);
	mutex_lock(&ts->lock);
	sec_ts_release_all(ts);
	sec_ts_write(ts, SEC_TS_CMD_SENSE_OFF, NULL, 0);
	ts->sense_off = true;
	mutex_unlock(&ts->lock);
	return 0;
}

static int sec_ts_resume(struct device *dev)
{
	struct sec_ts *ts = dev_get_drvdata(dev);
	bool sense_off;

	mutex_lock(&ts->lock);
	ts->suspended = false;
	sense_off = ts->sense_off;
	ts->sense_off = false;
	/* with the screen still off, a double tap has to stay armed */
	if (!(ts->screen_off && ts->double_tap && ts->low_power)) {
		if (ts->low_power)
			sec_ts_low_power_off(ts);
		sec_ts_configure(ts);
	}
	mutex_unlock(&ts->lock);
	if (sense_off)
		enable_irq(ts->client->irq);
	return 0;
}

static DEFINE_SIMPLE_DEV_PM_OPS(sec_ts_pm, sec_ts_suspend, sec_ts_resume);

static const struct of_device_id sec_ts_of_match[] = {
	{ .compatible = "sec,sec_ts" },
	{ }
};
MODULE_DEVICE_TABLE(of, sec_ts_of_match);

static const struct i2c_device_id sec_ts_id[] = {
	{ "sec_ts" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, sec_ts_id);

static struct i2c_driver sec_ts_driver = {
	.driver = {
		.name = "sec_ts",
		.of_match_table = sec_ts_of_match,
		.dev_groups = sec_ts_groups,
		.pm = pm_sleep_ptr(&sec_ts_pm),
	},
	.probe = sec_ts_probe,
	.remove = sec_ts_remove,
	.id_table = sec_ts_id,
};
module_i2c_driver(sec_ts_driver);

MODULE_DESCRIPTION("Samsung sec_ts I2C touchscreen driver");
MODULE_LICENSE("GPL");
