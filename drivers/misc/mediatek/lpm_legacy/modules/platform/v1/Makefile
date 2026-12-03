# SPDX-License-Identifier: GPL-2.0
# The Bazel build makes mtk-lpm-plat-v1-legacy.ko of these (local_defines MTK_LPM_MODE_MODULE).
LPM_LEGACY_DIR := $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/lpm_legacy

ccflags-y += -DMTK_LPM_MODE_MODULE
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/platform/v1
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/platform/v1/suspend_v1
ccflags-y += -I$(LPM_LEGACY_DIR)/inc
ccflags-y += -I$(LPM_LEGACY_DIR)/inc/lpm_trace_event
ccflags-y += -I$(LPM_LEGACY_DIR)/mtk_lpm_fs
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mcupm/include

obj-$(CONFIG_MTK_LPM_LEGACY) += mtk-lpm-plat-v1-legacy.o
mtk-lpm-plat-v1-legacy-y += lpm_plat_apmcu.o
mtk-lpm-plat-v1-legacy-y += lpm_plat_apmcu_mbox.o
mtk-lpm-plat-v1-legacy-y += lpm_plat.o
mtk-lpm-plat-v1-legacy-y += suspend_v1/lpm_plat_suspend.o
