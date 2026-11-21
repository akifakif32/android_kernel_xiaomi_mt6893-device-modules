# SPDX-License-Identifier: GPL-2.0
#
# Copyright (C) 2021 MediaTek Inc.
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

#ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2 \
#             -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/dpc \
#             -I$(DEVICE_MODULES_PATH)/drivers/devfreq \
#             -I$(DEVICE_MODULES_PATH)/drivers/dma-buf/heaps/ \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmdvfs \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/smi \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat \
#             -I$(DEVICE_MODULES_PATH)/drivers/iommu \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mtk-interconnect \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cmdq/mailbox \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/slbc \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmp \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/tinysys_scmi \
#             -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3 \
#             -I$(DEVICE_MODULES_PATH)/drivers/media/platform/mtk-vcodec \
#             -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mminfra/
#
#ifneq ($(filter y m, $(CONFIG_MTK_MME_SUPPORT)),)
#ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mme
#endif
#
#obj-$(CONFIG_MTK_MML_LEGACY) := mtk-mml.o
#obj-$(CONFIG_MTK_MML) := mtk-mml.o
#
#mtk-mml-legacy-objs := mtk-mml.o
#
#mtk-mml-objs += mtk-mml-monitor.o
#
#mtk-mml-objs += mtk-mml-driver.o
#mtk-mml-objs += mtk-mml-core.o
#mtk-mml-objs += mtk-mml-tile.o
#mtk-mml-objs += mtk-mml-pq-core.o
#mtk-mml-objs += mtk-mml-adaptor.o
#mtk-mml-objs += mtk-mml-drm-adaptor.o
#mtk-mml-objs += mtk-mml-dle-adaptor.o
#mtk-mml-objs += mtk-mml-m2m-adaptor.o
#mtk-mml-objs += mtk-mml-buf.o
#mtk-mml-objs += mtk-mml-sys.o
#mtk-mml-objs += tile_core.o
#mtk-mml-objs += tile_mdp_func.o
#mtk-mml-objs += DpTileScaler.o
## device components
#mtk-mml-objs += mtk-mml-aal.o
#mtk-mml-objs += mtk-mml-color.o
#mtk-mml-objs += mtk-mml-fg.o
#mtk-mml-objs += mtk-mml-fg-fw.o
#mtk-mml-objs += mtk-mml-hdr.o
#mtk-mml-objs += mtk-mml-mutex.o
#mtk-mml-objs += mtk-mml-rdma.o
#mtk-mml-objs += mtk-mml-rsz.o
#mtk-mml-objs += mtk-mml-rsz-fw.o
#mtk-mml-objs += mtk-mml-pq-rdma.o
#mtk-mml-objs += mtk-mml-pq-birsz.o
#mtk-mml-objs += mtk-mml-pq-birsz-fw.o
#mtk-mml-objs += mtk-mml-tcc.o
#mtk-mml-objs += mtk-mml-tdshp.o
#mtk-mml-objs += mtk-mml-wrot.o
#mtk-mml-objs += mtk-mml-rrot.o
#mtk-mml-objs += mtk-mml-merge.o
#mtk-mml-objs += mtk-mml-c3d.o
#mtk-mml-objs += mtk-mml-dpc.o
#mtk-mml-objs += mtk-mml-wdma.o
#mtk-mml-objs += mtk-mml-chist.o
#
## mml call sspm support
#mtk-mml-objs += mtk-mml-scmi.o
#
#ifneq (,$(strip $(CONFIG_MMPROFILE)))
#mtk-mml-objs += mtk-mml-mmp.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6878.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6878.o
#mtk-mml-mt6878-objs := mtk-mml-tp-mt6878.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6886.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6886.o
#mtk-mml-mt6886-objs := mtk-mml-tp-mt6886.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6895.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6895.o
#mtk-mml-mt6895-objs := mtk-mml-tp-mt6895.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6897.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6897.o
#mtk-mml-mt6897-objs := mtk-mml-tp-mt6897.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6899.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6899.o
#mtk-mml-mt6899-objs := mtk-mml-tp-mt6899.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6983.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6983.o
#mtk-mml-mt6983-objs := mtk-mml-tp-mt6983.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6985.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6985.o
#mtk-mml-mt6985-objs := mtk-mml-tp-mt6985.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6989.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6989.o
#mtk-mml-mt6989-objs := mtk-mml-tp-mt6989.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6991.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6991.o
#mtk-mml-mt6991-objs := mtk-mml-tp-mt6991.o
#endif
#
#ifneq ($(wildcard $(src)/mtk-mml-tp-mt6993.c),)
#obj-$(CONFIG_MTK_MML) += mtk-mml-mt6993.o
#mtk-mml-mt6993-objs := mtk-mml-tp-mt6993.o
#endif
#
## for unit test
#ifeq ($(strip $(CONFIG_MTK_MML_DEBUG)),y)
#mtk-mml-objs += mtk-mml-test.o
#endif
#
## for FPGA early porting
#ifeq ($(strip $(CONFIG_FPGA_EARLY_PORTING)),y)
#ccflags-y += -DMML_FPGA
#endif
#
#ccflags-y += -DMML_DL_SUPPORT
#ccflags-y += -DMML_STASH_SUPPORT
#
#ifeq ($(strip $(MGK_INTERNAL)),true)
#ccflags-y += -DMML_IR_SUPPORT
#endif

# --- Kbuild ile derleme (BUILD.bazel 'mtk-mml' ve platform hedeflerinden uretildi) ---
# Bazel'in platform listesinde (6878/6895/6991/6993) mt6893 yok, ama mtk-mml-tp-mt6893.c depoda var.
ccflags-y += -DMML_STASH_SUPPORT=1 -DMML_DL_SUPPORT=1
ccflags-y += -I$(src) \
	-I$(DEVICE_MODULES_PATH)/drivers/devfreq \
	-I$(DEVICE_MODULES_PATH)/drivers/dma-buf/heaps \
	-I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/dpc \
	-I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2 \
	-I$(DEVICE_MODULES_PATH)/drivers/iommu \
	-I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3 \
	-I$(DEVICE_MODULES_PATH)/drivers/media/platform/mtk-vcodec \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cmdq/mailbox \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cmdq \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mme \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmdvfs \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mminfra \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmp \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mtk-interconnect \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/slbc \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/smi \
	-I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/tinysys_scmi
ccflags-y += -Wno-unused-but-set-parameter -Wno-dangling-else -Wno-unused-variable \
	-Wno-unused-label -Wno-uninitialized -Wno-shift-op-parentheses -Wno-format \
	-Wno-format-insufficient-args -Wno-unused-function -Wno-missing-braces \
	-Wno-macro-redefined -Wno-frame-larger-than -Wno-undefined-internal \
	-Wno-implicit-function-declaration -Wno-switch -Wno-misleading-indentation \
	-Wno-int-conversion -Wno-visibility -Wno-c23-extensions -Wno-implicit-fallthrough \
	-Wno-compare-distinct-pointer-types -Wno-logical-op-parentheses -Wno-error
ccflags-y += -Wno-error=incompatible-pointer-types -Wno-error=incompatible-function-pointer-types \
	-Wno-error=int-conversion -Wno-error=return-type

obj-$(CONFIG_DEVICE_MODULES_DRM_MEDIATEK) += mtk-mml.o
mtk-mml-y := DpTileScaler.o \
	mtk-mml-aal.o \
	mtk-mml-adaptor.o \
	mtk-mml-buf.o \
	mtk-mml-c3d.o \
	mtk-mml-chist.o \
	mtk-mml-color.o \
	mtk-mml-core.o \
	mtk-mml-dbgtp.o \
	mtk-mml-dle-adaptor.o \
	mtk-mml-dpc.o \
	mtk-mml-driver.o \
	mtk-mml-drm-adaptor.o \
	mtk-mml-fg.o \
	mtk-mml-fg-fw.o \
	mtk-mml-hdr.o \
	mtk-mml-m2m-adaptor.o \
	mtk-mml-merge.o \
	mtk-mml-mmp.o \
	mtk-mml-monitor.o \
	mtk-mml-mutex.o \
	mtk-mml-pq-birsz.o \
	mtk-mml-pq-birsz-fw.o \
	mtk-mml-pq-core.o \
	mtk-mml-pq-rdma.o \
	mtk-mml-rdma.o \
	mtk-mml-rrot.o \
	mtk-mml-rsz.o \
	mtk-mml-rsz-fw.o \
	mtk-mml-scmi.o \
	mtk-mml-sys.o \
	mtk-mml-tcc.o \
	mtk-mml-tdshp.o \
	mtk-mml-tile.o \
	mtk-mml-wdma.o \
	mtk-mml-wrot.o \
	tile_core.o \
	tile_mdp_func.o

obj-$(CONFIG_DEVICE_MODULES_DRM_MEDIATEK) += mtk-mml-mt6893.o
mtk-mml-mt6893-y := mtk-mml-tp-mt6893.o
