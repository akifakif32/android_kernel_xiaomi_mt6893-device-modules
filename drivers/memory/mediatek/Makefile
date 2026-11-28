# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/memory/mediatek/


obj-$(CONFIG_MTK_DRAMC) += mtk_dramc.o
mtk_dramc-y := dramc.o dramc_bin.o

ifneq ($(filter y m,$(CONFIG_MTK_EMI_LEGACY)),)
obj-$(CONFIG_MTK_EMI) += emi.o
emi-y := emi_legacy/emi_legacy_v2/emi-cen.o \
	emi_legacy/emi_legacy_v2/emi-isu.o \
	emi_legacy/emi_legacy_v2/emi-dbg.o
# As BUILD.bazel: emi depends on emi-mpu (emimpu_ap_region_init), the
# legacy EMI MPU driver, which the connectivity drivers use too
obj-$(CONFIG_MTK_EMI) += emi-mpu.o
emi-mpu-y := emi_legacy/emi_legacy_v2/mtk-emi-mpu.o
endif
