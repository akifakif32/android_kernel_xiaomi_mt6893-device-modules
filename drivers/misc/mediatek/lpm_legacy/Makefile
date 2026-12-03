# SPDX-License-Identifier: GPL-2.0
# The Bazel build makes mtk-lpm-legacy.ko of these; Kbuild needs the module line too.
LPM_LEGACY_DIR := $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/lpm_legacy

ccflags-y += -I$(LPM_LEGACY_DIR)
ccflags-y += -I$(LPM_LEGACY_DIR)/inc
ccflags-y += -I$(LPM_LEGACY_DIR)/platform
ccflags-y += -I$(LPM_LEGACY_DIR)/inc/lpm_trace_event
ccflags-y += -I$(LPM_LEGACY_DIR)/lpm_trace_event
ccflags-y += -I$(LPM_LEGACY_DIR)/mtk_lpm_fs
ccflags-y += -I$(LPM_LEGACY_DIR)/modules

obj-$(CONFIG_MTK_LPM_LEGACY) += mtk-lpm-legacy.o
mtk-lpm-legacy-y += lpm_call.o
mtk-lpm-legacy-y += lpm_module.o
mtk-lpm-legacy-y += lpm_registry.o
mtk-lpm-legacy-y += lpm_trace_event/lpm_trace_event.o
mtk-lpm-legacy-y += platform/lpm_platform.o
mtk-lpm-legacy-y += platform/lpm_irqremain.o
mtk-lpm-legacy-y += platform/lpm_resource_ctrl.o
mtk-lpm-legacy-y += platform/lpm_rc.o
mtk-lpm-legacy-y += platform/lpm_trace.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_cpuidle_sysfs.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_lp_sysfs.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_suspend_sysfs.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_spm_sysfs.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_lpm_sysfs.o
mtk-lpm-legacy-y += mtk_lpm_fs/mtk_lp_sysfs_procfs.o

obj-$(CONFIG_MTK_LPM_LEGACY) += modules/
