# SPDX-License-Identifier: GPL-2.0

obj-$(CONFIG_HAVE_MTK_MC)	+= mediatek/

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/memory
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mme
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/clk/mediatek
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mminfra
obj-$(CONFIG_DEVICE_MODULES_MTK_SMI) += mtk-smi.o
