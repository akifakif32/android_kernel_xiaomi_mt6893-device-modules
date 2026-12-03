# SPDX-License-Identifier: GPL-2.0
# Xiaomi 11T (agate) charging stack from the 4.14 kernel. The include paths
# stand for the 4.14 ones: drivers/misc/mediatek/pmic (for "include/..."),
# drivers/misc/mediatek/include(/mt-plat, /mt-plat/mt6885/include),
# drivers/misc/mediatek/pmic/include and drivers/power/supply/mediatek/misc.
# The TCPC is the one of this tree.
subdir-ccflags-y += -I$(src)/include -I$(src)/include/mt-plat -I$(src)/include/mach
subdir-ccflags-y += -I$(src)/misc -I$(src)/charger -I$(src)/battery -I$(src)/pmic -I$(src)/pmic/include
subdir-ccflags-y += -I$(src)
subdir-ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/typec/tcpc/inc

# charger_class on its own, loaded before the TCPC driver that uses it.
obj-m += charger/charger_class.o

# The rest is built in on 4.14 and is one module here, which runs the 4.14
# initcalls in order (agate_charger_init.c). 4.14 link order:
# drivers/misc/mediatek/{pmic,power/mt6885}, drivers/power/supply/
# {pmic-voter,battery}.c, mediatek/{battery_agate,charger_agate,misc},
# ti_agate.
obj-m += agate_charger.o
agate_charger-y := agate_charger_init.o \
	pmic/mt6359p/v1/mt6359_gauge.o pmic/mt6359p/v1/pmic_common.o \
	pmic/mtk_pmic_api.o pmic/mt6360/pmu/mt6360_pmu_chg.o pmic/mtk_battery_adc_intf.o \
	power/mt6885/mtk_battery_intf.o \
	pmic-voter.o battery.o \
	battery/mtk_battery.o battery/mtk_power_misc.o \
	battery/mtk_gauge_coulomb_service.o battery/mtk_gauge_class.o \
	battery/mtk_battery_recovery.o battery/mtk_battery_core.o battery/bq27z561_fg.o \
	charger/mtk_charger.o charger/mtk_switch_charging.o \
	charger/mtk_pdc_intf.o charger/mtk_chg_type_det.o charger/mtk_pe40_intf.o \
	charger/mtk_linear_charging.o charger/adapter_class.o \
	charger/mtk_pd_adapter.o charger/mtk_switch_charging2.o charger/mtk_intf.o \
	charger/mtk_pe40.o charger/mtk_pdc.o charger/xmusb350.o \
	misc/mtk_gauge_time_service.o \
	ti/bq25980_charger.o ti/bq2597x_charger.o ti/bq25790_charger.o ti/max77932.o \
	ti/pd_policy_manager.o ti/cp_qc30.o ti/ln8000_charger.o \
	mi_thermal_interface.o

# mi_thermal_interface takes the screen state from the MTK disp notifier.
CFLAGS_mi_thermal_interface.o += -I$(DEVICE_MODULES_PATH)/drivers/gpu/drm/mediatek/mediatek_v2

# The SC8551 ADC of bq2597x_charger scales by float LSBs, between
# kernel_neon_begin() and kernel_neon_end(); 4.14 built it with clang and
# -mno-implicit-float instead of -mgeneral-regs-only.
CFLAGS_ti/bq2597x_charger.o += $(CC_FLAGS_FPU) -mno-implicit-float
CFLAGS_REMOVE_ti/bq2597x_charger.o += $(CC_FLAGS_NO_FPU)
