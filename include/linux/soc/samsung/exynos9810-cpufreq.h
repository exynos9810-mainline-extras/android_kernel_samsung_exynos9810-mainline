/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_SOC_EXYNOS9810_CPUFREQ_H
#define __LINUX_SOC_EXYNOS9810_CPUFREQ_H

#include <linux/types.h>

/* True while the big cluster may run faster with some of its cores off. */
bool exynos9810_cpufreq_can_boost(void);

#endif
