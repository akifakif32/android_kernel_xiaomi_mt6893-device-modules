// SPDX-License-Identifier: GPL-2.0
/*
 * The 4.14 ION ioctl ABI, served on DMA-BUF heaps.
 *
 * The Xiaomi 11T's vendor userspace was built for MediaTek's 4.14 ION:
 * libion_mtk, the camera HAL, the MDP framework (HWC) and the codec stack
 * open /dev/ion, import buffers into it as handles, ask it for the IOMMU
 * address of a buffer for an M4U port and use it for cache maintenance.
 * Measured on the 4.14 kernel with the same ROM (camera, video recording,
 * YouTube): handle imports, ION_SYS_CACHE_SYNC and ION_MM_GET_IOVA for the
 * MDP, camera and codec ports carry nearly all of the traffic.
 *
 * 6.12 has no ION and gralloc allocates from the mtk_mm DMA-BUF heaps, so
 * the buffers this userspace imports were not allocated by ION. The 4.14
 * ION core only imported its own buffers and is not ported. This driver
 * keeps the 4.14 ABI (uapi/ion.h, mtk/ion_drv.h) on 6.12 interfaces:
 *
 *  - a handle is a per-open reference to a dma-buf from any exporter;
 *    importing the same dma-buf again returns the same handle with one more
 *    reference, as 4.14 did;
 *  - ION_IOC_ALLOC allocates from the mtk_mm heaps, the secure heaps from
 *    their region heaps;
 *  - ION_MM_GET_IOVA maps the buffer for the device that owns the port in
 *    the device tree. MediaTek's mtk_mm heap keeps an IOMMU mapping until
 *    the buffer is freed, which is how the address outlived the handle on
 *    4.14; for other exporters the mapping is held as long as the handle;
 *  - ION_SYS_CACHE_SYNC cleans and/or invalidates the range through a
 *    non-coherent attachment held for the life of the handle (the heaps
 *    only maintain caches for attachments that are mapped).
 *
 * Commands this userspace was not seen to use are rejected and logged once.
 */
#define pr_fmt(fmt) "ion_legacy: " fmt

#include <linux/bitmap.h>
#include <linux/compat.h>
#include <linux/dma-buf.h>
#include <linux/dma-heap.h>
#include <linux/dma-mapping.h>
#include <linux/fs.h>
#include <linux/idr.h>
#include <linux/iommu.h>
#include <linux/kref.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "uapi/ion.h"
#include "mtk/ion_drv.h"
#include "mtk/mtk_ion.h"

/* M4U port IDs are MTK_M4U_ID(larb, port); 6.12 adds domain bits above. */
#define IONL_PORT_MASK		0x7ff
#define IONL_NR_PORTS		(IONL_PORT_MASK + 1)

struct ionl_client {
	struct mutex lock;		/* handles */
	struct idr handles;
	char name[ION_MM_DBG_NAME_LEN];
};

struct ionl_map {
	struct list_head list;
	struct device *dev;
	struct dma_buf_attachment *att;
	struct sg_table *sgt;
};

struct ionl_handle {
	struct kref kref;		/* lookups in flight + the idr entry */
	unsigned int user_refs;		/* ION_IOC_FREE calls still to come */
	struct dma_buf *dmabuf;
	struct mutex lock;		/* sync_att, sync_sgt, maps */
	struct dma_buf_attachment *sync_att;
	struct sg_table *sync_sgt;
	struct list_head maps;
	int module_id;
	char dbg_name[ION_MM_DBG_NAME_LEN];
};

static struct platform_device *ionl_sync_pdev;
static struct device_node *ionl_port_np[IONL_NR_PORTS];
static struct device *ionl_port_dev[IONL_NR_PORTS];
static DEFINE_MUTEX(ionl_port_lock);
static DECLARE_BITMAP(ionl_port_warned, IONL_NR_PORTS);
static DECLARE_BITMAP(ionl_cmd_warned, 64);
/* devices of the "mediatek,ion-legacy-iommu" nodes, by the ports they list */
static struct device *ionl_pseudo_dev[IONL_NR_PORTS];

static void ionl_warn_cmd(unsigned int group, unsigned int cmd)
{
	unsigned int bit = group * 16 + (cmd & 15);

	if (!test_and_set_bit(bit, ionl_cmd_warned))
		pr_warn("%s: unsupported command group %u cmd %u\n",
			current->comm, group, cmd);
}

/* ------------------------------------------------------------------ */
/* M4U port -> device that owns it in the device tree                  */

static void ionl_scan_ports(void)
{
	struct of_phandle_args args;
	struct device_node *np;
	int i;

	for_each_node_with_property(np, "iommus") {
		for (i = 0; !of_parse_phandle_with_args(np, "iommus",
							"#iommu-cells", i,
							&args); i++) {
			u32 port;

			of_node_put(args.np);
			if (args.args_count < 1)
				continue;
			port = args.args[0] & IONL_PORT_MASK;
			if (!ionl_port_np[port])
				ionl_port_np[port] = of_node_get(np);
		}
	}
}

static void ionl_put_ports(void)
{
	int i;

	for (i = 0; i < IONL_NR_PORTS; i++) {
		if (ionl_port_dev[i])
			put_device(ionl_port_dev[i]);
		of_node_put(ionl_port_np[i]);
		ionl_port_dev[i] = NULL;
		ionl_port_np[i] = NULL;
	}
}

/*
 * The IOMMU is set up for a platform device when its driver probes, so a
 * port is usable once the driver of its owner is bound.
 */
static struct device *ionl_get_port_dev(int module_id)
{
	u32 port = (u32)module_id & IONL_PORT_MASK;
	struct platform_device *pdev;
	struct device *dev;

	mutex_lock(&ionl_port_lock);
	dev = ionl_pseudo_dev[port];
	if (!dev)
		dev = ionl_port_dev[port];
	if (!dev && ionl_port_np[port]) {
		pdev = of_find_device_by_node(ionl_port_np[port]);
		if (pdev) {
			if (dev_iommu_fwspec_get(&pdev->dev))
				dev = ionl_port_dev[port] = &pdev->dev;
			else
				put_device(&pdev->dev);
		}
	}
	mutex_unlock(&ionl_port_lock);

	if (!dev && !test_and_set_bit(port, ionl_port_warned))
		pr_warn("%s: no IOMMU device for port %d (larb %u port %u)%s\n",
			current->comm, module_id, port >> 5, port & 0x1f,
			ionl_port_np[port] ? ", driver not bound" : "");
	return dev;
}

/* ------------------------------------------------------------------ */
/* handles                                                             */

static void ionl_handle_release(struct kref *kref)
{
	struct ionl_handle *h = container_of(kref, struct ionl_handle, kref);
	struct ionl_map *m, *tmp;

	list_for_each_entry_safe(m, tmp, &h->maps, list) {
		dma_buf_unmap_attachment_unlocked(m->att, m->sgt,
						  DMA_BIDIRECTIONAL);
		dma_buf_detach(h->dmabuf, m->att);
		kfree(m);
	}
	if (h->sync_att) {
		dma_buf_unmap_attachment_unlocked(h->sync_att, h->sync_sgt,
						  DMA_BIDIRECTIONAL);
		dma_buf_detach(h->dmabuf, h->sync_att);
	}
	dma_buf_put(h->dmabuf);
	kfree(h);
}

static void ionl_handle_put(struct ionl_handle *h)
{
	kref_put(&h->kref, ionl_handle_release);
}

static struct ionl_handle *ionl_handle_get(struct ionl_client *c, int id)
{
	struct ionl_handle *h;

	mutex_lock(&c->lock);
	h = idr_find(&c->handles, id);
	if (h)
		kref_get(&h->kref);
	mutex_unlock(&c->lock);
	return h;
}

/* Called with c->lock held; takes over the reference to @buf. */
static int ionl_handle_create(struct ionl_client *c, struct dma_buf *buf)
{
	struct ionl_handle *h;
	int id;

	h = kzalloc(sizeof(*h), GFP_KERNEL);
	if (!h) {
		dma_buf_put(buf);
		return -ENOMEM;
	}
	kref_init(&h->kref);
	h->user_refs = 1;
	h->dmabuf = buf;
	h->module_id = -1;
	mutex_init(&h->lock);
	INIT_LIST_HEAD(&h->maps);

	id = idr_alloc(&c->handles, h, 1, 0, GFP_KERNEL);
	if (id < 0) {
		dma_buf_put(buf);
		kfree(h);
	}
	return id;
}

static int ionl_free(struct ionl_client *c, int id)
{
	struct ionl_handle *h;
	bool drop = false;

	mutex_lock(&c->lock);
	h = idr_find(&c->handles, id);
	if (!h) {
		mutex_unlock(&c->lock);
		return -EINVAL;
	}
	if (--h->user_refs == 0) {
		idr_remove(&c->handles, id);
		drop = true;
	}
	mutex_unlock(&c->lock);

	if (drop)
		ionl_handle_put(h);
	return 0;
}

static const char *ionl_heap_name(unsigned int heap_id_mask,
				  unsigned int flags)
{
	if (heap_id_mask & ION_HEAP_MULTIMEDIA_SEC_MASK)
		return "mtk_svp_region";
	if (heap_id_mask & ION_HEAP_MULTIMEDIA_PROT_MASK)
		return "mtk_prot_region";
	if (heap_id_mask & ION_HEAP_MULTIMEDIA_WFD_MASK)
		return "mtk_wfd_region";
	if (heap_id_mask & (ION_HEAP_MULTIMEDIA_2D_FR_MASK |
			    ION_HEAP_MULTIMEDIA_HAPP_MASK |
			    ION_HEAP_MULTIMEDIA_HAPP_EXTRA_MASK |
			    ION_HEAP_MULTIMEDIA_SDSP_MASK |
			    ION_HEAP_MULTIMEDIA_SDSP_SHARED_MASK))
		return NULL;
	return (flags & ION_FLAG_CACHED) ? "mtk_mm" : "mtk_mm-uncached";
}

static int ionl_alloc(struct ionl_client *c, size_t len,
		      unsigned int heap_id_mask, unsigned int flags)
{
	const char *name;
	struct dma_heap *heap;
	struct dma_buf *buf;
	int id;

	/*
	 * As the 4.14 MTK ION: a caller that cannot name a heap, the Codec2
	 * software codecs among them (their usage mapper falls back to all heaps),
	 * gets the multimedia heap. Taken as is, the mask also holds the secure
	 * heaps, which come first above: the software audio encoder got secure
	 * memory requests that failed, and recording stopped at once.
	 */
	if (heap_id_mask == ~0U)
		heap_id_mask = ION_HEAP_MULTIMEDIA_MASK;
	name = ionl_heap_name(heap_id_mask, flags);

	if (!name || !len) {
		pr_warn_ratelimited("%s: no heap for mask %#x flags %#x len %zu\n",
				    current->comm, heap_id_mask, flags, len);
		return -ENODEV;
	}
	heap = dma_heap_find(name);
	if (!heap)
		return -ENODEV;
	buf = dma_heap_buffer_alloc(heap, PAGE_ALIGN(len), O_RDWR, 0);
	dma_heap_put(heap);
	if (IS_ERR(buf))
		return PTR_ERR(buf);

	mutex_lock(&c->lock);
	id = ionl_handle_create(c, buf);
	mutex_unlock(&c->lock);
	return id;
}

static int ionl_import(struct ionl_client *c, int fd)
{
	struct ionl_handle *h;
	struct dma_buf *buf;
	int id;

	buf = dma_buf_get(fd);
	if (IS_ERR(buf))
		return PTR_ERR(buf);

	mutex_lock(&c->lock);
	idr_for_each_entry(&c->handles, h, id) {
		if (h->dmabuf == buf) {
			h->user_refs++;
			mutex_unlock(&c->lock);
			dma_buf_put(buf);
			return id;
		}
	}
	id = ionl_handle_create(c, buf);
	mutex_unlock(&c->lock);
	return id;
}

static int ionl_share(struct ionl_client *c, int id)
{
	struct ionl_handle *h = ionl_handle_get(c, id);
	int fd;

	if (!h)
		return -EINVAL;
	get_dma_buf(h->dmabuf);
	fd = dma_buf_fd(h->dmabuf, O_CLOEXEC);
	if (fd < 0)
		dma_buf_put(h->dmabuf);
	ionl_handle_put(h);
	return fd;
}

/* ------------------------------------------------------------------ */
/* cache maintenance                                                   */

static bool ionl_buf_uncached(struct dma_buf *buf)
{
	return buf->exp_name && strstr(buf->exp_name, "-uncached");
}

static void ionl_sync_range(struct sg_table *sgt, size_t off, size_t len,
			    unsigned int type)
{
	struct device *dev = &ionl_sync_pdev->dev;
	bool clean, inval;
	struct scatterlist *sg;
	size_t pos = 0, end = off + len;
	unsigned int i;

	switch (type) {
	case ION_CACHE_CLEAN_BY_RANGE:
	case ION_CACHE_CLEAN_BY_RANGE_USE_PA:
	case ION_CACHE_CLEAN_ALL:
		clean = true;
		inval = false;
		break;
	case ION_CACHE_INVALID_BY_RANGE:
	case ION_CACHE_INVALID_BY_RANGE_USE_PA:
	case ION_CACHE_INVALID_ALL:
		clean = false;
		inval = true;
		break;
	default:
		clean = true;
		inval = true;
		break;
	}

	/* the sync device is not behind an IOMMU: DMA segments are pages */
	for_each_sgtable_dma_sg(sgt, sg, i) {
		size_t seg = sg_dma_len(sg), s, e;

		if (pos >= end)
			break;
		if (pos + seg > off) {
			s = max(pos, off) - pos;
			e = min(pos + seg, end) - pos;
			if (clean)
				dma_sync_single_for_device(dev,
							   sg_dma_address(sg) + s,
							   e - s, DMA_TO_DEVICE);
			if (inval)
				dma_sync_single_for_cpu(dev,
							sg_dma_address(sg) + s,
							e - s, DMA_FROM_DEVICE);
		}
		pos += seg;
	}
}

static int ionl_sync_attach(struct dma_buf *buf,
			    struct dma_buf_attachment **attp,
			    struct sg_table **sgtp)
{
	struct dma_buf_attachment *att;
	struct sg_table *sgt;

	att = dma_buf_attach(buf, &ionl_sync_pdev->dev);
	if (IS_ERR(att))
		return PTR_ERR(att);
	att->dma_map_attrs |= DMA_ATTR_SKIP_CPU_SYNC;
	sgt = dma_buf_map_attachment_unlocked(att, DMA_BIDIRECTIONAL);
	if (IS_ERR(sgt)) {
		dma_buf_detach(buf, att);
		return PTR_ERR(sgt);
	}
	*attp = att;
	*sgtp = sgt;
	return 0;
}

/* Offset of user address @va in @buf, if it lies in a mapping of @buf. */
static int ionl_va_to_offset(struct dma_buf *buf, unsigned long va,
			     size_t *off)
{
	struct mm_struct *mm = current->mm;
	struct vm_area_struct *vma;
	int ret = -ENOENT;

	if (!mm)
		return ret;
	mmap_read_lock(mm);
	vma = vma_lookup(mm, va);
	if (vma && vma->vm_file == buf->file) {
		*off = (va - vma->vm_start) +
		       ((size_t)vma->vm_pgoff << PAGE_SHIFT);
		if (*off < buf->size)
			ret = 0;
	}
	mmap_read_unlock(mm);
	return ret;
}

static int ionl_cache_sync(struct ionl_client *c, int id, unsigned long va,
			   unsigned int size, unsigned int type)
{
	struct ionl_handle *h = ionl_handle_get(c, id);
	size_t off = 0, len;
	int ret = 0;

	if (!h)
		return -EINVAL;
	len = h->dmabuf->size;
	if (ionl_buf_uncached(h->dmabuf))
		goto out;

	if (type <= ION_CACHE_FLUSH_BY_RANGE && va && size &&
	    !ionl_va_to_offset(h->dmabuf, va, &off))
		len = min_t(size_t, size, h->dmabuf->size - off);
	else
		off = 0;

	mutex_lock(&h->lock);
	if (!h->sync_att)
		ret = ionl_sync_attach(h->dmabuf, &h->sync_att, &h->sync_sgt);
	if (!ret)
		ionl_sync_range(h->sync_sgt, off, len, type);
	mutex_unlock(&h->lock);
out:
	ionl_handle_put(h);
	return ret;
}

/* ION_IOC_SYNC: clean the whole buffer behind @fd for the device. */
static int ionl_sync_fd(int fd)
{
	struct dma_buf_attachment *att;
	struct sg_table *sgt;
	struct dma_buf *buf;
	int ret = 0;

	buf = dma_buf_get(fd);
	if (IS_ERR(buf))
		return PTR_ERR(buf);
	if (!ionl_buf_uncached(buf)) {
		ret = ionl_sync_attach(buf, &att, &sgt);
		if (!ret) {
			ionl_sync_range(sgt, 0, buf->size,
					ION_CACHE_CLEAN_BY_RANGE);
			dma_buf_unmap_attachment_unlocked(att, sgt,
							  DMA_BIDIRECTIONAL);
			dma_buf_detach(buf, att);
		}
	}
	dma_buf_put(buf);
	return ret;
}

/* ------------------------------------------------------------------ */
/* IOMMU addresses                                                     */

/* mtk_mm heap buffers keep IOMMU mappings until they are freed */
static bool ionl_exporter_keeps_iova(struct dma_buf *buf)
{
	return buf->exp_name && !strncmp(buf->exp_name, "mtk_mm", 6);
}

static int ionl_get_iova(struct ionl_client *c, int id, int module_id,
			 u64 *iova, unsigned long *len)
{
	struct ionl_handle *h = ionl_handle_get(c, id);
	struct dma_buf_attachment *att;
	struct sg_table *sgt;
	struct ionl_map *m;
	struct device *dev;
	int ret = 0;

	if (!h)
		return -EINVAL;
	dev = ionl_get_port_dev(module_id);
	if (!dev) {
		ret = -ENODEV;
		goto out;
	}

	mutex_lock(&h->lock);
	list_for_each_entry(m, &h->maps, list) {
		if (m->dev == dev) {
			*iova = sg_dma_address(m->sgt->sgl);
			*len = h->dmabuf->size;
			mutex_unlock(&h->lock);
			goto out;
		}
	}

	att = dma_buf_attach(h->dmabuf, dev);
	if (IS_ERR(att)) {
		ret = PTR_ERR(att);
		goto unlock;
	}
	/* 4.14 left cache maintenance to ION_SYS_CACHE_SYNC */
	att->dma_map_attrs |= DMA_ATTR_SKIP_CPU_SYNC;
	sgt = dma_buf_map_attachment_unlocked(att, DMA_BIDIRECTIONAL);
	if (IS_ERR(sgt)) {
		dma_buf_detach(h->dmabuf, att);
		ret = PTR_ERR(sgt);
		goto unlock;
	}
	*iova = sg_dma_address(sgt->sgl);
	*len = h->dmabuf->size;

	if (ionl_exporter_keeps_iova(h->dmabuf)) {
		dma_buf_unmap_attachment_unlocked(att, sgt, DMA_BIDIRECTIONAL);
		dma_buf_detach(h->dmabuf, att);
		goto unlock;
	}
	m = kzalloc(sizeof(*m), GFP_KERNEL);
	if (!m) {
		dma_buf_unmap_attachment_unlocked(att, sgt, DMA_BIDIRECTIONAL);
		dma_buf_detach(h->dmabuf, att);
		ret = -ENOMEM;
		goto unlock;
	}
	m->dev = dev;
	m->att = att;
	m->sgt = sgt;
	list_add(&m->list, &h->maps);
unlock:
	mutex_unlock(&h->lock);
out:
	ionl_handle_put(h);
	return ret;
}

/* ------------------------------------------------------------------ */
/* ION_IOC_CUSTOM                                                      */

/* layouts of the ion_drv.h structures for 32-bit userspace */
struct compat_ion_sys_cache_sync_param {
	compat_int_t handle;
	compat_uptr_t va;
	compat_uint_t size;
	compat_uint_t sync_type;
	compat_u64 iova;
};

struct compat_ion_sys_get_phys_param {
	compat_int_t handle;
	compat_ulong_t phy_addr;
	compat_ulong_t len;
};

struct compat_ion_sys_data {
	compat_uint_t sys_cmd;
	union {
		struct compat_ion_sys_cache_sync_param cache_sync_param;
		struct compat_ion_sys_get_phys_param get_phys_param;
		struct ion_sys_client_name client_name_param;
		u8 record_param[92];	/* struct ion_sys_record_param */
	};
};

struct compat_ion_mm_config_buffer_param {
	compat_int_t handle;
	compat_int_t module_id;
	compat_uint_t security;
	compat_uint_t coherent;
	compat_uint_t reserve_iova_start;
	compat_uint_t reserve_iova_end;
};

struct compat_ion_mm_buf_debug_info {
	compat_int_t handle;
	char dbg_name[ION_MM_DBG_NAME_LEN];
	compat_uint_t value1;
	compat_uint_t value2;
	compat_uint_t value3;
	compat_uint_t value4;
};

struct compat_ion_mm_pool_info {
	compat_size_t len;
	compat_size_t align;
	compat_uint_t heap_id_mask;
	compat_uint_t flags;
	compat_uint_t ret;
};

struct compat_ion_mm_get_iova_param {
	compat_int_t handle;
	compat_int_t module_id;
	compat_uint_t security;
	compat_uint_t coherent;
	compat_uint_t reserve_iova_start;
	compat_uint_t reserve_iova_end;
	compat_u64 phy_addr;
	compat_ulong_t len;
};

struct compat_ion_mm_data {
	compat_uint_t mm_cmd;
	union {
		struct compat_ion_mm_config_buffer_param config_buffer_param;
		struct compat_ion_mm_buf_debug_info buf_debug_info_param;
		struct compat_ion_mm_pool_info pool_info_param;
		struct compat_ion_mm_get_iova_param get_phys_param;
	};
};

static int ionl_set_handle_info(struct ionl_client *c, int id, int module_id,
				const char *dbg_name)
{
	struct ionl_handle *h = ionl_handle_get(c, id);

	if (!h)
		return -EINVAL;
	mutex_lock(&h->lock);
	if (module_id >= 0)
		h->module_id = module_id;
	if (dbg_name)
		strscpy(h->dbg_name, dbg_name, sizeof(h->dbg_name));
	mutex_unlock(&h->lock);
	ionl_handle_put(h);
	return 0;
}

static long ionl_sys(struct ionl_client *c, void __user *u, bool compat)
{
	union {
		struct ion_sys_data n;
		struct compat_ion_sys_data c32;
	} d;
	size_t sz = compat ? sizeof(d.c32) : sizeof(d.n);
	unsigned int cmd;

	if (copy_from_user(&d, u, sz))
		return -EFAULT;
	cmd = compat ? d.c32.sys_cmd : d.n.sys_cmd;

	switch (cmd) {
	case ION_SYS_CACHE_SYNC:
		if (compat)
			return ionl_cache_sync(c, d.c32.cache_sync_param.handle,
					       d.c32.cache_sync_param.va,
					       d.c32.cache_sync_param.size,
					       d.c32.cache_sync_param.sync_type);
		return ionl_cache_sync(c, d.n.cache_sync_param.handle,
				       (unsigned long)d.n.cache_sync_param.va,
				       d.n.cache_sync_param.size,
				       d.n.cache_sync_param.sync_type);
	case ION_SYS_SET_CLIENT_NAME:
		mutex_lock(&c->lock);
		memcpy(c->name, d.n.client_name_param.name, sizeof(c->name));
		c->name[sizeof(c->name) - 1] = '\0';
		mutex_unlock(&c->lock);
		return 0;
	case ION_SYS_SET_HANDLE_BACKTRACE:
		return 0;
	default:
		ionl_warn_cmd(ION_CMD_SYSTEM, cmd);
		return -EINVAL;
	}
}

static long ionl_mm(struct ionl_client *c, void __user *u, bool compat)
{
	union {
		struct ion_mm_data n;
		struct compat_ion_mm_data c32;
	} d;
	size_t sz = compat ? sizeof(d.c32) : sizeof(d.n);
	unsigned long len;
	unsigned int cmd;
	u64 iova;
	int ret;

	if (copy_from_user(&d, u, sz))
		return -EFAULT;
	cmd = compat ? d.c32.mm_cmd : d.n.mm_cmd;

	switch (cmd) {
	case ION_MM_GET_IOVA:
	case ION_MM_GET_IOVA_EXT:
		if (compat)
			ret = ionl_get_iova(c, d.c32.get_phys_param.handle,
					    d.c32.get_phys_param.module_id,
					    &iova, &len);
		else
			ret = ionl_get_iova(c, d.n.get_phys_param.handle,
					    d.n.get_phys_param.module_id,
					    &iova, &len);
		if (ret)
			return ret;
		if (compat) {
			d.c32.get_phys_param.phy_addr = iova;
			d.c32.get_phys_param.len = len;
		} else {
			d.n.get_phys_param.phy_addr = iova;
			d.n.get_phys_param.len = len;
		}
		return copy_to_user(u, &d, sz) ? -EFAULT : 0;
	case ION_MM_CONFIG_BUFFER:
	case ION_MM_CONFIG_BUFFER_EXT:
		if (compat)
			return ionl_set_handle_info(c,
					d.c32.config_buffer_param.handle,
					d.c32.config_buffer_param.module_id,
					NULL);
		return ionl_set_handle_info(c, d.n.config_buffer_param.handle,
					    d.n.config_buffer_param.module_id,
					    NULL);
	case ION_MM_SET_DEBUG_INFO:
		if (compat) {
			d.c32.buf_debug_info_param.dbg_name[ION_MM_DBG_NAME_LEN - 1] = '\0';
			return ionl_set_handle_info(c,
					d.c32.buf_debug_info_param.handle, -1,
					d.c32.buf_debug_info_param.dbg_name);
		}
		d.n.buf_debug_info_param.dbg_name[ION_MM_DBG_NAME_LEN - 1] = '\0';
		return ionl_set_handle_info(c, d.n.buf_debug_info_param.handle,
					    -1, d.n.buf_debug_info_param.dbg_name);
	case ION_MM_ACQ_CACHE_POOL:
	case ION_MM_QRY_CACHE_POOL:
		return 0;
	default:
		ionl_warn_cmd(ION_CMD_MULTIMEDIA, cmd);
		return -EINVAL;
	}
}

static long ionl_custom(struct ionl_client *c, unsigned int cmd,
			void __user *u, bool compat)
{
	switch (cmd) {
	case ION_CMD_SYSTEM:
		return ionl_sys(c, u, compat);
	case ION_CMD_MULTIMEDIA:
		return ionl_mm(c, u, compat);
	default:
		ionl_warn_cmd(3, cmd);
		return -ENOTTY;
	}
}

/* ------------------------------------------------------------------ */
/* ION_IOC_HEAP_QUERY: the heaps 4.14 registered that are served here  */

static const struct {
	const char *name;
	u32 type;
} ionl_heaps[] = {
	{ "ion_system_heap", ION_HEAP_TYPE_SYSTEM },
	{ "ion_mm_heap", ION_HEAP_TYPE_MULTIMEDIA },
	{ "ion_mm_heap_for_camera", ION_HEAP_TYPE_MULTIMEDIA_FOR_CAMERA },
	{ "ion_sec_heap", ION_HEAP_TYPE_MULTIMEDIA_SEC },
	{ "ion_sec_heap_protected", ION_HEAP_TYPE_MULTIMEDIA_PROT },
	{ "ion_sec_heap_wfd", ION_HEAP_TYPE_MULTIMEDIA_WFD },
};

static long ionl_heap_query(void __user *u)
{
	struct ion_heap_query q;
	struct ion_heap_data hd;
	struct ion_heap_data __user *dst;
	u32 i, n = ARRAY_SIZE(ionl_heaps);

	if (copy_from_user(&q, u, sizeof(q)))
		return -EFAULT;
	if (!q.heaps) {
		q.cnt = n;
		return copy_to_user(u, &q, sizeof(q)) ? -EFAULT : 0;
	}
	dst = u64_to_user_ptr(q.heaps);
	n = min(n, q.cnt);
	for (i = 0; i < n; i++) {
		memset(&hd, 0, sizeof(hd));
		strscpy(hd.name, ionl_heaps[i].name, sizeof(hd.name));
		hd.type = ionl_heaps[i].type;
		hd.heap_id = ionl_heaps[i].type;
		if (copy_to_user(&dst[i], &hd, sizeof(hd)))
			return -EFAULT;
	}
	q.cnt = n;
	return copy_to_user(u, &q, sizeof(q)) ? -EFAULT : 0;
}

/* ------------------------------------------------------------------ */
/* file operations                                                     */

static long ionl_ioctl(struct file *f, unsigned int cmd, unsigned long arg)
{
	struct ionl_client *c = f->private_data;
	void __user *u = (void __user *)arg;
	int ret;

	switch (cmd) {
	case ION_IOC_ALLOC: {
		struct ion_allocation_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		ret = ionl_alloc(c, d.len, d.heap_id_mask, d.flags);
		if (ret < 0)
			return ret;
		d.handle = ret;
		if (copy_to_user(u, &d, sizeof(d))) {
			ionl_free(c, ret);
			return -EFAULT;
		}
		return 0;
	}
	case ION_IOC_FREE: {
		struct ion_handle_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		return ionl_free(c, d.handle);
	}
	case ION_IOC_SHARE:
	case ION_IOC_MAP: {
		struct ion_fd_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		ret = ionl_share(c, d.handle);
		if (ret < 0)
			return ret;
		d.fd = ret;
		return copy_to_user(u, &d, sizeof(d)) ? -EFAULT : 0;
	}
	case ION_IOC_IMPORT: {
		struct ion_fd_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		ret = ionl_import(c, d.fd);
		if (ret < 0)
			return ret;
		d.handle = ret;
		if (copy_to_user(u, &d, sizeof(d))) {
			ionl_free(c, ret);
			return -EFAULT;
		}
		return 0;
	}
	case ION_IOC_SYNC: {
		struct ion_fd_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		return ionl_sync_fd(d.fd);
	}
	case ION_IOC_CUSTOM: {
		struct ion_custom_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		return ionl_custom(c, d.cmd, (void __user *)d.arg, false);
	}
	case ION_IOC_HEAP_QUERY:
		return ionl_heap_query(u);
	default:
		return -ENOTTY;
	}
}

#ifdef CONFIG_COMPAT
struct compat_ion_allocation_data {
	compat_size_t len;
	compat_size_t align;
	compat_uint_t heap_id_mask;
	compat_uint_t flags;
	compat_int_t handle;
};

struct compat_ion_custom_data {
	compat_uint_t cmd;
	compat_ulong_t arg;
};

#define COMPAT_ION_IOC_ALLOC	_IOWR(ION_IOC_MAGIC, 0, \
				      struct compat_ion_allocation_data)
#define COMPAT_ION_IOC_CUSTOM	_IOWR(ION_IOC_MAGIC, 6, \
				      struct compat_ion_custom_data)

static long ionl_compat_ioctl(struct file *f, unsigned int cmd,
			      unsigned long arg)
{
	struct ionl_client *c = f->private_data;
	void __user *u = compat_ptr(arg);
	int ret;

	switch (cmd) {
	case COMPAT_ION_IOC_ALLOC: {
		struct compat_ion_allocation_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		ret = ionl_alloc(c, d.len, d.heap_id_mask, d.flags);
		if (ret < 0)
			return ret;
		d.handle = ret;
		if (copy_to_user(u, &d, sizeof(d))) {
			ionl_free(c, ret);
			return -EFAULT;
		}
		return 0;
	}
	case COMPAT_ION_IOC_CUSTOM: {
		struct compat_ion_custom_data d;

		if (copy_from_user(&d, u, sizeof(d)))
			return -EFAULT;
		return ionl_custom(c, d.cmd, compat_ptr(d.arg), true);
	}
	case ION_IOC_FREE:
	case ION_IOC_SHARE:
	case ION_IOC_MAP:
	case ION_IOC_IMPORT:
	case ION_IOC_SYNC:
	case ION_IOC_HEAP_QUERY:
		return ionl_ioctl(f, cmd, (unsigned long)u);
	default:
		return -ENOTTY;
	}
}
#endif

static int ionl_open(struct inode *inode, struct file *f)
{
	struct ionl_client *c;

	c = kzalloc(sizeof(*c), GFP_KERNEL);
	if (!c)
		return -ENOMEM;
	mutex_init(&c->lock);
	idr_init(&c->handles);
	strscpy(c->name, current->comm, sizeof(c->name));
	f->private_data = c;
	return 0;
}

static int ionl_release(struct inode *inode, struct file *f)
{
	struct ionl_client *c = f->private_data;
	struct ionl_handle *h;
	int id;

	idr_for_each_entry(&c->handles, h, id)
		ionl_handle_put(h);
	idr_destroy(&c->handles);
	kfree(c);
	return 0;
}

static const struct file_operations ionl_fops = {
	.owner		= THIS_MODULE,
	.open		= ionl_open,
	.release	= ionl_release,
	.unlocked_ioctl	= ionl_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl	= ionl_compat_ioctl,
#endif
};

static struct miscdevice ionl_misc = {
	.minor	= MISC_DYNAMIC_MINOR,
	.name	= "ion",
	.fops	= &ionl_fops,
	.mode	= 0666,
};

/*
 * Ports the 4.14 userspace asks IOVAs for that no 6.12 device lists in its
 * iommus (camera raw input L13 MRAWI, CCU L22/L23): the IOMMU only enables a
 * port once a device listing it attaches, and a device joins one IOMMU
 * domain. The device tree adds a node per domain with those ports; bound
 * here, it attaches them and serves their mappings, ahead of other owners.
 */
static int ionl_pseudo_probe(struct platform_device *pdev)
{
	struct iommu_fwspec *fwspec = dev_iommu_fwspec_get(&pdev->dev);
	unsigned int i;
	int ret;

	if (!fwspec || !fwspec->num_ids) {
		dev_err(&pdev->dev, "no IOMMU ports\n");
		return -ENODEV;
	}
	ret = dma_set_mask_and_coherent(&pdev->dev, DMA_BIT_MASK(34));
	if (ret)
		return ret;

	mutex_lock(&ionl_port_lock);
	for (i = 0; i < fwspec->num_ids; i++)
		ionl_pseudo_dev[fwspec->ids[i] & IONL_PORT_MASK] = &pdev->dev;
	mutex_unlock(&ionl_port_lock);
	dev_info(&pdev->dev, "serving %u port(s) from %#x\n", fwspec->num_ids,
		 fwspec->ids[0] & IONL_PORT_MASK);
	return 0;
}

static void ionl_pseudo_remove(struct platform_device *pdev)
{
	int i;

	mutex_lock(&ionl_port_lock);
	for (i = 0; i < IONL_NR_PORTS; i++)
		if (ionl_pseudo_dev[i] == &pdev->dev)
			ionl_pseudo_dev[i] = NULL;
	mutex_unlock(&ionl_port_lock);
}

static const struct of_device_id ionl_pseudo_of_match[] = {
	{ .compatible = "mediatek,ion-legacy-iommu" },
	{}
};
MODULE_DEVICE_TABLE(of, ionl_pseudo_of_match);

static struct platform_driver ionl_pseudo_driver = {
	.probe	= ionl_pseudo_probe,
	.remove	= ionl_pseudo_remove,
	.driver	= {
		.name		= "ion-legacy-iommu",
		.of_match_table	= ionl_pseudo_of_match,
	},
};

static int __init ionl_init(void)
{
	struct platform_device_info info = {
		.name		= "ion_legacy_sync",
		.id		= PLATFORM_DEVID_NONE,
		.dma_mask	= DMA_BIT_MASK(64),
	};
	int ret;

	/* 4.14 sizes, matching the copies in its ion_mm_ioctl/_ion_ioctl */
	BUILD_BUG_ON(sizeof(struct ion_mm_data) != 80);
	BUILD_BUG_ON(sizeof(struct ion_sys_data) != 120);
	BUILD_BUG_ON(offsetof(struct ion_mm_data, get_phys_param.phy_addr) != 40);
#ifdef CONFIG_COMPAT
	BUILD_BUG_ON(sizeof(struct compat_ion_mm_data) != 80);
	BUILD_BUG_ON(sizeof(struct compat_ion_sys_data) != 104);
	BUILD_BUG_ON(offsetof(struct compat_ion_mm_data,
			      get_phys_param.phy_addr) != 32);
	BUILD_BUG_ON(sizeof(struct compat_ion_allocation_data) != 20);
#endif

	/* non-coherent and not behind an IOMMU: syncs reach the caches */
	ionl_sync_pdev = platform_device_register_full(&info);
	if (IS_ERR(ionl_sync_pdev))
		return PTR_ERR(ionl_sync_pdev);

	ionl_scan_ports();

	ret = platform_driver_register(&ionl_pseudo_driver);
	if (ret)
		goto err_ports;
	ret = misc_register(&ionl_misc);
	if (ret)
		goto err_driver;
	return 0;

err_driver:
	platform_driver_unregister(&ionl_pseudo_driver);
err_ports:
	ionl_put_ports();
	platform_device_unregister(ionl_sync_pdev);
	return ret;
}

static void __exit ionl_exit(void)
{
	misc_deregister(&ionl_misc);
	platform_driver_unregister(&ionl_pseudo_driver);
	ionl_put_ports();
	platform_device_unregister(ionl_sync_pdev);
}

module_init(ionl_init);
module_exit(ionl_exit);

MODULE_DESCRIPTION("4.14 ION ioctl ABI on DMA-BUF heaps");
MODULE_LICENSE("GPL");
MODULE_IMPORT_NS(DMA_BUF);
