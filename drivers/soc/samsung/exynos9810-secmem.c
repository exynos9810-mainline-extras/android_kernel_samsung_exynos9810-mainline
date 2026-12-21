// SPDX-License-Identifier: GPL-2.0
/*
 * Secure memory helper for the Exynos 9810 (ported from Samsung's 4.9
 * drivers/soc/samsung/secmem.c, minus the ION plumbing).
 *
 * Samsung's secure-world client libraries (the iris TLC, the DRM
 * plug-ins) open /dev/s5p-smem to learn the physical address behind a
 * buffer they hold as a dma-buf fd, which they then hand to a trustlet.
 * The 4.9 ABI is kept as-is so the stock binaries work unmodified.
 *
 * Copyright (c) 2015 Samsung Electronics Co., Ltd.
 */

#include <linux/arm-smccc.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/platform_device.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define SMC_DRM_VIDEO_PROC		0x81000007

#define DRM_PROT_VER_BUFFER_BASED_PROT	1

struct secfd_info {
	int		fd;
	unsigned long	phys;
};

#define SECMEM_IOC_SET_DRM_ONOFF	_IOWR('S', 2, int)
#define SECMEM_IOC_GET_DRM_ONOFF	_IOWR('S', 3, int)
#define SECMEM_IOC_GET_CRYPTO_LOCK	_IOR('S', 4, int)
#define SECMEM_IOC_RELEASE_CRYPTO_LOCK	_IOR('S', 5, int)
#define SECMEM_IOC_GET_FD_PHYS_ADDR	_IOWR('S', 8, struct secfd_info)
#define SECMEM_IOC_SET_TZPC		_IOWR('S', 11, int[2])
#define SECMEM_IOC_SET_VIDEO_EXT_PROC	_IOWR('S', 13, int)
#define SECMEM_IOC_GET_DRM_PROT_VER	_IOWR('S', 14, int)

struct secmem {
	struct miscdevice	misc;
	struct device		*dev;
	struct mutex		lock;		/* drm_onoff, instance_count */
	struct mutex		smc_lock;
	bool			drm_onoff;
	unsigned int		instance_count;
};

struct secmem_file {
	struct secmem	*sm;
	bool		drm_enabled;
};

static int secmem_drm_enable_locked(struct secmem_file *sf, bool enable)
{
	struct secmem *sm = sf->sm;

	if (sm->drm_onoff == enable)
		return -EINVAL;

	sm->drm_onoff = enable;
	/* only the instance that enabled DRM may turn it off again */
	sf->drm_enabled = enable;
	return 0;
}

static int secmem_open(struct inode *inode, struct file *file)
{
	struct secmem *sm = container_of(file->private_data, struct secmem, misc);
	struct secmem_file *sf;

	sf = kzalloc(sizeof(*sf), GFP_KERNEL);
	if (!sf)
		return -ENOMEM;

	sf->sm = sm;
	file->private_data = sf;

	mutex_lock(&sm->lock);
	sm->instance_count++;
	mutex_unlock(&sm->lock);

	return 0;
}

static int secmem_release(struct inode *inode, struct file *file)
{
	struct secmem_file *sf = file->private_data;
	struct secmem *sm = sf->sm;

	/* the last user switches DRM off again if it had switched it on */
	mutex_lock(&sm->lock);
	if (!--sm->instance_count && sf->drm_enabled)
		secmem_drm_enable_locked(sf, false);
	mutex_unlock(&sm->lock);

	kfree(sf);
	return 0;
}

static int secmem_fd_to_phys(struct secmem *sm, struct secfd_info *info)
{
	struct dma_buf_attachment *attach;
	struct dma_buf *dmabuf;
	struct sg_table *sgt;
	int ret = 0;

	dmabuf = dma_buf_get(info->fd);
	if (IS_ERR(dmabuf))
		return PTR_ERR(dmabuf);

	attach = dma_buf_attach(dmabuf, sm->dev);
	if (IS_ERR(attach)) {
		ret = PTR_ERR(attach);
		goto put;
	}

	sgt = dma_buf_map_attachment_unlocked(attach, DMA_TO_DEVICE);
	if (IS_ERR(sgt)) {
		ret = PTR_ERR(sgt);
		goto detach;
	}

	info->phys = sg_phys(sgt->sgl);
	dma_buf_unmap_attachment_unlocked(attach, sgt, DMA_TO_DEVICE);
detach:
	dma_buf_detach(dmabuf, attach);
put:
	dma_buf_put(dmabuf);
	return ret;
}

static long secmem_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct secmem_file *sf = file->private_data;
	struct secmem *sm = sf->sm;
	void __user *uarg = (void __user *)arg;
	int val, ret;

	switch (cmd) {
	case SECMEM_IOC_GET_FD_PHYS_ADDR: {
		struct secfd_info info;

		if (copy_from_user(&info, uarg, sizeof(info)))
			return -EFAULT;
		ret = secmem_fd_to_phys(sm, &info);
		if (ret)
			return ret;
		if (copy_to_user(uarg, &info, sizeof(info)))
			return -EFAULT;
		return 0;
	}
	case SECMEM_IOC_GET_DRM_ONOFF:
		val = READ_ONCE(sm->drm_onoff);
		return copy_to_user(uarg, &val, sizeof(val)) ? -EFAULT : 0;
	case SECMEM_IOC_SET_DRM_ONOFF:
		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		mutex_lock(&sm->lock);
		if (sf->drm_enabled != !!val)
			secmem_drm_enable_locked(sf, !!val);
		mutex_unlock(&sm->lock);
		return 0;
	case SECMEM_IOC_SET_VIDEO_EXT_PROC: {
		struct arm_smccc_res res;

		if (copy_from_user(&val, uarg, sizeof(val)))
			return -EFAULT;
		mutex_lock(&sm->smc_lock);
		arm_smccc_smc(SMC_DRM_VIDEO_PROC, val, 0, 0, 0, 0, 0, 0, &res);
		mutex_unlock(&sm->smc_lock);
		if (res.a0) {
			dev_err(sm->dev, "video ext protection %d failed: %#lx\n",
				val, res.a0);
			return -ENOMEM;
		}
		return 0;
	}
	case SECMEM_IOC_GET_DRM_PROT_VER:
		val = DRM_PROT_VER_BUFFER_BASED_PROT;
		return copy_to_user(uarg, &val, sizeof(val)) ? -EFAULT : 0;
	/* accepted for compatibility, the 4.9 driver does nothing for them too */
	case SECMEM_IOC_GET_CRYPTO_LOCK:
	case SECMEM_IOC_RELEASE_CRYPTO_LOCK:
	case SECMEM_IOC_SET_TZPC:
		return 0;
	}

	return -ENOTTY;
}

static const struct file_operations secmem_fops = {
	.owner		= THIS_MODULE,
	.open		= secmem_open,
	.release	= secmem_release,
	.unlocked_ioctl	= secmem_ioctl,
	.compat_ioctl	= compat_ptr_ioctl,
};

static int secmem_probe(struct platform_device *pdev)
{
	struct secmem *sm;
	int ret;

	sm = devm_kzalloc(&pdev->dev, sizeof(*sm), GFP_KERNEL);
	if (!sm)
		return -ENOMEM;

	/* buffers can live anywhere in the 36-bit physical space */
	ret = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(64));
	if (ret)
		return ret;

	sm->dev = &pdev->dev;
	mutex_init(&sm->lock);
	mutex_init(&sm->smc_lock);
	sm->misc.minor = MISC_DYNAMIC_MINOR;
	sm->misc.name = "s5p-smem";
	sm->misc.fops = &secmem_fops;

	platform_set_drvdata(pdev, sm);
	return misc_register(&sm->misc);
}

static void secmem_remove(struct platform_device *pdev)
{
	misc_deregister(&((struct secmem *)platform_get_drvdata(pdev))->misc);
}

static const struct of_device_id secmem_of_match[] = {
	{ .compatible = "samsung,exynos9810-secmem" },
	{ }
};
MODULE_DEVICE_TABLE(of, secmem_of_match);

static struct platform_driver secmem_driver = {
	.probe	= secmem_probe,
	.remove	= secmem_remove,
	.driver	= {
		.name		= "exynos9810-secmem",
		.of_match_table	= secmem_of_match,
	},
};
builtin_platform_driver(secmem_driver);

MODULE_DESCRIPTION("Exynos 9810 secure memory helper (/dev/s5p-smem)");
MODULE_LICENSE("GPL");
