/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright (C) 2010 Samsung Electronics.
 */
#ifndef __MODEM_VARIATION_H__
#define __MODEM_VARIATION_H__

#include "modem_prj.h"

int ss310ap_init_modemctl_device(struct modem_ctl *mc,
				 struct modem_data *pdata);
struct link_device *shmem_create_link_device(struct platform_device *pdev);

int call_modem_init_func(struct modem_ctl *mc, struct modem_data *pdata);

struct link_device *call_link_init_func(struct platform_device *pdev,
					enum modem_link link_type);

#endif
