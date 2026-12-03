# SPDX-License-Identifier: GPL-2.0

# The 4.14 build linked these into the kernel (obj-y); here they make one
# module, as in its commented elliptic_driver-y lines.
ccflags-y := -I$(src) -Wall -Werror
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/scp/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/scp/rv
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sensor/xiaomi_agate/core

# EXTRA_CFLAGS += -DDEBUG

obj-$(CONFIG_MTK_ULTRASND_PROXIMITY) += elliptic_driver.o
elliptic_driver-y := elliptic.o
elliptic_driver-y += elliptic_mixer_controls.o
elliptic_driver-y += io_modules/mtk/elliptic_data_mtk_io.o
elliptic_driver-y += elliptic_sysfs.o
