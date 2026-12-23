// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos9810 shared memory of the modem (CP)
 *
 * The CP shares one reserved region with the AP: its images, the VSS voice
 * firmware, the IPC rings of the link device, the zero copy area and the VSS
 * parameters. The layout is described by the device tree.
 *
 * Copyright (C) 2014 Samsung Electronics Co.Ltd
 *
 * The device tree binding (memory-region plus the size/offset properties), the
 * consistency checks of the layout and the VSS mappings follow the
 * exynos9810-shmem driver of the android-mainline-exynos9810 tree by
 * Mathias Gluszczynski (kraZey) <admin@krazey.de>. The security parameter
 * helpers and the CP RAM log device come from the Samsung 4.9 shm_ipc.c.
 */

#include <linux/device.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/io.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/platform_device.h>
#include <linux/shm_ipc.h>
#include <linux/string.h>
#include <linux/uaccess.h>

struct shm_plat_data {
	phys_addr_t base;
	size_t size;
	u32 cp_size;
	u32 vss_size;
	u32 vparam_size;
	u32 ipc_off;
	u32 ipc_size;
	u32 zmb_off;
	u32 zmb_size;
	void __iomem *v_boot;
	void __iomem *v_ipc;
	void __iomem *v_zmb;
	void __iomem *v_vss;
	void __iomem *v_vparam;

	/* RAM log of the CP */
	phys_addr_t cplog_base;
	size_t cplog_size;
	void __iomem *v_cplog;
	int cplog_on;
	struct miscdevice mdev;
	bool ready;
	bool use_cp_memory_map;
};

static struct shm_plat_data pdata;

unsigned long shm_get_phys_base(void)
{
	return pdata.ready ? pdata.base : 0;
}
EXPORT_SYMBOL_GPL(shm_get_phys_base);

unsigned int shm_get_phys_size(void)
{
	return pdata.ready ? pdata.size : 0;
}
EXPORT_SYMBOL_GPL(shm_get_phys_size);

/* The boot region holds everything below the IPC rings: images and VSS. */
unsigned int shm_get_boot_size(void)
{
	return pdata.ipc_off;
}
EXPORT_SYMBOL_GPL(shm_get_boot_size);

unsigned int shm_get_cp_size(void)
{
	return pdata.cp_size;
}
EXPORT_SYMBOL_GPL(shm_get_cp_size);

unsigned int shm_get_ipc_rgn_offset(void)
{
	return pdata.ipc_off;
}
EXPORT_SYMBOL_GPL(shm_get_ipc_rgn_offset);

unsigned int shm_get_ipc_rgn_size(void)
{
	return pdata.ipc_size;
}
EXPORT_SYMBOL_GPL(shm_get_ipc_rgn_size);

bool shm_get_use_cp_memory_map_flag(void)
{
	return pdata.use_cp_memory_map;
}
EXPORT_SYMBOL_GPL(shm_get_use_cp_memory_map_flag);

unsigned int shm_get_zmb_size(void)
{
	return pdata.zmb_size;
}
EXPORT_SYMBOL_GPL(shm_get_zmb_size);

unsigned long shm_get_vss_base(void)
{
	return pdata.ready ? pdata.base + pdata.cp_size : 0;
}
EXPORT_SYMBOL_GPL(shm_get_vss_base);

unsigned int shm_get_vss_size(void)
{
	return pdata.vss_size;
}
EXPORT_SYMBOL_GPL(shm_get_vss_size);

unsigned long shm_get_vparam_base(void)
{
	return pdata.ready ? pdata.base + pdata.zmb_off + pdata.zmb_size : 0;
}
EXPORT_SYMBOL_GPL(shm_get_vparam_base);

unsigned int shm_get_vparam_size(void)
{
	return pdata.vparam_size;
}
EXPORT_SYMBOL_GPL(shm_get_vparam_size);

unsigned long shm_get_cplog_base(void)
{
	return pdata.cplog_base;
}
EXPORT_SYMBOL_GPL(shm_get_cplog_base);

unsigned int shm_get_cplog_size(void)
{
	return pdata.cplog_size;
}
EXPORT_SYMBOL_GPL(shm_get_cplog_size);

int shm_get_cplog_flag(void)
{
	return pdata.cplog_on;
}
EXPORT_SYMBOL_GPL(shm_get_cplog_flag);

/* What the secure monitor wants to know before it boots / dumps the CP */
int shm_get_security_param3(unsigned long mode, u32 main_size,
			    unsigned long *param)
{
	switch (mode) {
	case 0: /* CP_BOOT_MODE_NORMAL */
		*param = main_size;
		return 0;
	case 1: /* CP_BOOT_MODE_DUMP */
		*param = pdata.base + pdata.ipc_off;
		return 0;
	case 2: /* CP_BOOT_RE_INIT */
		*param = 0;
		return 0;
	}

	pr_info("%s: Invalid sec_mode(%lu)\n", __func__, mode);
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(shm_get_security_param3);

int shm_get_security_param2(unsigned long mode, u32 bl_size,
			    unsigned long *param)
{
	switch (mode) {
	case 0: /* CP_BOOT_MODE_NORMAL */
	case 1: /* CP_BOOT_MODE_DUMP */
		*param = bl_size;
		return 0;
	case 2: /* CP_BOOT_RE_INIT */
		*param = 0;
		return 0;
	}

	pr_info("%s: Invalid sec_mode(%lu)\n", __func__, mode);
	return -EINVAL;
}
EXPORT_SYMBOL_GPL(shm_get_security_param2);

void __iomem *shm_request_region(unsigned long sh_addr, unsigned int size)
{
	if (!sh_addr || !size)
		return NULL;

	return ioremap_wc(sh_addr, size);
}
EXPORT_SYMBOL_GPL(shm_request_region);

void shm_release_region(void __iomem *v_addr)
{
	iounmap(v_addr);
}
EXPORT_SYMBOL_GPL(shm_release_region);

void __iomem *shm_get_boot_region(void)
{
	if (!pdata.v_boot)
		pdata.v_boot = shm_request_region(pdata.base, pdata.ipc_off);
	return pdata.v_boot;
}
EXPORT_SYMBOL_GPL(shm_get_boot_region);

void __iomem *shm_get_ipc_region(void)
{
	if (!pdata.v_ipc)
		pdata.v_ipc = shm_request_region(pdata.base + pdata.ipc_off,
						 pdata.ipc_size);
	return pdata.v_ipc;
}
EXPORT_SYMBOL_GPL(shm_get_ipc_region);

void __iomem *shm_get_zmb_region(void)
{
	if (!pdata.v_zmb)
		pdata.v_zmb = shm_request_region(pdata.base + pdata.zmb_off,
						 pdata.zmb_size);
	return pdata.v_zmb;
}
EXPORT_SYMBOL_GPL(shm_get_zmb_region);

void __iomem *shm_get_vss_region(void)
{
	if (!pdata.v_vss)
		pdata.v_vss = shm_request_region(pdata.base + pdata.cp_size,
						 pdata.vss_size);
	return pdata.v_vss;
}
EXPORT_SYMBOL_GPL(shm_get_vss_region);

void __iomem *shm_get_vparam_region(void)
{
	if (!pdata.v_vparam)
		pdata.v_vparam = shm_request_region(shm_get_vparam_base(),
						    pdata.vparam_size);
	return pdata.v_vparam;
}
EXPORT_SYMBOL_GPL(shm_get_vparam_region);

void __iomem *shm_get_cplog_region(void)
{
	if (!pdata.v_cplog)
		pdata.v_cplog = shm_request_region(pdata.cplog_base,
						   pdata.cplog_size);
	return pdata.v_cplog;
}
EXPORT_SYMBOL_GPL(shm_get_cplog_region);

/* "androidboot.cp_reserved_mem=on" tells the CP to dump its RAM log */
static int __init cp_reserved_mem_setup(char *str)
{
	if (!strcmp(str, "ON") || !strcmp(str, "on"))
		pdata.cplog_on = 1;
	return 1;
}
__setup("androidboot.cp_reserved_mem=", cp_reserved_mem_setup);

/* /dev/ramdump_memshare: read the CP RAM log */
static ssize_t memshare_read(struct file *filep, char __user *buf,
			     size_t count, loff_t *pos)
{
	void __iomem *log = shm_get_cplog_region();
	size_t left;

	if (!log || *pos < 0 || *pos >= pdata.cplog_size)
		return 0;

	left = pdata.cplog_size - *pos;
	count = min(count, left);
	count = min_t(size_t, count, SZ_1M);

	if (copy_to_user(buf, (void __force *)log + *pos, count))
		return -EFAULT;

	*pos += count;
	return count;
}

static const struct file_operations memshare_file_ops = {
	.owner = THIS_MODULE,
	.read = memshare_read,
};

static int shm_read_u32(struct device *dev, const char *name, u32 *value)
{
	int ret = of_property_read_u32(dev->of_node, name, value);

	if (ret)
		dev_err(dev, "missing %s property\n", name);
	return ret;
}

/*
 * The boot image of the CP carries a table that describes how the CP wants the
 * region split: at offset 0x200 (the TOC) + 0xa0, with the layout below. The
 * bootloader leaves the start of the image in the region.
 */
#define CP_MEMMAP_OFFSET	(0x200 + 0xa0)
#define CP_MEMMAP_MAX_BINS	5

struct cp_memmap_bin {
	u32 tag;
	u32 addr;
	u32 size;
};

struct cp_memmap {
	u32 id_ver;
	u32 dram_size;
	u32 ext_mem_size;
	u32 bin_count;
	struct cp_memmap_bin bin[CP_MEMMAP_MAX_BINS];
	u32 guard;
};

#define CP_MEMMAP_ID(ver)	(((u32)'M' << 24) | ((u32)'E' << 16) | ((u32)'M' << 8) | (ver))
#define CP_MEMMAP_TAG(a, b, c)	(((u32)(a) << 16) | ((u32)(b) << 8) | (u32)(c))

static bool shm_memmap_valid(const struct cp_memmap *map)
{
	u32 i;

	if ((map->id_ver >> 8) != (CP_MEMMAP_ID(0) >> 8))
		return false;
	if (!map->bin_count || map->bin_count > CP_MEMMAP_MAX_BINS)
		return false;
	/* the bins follow each other */
	for (i = 1; i < map->bin_count; i++)
		if (map->bin[i - 1].addr + map->bin[i - 1].size != map->bin[i].addr)
			return false;
	return true;
}

/* Take the layout from the memory map of the CP image, if there is one. */
static void shm_read_memmap(struct device *dev)
{
	struct cp_memmap map;
	void __iomem *v = shm_request_region(pdata.base, PAGE_SIZE);
	u32 i;

	if (!v)
		return;
	memcpy_fromio(&map, v + CP_MEMMAP_OFFSET, sizeof(map));
	iounmap(v);

	dev_info(dev, "CP memory map id %#x bins %u\n", map.id_ver, map.bin_count);
	if (!shm_memmap_valid(&map))
		return;

	pdata.use_cp_memory_map = true;
	pdata.cp_size = map.dram_size;
	for (i = 0; i < map.bin_count; i++) {
		u32 tag = map.bin[i].tag & 0xffffff;

		if (tag == CP_MEMMAP_TAG('I', 'P', 'C')) {
			pdata.ipc_off = map.bin[i].addr;
			pdata.ipc_size = map.bin[i].size;
		} else if (tag == CP_MEMMAP_TAG('V', 'S', 'S')) {
			pdata.vss_size = map.bin[i].size;
		} else if (tag == CP_MEMMAP_TAG('V', 'P', 'A')) {
			pdata.vparam_size = map.bin[i].size;
		} else if (tag == CP_MEMMAP_TAG('Z', 'M', 'C')) {
			pdata.zmb_off = map.bin[i].addr;
			pdata.zmb_size = map.bin[i].size;
		}
	}
	dev_info(dev, "layout taken from the CP memory map\n");
}

static int shm_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct device_node *np;
	struct reserved_mem *rmem;
	u64 vparam_off;
	int ret;

	np = of_parse_phandle(dev->of_node, "memory-region", 0);
	if (!np)
		return dev_err_probe(dev, -EINVAL, "missing memory-region\n");
	rmem = of_reserved_mem_lookup(np);
	of_node_put(np);
	if (!rmem)
		return dev_err_probe(dev, -EPROBE_DEFER,
				     "reserved memory not ready\n");

	ret = shm_read_u32(dev, "samsung,cp-size", &pdata.cp_size);
	ret |= shm_read_u32(dev, "samsung,vss-size", &pdata.vss_size);
	ret |= shm_read_u32(dev, "samsung,ipc-offset", &pdata.ipc_off);
	ret |= shm_read_u32(dev, "samsung,ipc-size", &pdata.ipc_size);
	ret |= shm_read_u32(dev, "samsung,zmb-offset", &pdata.zmb_off);
	ret |= shm_read_u32(dev, "samsung,zmb-size", &pdata.zmb_size);
	ret |= shm_read_u32(dev, "samsung,vparam-size", &pdata.vparam_size);
	if (ret)
		return -EINVAL;

	pdata.base = rmem->base;
	pdata.size = rmem->size;

	shm_read_memmap(dev);

	if (pdata.ipc_off != pdata.cp_size + pdata.vss_size)
		return dev_err_probe(dev, -EINVAL,
				     "VSS does not end at the IPC boundary\n");
	if (pdata.zmb_off != pdata.ipc_off + pdata.ipc_size)
		return dev_err_probe(dev, -EINVAL,
				     "IPC does not end at the ZMB boundary\n");

	vparam_off = (u64)pdata.zmb_off + pdata.zmb_size;
	if (vparam_off + pdata.vparam_size > rmem->size)
		return dev_err_probe(dev, -EINVAL,
				     "layout exceeds the reserved region\n");

	/* optional RAM log region of the CP */
	np = of_parse_phandle(dev->of_node, "memory-region", 1);
	if (np) {
		rmem = of_reserved_mem_lookup(np);
		of_node_put(np);
		if (rmem) {
			pdata.cplog_base = rmem->base;
			pdata.cplog_size = rmem->size;
		}
	}

	if (pdata.cplog_size) {
		pdata.mdev.minor = MISC_DYNAMIC_MINOR;
		pdata.mdev.name = "ramdump_memshare";
		pdata.mdev.fops = &memshare_file_ops;
		pdata.mdev.parent = dev;
		ret = misc_register(&pdata.mdev);
		if (ret)
			dev_warn(dev, "memshare device failed: %d\n", ret);
	}

	pdata.ready = true;
	dev_info(dev, "%pa+%#zx: cp %#x vss %#x ipc %#x+%#x zmb %#x+%#x vparam %#x cplog %#zx(%s)\n",
		 &pdata.base, pdata.size, pdata.cp_size, pdata.vss_size,
		 pdata.ipc_off, pdata.ipc_size, pdata.zmb_off, pdata.zmb_size,
		 pdata.vparam_size, pdata.cplog_size,
		 pdata.cplog_on ? "on" : "off");

	return 0;
}

static const struct of_device_id shm_of_match[] = {
	{ .compatible = "samsung,exynos9810-shmem" },
	{ }
};
MODULE_DEVICE_TABLE(of, shm_of_match);

static struct platform_driver shm_driver = {
	.probe = shm_probe,
	.driver = {
		.name = "exynos9810-shmem",
		.of_match_table = shm_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(shm_driver);

MODULE_DESCRIPTION("Exynos9810 modem shared memory");
MODULE_LICENSE("GPL");
