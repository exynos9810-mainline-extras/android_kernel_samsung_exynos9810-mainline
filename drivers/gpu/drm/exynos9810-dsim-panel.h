/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __EXYNOS9810_DSIM_PANEL_H__
#define __EXYNOS9810_DSIM_PANEL_H__

#include <linux/types.h>

struct device;
struct exynos9810_panel;

struct exynos9810_panel *exynos9810_panel_create(struct device *dev, void __iomem *dsim);
int exynos9810_panel_wake(struct exynos9810_panel *pan);
int exynos9810_panel_set_enabled(struct exynos9810_panel *pan, bool enabled);

#endif
