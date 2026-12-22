# SPDX-License-Identifier: GPL-2.0

# MENU Governor Predict(low power) include path
ifeq ($(CONFIG_MTK_ACAO_SUPPORT),y)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/base/power/mcdi/include/
endif

# adsp include path; the audio DSP stack of the 4.14 kernel has its own headers (its task
# IDs differ from the audio DSP driver of this tree)
ifneq ($(CONFIG_MTK_AUDIODSP_LEGACY),)
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/framework
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/tasks/audplayback
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/tasks/call
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/utility
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/common
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/audio_dsp_legacy
else
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/audio_dsp
endif

# spm include path
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/base/power/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat/$(MTK_PLATFORM)/include

# platform driver
obj-$(CONFIG_SND_SOC_MT6885) += snd-soc-mt6885-afe.o
snd-soc-mt6885-afe-objs += \
	mt6885-afe-pcm.o \
	mt6885-afe-clk.o \
	mt6885-afe-gpio.o \
	mt6885-dai-adda.o \
	mt6885-afe-control.o \
	mt6885-dai-i2s.o \
	mt6885-dai-hw-gain.o \
	mt6885-dai-src.o \
	mt6885-dai-pcm.o \
	mt6885-dai-tdm.o \
	mt6885-dai-hostless.o \
	mt6885-misc-control.o

# machine driver
CFLAGS_mt6885-mt6359p.o += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/et7480
obj-$(CONFIG_SND_SOC_MT6885_MT6359P) += mt6885-mt6359p.o
