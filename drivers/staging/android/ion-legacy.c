// SPDX-License-Identifier: GPL-2.0
/*
 * Legacy (pre-4.12, handle based) /dev/ion ABI on top of dma-buf heaps.
 *
 * The Samsung Exynos 9810 userspace blobs (gralloc, HWC, camera, codec, GPU)
 * were built against the 4.9 vendor ION: open("/dev/ion"), ION_IOC_ALLOC
 * returning an opaque handle, then SHARE/MAP to get a dma-buf fd, IMPORT to
 * turn an fd back into a handle, FREE, and SYNC.  Mainline removed ION long
 * ago, so this provides just that ABI, backed by the dma-buf "system" heaps.
 *
 * Every allocation is served from the system heap; the Exynos carve-out,
 * secure (video/crypto/camera) and HPA heaps are not provided, a request
 * that names only such heaps is satisfied from system memory and logged
 * once.  ION_FLAG_PROTECTED requests fail.  The Samsung dmabuf-container
 * custom ioctl is not implemented.
 */

#include <linux/compat.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/idr.h>
#include <linux/miscdevice.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/uaccess.h>

#define ION_FLAG_CACHED			1
#define ION_FLAG_PROTECTED		16

struct ion_allocation_data {
	size_t len;
	size_t align;
	unsigned int heap_id_mask;
	unsigned int flags;
	int handle;
};

struct ion_fd_data {
	int handle;
	int fd;
};

struct ion_fd_partial_data {
	int handle;
	int fd;
	__kernel_off_t offset;
	size_t len;
};

struct ion_handle_data {
	int handle;
};

struct ion_custom_data {
	unsigned int cmd;
	unsigned long arg;
};

#define ION_IOC_MAGIC		'I'
#define ION_IOC_ALLOC		_IOWR(ION_IOC_MAGIC, 0, struct ion_allocation_data)
#define ION_IOC_FREE		_IOWR(ION_IOC_MAGIC, 1, struct ion_handle_data)
#define ION_IOC_MAP		_IOWR(ION_IOC_MAGIC, 2, struct ion_fd_data)
#define ION_IOC_SHARE		_IOWR(ION_IOC_MAGIC, 4, struct ion_fd_data)
#define ION_IOC_IMPORT		_IOWR(ION_IOC_MAGIC, 5, struct ion_fd_data)
#define ION_IOC_CUSTOM		_IOWR(ION_IOC_MAGIC, 6, struct ion_custom_data)
#define ION_IOC_SYNC		_IOWR(ION_IOC_MAGIC, 7, struct ion_fd_data)
#define ION_IOC_SYNC_PARTIAL	_IOWR(ION_IOC_MAGIC, 9, struct ion_fd_partial_data)

#ifdef CONFIG_COMPAT
struct compat_ion_allocation_data {
	compat_size_t len;
	compat_size_t align;
	compat_uint_t heap_id_mask;
	compat_uint_t flags;
	compat_int_t handle;
};

struct compat_ion_fd_partial_data {
	compat_int_t handle;
	compat_int_t fd;
	compat_off_t offset;
	compat_size_t len;
};

struct compat_ion_custom_data {
	compat_uint_t cmd;
	compat_ulong_t arg;
};

#define COMPAT_ION_IOC_ALLOC		_IOWR(ION_IOC_MAGIC, 0, struct compat_ion_allocation_data)
#define COMPAT_ION_IOC_CUSTOM		_IOWR(ION_IOC_MAGIC, 6, struct compat_ion_custom_data)
#define COMPAT_ION_IOC_SYNC_PARTIAL	_IOWR(ION_IOC_MAGIC, 9, struct compat_ion_fd_partial_data)
#endif

struct ion_client {
	struct mutex lock;
	struct idr handles;
};

struct ion_handle {
	struct dma_buf *dmabuf;
	unsigned int refs;
};

static struct dma_heap *ion_pick_heap(unsigned int flags)
{
	struct dma_heap *heap = NULL;

	if (!(flags & ION_FLAG_CACHED))
		heap = dma_heap_find("system-uncached");
	if (!heap)
		heap = dma_heap_find("system");
	return heap;
}

static int ion_do_alloc(struct ion_client *c, size_t len, unsigned int mask,
			unsigned int flags)
{
	struct dma_heap *heap;
	struct dma_buf *buf;
	struct ion_handle *h;
	int id;

	if (flags & ION_FLAG_PROTECTED)
		return -EINVAL;
	if (!len)
		return -EINVAL;
	if (!(mask & 1))
		pr_warn_once("ion: heap mask %#x has no system heap, using system memory\n",
			     mask);

	heap = ion_pick_heap(flags);
	if (!heap)
		return -ENODEV;
	buf = dma_heap_buffer_alloc(heap, len, O_RDWR | O_CLOEXEC, 0);
	dma_heap_put(heap);
	if (IS_ERR(buf))
		return PTR_ERR(buf);

	h = kzalloc_obj(*h);
	if (!h) {
		dma_buf_put(buf);
		return -ENOMEM;
	}
	h->dmabuf = buf;
	h->refs = 1;

	mutex_lock(&c->lock);
	id = idr_alloc(&c->handles, h, 1, INT_MAX, GFP_KERNEL);
	mutex_unlock(&c->lock);
	if (id < 0) {
		dma_buf_put(buf);
		kfree(h);
	}
	return id;
}

static struct dma_buf *ion_get_buf(struct ion_client *c, int handle)
{
	struct ion_handle *h;
	struct dma_buf *buf = NULL;

	mutex_lock(&c->lock);
	h = idr_find(&c->handles, handle);
	if (h) {
		buf = h->dmabuf;
		get_dma_buf(buf);
	}
	mutex_unlock(&c->lock);
	return buf;
}

static int ion_do_free(struct ion_client *c, int handle)
{
	struct ion_handle *h;
	int ret = -EINVAL;

	mutex_lock(&c->lock);
	h = idr_find(&c->handles, handle);
	if (h) {
		ret = 0;
		if (!--h->refs) {
			idr_remove(&c->handles, handle);
			dma_buf_put(h->dmabuf);
			kfree(h);
		}
	}
	mutex_unlock(&c->lock);
	return ret;
}

static int ion_do_share(struct ion_client *c, int handle)
{
	struct dma_buf *buf = ion_get_buf(c, handle);
	int fd;

	if (!buf)
		return -EINVAL;
	fd = dma_buf_fd(buf, O_CLOEXEC);
	if (fd < 0)
		dma_buf_put(buf);
	return fd;
}

static int ion_do_import(struct ion_client *c, int fd)
{
	struct dma_buf *buf = dma_buf_get(fd);
	struct ion_handle *h;
	int id;

	if (IS_ERR(buf))
		return PTR_ERR(buf);

	mutex_lock(&c->lock);
	idr_for_each_entry(&c->handles, h, id) {
		if (h->dmabuf == buf) {
			h->refs++;
			mutex_unlock(&c->lock);
			dma_buf_put(buf);
			return id;
		}
	}
	h = kzalloc_obj(*h);
	if (!h) {
		mutex_unlock(&c->lock);
		dma_buf_put(buf);
		return -ENOMEM;
	}
	h->dmabuf = buf;
	h->refs = 1;
	id = idr_alloc(&c->handles, h, 1, INT_MAX, GFP_KERNEL);
	mutex_unlock(&c->lock);
	if (id < 0) {
		dma_buf_put(buf);
		kfree(h);
	}
	return id;
}

static int ion_do_sync(int fd)
{
	struct dma_buf *buf = dma_buf_get(fd);
	int ret;

	if (IS_ERR(buf))
		return PTR_ERR(buf);
	ret = dma_buf_begin_cpu_access(buf, DMA_BIDIRECTIONAL);
	if (!ret)
		ret = dma_buf_end_cpu_access(buf, DMA_BIDIRECTIONAL);
	dma_buf_put(buf);
	return ret;
}

static long ion_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct ion_client *c = file->private_data;
	void __user *uarg = (void __user *)arg;
	union {
		struct ion_allocation_data alloc;
		struct ion_fd_data fd;
		struct ion_fd_partial_data part;
		struct ion_handle_data hd;
	} d;
	int ret;

	if (_IOC_TYPE(cmd) != ION_IOC_MAGIC)
		return -ENOTTY;
	if (_IOC_SIZE(cmd) > sizeof(d))
		return -EINVAL;
	if ((_IOC_DIR(cmd) & _IOC_WRITE) &&
	    copy_from_user(&d, uarg, _IOC_SIZE(cmd)))
		return -EFAULT;

	switch (cmd) {
	case ION_IOC_ALLOC:
		ret = ion_do_alloc(c, d.alloc.len, d.alloc.heap_id_mask,
				   d.alloc.flags);
		if (ret < 0)
			return ret;
		d.alloc.handle = ret;
		break;
	case ION_IOC_FREE:
		ret = ion_do_free(c, d.hd.handle);
		if (ret)
			return ret;
		break;
	case ION_IOC_MAP:
	case ION_IOC_SHARE:
		ret = ion_do_share(c, d.fd.handle);
		if (ret < 0)
			return ret;
		d.fd.fd = ret;
		break;
	case ION_IOC_IMPORT:
		ret = ion_do_import(c, d.fd.fd);
		if (ret < 0)
			return ret;
		d.fd.handle = ret;
		break;
	case ION_IOC_SYNC:
		ret = ion_do_sync(d.fd.fd);
		if (ret)
			return ret;
		break;
	case ION_IOC_SYNC_PARTIAL:
		ret = ion_do_sync(d.part.fd);
		if (ret)
			return ret;
		break;
	default:
		/*
		 * CUSTOM (Samsung dmabuf containers) and everything newer
		 * than the legacy ABI, e.g. ION_IOC_HEAP_QUERY and
		 * ION_IOC_ABI_VERSION which libion probes for.
		 */
		return -ENOTTY;
	}

	if ((_IOC_DIR(cmd) & _IOC_READ) &&
	    copy_to_user(uarg, &d, _IOC_SIZE(cmd)))
		return -EFAULT;
	return 0;
}

#ifdef CONFIG_COMPAT
static long ion_compat_ioctl(struct file *file, unsigned int cmd,
			     unsigned long arg)
{
	struct ion_client *c = file->private_data;
	void __user *uarg = compat_ptr(arg);

	switch (cmd) {
	case COMPAT_ION_IOC_ALLOC: {
		struct compat_ion_allocation_data a;
		int ret;

		if (copy_from_user(&a, uarg, sizeof(a)))
			return -EFAULT;
		ret = ion_do_alloc(c, a.len, a.heap_id_mask, a.flags);
		if (ret < 0)
			return ret;
		a.handle = ret;
		return copy_to_user(uarg, &a, sizeof(a)) ? -EFAULT : 0;
	}
	case COMPAT_ION_IOC_SYNC_PARTIAL: {
		struct compat_ion_fd_partial_data p;

		if (copy_from_user(&p, uarg, sizeof(p)))
			return -EFAULT;
		return ion_do_sync(p.fd);
	}
	case COMPAT_ION_IOC_CUSTOM:
		return -ENOTTY;
	/* The remaining structures have identical layout on 32 bit. */
	case ION_IOC_FREE:
	case ION_IOC_MAP:
	case ION_IOC_SHARE:
	case ION_IOC_IMPORT:
	case ION_IOC_SYNC:
		return ion_ioctl(file, cmd, (unsigned long)uarg);
	}
	return -ENOTTY;
}
#endif

static int ion_open(struct inode *inode, struct file *file)
{
	struct ion_client *c = kzalloc_obj(*c);

	if (!c)
		return -ENOMEM;
	mutex_init(&c->lock);
	idr_init(&c->handles);
	file->private_data = c;
	return 0;
}

static int ion_release(struct inode *inode, struct file *file)
{
	struct ion_client *c = file->private_data;
	struct ion_handle *h;
	int id;

	idr_for_each_entry(&c->handles, h, id) {
		dma_buf_put(h->dmabuf);
		kfree(h);
	}
	idr_destroy(&c->handles);
	kfree(c);
	return 0;
}

static const struct file_operations ion_fops = {
	.owner		= THIS_MODULE,
	.open		= ion_open,
	.release	= ion_release,
	.unlocked_ioctl	= ion_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= ion_compat_ioctl,
#endif
};

static struct miscdevice ion_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "ion",
	.fops	= &ion_fops,
	.mode	= 0666,
};

static int __init ion_legacy_init(void)
{
	return misc_register(&ion_misc);
}
device_initcall(ion_legacy_init);
