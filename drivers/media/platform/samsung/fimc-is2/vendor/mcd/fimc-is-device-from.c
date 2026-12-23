/*
 * driver for FIMC-IS FROM SPI
 *
 * The FROM holds the factory calibration of the rear cameras, which cannot be
 * recreated, so only the read commands are implemented.
 *
 * Copyright (c) 2011, Samsung Electronics. All rights reserved
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
 * or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
 * for more details.
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/spi/spi.h>

#include "fimc-is-core.h"
#include "fimc-is-regs.h"

int fimc_is_spi_read_status_bit(struct fimc_is_spi *spi, u8 *buf)
{
	unsigned char req_data;
	int ret;

	struct spi_transfer t_c;
	struct spi_transfer t_r;
	struct spi_message m;

	memset(&t_c, 0x00, sizeof(t_c));
	memset(&t_r, 0x00, sizeof(t_r));

	req_data = 0x05; /* read status cmd */

	t_c.tx_buf = &req_data;
	t_c.len = 1;

	t_r.rx_buf = buf;
	t_r.len = 1;

	spi_message_init(&m);
	spi_message_add_tail(&t_c, &m);
	spi_message_add_tail(&t_r, &m);

	ret = spi_sync(spi->device, &m);
	if (ret) {
		err("spi sync error - can't read data");
		return -EIO;
	} else {
		return 0;
	}
}

int fimc_is_spi_read_module_id(struct fimc_is_spi *spi, void *buf, u16 addr, size_t size)
{
	unsigned char req_data[4] = { 0x90,  };
	int ret;

	struct spi_transfer t_c;
	struct spi_transfer t_r;

	struct spi_message m;

	memset(&t_c, 0x00, sizeof(t_c));
	memset(&t_r, 0x00, sizeof(t_r));

	req_data[1] = (addr & 0xFF00) >> 8;
	req_data[2] = (addr & 0xFF);

	t_c.tx_buf = req_data;
	t_c.len = 4;

	t_r.rx_buf = buf;
	t_r.len = (u32)size;

	spi_message_init(&m);
	spi_message_add_tail(&t_c, &m);
	spi_message_add_tail(&t_r, &m);

	spi->device->max_speed_hz = 48000000;
	ret = spi_sync(spi->device, &m);
	if (ret) {
		err("spi sync error - can't read data");
		return -EIO;
	} else {
		return 0;
	}
}

MODULE_DESCRIPTION("FIMC-IS FROM SPI driver");
MODULE_LICENSE("GPL");
