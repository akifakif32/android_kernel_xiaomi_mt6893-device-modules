# SPDX-License-Identifier: GPL-2.0

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/gpu/mediatek/gpufreq/
# ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/power_throttling/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sched/core_ctl/

# ifeq ($(CONFIG_MTK_GCOV_KERNEL),y)
# GCOV_PROFILE_mtk_bp_thl.o := y
# endif

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/power_throttling/

obj-$(CONFIG_PMIC_LBAT_SERVICE) += pmic_lbat_service.o
obj-$(CONFIG_PMIC_LBAT_SERVICE) += pmic_lvsys_notify.o
obj-$(CONFIG_MTK_DYNAMIC_LOADING_POWER_THROTTLING) += mtk_dynamic_loading_throttling.o
obj-$(CONFIG_MTK_LOW_BATTERY_POWER_THROTTLING) += mtk_low_battery_throttling.o
obj-$(CONFIG_MTK_BATTERY_OC_POWER_THROTTLING) += mtk_battery_oc_throttling.o
obj-$(CONFIG_MTK_BATTERY_PERCENT_THROTTLING) += mtk_bp_thl.o
# Only in BUILD.bazel before: the MTK core_ctl needs register_pt_isolate_cb from it
obj-$(CONFIG_MTK_CPU_POWER_THROTTLING) += mtk_cpu_power_throttling.o
obj-$(CONFIG_MTK_MD_POWER_THROTTLING) += mtk_md_power_throttling.o
# no Kbuild line after the bazel move; apu_top registers its callbacks here
obj-$(CONFIG_MTK_APU_POWER_THROTTLING) += mtk_apu_power_throttling.o

