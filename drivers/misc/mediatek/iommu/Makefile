# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(src)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3

obj-$(CONFIG_DEVICE_MODULES_MTK_IOMMU) += mtk_iommu_util.o iommu_debug.o
mtk_iommu_util-y := mtk-iommu-util.o
iommu_debug-y := iommu-debug.o mtk-smmu-ela.o

# iommu_gz (only in BUILD.bazel): the pseudo IOMMU for the secure buffers of
# M4U platforms (mt6893-iommu-pseudo node) and its GenieZone part. The
# vcodec, MDP and secure heap use it (is_disable_map_sec, secure mapping).
obj-$(CONFIG_DEVICE_MODULES_MTK_IOMMU) += iommu_gz.o
iommu_gz-y := iommu_gz_dummy.o
ifeq ($(CONFIG_DEVICE_MODULES_ARM_SMMU_V3),)
iommu_gz-y += iommu_pseudo.o
endif
ifneq ($(filter y m,$(CONFIG_MTK_ENABLE_GENIEZONE)),)
iommu_gz-y += iommu_gz_sec.o
endif
CFLAGS_iommu_pseudo.o += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/trusted_mem \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/geniezone/public
CFLAGS_iommu_gz_sec.o += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/trusted_mem \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/geniezone/public
