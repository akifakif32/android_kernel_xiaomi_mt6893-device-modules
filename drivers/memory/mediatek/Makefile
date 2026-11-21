# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/memory/mediatek/


obj-$(CONFIG_MTK_DRAMC) += mtk_dramc.o
mtk_dramc-y := dramc.o dramc_bin.o

ifneq ($(filter y m,$(CONFIG_MTK_EMI_LEGACY)),)
obj-$(CONFIG_MTK_EMI) += emi.o
emi-y := emi_legacy/emi_legacy_v2/emi-cen.o \
	emi_legacy/emi_legacy_v2/emi-isu.o \
	emi_legacy/emi_legacy_v2/emi-dbg.o \
	emi_stub.o
endif
