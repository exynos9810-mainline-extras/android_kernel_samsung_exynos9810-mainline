/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_SOC_EXYNOS9810_CPUFREQ_H
#define __LINUX_SOC_EXYNOS9810_CPUFREQ_H

#include <linux/types.h>

/* True while the big cluster may run faster with some of its cores off. */
bool exynos9810_cpufreq_can_boost(void);

#if IS_ENABLED(CONFIG_ARM_EXYNOS9810_BOOST)
/* Keep all big cores on, and do not switch any, until released. */
void exynos9810_boost_hold(void);
void exynos9810_boost_release(void);
#else
static inline void exynos9810_boost_hold(void) { }
static inline void exynos9810_boost_release(void) { }
#endif

#endif
