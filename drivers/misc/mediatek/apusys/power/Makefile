# # common part
# ccflags-y += -I$(srctree)/drivers/devfreq/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/soc/mediatek/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/debug/
# # for mtk_sip_svc.h
# ccflags-y += -I$(DEVICE_MODULES_PATH)/include/linux/soc/mediatek/

# # apusys power driver v2.5
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/include/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/2.5/inc/
# SRC := 2.5/common/apu-clk.o 2.5/common/apu-common.o 2.5/common/apu-regulator.o 2.5/common/apu-rpc.o 2.5/common/apu-of.o 2.5/common/apu-plat.o  2.5/common/apu-driver.o 2.5/common/apu-dbg.o 2.5/common/apu-trace.o
# SRC += 2.5/governor/gov-apusys.o 2.5/governor/gov-user.o 2.5/governor/common.o 2.5/governor/gov-constrain.o 2.5/governor/gov-apusys-pe.o
# SRC += 2.5/devices/dev-freq-core.o 2.5/devices/dev-freq-conn.o 2.5/devices/dev-freq-vpu.o 2.5/devices/dev-freq-mdla.o 2.5/devices/dev-cb.o 2.5/devices/dev-freq-iommu.o 2.5/devices/dev-vb.o
# SRC += 2.5/backward_compatible/apu_power_table.o

# # apusys power driver v3.0
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/inc/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/inc/platform/
# SRC += 3.0/aputop_drv.o
# SRC += 3.0/aputop_rpmsg.o
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6983_aputop.c),)
# subdir-ccflags-y += -DMT6983_PLAT_DATA
# SRC += 3.0/platform/mt6983_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6983_pwr_func.c),)
# SRC += 3.0/platform/mt6983_pwr_func.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6879_aputop.c),)
# subdir-ccflags-y += -DMT6879_PLAT_DATA
# SRC += 3.0/platform/mt6879_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6879_pwr_func.c),)
# SRC += 3.0/platform/mt6879_pwr_func.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6897_aputop.c),)
# subdir-ccflags-y += -DMT6897_PLAT_DATA
# SRC += 3.0/platform/mt6897_aputop.o
# SRC += 3.0/platform/mt6897_ao.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6897_pwr_func.c),)
# SRC += 3.0/platform/mt6897_pwr_func.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6895_aputop.c),)
# subdir-ccflags-y += -DMT6895_PLAT_DATA
# SRC += 3.0/platform/mt6895_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6895_pwr_func.c),)
# SRC += 3.0/platform/mt6895_pwr_func.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6985_aputop.c),)
# subdir-ccflags-y += -DMT6985_PLAT_DATA
# SRC += 3.0/platform/mt6985_aputop.o
# SRC += 3.0/platform/mt6985_ao.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6985_pwr_func.c),)
# SRC += 3.0/platform/mt6985_pwr_func.o
# endif

# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6886_aputop.c),)
# subdir-ccflags-y += -DMT6886_PLAT_DATA
# SRC += 3.0/platform/mt6886_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6886_pwr_func.c),)
# SRC += 3.0/platform/mt6886_pwr_func.o
# endif

# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt8188_aputop.c),)
# subdir-ccflags-y += -DMT8188_PLAT_DATA
# SRC += 3.0/platform/mt8188_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt8188_pwr_func.c),)
# SRC += 3.0/platform/mt8188_pwr_func.o
# endif

# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6989_aputop.c),)
# subdir-ccflags-y += -DMT6989_PLAT_DATA
# SRC += 3.0/platform/mt6989_aputop.o
# SRC += 3.0/platform/mt6989_ao.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6989_pwr_func.c),)
# SRC += 3.0/platform/mt6989_pwr_func.o
# endif

# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6991_aputop.c),)
# subdir-ccflags-y += -DMT6991_PLAT_DATA
# SRC += 3.0/platform/mt6991_aputop.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6991_pwr_func.c),)
# SRC += 3.0/platform/mt6991_pwr_func.o
# endif

# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6993_aputop.c),)
# subdir-ccflags-y += -DMT6993_PLAT_DATA
# SRC += 3.0/platform/mt6993_aputop.o
# SRC += 3.0/platform/mt6993_ao.o
# SRC += 3.0/platform/mt6993_pwr_ce.o
# SRC += 3.0/platform/mt6993_apuce_impl.o
# endif
# ifneq ($(wildcard $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power/3.0/platform/mt6993_pwr_func.c),)
# SRC += 3.0/platform/mt6993_pwr_func.o
# endif

# SRC += apu_top_entry.o

# ifneq (,$(findstring aging,$(PROJECT_DTB_NAMES)))
# subdir-ccflags-y += -DAGING_MARGIN
# endif

# obj-$(CONFIG_MTK_APUSYS_SUPPORT) += apu_top.o
# apu_top-objs = $(SRC)

ifeq ($(CONFIG_MTK_APUSYS_MT6893),y)
# apu_top.ko for the MT6885/MT6893 APU (power 2.5, "mtk688x,apu*" nodes), from
# BUILD.bazel: the 2.5 framework (without apu-tag.c, as there) and the 3.0
# common code apu_top_entry.c calls; no 3.0 platform is built.
PWR := $(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/power

ccflags-y += -I$(srctree)/drivers/devfreq
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/soc/mediatek
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/debug
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/apusys/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/include/linux/soc/mediatek
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/power_throttling/
ccflags-y += -I$(PWR)/2.5/common -I$(PWR)/2.5/inc -I$(PWR)/2.5/inc/events
ccflags-y += -I$(PWR)/3.0/inc -I$(PWR)/3.0/inc/platform -I$(PWR)

obj-$(CONFIG_MTK_APUSYS_SUPPORT) += apu_top.o
apu_top-y := apu_top_entry.o
apu_top-y += 2.5/backward_compatible/apu_power_table.o
apu_top-y += 2.5/common/apu-clk.o 2.5/common/apu-common.o 2.5/common/apu-regulator.o
apu_top-y += 2.5/common/apu-rpc.o 2.5/common/apu-of.o 2.5/common/apu-plat.o
apu_top-y += 2.5/common/apu-driver.o 2.5/common/apu-dbg.o 2.5/common/apu-trace.o
apu_top-y += 2.5/devices/dev-cb.o 2.5/devices/dev-freq-conn.o 2.5/devices/dev-freq-core.o
apu_top-y += 2.5/devices/dev-freq-iommu.o 2.5/devices/dev-freq-mdla.o
apu_top-y += 2.5/devices/dev-freq-vpu.o 2.5/devices/dev-vb.o
apu_top-y += 2.5/governor/common.o 2.5/governor/gov-apusys.o 2.5/governor/gov-apusys-pe.o
apu_top-y += 2.5/governor/gov-constrain.o 2.5/governor/gov-user.o
apu_top-y += 3.0/aputop_cdev.o 3.0/aputop_drv.o 3.0/aputop_rpmsg.o
endif
