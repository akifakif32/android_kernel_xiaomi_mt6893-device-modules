# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(src)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3

obj-$(CONFIG_DEVICE_MODULES_DMABUF_HEAPS_SYSTEM) += system_heap.o
system_heap-y := mtk-deferred-free-helper.o \
	mtk_cache_pool.o \
	mtk_dmabuf_monitor.o \
	mtk_page_pool.o \
	mtk_system_heap.o

# mtk_sec_heap (only in BUILD.bazel): the secure dma-buf heaps (mtk_svp,
# mtk_prot, mtk_wfd...) on top of the trusted memory subsystem. The vcodec
# and MDP resolve secure buffers through it (dmabuf_to_secure_handle).
ifneq ($(filter y m,$(CONFIG_MTK_TRUSTED_MEMORY_SUBSYSTEM)),)
obj-$(CONFIG_DEVICE_MODULES_DMABUF_HEAPS_SYSTEM) += mtk_sec_heap.o
mtk_sec_heap-y := mtk_sec_heap_main.o mtk_tmem_interop.o
CFLAGS_mtk_sec_heap_main.o += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/iommu \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/trusted_mem
CFLAGS_mtk_tmem_interop.o += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/iommu \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/trusted_mem
endif
