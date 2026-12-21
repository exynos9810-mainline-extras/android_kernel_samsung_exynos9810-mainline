/*
 * Samsung Exynos5 SoC series FIMC-IS driver
 *
 * exynos5 fimc-is core functions
 *
 * Copyright (c) 2011 Samsung Electronics Co., Ltd
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/module.h>
#include <linux/delay.h>
#include <linux/kernel.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <video/videonode.h>
#include <asm/cacheflush.h>
#include <linux/dma-buf.h>
#include <linux/dma-direct.h>
#include <linux/firmware.h>
#include <linux/dma-mapping.h>
#include <linux/scatterlist.h>
#include <linux/videodev2.h>
#include <linux/videodev2_exynos_camera.h>
#include <linux/vmalloc.h>
#include <linux/interrupt.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/pm_runtime.h>
#include <linux/dma-buf.h>

#include "fimc-is-core.h"
#include "fimc-is-cmd.h"
#include "fimc-is-regs.h"
#include "fimc-is-err.h"

/*
 * Buffers are mapped for the camera blocks through the SysMMUs: the DMA API of
 * the fimc-is device returns one contiguous range of device addresses for a
 * whole buffer. The 4.9 driver got there with ION and iovmm.
 */

/* fimc-is vb2 buffer operations */
static inline ulong fimc_is_vb2_plane_kvaddr(struct fimc_is_vb2_buf *vbuf, u32 plane)
{
	return (ulong)vb2_plane_vaddr(&vbuf->vb.vb2_buf, plane);
}

static inline ulong fimc_is_vb2_plane_cookie(struct fimc_is_vb2_buf *vbuf, u32 plane)
{
	return (ulong)vb2_plane_cookie(&vbuf->vb.vb2_buf, plane);
}

static dma_addr_t fimc_is_vb2_plane_dvaddr(struct fimc_is_vb2_buf *vbuf, u32 plane)
{
	return vb2_dma_contig_plane_dma_addr(&vbuf->vb.vb2_buf, plane);
}

static enum dma_data_direction fimc_is_vb2_dir(struct vb2_buffer *vb)
{
	return V4L2_TYPE_IS_OUTPUT(vb->type) ? DMA_TO_DEVICE : DMA_FROM_DEVICE;
}

/* hand a plane to the device / take it back, as far as the CPU caches go */
static void fimc_is_vb2_plane_prepare(struct fimc_is_vb2_buf *vbuf, u32 plane, bool exact)
{
	struct vb2_buffer *vb = &vbuf->vb.vb2_buf;

	/* skip meta plane */
	if (plane == vb->num_planes - 1 || !vb->planes[plane].dbuf)
		return;

	dma_buf_end_cpu_access(vb->planes[plane].dbuf, fimc_is_vb2_dir(vb));
}

static void fimc_is_vb2_plane_finish(struct fimc_is_vb2_buf *vbuf, u32 plane, bool exact)
{
	struct vb2_buffer *vb = &vbuf->vb.vb2_buf;

	/* skip meta plane */
	if (plane == vb->num_planes - 1 || !vb->planes[plane].dbuf)
		return;

	dma_buf_begin_cpu_access(vb->planes[plane].dbuf, fimc_is_vb2_dir(vb));
}

static void fimc_is_vb2_buf_prepare(struct fimc_is_vb2_buf *vbuf, bool exact)
{
	u32 plane, spare = vbuf->vb.vb2_buf.num_planes - 1;

	for (plane = 0; plane < spare; plane++)
		fimc_is_vb2_plane_prepare(vbuf, plane, exact);
}

static void fimc_is_vb2_buf_finish(struct fimc_is_vb2_buf *vbuf, bool exact)
{
	u32 plane, spare = vbuf->vb.vb2_buf.num_planes - 1;

	for (plane = 0; plane < spare; plane++)
		fimc_is_vb2_plane_finish(vbuf, plane, exact);

	clear_bit(FIMC_IS_VBUF_CACHE_INVALIDATE, &vbuf->cache_state);
}

static dma_addr_t fimc_is_bufcon_map(struct fimc_is_vb2_buf *vbuf, struct device *dev,
				     int idx, struct dma_buf *dmabuf)
{
	vbuf->bufs[idx] = dmabuf;

	vbuf->attachment[idx] = dma_buf_attach(dmabuf, dev);
	if (IS_ERR(vbuf->attachment[idx])) {
		pr_err("%s: Failed to dma_buf_attach %d\n", __func__, idx);
		goto err_attach;
	}

	vbuf->sgt[idx] = dma_buf_map_attachment_unlocked(vbuf->attachment[idx], DMA_BIDIRECTIONAL);
	if (IS_ERR(vbuf->sgt[idx])) {
		pr_err("%s: Failed to dma_buf_map_attachment %d\n", __func__, idx);
		goto err_map_dmabuf;
	}

	/* the DMA layer maps the buffer into one range of device addresses */
	if (vbuf->sgt[idx]->nents != 1 && sg_dma_len(vbuf->sgt[idx]->sgl) <
	    dmabuf->size) {
		pr_err("%s: buffer %d is not contiguous for the device\n", __func__, idx);
		goto err_contig;
	}

	vbuf->dva[idx] = sg_dma_address(vbuf->sgt[idx]->sgl);

	return vbuf->dva[idx];

err_contig:
	dma_buf_unmap_attachment_unlocked(vbuf->attachment[idx], vbuf->sgt[idx], DMA_BIDIRECTIONAL);
err_map_dmabuf:
	dma_buf_detach(dmabuf, vbuf->attachment[idx]);
err_attach:
	vbuf->bufs[idx] = NULL;

	return 0;
}

static void fimc_is_bufcon_unmap(struct fimc_is_vb2_buf *vbuf, int idx)
{
	if (!vbuf->bufs[idx])
		return;

	vbuf->dva[idx] = 0;

	dma_buf_unmap_attachment_unlocked(vbuf->attachment[idx], vbuf->sgt[idx], DMA_BIDIRECTIONAL);
	dma_buf_detach(vbuf->bufs[idx], vbuf->attachment[idx]);

	vbuf->bufs[idx] = NULL;
}

const struct fimc_is_vb2_buf_ops fimc_is_vb2_buf_ops_dma = {
	.plane_kvaddr	= fimc_is_vb2_plane_kvaddr,
	.plane_cookie	= fimc_is_vb2_plane_cookie,
	.plane_dvaddr	= fimc_is_vb2_plane_dvaddr,
	.plane_prepare	= fimc_is_vb2_plane_prepare,
	.plane_finish	= fimc_is_vb2_plane_finish,
	.buf_prepare	= fimc_is_vb2_buf_prepare,
	.buf_finish	= fimc_is_vb2_buf_finish,
	.bufcon_map	= fimc_is_bufcon_map,
	.bufcon_unmap	= fimc_is_bufcon_unmap,
};

/* fimc-is private buffer operations: pages mapped for the device and, on demand, the CPU */
static void fimc_is_dma_free(struct fimc_is_priv_buf *pbuf)
{
	struct fimc_is_mem_ctx *ctx = pbuf->ctx;
	unsigned int i;

	dma_unmap_sgtable(ctx->dev, pbuf->cookie.sgt, DMA_BIDIRECTIONAL, 0);
	sg_free_table(pbuf->cookie.sgt);
	kfree(pbuf->cookie.sgt);

	if (pbuf->kva)
		vunmap(pbuf->kva - pbuf->cookie.offset);

	for (i = 0; i < pbuf->num_pages; i++)
		__free_page(pbuf->pages[i]);
	kvfree(pbuf->pages);
	kfree(pbuf);
}

static ulong fimc_is_dma_kvaddr(struct fimc_is_priv_buf *pbuf)
{
	if (!pbuf)
		return 0;

	if (!pbuf->kva)
		pbuf->kva = vmap(pbuf->pages, pbuf->num_pages, VM_MAP, PAGE_KERNEL);

	return (ulong)pbuf->kva;
}

static dma_addr_t fimc_is_dma_dvaddr(struct fimc_is_priv_buf *pbuf)
{
	if (!pbuf || !pbuf->cookie.ioaddr)
		return -EINVAL;

	return pbuf->cookie.ioaddr;
}

static phys_addr_t fimc_is_dma_phaddr(struct fimc_is_priv_buf *pbuf)
{
	/* the pages are not physically contiguous */
	return 0;
}

static void fimc_is_dma_sync(struct fimc_is_priv_buf *pbuf, off_t offset, size_t size,
			     enum dma_data_direction dir, bool for_cpu)
{
	struct fimc_is_mem_ctx *ctx = pbuf->ctx;
	struct scatterlist *sg;
	size_t pos = 0;
	int i;

	FIMC_BUG_VOID((offset < 0) || (offset > pbuf->size));
	FIMC_BUG_VOID((offset + size) < size);
	FIMC_BUG_VOID((size > pbuf->size) || ((offset + size) > pbuf->size));

	for_each_sgtable_dma_sg(pbuf->cookie.sgt, sg, i) {
		size_t len = sg_dma_len(sg), from, to;

		if (pos + len <= offset) {
			pos += len;
			continue;
		}
		if (pos >= offset + size)
			break;

		from = offset > pos ? offset - pos : 0;
		to = min_t(size_t, len, offset + size - pos);
		if (for_cpu)
			dma_sync_single_range_for_cpu(ctx->dev, sg_dma_address(sg), from,
						      to - from, dir);
		else
			dma_sync_single_range_for_device(ctx->dev, sg_dma_address(sg), from,
							 to - from, dir);
		pos += len;
	}
}

static void fimc_is_dma_sync_for_device(struct fimc_is_priv_buf *pbuf, off_t offset,
					size_t size, enum dma_data_direction dir)
{
	fimc_is_dma_sync(pbuf, offset, size, dir, false);
}

static void fimc_is_dma_sync_for_cpu(struct fimc_is_priv_buf *pbuf, off_t offset,
				     size_t size, enum dma_data_direction dir)
{
	fimc_is_dma_sync(pbuf, offset, size, dir, true);
}

const struct fimc_is_priv_buf_ops fimc_is_priv_buf_ops_dma = {
	.free			= fimc_is_dma_free,
	.kvaddr			= fimc_is_dma_kvaddr,
	.dvaddr			= fimc_is_dma_dvaddr,
	.phaddr			= fimc_is_dma_phaddr,
	.sync_for_device	= fimc_is_dma_sync_for_device,
	.sync_for_cpu		= fimc_is_dma_sync_for_cpu,
};

/* fimc-is memory operations */
static void *fimc_is_dma_init(struct platform_device *pdev)
{
	struct fimc_is_mem_ctx *ctx;
	int ret;

	ctx = kzalloc(sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return ERR_PTR(-ENOMEM);

	ctx->dev = &pdev->dev;

	/* a buffer must come out as one range of device addresses, however many pages it has */
	ret = dma_set_mask_and_coherent(ctx->dev, DMA_BIT_MASK(32));
	if (ret) {
		kfree(ctx);
		return ERR_PTR(ret);
	}
	dma_set_max_seg_size(ctx->dev, UINT_MAX);

	return ctx;
}

/*
 * The ISP SysMMUs only translate while they are runtime resumed, and the
 * IOMMU core ties that to the master device, which is the FIMC-IS core.
 * Sensor-only users (the secure camera, for one) never resume the core, so
 * the users of this context take a reference on the SysMMUs themselves for as
 * long as they need DMA: this replaces the iovmm_activate()/deactivate() of
 * the vendor kernel.
 */
static int fimc_is_dma_resume(void *ctx)
{
	struct fimc_is_mem_ctx *alloc_ctx = ctx;
	struct device_node *np;
	int i = 0, ret = 0;

	while ((np = of_parse_phandle(alloc_ctx->dev->of_node, "iommus", i++))) {
		struct platform_device *sysmmu = of_find_device_by_node(np);

		of_node_put(np);
		if (!sysmmu)
			continue;

		/* the usage count is raised even on failure, suspend always drops it */
		if (pm_runtime_get_sync(&sysmmu->dev) < 0) {
			dev_warn(&sysmmu->dev, "failed to resume the SysMMU\n");
			ret = -EIO;
		}
		put_device(&sysmmu->dev);
	}

	return ret;
}

static void fimc_is_dma_suspend(void *ctx)
{
	struct fimc_is_mem_ctx *alloc_ctx = ctx;
	struct device_node *np;
	int i = 0;

	while ((np = of_parse_phandle(alloc_ctx->dev->of_node, "iommus", i++))) {
		struct platform_device *sysmmu = of_find_device_by_node(np);

		of_node_put(np);
		if (!sysmmu)
			continue;

		pm_runtime_put_sync(&sysmmu->dev);
		put_device(&sysmmu->dev);
	}
}

static void fimc_is_dma_deinit(void *ctx)
{
	kfree(ctx);
}

static struct fimc_is_priv_buf *fimc_is_dma_alloc(void *ctx, size_t size, size_t align)
{
	struct fimc_is_mem_ctx *alloc_ctx = ctx;
	struct fimc_is_priv_buf *buf;
	unsigned int i;
	int ret = -ENOMEM;

	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	size = PAGE_ALIGN(size);
	buf->num_pages = size >> PAGE_SHIFT;
	buf->pages = kvcalloc(buf->num_pages, sizeof(*buf->pages), GFP_KERNEL);
	if (!buf->pages)
		goto err_pages;

	for (i = 0; i < buf->num_pages; i++) {
		buf->pages[i] = alloc_page(GFP_KERNEL | __GFP_ZERO);
		if (!buf->pages[i])
			goto err_alloc;
	}

	buf->cookie.sgt = kzalloc(sizeof(*buf->cookie.sgt), GFP_KERNEL);
	if (!buf->cookie.sgt)
		goto err_alloc;

	ret = sg_alloc_table_from_pages(buf->cookie.sgt, buf->pages, buf->num_pages, 0, size,
					GFP_KERNEL);
	if (ret)
		goto err_sgt;

	ret = dma_map_sgtable(alloc_ctx->dev, buf->cookie.sgt, DMA_BIDIRECTIONAL, 0);
	if (ret)
		goto err_map;

	if (buf->cookie.sgt->nents != 1 && sg_dma_len(buf->cookie.sgt->sgl) < size) {
		/* only the first segment is reported when the range is contiguous */
		ret = -ENOMEM;
		goto err_contig;
	}

	buf->cookie.ioaddr = sg_dma_address(buf->cookie.sgt->sgl);
	buf->ctx = alloc_ctx;
	buf->size = size;
	buf->align = align;
	buf->direction = DMA_BIDIRECTIONAL;
	buf->ops = &fimc_is_priv_buf_ops_dma;

	return buf;

err_contig:
	dma_unmap_sgtable(alloc_ctx->dev, buf->cookie.sgt, DMA_BIDIRECTIONAL, 0);
err_map:
	sg_free_table(buf->cookie.sgt);
err_sgt:
	kfree(buf->cookie.sgt);
err_alloc:
	for (i = 0; i < buf->num_pages && buf->pages[i]; i++)
		__free_page(buf->pages[i]);
	kvfree(buf->pages);
err_pages:
	kfree(buf);

	pr_err("%s: Error occured while allocating\n", __func__);
	return ERR_PTR(ret);
}

const struct fimc_is_mem_ops fimc_is_mem_ops_dma = {
	.init			= fimc_is_dma_init,
	.cleanup		= fimc_is_dma_deinit,
	.resume			= fimc_is_dma_resume,
	.suspend		= fimc_is_dma_suspend,
	.alloc			= fimc_is_dma_alloc,
};

/* fimc-is private buffer operations */
static void fimc_is_km_free(struct fimc_is_priv_buf *pbuf)
{
	kfree(pbuf->kvaddr);
	kfree(pbuf);
}

static ulong fimc_is_km_kvaddr(struct fimc_is_priv_buf *pbuf)
{
	if (!pbuf)
		return 0;

	return (ulong)pbuf->kvaddr;
}

static phys_addr_t fimc_is_km_phaddr(struct fimc_is_priv_buf *pbuf)
{
	phys_addr_t pa = 0;

	if (!pbuf)
		return 0;

	pa = virt_to_phys(pbuf->kvaddr);

	return pa;
}
const struct fimc_is_priv_buf_ops fimc_is_priv_buf_ops_km = {
	.free			= fimc_is_km_free,
	.kvaddr			= fimc_is_km_kvaddr,
	.phaddr			= fimc_is_km_phaddr,
};

static struct fimc_is_priv_buf *fimc_is_kmalloc(size_t size, size_t align)
{
	struct fimc_is_priv_buf *buf = NULL;
	int ret = 0;

	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	buf->kvaddr = kzalloc(DEBUG_REGION_SIZE + 0x10, GFP_KERNEL);
	if (!buf->kvaddr) {
		ret = -ENOMEM;
		goto err_priv_alloc;
	}

	buf->size = size;
	buf->align = align;
	buf->ops = &fimc_is_priv_buf_ops_km;

	return buf;

err_priv_alloc:
	kfree(buf);

	return ERR_PTR(ret);
}

int fimc_is_mem_init(struct fimc_is_mem *mem, struct platform_device *pdev)
{
	mem->fimc_is_mem_ops = &fimc_is_mem_ops_dma;
	mem->vb2_mem_ops = &vb2_dma_contig_memops;
	mem->fimc_is_vb2_buf_ops = &fimc_is_vb2_buf_ops_dma;
	mem->alloc_kmem = &fimc_is_kmalloc;

	mem->default_ctx = CALL_PTR_MEMOP(mem, init, pdev);
	if (IS_ERR_OR_NULL(mem->default_ctx)) {
		if (IS_ERR(mem->default_ctx))
			return PTR_ERR(mem->default_ctx);
		else
			return -EINVAL;
	}

	return 0;
}
