# SPDX-License-Identifier: GPL-2.0
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat

ifneq ($(filter y m, $(CONFIG_MTK_MME_SUPPORT)),)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mme
endif

obj-$(CONFIG_DRM_PANEL_NT37801_MSYNC2_RTE) += panel-nt37801-msync2-rte.o
obj-$(CONFIG_DRM_PANEL_BOE_TV106C9MLL0) += ocp2138_i2c.o
obj-$(CONFIG_DRM_PANEL_MAXIAM_MAX96851) += panel-maxiam-max96851.o
obj-$(CONFIG_DRM_PANEL_AC160_P_3_A0004_CMD_PANEL) += AC160_P_3_A0004_cmd_panel.o
obj-$(CONFIG_DRM_PANEL_AC160_P_7_A0001_CMD_PANEL) += AC160_P_7_A0001_cmd_panel.o
obj-$(CONFIG_DRM_PANEL_AC124_P_3_A0004_CMD_PANEL) += ac124_p_3_a0004_cmd_panel.o
obj-$(CONFIG_DRM_PANEL_AC124_P_B_A0012_CMD_PANEL) += ac124_p_b_a0012_cmd_panel.o
obj-$(CONFIG_DRM_PANEL_K11T_42_02_0A_DSC_CMD) += panel-k11t-42-02-0a-dsc-cmd.o
# the k11t panel uses the Xiaomi display layer headers, as on 4.14
CFLAGS_panel-k11t-42-02-0a-dsc-cmd.o += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2 -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2/mi_disp
CFLAGS_panel-k11t-42-02-0a-dsc-cmd.o += -Werror=implicit-function-declaration -Werror=incompatible-pointer-types -Werror=incompatible-function-pointer-types -Werror=int-conversion -Werror=return-type

ccflags-$(CONFIG_DRM_MEDIATEK_PANEL) += -I$(DEVICE_MODULES_PATH)/drivers/leds/
