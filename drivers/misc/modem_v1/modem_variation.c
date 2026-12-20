// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2010 Samsung Electronics.
 *
 * Only the Shannon 360 AP modem on the shared memory link is supported.
 */

#include "modem_variation.h"

int call_modem_init_func(struct modem_ctl *mc, struct modem_data *pdata)
{
	if (pdata->modem_type != SEC_SS310AP)
		return -ENOTSUPP;

	return ss310ap_init_modemctl_device(mc, pdata);
}

struct link_device *call_link_init_func(struct platform_device *pdev,
					enum modem_link link_type)
{
	if (link_type != LINKDEV_SHMEM)
		return NULL;

	return shmem_create_link_device(pdev);
}
