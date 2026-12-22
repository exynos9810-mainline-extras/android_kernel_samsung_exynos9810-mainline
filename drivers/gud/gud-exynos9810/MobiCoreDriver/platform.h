/*
 * Copyright (c) 2013-2018 TRUSTONIC LIMITED
 * All Rights Reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */
/*
 * Header file of MobiCore Driver Kernel Module Platform
 * specific structures
 *
 * Internal structures of the McDrvModule
 *
 * Header file the MobiCore Driver Kernel Module,
 * its internal structures and defines.
 */
#ifndef _MC_DRV_PLATFORM_H_
#define _MC_DRV_PLATFORM_H_

/*
 * Exynos 9810 (Galaxy S9/S9+) only. The SSIQ interrupt comes from the
 * "samsung,exynos-tee" devicetree node (SPI 233), not from a constant.
 */
#define IRQ_SPI(x)      (x + 32)

#define TBASE_CORE_SWITCHER

#define COUNT_OF_CPUS 8

/*
 * Values of MPIDR regs. On Cortex A55, bit 24 is used to differentiate
 * between different MPIDR format, so the whole MPIDR must be transmitted.
 */
#define CPU_IDS {0x81000000, 0x81000100, 0x81000200, 0x81000300, 0x80000100,\
		0x80000101, 0x80000102, 0x80000103}

/*
 * Start the TEE when mcDriverDaemon connects to /dev/mobicore rather than at
 * probe time: the secure OS needs a few seconds after boot before it accepts
 * the INIT fastcall.
 */
#define MC_DELAYED_TEE_START

/* Enable Fastcall worker thread */
#define MC_FASTCALL_WORKER_THREAD

/* Secure OS boost core numbers */
#define DEFAULT_LITTLE_CORE		0
#define NONBOOT_LITTLE_CORE		1
#define DEFAULT_BIG_CORE		4
#define MIGRATE_TARGET_CORE		DEFAULT_BIG_CORE

#define START_BIG_CORE			DEFAULT_BIG_CORE
#define END_BIG_CORE			7
#define START_LITTLE_CORE		DEFAULT_LITTLE_CORE
#define END_LITTLE_CORE			3

#define DEFAULT_SECOS_BOOST_TIME	5000
#define MAX_SECOS_BOOST_TIME		600000	/* 600 sec */

#endif /* _MC_DRV_PLATFORM_H_ */
