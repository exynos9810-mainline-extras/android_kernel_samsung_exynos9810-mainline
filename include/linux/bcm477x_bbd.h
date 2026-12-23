/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Sensor hub channel of the Broadcom BCM477x, for the driver of the sensors
 * that hang off the chip.
 */
#ifndef _LINUX_BCM477X_BBD_H
#define _LINUX_BCM477X_BBD_H

#include <linux/types.h>

struct device;

bool bcm477x_ready(void);

/* a device below /sys/class/sec, -EPROBE_DEFER while the chip is not there */
struct device *bcm477x_sec_device_create(void *drvdata, const char *name);

/* what the daemon reports on /dev/bbd_control */
#define ESW_CTRL_CRASHED	"ESW:CRASHED"
#define BBD_CTRL_GPS_ON		"GPSD:CORE_ON"
#define BBD_CTRL_GPS_OFF	"GPSD:CORE_OFF"
#define BBD_CTRL_LHD_STOP	"LHD:STOP"

#define BBD_MAX_DATA_SIZE	4096

/* Largest packet the daemon takes in either direction */
#define BBD_MAX_PACKET		1022

typedef struct {
	/* sensor bytes from the hub; preferred over the alarm below when set */
	int (*on_packet)(void *priv, const char *buf, size_t size);
	/* a sensor packet is waiting in bbd_pull_packet() */
	int (*on_packet_alarm)(void *priv);
	/* a message of the daemon that the transport has no use for */
	int (*on_control)(void *priv, const char *msg);
	/* the hub firmware has started or stopped */
	int (*on_mcu_ready)(void *priv, bool ready);
	/* the chip is about to be reset */
	int (*on_mcu_reset)(void *priv, bool no_response);
} bbd_callbacks;

void bbd_register(void *priv, const bbd_callbacks *cb);
ssize_t bbd_send_packet(const unsigned char *buf, size_t size);
ssize_t bbd_pull_packet(unsigned char *buf, size_t size, unsigned int timeout_ms);
int bbd_mcu_reset(bool no_response);

#endif
