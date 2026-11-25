#
# Copyright (C) 2018 MediaTek Inc.
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
# See http://www.gnu.org/licenses/gpl-2.0.html for more details.
#

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sspm/v2/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/qos/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/gpufreq/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/ged/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/mt-plat/

ifeq ($(CONFIG_MTK_GPU_SUPPORT),y)
ccflags-$(CONFIG_MTK_QOS_FRAMEWORK) += -DMTK_QOS_FRAMEWORK
$(info *GPU BM QoS 2.0 QOS Framework defined)
endif

ifeq ($(CONFIG_MTK_TINYSYS_SSPM_V3),y)
ccflags-y += -DMTK_SCMI
$(info *GPU BM QoS 2.0 SCMI defined)
endif

# MT6893's SSPM speaks the v2 IPI, and the 6.12 QoS framework that mtk_gpu_qos
# needs (mtk_qos) only builds for the SSPM v3 SCMI path: mtk_qos_common.c calls
# qos_ipi_to_sspm_scmi_command(). Use the bring-up provider of the same API
# (BUILD.bazel builds both), which needs no QoS backend.
#obj-$(CONFIG_MTK_GPU_SUPPORT) += mtk_gpu_qos.o
#mtk_gpu_qos-y := gpu_bm.o

obj-$(CONFIG_MTK_GPU_SUPPORT) += mtk_gpu_qos_bringup.o
mtk_gpu_qos_bringup-y := gpu_bm_bringup.o

