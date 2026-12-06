#
# Copyright (C) 2015 MediaTek Inc.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# The CM manager was only defined in BUILD.bazel, and there without an MT6893
# target. 4.14 built cm_mgr_v1 in (CONFIG_MTK_CM_MGR=y): the SSPM firmware
# runs the CPU/memory algorithm and raises the DRAM level (DVFSRC_SW_REQ2)
# while a CPU stalls on memory with the screen on; the kernel enables and
# configures it over the CM IPI. Without it the DRAM stayed at its
# bandwidth level and a load chasing memory on the prime core took 270-370
# ns an access instead of 165. Same split as Bazel and the MTK 6.6 Kbuild:
# the common part and the platform part. MT6893 has the SSPM v2 IPI (not
# SCMI), which the common part selects when CONFIG_MTK_CM_IPI is not set, so
# the SCMI-only mtk_cm_ipi module is left out.
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cm_mgr_legacy_v1
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sspm/v2
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cpufreq_v2/inc

obj-$(CONFIG_MTK_CM_MGR_LEGACY_V1) += mtk_cm_mgr_legacy_v1.o
mtk_cm_mgr_legacy_v1-y := mtk_cm_mgr_common.o
obj-$(CONFIG_MTK_CM_MGR_MT6893) += mtk_cm_mgr_mt6893.o
