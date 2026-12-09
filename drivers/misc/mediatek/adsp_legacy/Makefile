# SPDX-License-Identifier: GPL-2.0
#
# The 4.14 kernel built adsp/common and adsp/mt6885 (the platform it used for MT6893) into
# the kernel; here they are one module, like the ADSP driver of this tree.
ccflags-y += -Wformat
ccflags-y += -DMTK_ADSP_HW_VER=1
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/common
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/common

obj-$(CONFIG_MTK_AUDIODSP_LEGACY) += adsp.o
adsp-y := common/adsp_core.o common/adsp_fs.o common/adsp_semaphore.o \
	common/adsp_logger.o common/adsp_feature_table.o
adsp-y += mt6885/adsp_awake.o mt6885/adsp_clk.o mt6885/adsp_reserved_mem.o \
	mt6885/adsp_platform_driver.o mt6885/adsp_platform.o mt6885/adsp_mbox.o \
	mt6885/adsp_excep.o
