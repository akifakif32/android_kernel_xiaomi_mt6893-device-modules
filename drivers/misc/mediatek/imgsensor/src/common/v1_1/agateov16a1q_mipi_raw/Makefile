#include $(srctree)/drivers/misc/mediatek/Makefile.custom

# 4.14 linked the sensor as a built-in object (obj-y); 6.12 builds imgsensor as the
# imgsensor_isp6s module, so the sensor object goes into its -objs list like the other v1_1 drivers.
ifneq (,$(filter $(CONFIG_MTK_IMGSENSOR), m y))
imgsensor_isp6s-objs += $(subdrv-rpath)/agateov16a1qmipiraw_Sensor.o
endif

# digital_gain_calc() scales with float, between kernel_neon_begin() and kernel_neon_end(); 4.14 built it
# with clang and -mno-implicit-float, 6.12 builds with -mgeneral-regs-only, which turns the float math into
# soft-float libcalls (__mulsf3 ...) that the module cannot resolve.
CFLAGS_$(subdrv-rpath)/agateov16a1qmipiraw_Sensor.o += $(CC_FLAGS_FPU) -mno-implicit-float
CFLAGS_REMOVE_$(subdrv-rpath)/agateov16a1qmipiraw_Sensor.o += $(CC_FLAGS_NO_FPU)
