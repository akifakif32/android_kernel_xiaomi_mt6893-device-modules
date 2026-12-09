# SPDX-License-Identifier: GPL-2.0
#
# The 4.14 kernel built common/framework, common/tasks/call (phone call speech on the DSP)
# and mt6885 (the platform it used for MT6893) into the kernel; here they are one module.
ccflags-y += -Wformat
ccflags-y += -DMTK_ADSP_HW_VER=1
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/framework
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/utility
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/tasks/audplayback
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/audio_ipi_legacy/common/tasks/call
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/common
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/adsp_legacy/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/mt6885
ccflags-y += -I$(DEVICE_MODULES_PATH)/sound/soc/mediatek/common

obj-$(CONFIG_MTK_AUDIODSP_LEGACY) += audio_ipi.o
audio_ipi-y := common/framework/audio_ringbuf.o common/framework/audio_ipi_dma.o \
	common/framework/audio_ipi_driver.o common/framework/audio_ipi_queue.o \
	common/framework/audio_messenger_ipi.o common/framework/audio_task_manager.o \
	common/framework/adsp_ipi_queue.o
audio_ipi-$(CONFIG_MTK_AURISYS_PHONE_CALL_SUPPORT) += common/tasks/call/audio_ipi_client_phone_call.o
audio_ipi-y += mt6885/audio_ipi_platform.o
