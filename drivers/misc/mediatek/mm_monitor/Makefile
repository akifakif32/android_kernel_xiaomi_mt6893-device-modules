# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/iommu/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3/

obj-$(CONFIG_MTK_MM_MONITOR) += mtk-mm-monitor-controller.o

obj-$(CONFIG_MTK_MM_MONITOR) += mm-monitor-platform-mt6893.o
