# SPDX-License-Identifier: GPL-2.0
# The Bazel build makes mtk-lpm-dbg-common-v1-legacy.ko of cpc_v3/*.c, v1/*.c and v1/gs/*.c.
LPM_LEGACY_DIR := $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/lpm_legacy

ccflags-y += -I$(LPM_LEGACY_DIR)/inc
ccflags-y += -I$(LPM_LEGACY_DIR)/inc/lpm_trace_event
ccflags-y += -I$(LPM_LEGACY_DIR)/mtk_lpm_fs
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/include
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/debug
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/debug/v1
ccflags-y += -I$(LPM_LEGACY_DIR)/modules/debug/cpc_v3

obj-$(CONFIG_MTK_LPM_LEGACY) += mtk-lpm-dbg-common-v1-legacy.o
mtk-lpm-dbg-common-v1-legacy-y += ../cpc_v3/mtk_cpuidle_cpc.o
mtk-lpm-dbg-common-v1-legacy-y += ../cpc_v3/mtk_dbg_cpuidle_cpc.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_cpuidle_control.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_cpuidle_fs.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_cpuidle_profile.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_cpuidle_state.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_cpuidle_status.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_fs_common.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_logger.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_pm.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_rc_fs.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_timer.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_dbg_trace.o
mtk-lpm-dbg-common-v1-legacy-y += lpm_pwr_gs.o
mtk-lpm-dbg-common-v1-legacy-y += mtk_cpupm_dbg.o
mtk-lpm-dbg-common-v1-legacy-y += gs/lpm_pwr_gs_common.o
mtk-lpm-dbg-common-v1-legacy-y += gs/lpm_pwr_gs_dump_clk.o
mtk-lpm-dbg-common-v1-legacy-y += gs/lpm_pwr_gs_dump_pmic.o
