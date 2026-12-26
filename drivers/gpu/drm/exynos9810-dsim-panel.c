// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos 9810 DSIM command path and Samsung S6E3HA8 (STAR_A3_S0) panel control.
 *
 * The bootloader leaves DSIM0 running in command mode with the panel attached. This file
 * sends DCS commands through the DSIM packet FIFOs (panel on/off, per-unit calibrated
 * gamma/brightness, the stock green-screen recovery sequence) and exposes the result as a
 * backlight device. The register sequences come from the exynos9810 boot framebuffer driver
 * (exynos9810-bootfb-core.c) of the android-mainline-exynos9810 tree by Mathias
 * Gluszczynski (kraZey) <admin@krazey.de>, split out of its fbdev ABI.
 */
#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/slab.h>
#include <drm/drm_connector.h>
#include <drm/drm_panel.h>
#include <video/mipi_display.h>

#include "exynos9810-star-panel.h"
#include "exynos9810-star-mdnie.h"
#include "exynos9810-star2-mdnie.h"
#include "exynos9810-dsim-panel.h"

/* DSIM0 is left running by the bootloader with the panel attached. */
#define EXYNOS9810_DSIM_INTSRC			0x0050
#define EXYNOS9810_DSIM_PKTHDR			0x0058
#define EXYNOS9810_DSIM_PAYLOAD			0x005c
#define EXYNOS9810_DSIM_RXFIFO			0x0060
#define EXYNOS9810_DSIM_FIFOCTRL		0x0068
#define EXYNOS9810_DSIM_INTSRC_PH_EMPTY		BIT(28)
#define EXYNOS9810_DSIM_INTSRC_RX_DATA_DONE	BIT(18)
#define EXYNOS9810_DSIM_FIFO_EMPTY_RX		BIT(12)
#define EXYNOS9810_DSIM_FIFO_EMPTY_PH		BIT(10)
#define EXYNOS9810_DSIM_FIFO_EMPTY_PL		BIT(8)
#define EXYNOS9810_DSIM_FIFO_IDLE		\
	(EXYNOS9810_DSIM_FIFO_EMPTY_PH | EXYNOS9810_DSIM_FIFO_EMPTY_PL)
#define EXYNOS9810_DSIM_HEADER_DATA0(_value)	((u32)(_value) << 8)
#define EXYNOS9810_DSIM_HEADER_DATA1(_value)	((u32)(_value) << 16)
#define EXYNOS9810_DSIM_HEADER_BTA		BIT(24)
#define EXYNOS9810_DSIM_WRITE_TIMEOUT_US	50000
#define EXYNOS9810_DSIM_READ_TIMEOUT_US		100000
#define EXYNOS9810_DSIM_RX_FIFO_MAX_DEPTH	64
#define EXYNOS9810_DSIM_READ_RETRIES		5
#define EXYNOS9810_DSIM_RX_ERROR_MASK		0x3f3f

#define EXYNOS9810_STAR_DEFAULT_BRIGHTNESS	380	/* about 150 nits */
/* the vendor's "adaptive" mode, which it applies from boot */
#define EXYNOS9810_STAR_DEFAULT_COLOR_MODE	4
#define EXYNOS9810_STAR_GREENFIX_FRAME_US	16700
#define EXYNOS9810_STAR_GREENFIX_WAIT_US	126000
/* as the vendor kernel waits after each */
#define EXYNOS9810_STAR_SLEEP_IN_MS	100
#define EXYNOS9810_STAR_SLEEP_OUT_MS	10

static const u8 exynos9810_panel_key1_enable[] = { 0x9f, 0xa5, 0xa5 };
static const u8 exynos9810_panel_key1_disable[] = { 0x9f, 0x5a, 0x5a };
static const u8 exynos9810_panel_key2_enable[] = { 0xf0, 0x5a, 0x5a };
static const u8 exynos9810_panel_key2_disable[] = { 0xf0, 0xa5, 0xa5 };
static const u8 exynos9810_panel_key3_enable[] = { 0xfc, 0x5a, 0x5a };
static const u8 exynos9810_panel_key3_disable[] = { 0xfc, 0xa5, 0xa5 };

struct exynos9810_panel {
	/* lets the touchscreen follow the display */
	struct drm_panel follow;
	struct device *dev;
	void __iomem *dsim;
	struct backlight_device *backlight;
	struct exynos9810_star_panel panel;
	unsigned int panel_brightness;
	bool panel_enabled;
	bool asleep;
	ktime_t sleep_time;
	bool panel_greenfix;
	unsigned int color_mode;
	const u8 * const *mdnie_ui;
	/* Serializes DSIM command packets and the panel state. */
	struct mutex lock;
};

static int
exynos9810_panel_dsim_wait_idle(struct exynos9810_panel *pan)
{
	void __iomem *fifoctrl = pan->dsim + EXYNOS9810_DSIM_FIFOCTRL;
	u32 value;

	return readl_poll_timeout_atomic(fifoctrl, value,
		(value & EXYNOS9810_DSIM_FIFO_IDLE) ==
			EXYNOS9810_DSIM_FIFO_IDLE,
		10, EXYNOS9810_DSIM_WRITE_TIMEOUT_US);
}

static int
exynos9810_panel_dsim_write_header(struct exynos9810_panel *pan,
				    u8 type, u8 data0, u8 data1,
				    bool bus_turnaround)
{
	u32 header;
	int ret;

	ret = exynos9810_panel_dsim_wait_idle(pan);
	if (ret)
		return ret;

	header = type | EXYNOS9810_DSIM_HEADER_DATA0(data0) |
		 EXYNOS9810_DSIM_HEADER_DATA1(data1);
	if (bus_turnaround)
		header |= EXYNOS9810_DSIM_HEADER_BTA;

	writel(EXYNOS9810_DSIM_INTSRC_PH_EMPTY,
	       pan->dsim + EXYNOS9810_DSIM_INTSRC);
	writel(header, pan->dsim + EXYNOS9810_DSIM_PKTHDR);

	return exynos9810_panel_dsim_wait_idle(pan);
}

static int
exynos9810_panel_dsim_write(struct exynos9810_panel *pan,
			     const u8 *data, size_t len)
{
	size_t offset;
	u32 header;
	int ret;

	if (!data || !len || len > U16_MAX)
		return -EINVAL;

	if (len == 1)
		return exynos9810_panel_dsim_write_header(
			pan, MIPI_DSI_DCS_SHORT_WRITE, data[0], 0, false);

	ret = exynos9810_panel_dsim_wait_idle(pan);
	if (ret)
		return ret;

	writel(EXYNOS9810_DSIM_INTSRC_PH_EMPTY,
	       pan->dsim + EXYNOS9810_DSIM_INTSRC);
	for (offset = 0; offset < len; offset += sizeof(u32)) {
		size_t count = min_t(size_t, sizeof(u32), len - offset);
		u32 payload = 0;
		size_t index;

		for (index = 0; index < count; index++)
			payload |= (u32)data[offset + index] << (index * 8);
		writel(payload, pan->dsim + EXYNOS9810_DSIM_PAYLOAD);
	}

	header = MIPI_DSI_DCS_LONG_WRITE |
		 EXYNOS9810_DSIM_HEADER_DATA0(len & 0xff) |
		 EXYNOS9810_DSIM_HEADER_DATA1((len >> 8) & 0xff);
	writel(header, pan->dsim + EXYNOS9810_DSIM_PKTHDR);

	return exynos9810_panel_dsim_wait_idle(pan);
}

static int
exynos9810_panel_dsim_write_gpara(struct exynos9810_panel *pan,
				   u8 offset)
{
	return exynos9810_panel_dsim_write_header(
		pan, MIPI_DSI_DCS_SHORT_WRITE_PARAM, 0xb0, offset, false);
}

static int
exynos9810_panel_dsim_drain_rx(struct exynos9810_panel *pan)
{
	unsigned int depth;

	for (depth = 0; depth < EXYNOS9810_DSIM_RX_FIFO_MAX_DEPTH; depth++) {
		if (readl(pan->dsim + EXYNOS9810_DSIM_FIFOCTRL) &
		    EXYNOS9810_DSIM_FIFO_EMPTY_RX)
			return 0;
		readl(pan->dsim + EXYNOS9810_DSIM_RXFIFO);
	}

	return -EOVERFLOW;
}

struct exynos9810_panel_dsim_read_trace {
	u32 interrupt;
	u32 fifoctrl;
	u32 response;
	u32 response_size;
};

static int
exynos9810_panel_dsim_read(struct exynos9810_panel *pan, u8 command,
			    u8 *buffer, size_t count,
			    struct exynos9810_panel_dsim_read_trace *trace)
{
	u32 response_size;
	u32 interrupt;
	u32 payload;
	u32 word;
	unsigned int depth = 0;
	unsigned int index;
	unsigned int offset;
	int response = -ENODATA;
	int ret;

	if (!buffer || !count || count > U16_MAX)
		return -EINVAL;
	if (trace)
		*trace = (struct exynos9810_panel_dsim_read_trace) {};

	ret = exynos9810_panel_dsim_drain_rx(pan);
	if (ret)
		return ret;

	writel(EXYNOS9810_DSIM_INTSRC_RX_DATA_DONE,
	       pan->dsim + EXYNOS9810_DSIM_INTSRC);
	ret = exynos9810_panel_dsim_write_header(
		pan, MIPI_DSI_SET_MAXIMUM_RETURN_PACKET_SIZE,
		count & 0xff, (count >> 8) & 0xff, false);
	if (ret)
		goto clear_interrupt;

	ret = exynos9810_panel_dsim_write_header(
		pan, MIPI_DSI_DCS_READ, command, 0, true);
	if (ret)
		goto clear_interrupt;

	ret = readl_poll_timeout_atomic(
		pan->dsim + EXYNOS9810_DSIM_INTSRC, interrupt,
		interrupt & EXYNOS9810_DSIM_INTSRC_RX_DATA_DONE,
		10, EXYNOS9810_DSIM_READ_TIMEOUT_US);
	if (ret)
		goto drain_fifo;

	while (!(readl(pan->dsim + EXYNOS9810_DSIM_FIFOCTRL) &
		 EXYNOS9810_DSIM_FIFO_EMPTY_RX)) {
		if (depth >= EXYNOS9810_DSIM_RX_FIFO_MAX_DEPTH) {
			ret = -EOVERFLOW;
			goto clear_interrupt;
		}
		depth++;

		word = readl(pan->dsim + EXYNOS9810_DSIM_RXFIFO);
		if (trace &&
		    (word & 0xff) != MIPI_DSI_RX_END_OF_TRANSMISSION)
			trace->response = word;
		switch (word & 0xff) {
		case MIPI_DSI_RX_ACKNOWLEDGE_AND_ERROR_REPORT:
			if ((word >> 8) & EXYNOS9810_DSIM_RX_ERROR_MASK) {
				ret = -EIO;
				goto drain_fifo;
			}
			break;
		case MIPI_DSI_RX_END_OF_TRANSMISSION:
			break;
		case MIPI_DSI_RX_DCS_SHORT_READ_RESPONSE_1BYTE:
		case MIPI_DSI_RX_GENERIC_SHORT_READ_RESPONSE_1BYTE:
			response_size = 1;
			goto copy_short_response;
		case MIPI_DSI_RX_DCS_SHORT_READ_RESPONSE_2BYTE:
		case MIPI_DSI_RX_GENERIC_SHORT_READ_RESPONSE_2BYTE:
			response_size = 2;
copy_short_response:
			if (trace)
				trace->response_size = response_size;
			if (response >= 0) {
				ret = -EPROTO;
				goto drain_fifo;
			}
			if (response_size > count) {
				ret = -EMSGSIZE;
				goto drain_fifo;
			}
			for (index = 0; index < response_size; index++)
				buffer[index] = (word >> (8 + index * 8)) & 0xff;
			response = response_size;
			break;
		case MIPI_DSI_RX_DCS_LONG_READ_RESPONSE:
		case MIPI_DSI_RX_GENERIC_LONG_READ_RESPONSE:
			if (response >= 0) {
				ret = -EPROTO;
				goto drain_fifo;
			}
			response_size = (word >> 8) & 0xffff;
			if (trace)
				trace->response_size = response_size;
			for (offset = 0; offset < response_size;
			     offset += sizeof(u32)) {
				if (readl(pan->dsim +
					  EXYNOS9810_DSIM_FIFOCTRL) &
				    EXYNOS9810_DSIM_FIFO_EMPTY_RX) {
					ret = -EPROTO;
					goto clear_interrupt;
				}
				if (depth >=
				    EXYNOS9810_DSIM_RX_FIFO_MAX_DEPTH) {
					ret = -EPROTO;
					goto clear_interrupt;
				}
				depth++;
				payload = readl(pan->dsim +
						EXYNOS9810_DSIM_RXFIFO);
				if (response_size > count)
					continue;
				for (index = 0;
				     index < min_t(u32, sizeof(u32),
						   response_size - offset);
				     index++)
					buffer[offset + index] =
						(payload >> (index * 8)) & 0xff;
			}
			if (response_size > count) {
				ret = -EMSGSIZE;
				goto drain_fifo;
			}
			response = response_size;
			break;
		default:
			ret = -EPROTO;
			goto drain_fifo;
		}
	}

	ret = response;
	goto clear_interrupt;

drain_fifo:
	exynos9810_panel_dsim_drain_rx(pan);
clear_interrupt:
	if (trace) {
		trace->interrupt = readl(pan->dsim + EXYNOS9810_DSIM_INTSRC);
		trace->fifoctrl = readl(pan->dsim + EXYNOS9810_DSIM_FIFOCTRL);
	}
	writel(EXYNOS9810_DSIM_INTSRC_RX_DATA_DONE,
	       pan->dsim + EXYNOS9810_DSIM_INTSRC);
	return ret;
}

static int
exynos9810_panel_dsim_read_panel(struct exynos9810_panel *pan,
				  u8 command, u8 offset, u8 *buffer,
				  size_t count)
{
	struct exynos9810_panel_dsim_read_trace trace = {};
	int ret = -EIO;
	int attempt;

	for (attempt = 0; attempt < EXYNOS9810_DSIM_READ_RETRIES; attempt++) {
		trace = (struct exynos9810_panel_dsim_read_trace) {};
		if (offset) {
			ret = exynos9810_panel_dsim_write_gpara(pan, offset);
			if (ret)
				continue;
		}

		ret = exynos9810_panel_dsim_read(pan, command, buffer, count, &trace);
		if (ret == (int)count)
			return ret;
	}

	dev_warn(pan->dev,
		 "STAR panel 0x%02x+%u read failed: %d/%zu after %d attempts\n",
		 command, offset, ret, count, EXYNOS9810_DSIM_READ_RETRIES);
	dev_warn(pan->dev,
		 "DSIM read rx=%#010x size=%u intsrc=%#010x fifo=%#010x\n",
		 trace.response, trace.response_size, trace.interrupt,
		 trace.fifoctrl);

	return ret < 0 ? ret : -EIO;
}

static int
exynos9810_panel_disable_calibration_keys(
	struct exynos9810_panel *pan)
{
	int current_ret;
	int ret = 0;

	current_ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key3_disable,
		ARRAY_SIZE(exynos9810_panel_key3_disable));
	if (current_ret)
		ret = current_ret;
	current_ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_disable,
		ARRAY_SIZE(exynos9810_panel_key2_disable));
	if (!ret && current_ret)
		ret = current_ret;
	current_ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key1_disable,
		ARRAY_SIZE(exynos9810_panel_key1_disable));
	if (!ret && current_ret)
		ret = current_ret;

	return ret;
}

static int
exynos9810_panel_calibrate_panel(struct exynos9810_panel *pan)
{
	u8 mtp[EXYNOS9810_STAR_MTP_LEN];
	u8 id[EXYNOS9810_STAR_ID_LEN];
	u8 elvss_temp;
	int disable_ret;
	int ret;

	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key1_enable,
		ARRAY_SIZE(exynos9810_panel_key1_enable));
	if (ret)
		goto disable_keys;
	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_enable,
		ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		goto disable_keys;
	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key3_enable,
		ARRAY_SIZE(exynos9810_panel_key3_enable));
	if (ret)
		goto disable_keys;

	ret = exynos9810_panel_dsim_read_panel(pan, 0xc8, 0, mtp, sizeof(mtp));
	if (ret < 0)
		goto disable_keys;

	ret = exynos9810_panel_dsim_read_panel(pan, 0xb5, 22, &elvss_temp, sizeof(elvss_temp));
	if (ret < 0)
		goto disable_keys;

	/* without an ID, take the default version of the panel */
	ret = exynos9810_panel_dsim_read_panel(pan, 0x04, 0, id, sizeof(id));
	if (ret < 0)
		memset(id, 0, sizeof(id));

	ret = 0;
disable_keys:
	disable_ret = exynos9810_panel_disable_calibration_keys(pan);
	if (!ret)
		ret = disable_ret;
	if (ret)
		return ret;

	dev_info(pan->dev, "panel ID %*phN\n", (int)sizeof(id), id);

	return exynos9810_star_panel_calibrate(
		&pan->panel, id, mtp, sizeof(mtp), elvss_temp);
}

static int
exynos9810_panel_dsim_write_offset(struct exynos9810_panel *pan,
				    u8 offset, const u8 *data,
				    size_t len)
{
	int ret;

	ret = exynos9810_panel_dsim_write_gpara(pan, offset);
	if (ret)
		return ret;

	return exynos9810_panel_dsim_write(pan, data, len);
}

static int
exynos9810_panel_write_brightness_locked(
	struct exynos9810_panel *pan, unsigned int brightness)
{
	static const u8 acl_control[] = {
		0xb4, 0x00, 0x44, 0x80, 0x65, 0x26, 0x00,
	};
	static const u8 acl_dim[] = { 0xb4, 0x20 };
	static const u8 acl_off[] = { 0x55, 0x00 };
	static const u8 irc_on[] = { 0xb8, 0x15 };
	static const u8 poc_comp1[] = {
		0xb1, 0x01, 0xaf, 0x54, 0x68, 0xcc,
		0x78, 0x30, 0xcc, 0x64, 0xff,
	};
	static const u8 gamma_update[] = { 0xf7, 0x03 };
	struct exynos9810_star_setting setting;
	u8 gamma[EXYNOS9810_STAR_GAMMA_LEN + 1] = { 0xca };
	u8 aor[] = { 0xb1, 0x00, 0x00 };
	u8 tset[] = { 0xb5, 0x19, 0x00, 0x00 };
	u8 elvss_temp[] = { 0xb5, pan->panel.elvss_temp };
	u8 vgh_vint[] = { 0xf4, 0xeb, 0x00 };
	u8 irc[1 + EXYNOS9810_STAR_IRC_FIXED_LEN + 9] = { 0xb8 };
	u8 poc_comp2[] = { 0xb8, 0x00, 0x00 };
	int disable_ret;
	unsigned int index;
	int ret;

	ret = exynos9810_star_panel_get_setting(
		&pan->panel, brightness, &setting);
	if (ret)
		return ret;

	memcpy(&gamma[1], setting.gamma, EXYNOS9810_STAR_GAMMA_LEN);
	aor[1] = setting.aor[0];
	aor[2] = setting.aor[1];
	tset[2] = setting.mps;
	tset[3] = setting.elvss;
	vgh_vint[2] = setting.vint;
	memcpy(&irc[1], setting.irc_fixed, EXYNOS9810_STAR_IRC_FIXED_LEN);
	for (index = 0; index < 3; index++) {
		irc[9 + index * 3] = setting.irc[index];
		irc[10 + index * 3] = setting.irc[index];
		irc[11 + index * 3] = setting.irc[index];
	}
	poc_comp2[1] = setting.poc >> 8;
	poc_comp2[2] = setting.poc;

	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_enable,
		ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(pan, gamma, sizeof(gamma));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, aor, sizeof(aor));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, tset, sizeof(tset));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write_offset(
		pan, 22, elvss_temp, sizeof(elvss_temp));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, vgh_vint,
					     sizeof(vgh_vint));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, acl_control,
					     sizeof(acl_control));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write_offset(
		pan, 0x0f, acl_dim, sizeof(acl_dim));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, acl_off,
					     sizeof(acl_off));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write_offset(
		pan, 0x12, irc, sizeof(irc));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, irc_on,
					     sizeof(irc_on));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write_offset(
		pan, 0x06, poc_comp1, sizeof(poc_comp1));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write_offset(
		pan, 0x53, poc_comp2, sizeof(poc_comp2));
	if (ret)
		goto disable_key;
	ret = exynos9810_panel_dsim_write(pan, gamma_update,
					     sizeof(gamma_update));

disable_key:
	disable_ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_disable,
		ARRAY_SIZE(exynos9810_panel_key2_disable));
	if (!ret)
		ret = disable_ret;
	if (!ret)
		pan->panel_brightness = brightness;

	return ret;
}

static int
exynos9810_panel_backlight_update_status(struct backlight_device *backlight)
{
	struct exynos9810_panel *pan = bl_get_data(backlight);
	unsigned int brightness = backlight->props.brightness;
	int ret = 0;

	mutex_lock(&pan->lock);
	pan->panel_brightness = brightness;
	if (pan->panel_enabled && !backlight_is_blank(backlight))
		ret = exynos9810_panel_write_brightness_locked(
			pan, brightness);
	mutex_unlock(&pan->lock);

	if (ret)
		dev_warn_ratelimited(
			pan->dev, "panel brightness %u update failed: %d\n",
			brightness, ret);

	return ret;
}

static int
exynos9810_panel_backlight_get_brightness(
	struct backlight_device *backlight)
{
	struct exynos9810_panel *pan = bl_get_data(backlight);

	return pan->panel_brightness;
}

static const struct backlight_ops exynos9810_panel_backlight_ops = {
	.update_status = exynos9810_panel_backlight_update_status,
	.get_brightness = exynos9810_panel_backlight_get_brightness,
};

static int
exynos9810_panel_register_backlight(struct exynos9810_panel *pan)
{
	struct backlight_properties properties = {
		.type = BACKLIGHT_RAW,
		.brightness = EXYNOS9810_STAR_DEFAULT_BRIGHTNESS,
		.max_brightness = EXYNOS9810_STAR_MAX_BRIGHTNESS,
		.scale = BACKLIGHT_SCALE_LINEAR,
	};

	if (!pan->panel.calibrated)
		return -ENODEV;

	pan->panel_brightness = properties.brightness;
	pan->backlight = devm_backlight_device_register(
		pan->dev, "panel", pan->dev, pan,
		&exynos9810_panel_backlight_ops, &properties);
	if (IS_ERR(pan->backlight)) {
		int ret = PTR_ERR(pan->backlight);

		pan->backlight = NULL;
		return ret;
	}

	dev_info(pan->dev,
		 "calibrated STAR panel backlight registered\n");
	return 0;
}

static int
exynos9810_panel_disable_panel_key(struct exynos9810_panel *pan,
				    const u8 *key, size_t key_len,
				    int ret)
{
	int disable_ret;

	disable_ret = exynos9810_panel_dsim_write(pan, key, key_len);
	if (!ret)
		ret = disable_ret;

	return ret;
}

static int
exynos9810_panel_green_screen_recovery_locked(
	struct exynos9810_panel *pan)
{
	static const u8 lpm_aor[] = { 0xb1, 0x0b, 0x74 };
	static const u8 gamma_update[] = { 0xf7, 0x03 };
	static const u8 lpm_nit[] = {
		0xbb, 0x07, 0x0c, 0xbb, 0x4f, 0x4f, 0x84,
	};
	static const u8 avs_on[] = { 0xfd, 0x03 };
	static const u8 lpm_mode[] = { 0x53, 0x03 };
	static const u8 avc2_off[] = {
		0xf4, 0xeb, 0x23, 0x0b, 0x17, 0x8a,
	};
	static const u8 lpm_off[] = { 0xbb, 0x03 };
	static const u8 avc2_on[] = {
		0xf4, 0xeb, 0x23, 0x0b, 0x17, 0xca,
	};
	static const u8 exit_alpm[] = { 0x53, 0x00 };
	int ret;

	/* Match the stock STAR_A3_S0 ALPM entry sequence. */
	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_enable,
		ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(
		pan, lpm_aor, sizeof(lpm_aor));
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, gamma_update, sizeof(gamma_update));
	ret = exynos9810_panel_disable_panel_key(
		pan, exynos9810_panel_key2_disable,
		ARRAY_SIZE(exynos9810_panel_key2_disable), ret);
	if (ret)
		return ret;

	usleep_range(EXYNOS9810_STAR_GREENFIX_FRAME_US,
		     EXYNOS9810_STAR_GREENFIX_FRAME_US + 10);

	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_enable,
		ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(
		pan, lpm_nit, sizeof(lpm_nit));
	if (!ret) {
		ret = exynos9810_panel_dsim_write(
			pan, exynos9810_panel_key3_enable,
			ARRAY_SIZE(exynos9810_panel_key3_enable));
		if (!ret) {
			ret = exynos9810_panel_dsim_write_offset(
				pan, 0x2b, avs_on, sizeof(avs_on));
			ret = exynos9810_panel_disable_panel_key(
				pan, exynos9810_panel_key3_disable,
				ARRAY_SIZE(exynos9810_panel_key3_disable),
				ret);
		}
	}
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, lpm_mode, sizeof(lpm_mode));
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, avc2_off, sizeof(avc2_off));
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, gamma_update, sizeof(gamma_update));
	ret = exynos9810_panel_disable_panel_key(
		pan, exynos9810_panel_key2_disable,
		ARRAY_SIZE(exynos9810_panel_key2_disable), ret);
	if (ret)
		return ret;

	usleep_range(EXYNOS9810_STAR_GREENFIX_WAIT_US,
		     EXYNOS9810_STAR_GREENFIX_WAIT_US + 10);

	/* Match the stock STAR_A3_S0 ALPM exit sequence. */
	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key2_enable,
		ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(
		pan, lpm_off, sizeof(lpm_off));
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, avc2_on, sizeof(avc2_on));
	if (!ret)
		ret = exynos9810_panel_dsim_write(
			pan, exit_alpm, sizeof(exit_alpm));
	ret = exynos9810_panel_disable_panel_key(
		pan, exynos9810_panel_key2_disable,
		ARRAY_SIZE(exynos9810_panel_key2_disable), ret);
	if (ret)
		return ret;

	ret = exynos9810_panel_write_brightness_locked(
		pan, pan->panel_brightness);
	if (!ret)
		dev_info(pan->dev,
			 "STAR green-screen recovery completed\n");

	return ret;
}

static int
exynos9810_panel_write_panel_locked(struct exynos9810_panel *pan,
				     bool enabled)
{
	u8 command = enabled ? MIPI_DCS_SET_DISPLAY_ON :
			       MIPI_DCS_SET_DISPLAY_OFF;
	int disable_ret;
	int ret;

	ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key1_enable,
		ARRAY_SIZE(exynos9810_panel_key1_enable));
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(pan, &command, sizeof(command));
	disable_ret = exynos9810_panel_dsim_write(
		pan, exynos9810_panel_key1_disable,
		ARRAY_SIZE(exynos9810_panel_key1_disable));
	if (ret)
		return ret;

	pan->panel_enabled = enabled;
	dev_info(pan->dev, "panel display %s\n",
		 enabled ? "on" : "off");
	return disable_ret;
}

/* What the panel forgets while it sleeps, from the vendor's init sequence */
static int exynos9810_panel_init_locked(struct exynos9810_panel *pan)
{
	static const u8 set_area[] = { 0x1a, 0x1f, 0x00, 0x00, 0x00, 0x00 };
	static const u8 te_on[] = { MIPI_DCS_SET_TEAR_ON, 0x00 };
	static const u8 err_fg[] = { 0xed, 0x4c };
	static const u8 ffc[] = { 0xc5, 0x0d, 0x10, 0xb4, 0x3e, 0x01 };
	static const u8 tsp_hsync[] = {
		0xb9, 0x01, 0xb0, 0x81, 0x09, 0x00, 0x00, 0x00, 0x11, 0x03,
	};
	static const u8 isc[] = { 0xf6, 0x43 };
	int ret;

	ret = exynos9810_panel_dsim_write(pan, exynos9810_panel_key1_enable,
					  ARRAY_SIZE(exynos9810_panel_key1_enable));
	if (ret)
		return ret;
	ret = exynos9810_panel_dsim_write(pan, set_area, sizeof(set_area));
	if (!ret)
		ret = exynos9810_panel_dsim_write(pan, te_on, sizeof(te_on));
	ret = exynos9810_panel_disable_panel_key(pan, exynos9810_panel_key1_disable,
						 ARRAY_SIZE(exynos9810_panel_key1_disable),
						 ret);
	if (ret)
		return ret;

	ret = exynos9810_panel_dsim_write(pan, exynos9810_panel_key2_enable,
					  ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;
	ret = exynos9810_panel_dsim_write(pan, err_fg, sizeof(err_fg));
	if (!ret)
		ret = exynos9810_panel_dsim_write(pan, exynos9810_panel_key3_enable,
						  ARRAY_SIZE(exynos9810_panel_key3_enable));
	if (!ret) {
		/* follows the frequency of the link */
		ret = exynos9810_panel_dsim_write(pan, ffc, sizeof(ffc));
		ret = exynos9810_panel_disable_panel_key(pan, exynos9810_panel_key3_disable,
							 ARRAY_SIZE(exynos9810_panel_key3_disable),
							 ret);
	}
	if (!ret)
		ret = exynos9810_panel_dsim_write(pan, tsp_hsync, sizeof(tsp_hsync));
	if (!ret)
		ret = exynos9810_panel_dsim_write_offset(pan, 3, isc, sizeof(isc));
	return exynos9810_panel_disable_panel_key(pan, exynos9810_panel_key2_disable,
						  ARRAY_SIZE(exynos9810_panel_key2_disable),
						  ret);
}

/*
 * A panel with only its display turned off keeps its oscillator and converters
 * running, for about 50 mA from the battery.
 */
static int exynos9810_panel_sleep_locked(struct exynos9810_panel *pan, bool sleep)
{
	u8 command = sleep ? MIPI_DCS_ENTER_SLEEP_MODE : MIPI_DCS_EXIT_SLEEP_MODE;
	s64 left;
	int ret;

	if (pan->asleep == sleep)
		return 0;

	if (!sleep) {
		/* it must have gone to sleep before it can wake up */
		left = EXYNOS9810_STAR_SLEEP_IN_MS -
		       ktime_ms_delta(ktime_get(), pan->sleep_time);
		if (left > 0)
			msleep(left);
	}

	ret = exynos9810_panel_dsim_write(pan, exynos9810_panel_key1_enable,
					  ARRAY_SIZE(exynos9810_panel_key1_enable));
	if (ret)
		return ret;
	ret = exynos9810_panel_dsim_write(pan, &command, sizeof(command));
	ret = exynos9810_panel_disable_panel_key(pan, exynos9810_panel_key1_disable,
						 ARRAY_SIZE(exynos9810_panel_key1_disable),
						 ret);
	if (ret)
		return ret;

	pan->asleep = sleep;
	if (sleep) {
		pan->sleep_time = ktime_get();
		return 0;
	}

	msleep(EXYNOS9810_STAR_SLEEP_OUT_MS);
	ret = exynos9810_panel_init_locked(pan);
	if (ret)
		dev_warn(pan->dev, "panel setup after sleep failed: %d\n", ret);

	return 0;
}

/* The colour engine sits in the panel and forgets with the panel's power */
static int exynos9810_panel_write_color_mode_locked(struct exynos9810_panel *pan)
{
	static const struct {
		u8 reg;
		u8 len;
	} blocks[] = {
		{ 0xdf, EXYNOS9810_MDNIE_DF_LEN },
		{ 0xde, EXYNOS9810_MDNIE_DE_LEN },
		{ 0xdd, EXYNOS9810_MDNIE_DD_LEN },
	};
	const u8 *table = pan->mdnie_ui[pan->color_mode];
	u8 packet[1 + EXYNOS9810_MDNIE_DE_LEN];
	int disable_ret;
	int ret;
	int i;

	ret = exynos9810_panel_dsim_write(pan, exynos9810_panel_key2_enable,
					  ARRAY_SIZE(exynos9810_panel_key2_enable));
	if (ret)
		return ret;

	for (i = 0; !ret && i < ARRAY_SIZE(blocks); i++) {
		packet[0] = blocks[i].reg;
		memcpy(&packet[1], table, blocks[i].len);
		table += blocks[i].len;
		ret = exynos9810_panel_dsim_write(pan, packet,
						  blocks[i].len + 1);
	}

	disable_ret = exynos9810_panel_dsim_write(pan,
			exynos9810_panel_key2_disable,
			ARRAY_SIZE(exynos9810_panel_key2_disable));
	return ret ? ret : disable_ret;
}

/*
 * The vendor kernel's /sys/class/mdnie/mdnie files, which userspace knows the
 * colour modes by.
 */
static ssize_t mode_show(struct device *dev, struct device_attribute *attr,
			 char *buf)
{
	struct exynos9810_panel *pan = dev_get_drvdata(dev);

	return sysfs_emit(buf, "%u\n", pan->color_mode);
}

static ssize_t mode_store(struct device *dev, struct device_attribute *attr,
			  const char *buf, size_t count)
{
	struct exynos9810_panel *pan = dev_get_drvdata(dev);
	unsigned int mode;
	int ret;

	ret = kstrtouint(buf, 10, &mode);
	if (ret)
		return ret;
	if (mode >= ARRAY_SIZE(exynos9810_mdnie_ui) ||
	    !pan->mdnie_ui[mode])
		return -EINVAL;

	mutex_lock(&pan->lock);
	pan->color_mode = mode;
	/* a panel that is off gets it when it comes back */
	if (pan->panel_enabled)
		ret = exynos9810_panel_write_color_mode_locked(pan);
	mutex_unlock(&pan->lock);
	return ret ? ret : count;
}
static DEVICE_ATTR_RW(mode);

static ssize_t mode_max_show(struct device *dev, struct device_attribute *attr,
			     char *buf)
{
	return sysfs_emit(buf, "%zu\n", ARRAY_SIZE(exynos9810_mdnie_ui));
}
static DEVICE_ATTR_RO(mode_max);

/* the numbers below mode_max that have a table */
static ssize_t mode_list_show(struct device *dev, struct device_attribute *attr,
			      char *buf)
{
	struct exynos9810_panel *pan = dev_get_drvdata(dev);
	unsigned int mode;
	int len = 0;

	for (mode = 0; mode < ARRAY_SIZE(exynos9810_mdnie_ui); mode++)
		if (pan->mdnie_ui[mode])
			len += sysfs_emit_at(buf, len, "%u ", mode);
	buf[len - 1] = '\n';
	return len;
}
static DEVICE_ATTR_RO(mode_list);

static struct attribute *exynos9810_mdnie_attrs[] = {
	&dev_attr_mode.attr,
	&dev_attr_mode_max.attr,
	&dev_attr_mode_list.attr,
	NULL
};
ATTRIBUTE_GROUPS(exynos9810_mdnie);

static const struct class exynos9810_mdnie_class = {
	.name = "mdnie",
};

static void exynos9810_mdnie_remove(void *data)
{
	device_unregister(data);
	class_unregister(&exynos9810_mdnie_class);
}

static int exynos9810_mdnie_register(struct exynos9810_panel *pan)
{
	struct device *mdnie;
	int ret;

	ret = class_register(&exynos9810_mdnie_class);
	if (ret)
		return ret;

	mdnie = device_create_with_groups(&exynos9810_mdnie_class, pan->dev, 0,
					  pan, exynos9810_mdnie_groups, "mdnie");
	if (IS_ERR(mdnie)) {
		class_unregister(&exynos9810_mdnie_class);
		return PTR_ERR(mdnie);
	}

	return devm_add_action_or_reset(pan->dev, exynos9810_mdnie_remove, mdnie);
}

static int
exynos9810_panel_set_panel_locked(struct exynos9810_panel *pan,
				   bool enabled)
{
	bool brightness_restored = false;
	int ret;

	if (pan->panel_enabled == enabled)
		return 0;
	if (enabled) {
		ret = exynos9810_panel_sleep_locked(pan, false);
		if (ret)
			return ret;
	}
	if (enabled && pan->backlight &&
	    READ_ONCE(pan->panel_greenfix)) {
		ret = exynos9810_panel_green_screen_recovery_locked(pan);
		if (ret)
			return ret;
		brightness_restored = true;
	}

	ret = exynos9810_panel_write_panel_locked(pan, enabled);
	if (ret)
		return ret;

	if (!enabled)
		return exynos9810_panel_sleep_locked(pan, true);

	if (exynos9810_panel_write_color_mode_locked(pan))
		dev_warn(pan->dev, "cannot set the colour mode\n");

	if (pan->backlight && !brightness_restored)
		ret = exynos9810_panel_write_brightness_locked(
			pan, pan->panel_brightness);

	return ret;
}

static void
exynos9810_panel_run_boot_greenfix(struct exynos9810_panel *pan)
{
	int display_ret;
	int ret;

	mutex_lock(&pan->lock);
	ret = exynos9810_panel_green_screen_recovery_locked(pan);
	display_ret = exynos9810_panel_write_panel_locked(pan, true);
	mutex_unlock(&pan->lock);

	if (!ret)
		ret = display_ret;
	if (ret) {
		dev_warn(pan->dev,
			 "STAR boot green-screen recovery failed: %d\n", ret);
		return;
	}

	dev_info(pan->dev,
		 "STAR boot green-screen recovery applied\n");
}

/* let the panel take frames, it shows them once it is enabled */
int exynos9810_panel_wake(struct exynos9810_panel *pan)
{
	int ret;

	mutex_lock(&pan->lock);
	ret = exynos9810_panel_sleep_locked(pan, false);
	mutex_unlock(&pan->lock);
	if (ret)
		dev_warn(pan->dev, "cannot wake the panel: %d\n", ret);
	return ret;
}

int exynos9810_panel_set_enabled(struct exynos9810_panel *pan, bool enabled)
{
	int ret;

	if (!enabled && pan->follow.prepared)
		drm_panel_unprepare(&pan->follow);

	mutex_lock(&pan->lock);
	ret = exynos9810_panel_set_panel_locked(pan, enabled);
	mutex_unlock(&pan->lock);
	if (ret)
		dev_warn(pan->dev, "panel display %s failed: %d\n", enabled ? "on" : "off", ret);
	else if (enabled && !pan->follow.prepared)
		drm_panel_prepare(&pan->follow);
	return ret;
}

static const struct drm_panel_funcs exynos9810_panel_follow_funcs = {
};

static void exynos9810_panel_remove_follow(void *data)
{
	drm_panel_remove(data);
}

struct exynos9810_panel *exynos9810_panel_create(struct device *dev, void __iomem *dsim)
{
	struct exynos9810_panel *pan;
	int ret;

	pan = devm_drm_panel_alloc(dev, struct exynos9810_panel, follow,
				   &exynos9810_panel_follow_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(pan))
		return pan;
	pan->dev = dev;
	pan->dsim = dsim;
	/* the bootloader leaves the panel showing its splash */
	pan->panel_enabled = true;
	pan->panel_brightness = EXYNOS9810_STAR_DEFAULT_BRIGHTNESS;
	pan->color_mode = EXYNOS9810_STAR_DEFAULT_COLOR_MODE;
	static_assert(ARRAY_SIZE(exynos9810_star_mdnie_ui) ==
		      ARRAY_SIZE(exynos9810_mdnie_ui));
	pan->mdnie_ui = of_machine_is_compatible("samsung,starlte") ?
			exynos9810_star_mdnie_ui : exynos9810_mdnie_ui;
	mutex_init(&pan->lock);

	drm_panel_add(&pan->follow);
	ret = devm_add_action_or_reset(dev, exynos9810_panel_remove_follow, &pan->follow);
	if (ret)
		return ERR_PTR(ret);
	drm_panel_prepare(&pan->follow);

	mutex_lock(&pan->lock);
	ret = exynos9810_panel_calibrate_panel(pan);
	mutex_unlock(&pan->lock);
	if (ret) {
		dev_warn(dev, "STAR panel calibration failed: %d; bootloader brightness retained\n", ret);
		return pan;
	}

	ret = exynos9810_panel_register_backlight(pan);
	if (ret)
		dev_warn(dev, "calibrated panel backlight unavailable: %d\n", ret);
	else
		exynos9810_panel_run_boot_greenfix(pan);

	mutex_lock(&pan->lock);
	ret = exynos9810_panel_write_color_mode_locked(pan);
	mutex_unlock(&pan->lock);
	if (!ret)
		ret = exynos9810_mdnie_register(pan);
	if (ret)
		dev_warn(dev, "colour modes unavailable: %d\n", ret);
	return pan;
}
