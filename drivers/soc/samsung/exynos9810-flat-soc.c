// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos9810: register the children of the "soc" node directly under the
 * platform root.
 *
 * The vendor 4.9 kernel had a flat devicetree, so every peripheral showed up
 * as /sys/devices/platform/<addr>.<name>. Android's ueventd derives the
 * /dev/block/platform/<dev>/by-name symlinks (and the first-stage boot device
 * match) from that path, and the whole device/vendor configuration (fstab,
 * ueventd.rc, init rc files) uses "/dev/block/platform/11120000.ufs/...".
 * Keeping the "soc@0" simple-bus parent in the sysfs path would silently
 * break all of it, so populate the children with no parent device instead.
 */
#include <linux/init.h>
#include <linux/of.h>
#include <linux/of_platform.h>

static const struct of_device_id exynos9810_bus_match[] = {
	{ .compatible = "simple-bus", },
	{ .compatible = "simple-mfd", },
	{ .compatible = "arm,amba-bus", },
	{ /* sentinel */ }
};

static int __init exynos9810_flat_soc_init(void)
{
	struct device_node *soc;
	int ret;

	soc = of_find_compatible_node(NULL, NULL, "samsung,exynos9810-soc");
	if (!soc)
		return 0;

	ret = of_platform_populate(soc, exynos9810_bus_match, NULL, NULL);
	of_node_put(soc);
	if (ret)
		pr_err("exynos9810-flat-soc: populate failed: %d\n", ret);
	return ret;
}
arch_initcall_sync(exynos9810_flat_soc_init);
