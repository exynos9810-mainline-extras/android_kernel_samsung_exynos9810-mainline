/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_SOC_SAMSUNG_EXYNOS9810_BTS_H
#define __LINUX_SOC_SAMSUNG_EXYNOS9810_BTS_H

#include <linux/types.h>

enum exynos9810_bts_mfc {
	EXYNOS9810_BTS_MFC_NORMAL,
	EXYNOS9810_BTS_MFC_UHD,		/* more than 4K60 worth of decoding */
	EXYNOS9810_BTS_MFC_UHD_ENC60,	/* encoding 4K at 60 fps */
};

#ifdef CONFIG_EXYNOS9810_BTS
void exynos9810_bts_set_camera(bool on);
void exynos9810_bts_set_mfc(enum exynos9810_bts_mfc mfc);
#else
static inline void exynos9810_bts_set_camera(bool on) { }
static inline void exynos9810_bts_set_mfc(enum exynos9810_bts_mfc mfc) { }
#endif

#endif
