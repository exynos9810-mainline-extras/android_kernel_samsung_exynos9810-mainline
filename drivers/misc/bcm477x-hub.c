// SPDX-License-Identifier: GPL-2.0
/*
 * The sensor hub channel of the Broadcom BCM477x.
 *
 * Requests to the hub are queued here for the daemon, which reads them from
 * /dev/bbd_sensor and sends them on. The replies arrive in the chip's byte
 * stream, mixed with everything else, and are taken out of it before the
 * daemon sees it.
 *
 * Based on the Broadcom/Samsung "BBD" driver,
 * Copyright (C) 2015 Broadcom Corporation
 */

#include <linux/crc8.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/kfifo.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/uaccess.h>
#include <linux/unaligned.h>
#include <linux/wait.h>
#include <linux/bcm477x_bbd.h>

#include "bcm477x-hub.h"

/* framing: ESC SOP message ESC EOP, with ESC, XON and XOFF escaped */
#define FRAME_ESC		0xb0
#define FRAME_SOP		0x00
#define FRAME_EOP		0x01
#define FRAME_ESC_ESC		0x03
#define FRAME_ESC_XON		0x04
#define FRAME_ESC_XOFF		0x05
#define FRAME_XON		0x11
#define FRAME_XOFF		0x13

/* message: sequence, size, flags, one byte per flag, payload, checksum */
#define MSG_MIN_LEN		4
#define MSG_CRC_POLY		0x4d
#define FLAG_SIZE_EXTENDED	6
#define FLAG_EXTENDED		7
#define FLAG_INTERNAL		8

/* remote procedure calls in the payload */
#define RPC_SENSOR_RESPONSE	33

DECLARE_CRC8_TABLE(hub_crc_table);

static DEFINE_KFIFO(hub_to_daemon, u8, 16384);
static DEFINE_KFIFO(hub_from_chip, u8, 65536);
static DEFINE_MUTEX(hub_to_lock);
static DEFINE_MUTEX(hub_from_lock);
static DECLARE_WAIT_QUEUE_HEAD(hub_to_wait);
static DECLARE_WAIT_QUEUE_HEAD(hub_from_wait);

/* the sensor driver and the chip, registered in either order */
static DEFINE_MUTEX(hub_lock);
static const bbd_callbacks *hub_cb;
static void *hub_cb_priv;
static void *hub_chip;
static void (*hub_send_control)(void *chip, const char *msg);
static void (*hub_reset)(void *chip);
static bool hub_ready;

void bbd_register(void *priv, const bbd_callbacks *cb)
{
	guard(mutex)(&hub_lock);
	hub_cb_priv = priv;
	hub_cb = cb;
	/* the firmware may have come up before the sensor driver did */
	if (cb && hub_ready && cb->on_mcu_ready)
		cb->on_mcu_ready(priv, true);
}
EXPORT_SYMBOL_GPL(bbd_register);

ssize_t bbd_send_packet(const unsigned char *buf, size_t size)
{
	__le16 len = cpu_to_le16(size);

	if (!size || size > BBD_MAX_PACKET)
		return -EINVAL;

	scoped_guard(mutex, &hub_to_lock) {
		if (kfifo_avail(&hub_to_daemon) < sizeof(len) + size)
			return -ENOSPC;
		kfifo_in(&hub_to_daemon, (u8 *)&len, sizeof(len));
		kfifo_in(&hub_to_daemon, buf, size);
	}
	wake_up_interruptible(&hub_to_wait);

	return size + sizeof(len);
}
EXPORT_SYMBOL_GPL(bbd_send_packet);

ssize_t bbd_pull_packet(unsigned char *buf, size_t size, unsigned int timeout_ms)
{
	if (timeout_ms &&
	    !wait_event_interruptible_timeout(hub_from_wait,
					      !kfifo_is_empty(&hub_from_chip),
					      msecs_to_jiffies(timeout_ms)))
		return -ETIMEDOUT;

	guard(mutex)(&hub_from_lock);
	return kfifo_out(&hub_from_chip, buf, size);
}
EXPORT_SYMBOL_GPL(bbd_pull_packet);

int bbd_mcu_reset(bool no_response)
{
	guard(mutex)(&hub_lock);
	if (!hub_chip)
		return -ENODEV;

	if (hub_cb && hub_cb->on_mcu_reset)
		hub_cb->on_mcu_reset(hub_cb_priv, no_response);
	hub_reset(hub_chip);

	return 0;
}
EXPORT_SYMBOL_GPL(bbd_mcu_reset);

void bcm477x_hub_attach(void *chip, void (*send_control)(void *chip, const char *msg),
			void (*reset)(void *chip))
{
	guard(mutex)(&hub_lock);
	hub_chip = chip;
	hub_send_control = send_control;
	hub_reset = reset;
}

static void hub_drop_requests(void)
{
	guard(mutex)(&hub_to_lock);
	kfifo_reset(&hub_to_daemon);
}

/* a message the daemon wrote to /dev/bbd_control */
void bcm477x_hub_control(const char *msg)
{
	bool ready = strstr(msg, "ESW:READY");
	bool stopped = strstr(msg, "ESW:NOTREADY");
	bool crashed = strstr(msg, "ESW:CRASHED");

	if (stopped || crashed)
		hub_drop_requests();

	guard(mutex)(&hub_lock);
	if (ready || stopped || crashed)
		hub_ready = ready;
	if (!hub_cb)
		return;
	if ((ready || stopped || crashed) && hub_cb->on_mcu_ready)
		hub_cb->on_mcu_ready(hub_cb_priv, ready);
	if (!ready && !stopped && hub_cb->on_control)
		hub_cb->on_control(hub_cb_priv, msg);
}

ssize_t bcm477x_hub_read(char __user *buf, size_t count)
{
	unsigned int copied;
	int ret;

	guard(mutex)(&hub_to_lock);
	ret = kfifo_to_user(&hub_to_daemon, buf, count, &copied);

	return ret ? ret : copied;
}

__poll_t bcm477x_hub_poll(struct file *file, poll_table *wait)
{
	poll_wait(file, &hub_to_wait, wait);

	return kfifo_is_empty(&hub_to_daemon) ? 0 : EPOLLIN | EPOLLRDNORM;
}

static void hub_deliver(const u8 *data, size_t len)
{
	scoped_guard(mutex, &hub_lock) {
		if (hub_cb && hub_cb->on_packet) {
			hub_cb->on_packet(hub_cb_priv, data, len);
			return;
		}
	}

	scoped_guard(mutex, &hub_from_lock) {
		/* all or nothing, the reader frames on the content */
		if (kfifo_avail(&hub_from_chip) < len) {
			pr_err_ratelimited("bcm477x: sensor data overrun\n");
			return;
		}
		kfifo_in(&hub_from_chip, data, len);
	}
	wake_up_interruptible(&hub_from_wait);

	guard(mutex)(&hub_lock);
	if (hub_cb && hub_cb->on_packet_alarm)
		hub_cb->on_packet_alarm(hub_cb_priv);
}

/*
 * A call is its number and the length of its arguments, one byte each or two
 * with the top bit of the first set. Returns the next call, NULL at a
 * malformed one.
 */
static const u8 *hub_next_call(const u8 *p, const u8 *end, unsigned int *id,
			       const u8 **args, size_t *args_len)
{
	unsigned int field[2];
	int i;

	for (i = 0; i < 2; i++) {
		if (p >= end)
			return NULL;
		field[i] = *p++;
		if (field[i] & 0x80) {
			if (p >= end)
				return NULL;
			field[i] = (field[i] & 0x7f) << 8 | *p++;
		}
	}
	if (field[1] > end - p)
		return NULL;

	*id = field[0];
	*args = p;
	*args_len = field[1];

	return p + field[1];
}

/* Hands the sensor data of a message to the driver; true if it had any */
static bool hub_take_message(const u8 *msg, size_t len)
{
	const u8 *p, *end, *next, *args;
	unsigned int flags, size, id, bit;
	size_t args_len;
	bool sensor = false;
	u8 crc;

	if (len < MSG_MIN_LEN)
		return false;

	/* the sequence number is not covered, the nibbles come swapped */
	crc = crc8(hub_crc_table, msg + 1, len - 2, 0);
	if ((u8)(crc << 4 | crc >> 4) != msg[len - 1])
		return false;

	size = msg[1];
	flags = msg[2];
	p = msg + 3;
	end = msg + len - 1;

	for (bit = 0; bit < 16; bit++) {
		if (!(flags & BIT(bit)))
			continue;
		if (p >= end)
			return false;
		if (bit == FLAG_SIZE_EXTENDED)
			size |= *p << 8;
		else if (bit == FLAG_EXTENDED)
			flags |= *p << 8;
		p++;
	}

	if (size != end - p || flags & BIT(FLAG_INTERNAL))
		return false;

	/* only take apart a payload that parses as a whole */
	for (next = p; next < end; ) {
		next = hub_next_call(next, end, &id, &args, &args_len);
		if (!next)
			return false;
	}

	while (p < end) {
		p = hub_next_call(p, end, &id, &args, &args_len);
		if (id != RPC_SENSOR_RESPONSE || args_len < 2)
			continue;
		sensor = true;
		hub_deliver(args + 2, min_t(size_t, get_unaligned_le16(args),
					    args_len - 2));
	}

	return sensor;
}

/* Pass on what was held back and look for the next frame */
static void hub_release(struct bcm477x_deframer *d, bcm477x_forward_t forward,
			void *ctx)
{
	if (d->raw_len)
		forward(ctx, d->raw, d->raw_len);
	d->raw_len = 0;
	d->state = FRAME_OUTSIDE;
}

static void hub_add(struct bcm477x_deframer *d, u8 byte)
{
	if (d->msg_len < sizeof(d->msg))
		d->msg[d->msg_len] = byte;
	d->msg_len++;
}

/*
 * Forward the stream of the chip without the messages that carry sensor data.
 * A frame is held back until its end shows what it is; everything else goes
 * through unchanged.
 */
void bcm477x_hub_rx(struct bcm477x_deframer *d, const u8 *data, size_t len,
		    bcm477x_forward_t forward, void *ctx)
{
	size_t plain = 0;	/* start of the bytes outside any frame */
	size_t i;
	u8 c;

	for (i = 0; i < len; i++) {
		c = data[i];

		if (d->state == FRAME_OUTSIDE) {
			if (c != FRAME_ESC)
				continue;
			if (i > plain)
				forward(ctx, data + plain, i - plain);
			d->raw[0] = c;
			d->raw_len = 1;
			d->state = FRAME_START;
			continue;
		}

		d->raw[d->raw_len++] = c;

		switch (d->state) {
		case FRAME_START:
			if (c == FRAME_SOP) {
				d->msg_len = 0;
				d->state = FRAME_INSIDE;
			} else if (c != FRAME_ESC) {
				hub_release(d, forward, ctx);
				plain = i + 1;
			}
			break;
		case FRAME_INSIDE:
			if (c == FRAME_ESC)
				d->state = FRAME_ESCAPE;
			else if (c != FRAME_XON && c != FRAME_XOFF)
				hub_add(d, c);
			break;
		case FRAME_ESCAPE:
			d->state = FRAME_INSIDE;
			if (c == FRAME_EOP) {
				if (d->msg_len <= sizeof(d->msg) &&
				    hub_take_message(d->msg, d->msg_len))
					d->raw_len = 0;
				hub_release(d, forward, ctx);
				plain = i + 1;
			} else if (c == FRAME_ESC_ESC) {
				hub_add(d, FRAME_ESC);
			} else if (c == FRAME_ESC_XON) {
				hub_add(d, FRAME_XON);
			} else if (c == FRAME_ESC_XOFF) {
				hub_add(d, FRAME_XOFF);
			} else if (c == FRAME_SOP) {
				/* the end was lost, a new frame begins */
				forward(ctx, d->raw, d->raw_len - 2);
				d->raw[0] = FRAME_ESC;
				d->raw[1] = FRAME_SOP;
				d->raw_len = 2;
				d->msg_len = 0;
			} else if (c == FRAME_ESC) {
				/* this one may start the next frame */
				forward(ctx, d->raw, d->raw_len - 1);
				d->raw[0] = FRAME_ESC;
				d->raw_len = 1;
				d->state = FRAME_START;
			} else {
				hub_release(d, forward, ctx);
				plain = i + 1;
			}
			break;
		default:
			break;
		}

		/* too long to be a message */
		if (d->raw_len == sizeof(d->raw)) {
			hub_release(d, forward, ctx);
			plain = i + 1;
		}
	}

	if (d->state == FRAME_OUTSIDE && len > plain)
		forward(ctx, data + plain, len - plain);
}

static int __init bcm477x_hub_init(void)
{
	crc8_populate_msb(hub_crc_table, MSG_CRC_POLY);

	return 0;
}
subsys_initcall(bcm477x_hub_init);
