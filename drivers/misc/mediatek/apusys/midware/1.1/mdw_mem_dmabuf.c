// SPDX-License-Identifier: GPL-2.0
/*
 * DMA-BUF memory backend of the 4.14 midware on 6.12, in place of
 * mdw_mem_ion.c.
 *
 * On 4.14 the midware imported the ION fd of a buffer and asked ION for
 * its IOVA on the APU port (M4U_PORT_L21_APU_FAKE_DATA), or mapped it into
 * the kernel. On 6.12 the fds userspace passes are dma-bufs (ion_legacy
 * hands out dma-buf fds as well), and the APU memory driver (apu_sysmem)
 * maps dma-bufs for the APU through the apu_mem nodes, which carry that
 * same port: map_iova takes the device address from it, map_kva vmaps the
 * buffer. One object per memory backs both, as the ION handle did.
 */

#include <linux/dma-buf.h>
#include <linux/dma-direction.h>
#include <linux/iosys-map.h>
#include <linux/slab.h>

#include "mdw_cmn.h"
#include "mdw_mem.h"
#include "mdw_mem_cmn.h"
#include "apu_sysmem.h"

/* any session id: this midware is the only allocator user here */
#define MDW_MEM_SYSMEM_SESSION 1

struct mdw_mem_dbuf {
	struct dma_buf *dbuf;
	struct iosys_map map;		/* map_kva */
	bool kmapped;
	struct apu_sysmem_map *smap;	/* map_iova */
};

static struct mdw_mem_ops mdw_mem_dbuf_ops;
static struct apu_sysmem_allocator *mdw_mem_dbuf_allocator;

static struct mdw_mem_dbuf *mdw_mem_dbuf_get(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b;

	if (mem->khandle)
		return (struct mdw_mem_dbuf *)mem->khandle;

	b = kzalloc(sizeof(*b), GFP_KERNEL);
	if (!b)
		return ERR_PTR(-ENOMEM);
	b->dbuf = dma_buf_get(mem->fd);
	if (IS_ERR(b->dbuf)) {
		int ret = PTR_ERR(b->dbuf);

		mdw_drv_err("fd(%d) is no dma-buf (%d)\n", mem->fd, ret);
		kfree(b);
		return ERR_PTR(ret);
	}
	mem->khandle = (uint64_t)b;

	return b;
}

static void mdw_mem_dbuf_put(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b = (struct mdw_mem_dbuf *)mem->khandle;

	if (!b || b->kmapped || b->smap)
		return;
	dma_buf_put(b->dbuf);
	kfree(b);
	mem->khandle = 0;
}

static int mdw_mem_dbuf_map_kva(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b = mdw_mem_dbuf_get(mem);
	int ret;

	if (IS_ERR(b))
		return PTR_ERR(b);
	if (b->kmapped)
		return 0;

	ret = dma_buf_vmap_unlocked(b->dbuf, &b->map);
	if (ret) {
		mdw_drv_err("vmap fd(%d) failed (%d)\n", mem->fd, ret);
		mdw_mem_dbuf_put(mem);
		return ret;
	}
	b->kmapped = true;
	mem->kva = (uint64_t)b->map.vaddr;

	return 0;
}

static int mdw_mem_dbuf_unmap_kva(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b = (struct mdw_mem_dbuf *)mem->khandle;

	if (!b || !b->kmapped)
		return -EINVAL;

	dma_buf_vunmap_unlocked(b->dbuf, &b->map);
	b->kmapped = false;
	mem->kva = 0;
	mdw_mem_dbuf_put(mem);

	return 0;
}

/* the argument checks of mdw_mem_ion_check() */
static int mdw_mem_dbuf_check(struct apusys_kmem *mem)
{
	if (mem->align && (mem->align > PAGE_SIZE ||
		(PAGE_SIZE % mem->align))) {
		mdw_drv_err("align argument invalid (%d)\n", mem->align);
		return -EINVAL;
	}
	if (mem->cache > 1) {
		mdw_drv_err("Cache argument invalid (%d)\n", mem->cache);
		return -EINVAL;
	}
	if (mem->iova_size % PAGE_SIZE) {
		mdw_drv_err("iova_size argument invalid 0x%x\n",
			mem->iova_size);
		return -EINVAL;
	}

	return 0;
}

static int mdw_mem_dbuf_map_iova(struct apusys_kmem *mem)
{
	struct apu_sysmem_allocator *a = mdw_mem_dbuf_allocator;
	struct mdw_mem_dbuf *b;

	if (mdw_mem_dbuf_check(mem))
		return -EINVAL;

	b = mdw_mem_dbuf_get(mem);
	if (IS_ERR(b))
		return PTR_ERR(b);
	if (!b->smap) {
		b->smap = a->map(a, b->dbuf, APU_SYSMEM_TYPE_DRAM,
			F_APU_SYSMEM_MAP_TYPE_DEVICE_VA);
		if (!b->smap) {
			mdw_drv_err("map fd(%d) for the APU failed\n", mem->fd);
			mdw_mem_dbuf_put(mem);
			return -ENOMEM;
		}
	}
	/*
	 * The APU domain sits above 4 GB (0x3_0000_0000); the 4.14 interface
	 * gives userspace the low 32 bits, as ION's 34-bit IOVA was stored there.
	 */
	mem->iova = (uint32_t)b->smap->device_va;
	mem->iova_size = (uint32_t)b->smap->size;

	return 0;
}

static int mdw_mem_dbuf_unmap_iova(struct apusys_kmem *mem)
{
	struct apu_sysmem_allocator *a = mdw_mem_dbuf_allocator;
	struct mdw_mem_dbuf *b = (struct mdw_mem_dbuf *)mem->khandle;

	if (!b || !b->smap)
		return -EINVAL;

	a->unmap(a, b->smap);
	b->smap = NULL;
	mem->iova = 0;
	mdw_mem_dbuf_put(mem);

	return 0;
}

/* clean CPU writes for the APU */
static int mdw_mem_dbuf_flush(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b = (struct mdw_mem_dbuf *)mem->khandle;

	if (!b) {
		mdw_drv_err("invalid argument\n");
		return -EINVAL;
	}

	return dma_buf_end_cpu_access(b->dbuf, DMA_TO_DEVICE);
}

/* drop stale CPU lines before reading what the APU wrote */
static int mdw_mem_dbuf_invalidate(struct apusys_kmem *mem)
{
	struct mdw_mem_dbuf *b = (struct mdw_mem_dbuf *)mem->khandle;

	if (!b) {
		mdw_drv_err("invalid argument\n");
		return -EINVAL;
	}

	return dma_buf_begin_cpu_access(b->dbuf, DMA_FROM_DEVICE);
}

/*
 * APUSYS_IOCTL_MEM_ALLOC/FREE: userspace allocates through ION (ion_legacy)
 * and imports; 4.14 was not seen allocating through the midware.
 */
static int mdw_mem_dbuf_alloc(struct apusys_kmem *mem)
{
	return -EOPNOTSUPP;
}

static int mdw_mem_dbuf_free(struct apusys_kmem *mem)
{
	return -EOPNOTSUPP;
}

static void mdw_mem_dbuf_destroy(void)
{
	if (mdw_mem_dbuf_allocator &&
		!apu_sysmem_delete_allocator(mdw_mem_dbuf_allocator))
		mdw_mem_dbuf_allocator = NULL;
}

struct mdw_mem_ops *mdw_mem_dmabuf_init(void)
{
	mdw_mem_dbuf_allocator =
		apu_sysmem_create_allocator(MDW_MEM_SYSMEM_SESSION);
	if (!mdw_mem_dbuf_allocator) {
		mdw_drv_err("no APU memory allocator\n");
		return NULL;
	}

	mdw_mem_dbuf_ops.alloc = mdw_mem_dbuf_alloc;
	mdw_mem_dbuf_ops.free = mdw_mem_dbuf_free;
	mdw_mem_dbuf_ops.flush = mdw_mem_dbuf_flush;
	mdw_mem_dbuf_ops.invalidate = mdw_mem_dbuf_invalidate;
	mdw_mem_dbuf_ops.map_kva = mdw_mem_dbuf_map_kva;
	mdw_mem_dbuf_ops.unmap_kva = mdw_mem_dbuf_unmap_kva;
	mdw_mem_dbuf_ops.map_iova = mdw_mem_dbuf_map_iova;
	mdw_mem_dbuf_ops.unmap_iova = mdw_mem_dbuf_unmap_iova;
	mdw_mem_dbuf_ops.destroy = mdw_mem_dbuf_destroy;

	return &mdw_mem_dbuf_ops;
}
