// SPDX-License-Identifier: GPL-2.0
/*
 * dma-buf heap over the Exynos 9810 secure camera carve-out.
 *
 * S-Boot reserves a 30 MiB region at 0xe1900000 and protects it with the
 * TZASC ("set_tzpc_secure_camera") so only the secure world and the
 * camera/ISP masters can touch it. Samsung's 4.9 kernel exposed it as ION
 * heap 11; the camera HAL allocates the iris sensor's raw buffers there,
 * and the iris trustlet reads them. This heap hands out page-aligned chunks
 * of that region as dma-bufs.
 *
 * Samsung's libion_exynos allocates through /dev/dma_heap/<name>, and for
 * ION_FLAG_PROTECTED requests it appends "-secure" to the heap name, so the
 * heap is called "secure_camera-secure".
 *
 * Like the 4.9 ion carveout heap, every buffer is registered with the secure
 * world (SMC_DRM_PPMP_PROT) when it is allocated and released again
 * (SMC_DRM_PPMP_UNPROT) when it is freed. The secure world wants 64 KiB
 * aligned chunks and a distinct address in the 0x80000000-0xe0000000 secure
 * IOVA window for each of them.
 *
 * The CPU must never touch the region (the normal world would take an
 * external abort), so there is no kernel mapping, no mmap and no cache
 * maintenance: only attach/map for devices.
 */

#include <linux/arm-smccc.h>
#include <linux/cacheflush.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/genalloc.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>

#define SC_HEAP_ID		11		/* ION_EXYNOS_HEAP_ID_SECURE_CAMERA */
#define SC_PROT_ALIGN		SZ_64K		/* ION_PROTECTED_BUF_ALIGN */
#define SC_SECURE_IOVA_BASE	0x80000000UL	/* ION_SECURE_DMA_BASE */
#define SC_SECURE_IOVA_END	0xe0000000UL	/* ION_SECURE_DMA_END */

#define SMC_DRM_PPMP_PROT	0x82002110
#define SMC_DRM_PPMP_UNPROT	0x82002111
#define DRMDRV_OK		0

/* descriptor the secure world reads from normal memory: struct ion_buffer_prot_info */
struct sc_prot_info {
	unsigned int	chunk_count;
	unsigned int	dma_addr;
	unsigned int	flags;
	unsigned int	chunk_size;
	unsigned long	bus_address;
};

struct sc_heap {
	struct dma_heap	*heap;
	struct gen_pool	*pool;
	struct gen_pool	*iova_pool;
};

struct sc_buffer {
	struct sc_heap		*sc;
	unsigned long		addr;
	size_t			len;
	struct sc_prot_info	*prot;
};

static int sc_smc_prot(u32 fid, struct sc_prot_info *prot)
{
	struct arm_smccc_res res;

	/* the secure world reads the descriptor from DRAM, not from our cache */
	dcache_clean_poc((unsigned long)prot, (unsigned long)prot + sizeof(*prot));
	arm_smccc_smc(fid, virt_to_phys(prot), 0, 0, 0, 0, 0, 0, &res);
	return res.a0;
}

static int sc_protect(struct sc_buffer *buf)
{
	struct sc_heap *sc = buf->sc;
	unsigned long iova;
	int ret;

	buf->prot = kzalloc(sizeof(*buf->prot), GFP_KERNEL);
	if (!buf->prot)
		return -ENOMEM;

	iova = gen_pool_alloc(sc->iova_pool, buf->len);
	if (!iova) {
		kfree(buf->prot);
		return -ENOMEM;
	}

	buf->prot->chunk_count = 1;
	buf->prot->dma_addr = iova;
	buf->prot->flags = SC_HEAP_ID;
	buf->prot->chunk_size = buf->len;
	buf->prot->bus_address = buf->addr;

	ret = sc_smc_prot(SMC_DRM_PPMP_PROT, buf->prot);
	if (ret != DRMDRV_OK) {
		pr_err("secure camera heap: protecting %#lx+%#zx failed (%#x)\n",
		       buf->addr, buf->len, ret);
		gen_pool_free(sc->iova_pool, iova, buf->len);
		kfree(buf->prot);
		buf->prot = NULL;
		return -EINVAL;
	}
	return 0;
}

static void sc_unprotect(struct sc_buffer *buf)
{
	int ret = sc_smc_prot(SMC_DRM_PPMP_UNPROT, buf->prot);

	if (ret != DRMDRV_OK) {
		/* keep the IOVA and the memory: the next protect on it would fail too */
		pr_err("secure camera heap: unprotecting %#lx+%#zx failed (%#x), leaking it\n",
		       buf->addr, buf->len, ret);
		return;
	}
	gen_pool_free(buf->sc->iova_pool, buf->prot->dma_addr, buf->len);
	gen_pool_free(buf->sc->pool, buf->addr, buf->len);
	kfree(buf->prot);
}

/*
 * A device reaches a protected buffer at its secure IOVA, which the secure world
 * mapped when the buffer was protected, not through a mapping of ours. So hand
 * that address out as the DMA address, as the 4.9 ion_iovmm_map() does. The page
 * stays in the table for users that want the physical address (s5p-smem).
 */
static struct sg_table *sc_map_dma_buf(struct dma_buf_attachment *att,
				       enum dma_data_direction dir)
{
	struct sc_buffer *buf = att->dmabuf->priv;
	struct sg_table *table;
	int ret;

	table = kzalloc(sizeof(*table), GFP_KERNEL);
	if (!table)
		return ERR_PTR(-ENOMEM);

	ret = sg_alloc_table(table, 1, GFP_KERNEL);
	if (ret) {
		kfree(table);
		return ERR_PTR(ret);
	}
	sg_set_page(table->sgl, pfn_to_page(PHYS_PFN(buf->addr)), buf->len, 0);
	sg_dma_address(table->sgl) = buf->prot->dma_addr;
	sg_dma_len(table->sgl) = buf->len;
	return table;
}

static void sc_unmap_dma_buf(struct dma_buf_attachment *att,
			     struct sg_table *table,
			     enum dma_data_direction dir)
{
	sg_free_table(table);
	kfree(table);
}

static int sc_mmap(struct dma_buf *dmabuf, struct vm_area_struct *vma)
{
	return -EPERM;
}

static void sc_release(struct dma_buf *dmabuf)
{
	struct sc_buffer *buf = dmabuf->priv;

	sc_unprotect(buf);
	kfree(buf);
}

static const struct dma_buf_ops sc_buf_ops = {
	.map_dma_buf	= sc_map_dma_buf,
	.unmap_dma_buf	= sc_unmap_dma_buf,
	.mmap		= sc_mmap,
	.release	= sc_release,
};

static struct dma_buf *sc_allocate(struct dma_heap *heap, unsigned long len,
				   u32 fd_flags, u64 heap_flags)
{
	struct sc_heap *sc = dma_heap_get_drvdata(heap);
	DEFINE_DMA_BUF_EXPORT_INFO(exp_info);
	struct sc_buffer *buf;
	struct dma_buf *dmabuf;
	int ret;

	len = ALIGN(len, SC_PROT_ALIGN);
	if (!len)
		return ERR_PTR(-EINVAL);

	buf = kzalloc(sizeof(*buf), GFP_KERNEL);
	if (!buf)
		return ERR_PTR(-ENOMEM);

	buf->addr = gen_pool_alloc_algo(sc->pool, len, gen_pool_first_fit_align,
					&(struct genpool_data_align){ .align = SC_PROT_ALIGN });
	if (!buf->addr) {
		kfree(buf);
		return ERR_PTR(-ENOMEM);
	}
	buf->sc = sc;
	buf->len = len;

	ret = sc_protect(buf);
	if (ret) {
		gen_pool_free(sc->pool, buf->addr, len);
		kfree(buf);
		return ERR_PTR(ret);
	}

	exp_info.exp_name = dma_heap_get_name(heap);
	exp_info.ops = &sc_buf_ops;
	exp_info.size = len;
	exp_info.flags = fd_flags;
	exp_info.priv = buf;

	dmabuf = dma_buf_export(&exp_info);
	if (IS_ERR(dmabuf)) {
		sc_unprotect(buf);
		kfree(buf);
	}
	return dmabuf;
}

static const struct dma_heap_ops sc_heap_ops = {
	.allocate = sc_allocate,
};

static int sc_probe(struct platform_device *pdev)
{
	struct dma_heap_export_info info = { };
	struct device_node *np;
	struct resource res;
	struct sc_heap *sc;
	int ret;

	np = of_parse_phandle(pdev->dev.of_node, "memory-region", 0);
	if (!np)
		return dev_err_probe(&pdev->dev, -ENODEV, "no memory-region\n");
	ret = of_address_to_resource(np, 0, &res);
	of_node_put(np);
	if (ret)
		return ret;

	sc = devm_kzalloc(&pdev->dev, sizeof(*sc), GFP_KERNEL);
	if (!sc)
		return -ENOMEM;

	sc->pool = devm_gen_pool_create(&pdev->dev, PAGE_SHIFT, -1, NULL);
	if (IS_ERR(sc->pool))
		return PTR_ERR(sc->pool);
	/* the pool hands out physical addresses; nothing is ever mapped */
	ret = gen_pool_add(sc->pool, res.start, resource_size(&res), -1);
	if (ret)
		return ret;

	sc->iova_pool = devm_gen_pool_create(&pdev->dev, PAGE_SHIFT, -1, "secure-iova");
	if (IS_ERR(sc->iova_pool))
		return PTR_ERR(sc->iova_pool);
	ret = gen_pool_add(sc->iova_pool, SC_SECURE_IOVA_BASE,
			   SC_SECURE_IOVA_END - SC_SECURE_IOVA_BASE, -1);
	if (ret)
		return ret;

	info.name = "secure_camera-secure";
	info.ops = &sc_heap_ops;
	info.priv = sc;
	sc->heap = dma_heap_add(&info);
	if (IS_ERR(sc->heap))
		return PTR_ERR(sc->heap);

	dev_info(&pdev->dev, "secure camera heap: %pa + %#llx\n", &res.start,
		 (unsigned long long)resource_size(&res));
	return 0;
}

static const struct of_device_id sc_of_match[] = {
	{ .compatible = "samsung,exynos9810-secure-camera-heap" },
	{ }
};
MODULE_DEVICE_TABLE(of, sc_of_match);

static struct platform_driver sc_driver = {
	.probe	= sc_probe,
	.driver	= {
		.name		= "exynos9810-secure-camera-heap",
		.of_match_table	= sc_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(sc_driver);

MODULE_DESCRIPTION("Exynos 9810 secure camera carve-out dma-buf heap");
MODULE_LICENSE("GPL");
