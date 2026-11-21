# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(src)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3

obj-$(CONFIG_DEVICE_MODULES_MTK_IOMMU) += mtk_iommu_util.o iommu_debug.o
mtk_iommu_util-y := mtk-iommu-util.o
iommu_debug-y := iommu-debug.o mtk-smmu-ela.o
