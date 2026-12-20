/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Exynos9810 modem (CP) power and reset control
 */
#ifndef __LINUX_SOC_SAMSUNG_EXYNOS9810_CP_H
#define __LINUX_SOC_SAMSUNG_EXYNOS9810_CP_H

#include <linux/errno.h>
#include <linux/types.h>

/* SMC function of the secure monitor for CP boot control, and its commands */
#define EXYNOS9810_CP_SMC_ID		0x82000700
#define EXYNOS9810_CP_SMC_CLK_ID	0x82001011
#define EXYNOS9810_CP_SSS_CLK_ENABLE	0
#define EXYNOS9810_CP_SSS_CLK_DISABLE	1

#if IS_ENABLED(CONFIG_EXYNOS9810_CP)
int exynos9810_cp_smc(unsigned long cmd, unsigned long a1, unsigned long a2,
		      unsigned long a3);
int exynos9810_cp_init(void);
int exynos9810_cp_status(void);
int exynos9810_cp_reset_assert(void);
int exynos9810_cp_reset_release(void);
int exynos9810_cp_active_clear(void);
int exynos9810_cp_reset_req_clear(void);
int exynos9810_cp_enable_dump_pc_no_pg(void);
int exynos9810_cp_disable_dump_pc_no_pg(void);
#else
static inline int exynos9810_cp_smc(unsigned long cmd, unsigned long a1,
				    unsigned long a2, unsigned long a3)
{ return -ENODEV; }
static inline int exynos9810_cp_init(void) { return -ENODEV; }
static inline int exynos9810_cp_status(void) { return -ENODEV; }
static inline int exynos9810_cp_reset_assert(void) { return -ENODEV; }
static inline int exynos9810_cp_reset_release(void) { return -ENODEV; }
static inline int exynos9810_cp_active_clear(void) { return -ENODEV; }
static inline int exynos9810_cp_reset_req_clear(void) { return -ENODEV; }
static inline int exynos9810_cp_enable_dump_pc_no_pg(void) { return -ENODEV; }
static inline int exynos9810_cp_disable_dump_pc_no_pg(void) { return -ENODEV; }
#endif

#endif
