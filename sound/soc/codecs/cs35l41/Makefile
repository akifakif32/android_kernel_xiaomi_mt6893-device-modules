# SPDX-License-Identifier: GPL-2.0
#
# 4.14 built cs35l41.o + cs35l41-tables.o (SND_SOC_CS35L41), cs35l41-i2c.o (SND_SOC_CS35L41_I2C) and wm_adsp.o
# (SND_SOC_WM_ADSP) into the kernel. Here they are one module; wm_adsp.o is the driver's private copy. The i2c
# driver reports the amplifier type with mtk_spk_set_type() like the other MTK smart PA drivers.
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/common

snd-soc-cs35l41-xiaomi-y := cs35l41.o cs35l41-tables.o cs35l41-i2c.o wm_adsp.o
obj-$(CONFIG_DEVICE_MODULES_SND_SOC_CS35L41) += snd-soc-cs35l41-xiaomi.o
