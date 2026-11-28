#
# Makefile for all kinds of Fingerprint
#

obj-$(CONFIG_GOODIX_CAP_FINGERPRINT) += goodix_cap/
obj-$(CONFIG_FPC_FINGERPRINT) += fpc/fpc1022_tee.o
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/tee/teei/400/tz_driver/include
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/tee/teei/400/common/include
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/tee/teei/400/public
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/tee/teei/400/public/include
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2/mi_disp
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/include

# 4.14 code: a stale 6.12 prototype builds with a warning and then trips kCFI
# at run time (see mi_disp), so these warnings are errors here
subdir-ccflags-y += -Werror=implicit-function-declaration -Werror=incompatible-pointer-types \
	-Werror=incompatible-function-pointer-types -Werror=int-conversion -Werror=return-type
