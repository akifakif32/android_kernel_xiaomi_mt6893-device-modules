# SPDX-License-Identifier: GPL-2.0
#
# The 4.14 kernel built these and the mt6885 platform part (used for MT6893) into the kernel;
# here they are one module, on top of the legacy ADSP and audio IPI drivers.
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/audio_dsp_legacy
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/audio_dsp_legacy/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/common
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/framework
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/tasks/audplayback
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/utility
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/common
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -DMTK_ADSP_HW_VER=1

obj-$(CONFIG_SND_SOC_MTK_AUDIO_DSP) += snd-soc-audiodsp-common.o
snd-soc-audiodsp-common-y := audio_buf.o mtk-dsp-dai.o mtk-dsp-pcm.o mtk-dsp-common.o \
	mtk-dsp-platform-driver.o mtk-dsp-mem-control.o mt6885/dsp-platform-mem-control.o
