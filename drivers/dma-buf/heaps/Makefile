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
