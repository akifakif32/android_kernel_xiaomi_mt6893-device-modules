// SPDX-License-Identifier: GPL-2.0
/*
 * The stock 4.14 kernel of the Xiaomi 11T (agate) builds its charging stack
 * in. Its initcalls run by level and, within a level, in link order
 * (drivers/misc before drivers/power; in drivers/power/supply, mediatek/
 * battery_agate, charger_agate and misc, then ti_agate):
 *
 *   subsys  battery_agate/mtk_gauge_class.c   gauge_class_init()
 *           charger_agate/charger_class.c     charger_class_init()
 *           charger_agate/mtk_chg_type_det.c  mt_charger_det_init()
 *           charger_agate/adapter_class.c     adapter_class_init()
 *   device  pmic/mt6359p/v1/mt6359_gauge.c    mt6359_gauge_init()
 *           pmic/mt6360/pmu/mt6360_pmu_chg.c  mt6360_pmu_chg_driver
 *           battery_agate/mtk_battery.c       battery_init()
 *           battery_agate/bq27z561_fg.c       bq_fg_driver
 *           charger_agate/mtk_pd_adapter.c    mtk_pd_adapter_init()
 *           charger_agate/xmusb350.c          xmusb350_charger_driver
 *           misc/mtk_gauge_time_service.c     gauge_timer_service_init()
 *           ti_agate/bq25980_charger.c        bq25980_driver
 *           ti_agate/bq2597x_charger.c        bq2597x_charger_driver
 *           ti_agate/bq25790_charger.c        bq25790_charger_driver
 *           ti_agate/max77932.c               max77932_driver
 *           ti_agate/pd_policy_manager.c      usbpd_pm_driver
 *           ti_agate/ln8000_charger.c         ln8000_driver
 *   late    charger_agate/mtk_charger.c       mtk_charger_init()
 *           ti_agate/cp_qc30.c                cp_qc30_init()
 *
 * The parts call each other both ways, so here the stack is one module and
 * this runs those initcalls in the same order. As on 4.14, one failing does
 * not stop the others. There is no module_exit: the built-in stack was
 * never torn down (battery_exit() is empty).
 *
 * charger_class is a module of its own: the MT6360 TCPC driver uses it,
 * and as on 4.14 the TCPC has to be up before the rest of the stack (the
 * charger type detection, the PD adapter and the QC3 policy look it up
 * when they probe). It loads first, the TCPC next, then this module.
 */

#include <linux/kernel.h>
#include <linux/module.h>

#include "agate_charger_init.h"

static const struct {
	const char *name;
	int (*init)(void);
} agate_charger_initcalls[] __initconst = {
	/* subsys_initcall */
	{ "gauge_class_init", gauge_class_init },
	{ "mt_charger_det_init", mt_charger_det_init },
	{ "adapter_class_init", adapter_class_init },
	/* device_initcall */
	{ "mt6359_gauge_init", mt6359_gauge_init },
	{ "mt6360_pmu_chg_init", mt6360_pmu_chg_init },
	{ "battery_init", battery_init },
	{ "bq_fg_init", bq_fg_init },
	{ "mtk_pd_adapter_init", mtk_pd_adapter_init },
	{ "xmusb350_charger_init", xmusb350_charger_init },
	{ "gauge_timer_service_init", gauge_timer_service_init },
	{ "bq25980_init", bq25980_init },
	{ "bq2597x_charger_init", bq2597x_charger_init },
	{ "bq25790_charger_init", bq25790_charger_init },
	{ "max77932_init", max77932_init },
	{ "usbpd_pm_init", usbpd_pm_init },
	{ "ln8000_init", ln8000_init },
	/* late_initcall */
	{ "mtk_charger_init", mtk_charger_init },
	{ "cp_qc30_init", cp_qc30_init },
};

static int __init agate_charger_init(void)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(agate_charger_initcalls); i++) {
		ret = agate_charger_initcalls[i].init();
		if (ret)
			pr_err("%s: %s returned %d\n", __func__,
			       agate_charger_initcalls[i].name, ret);
	}

	return 0;
}
module_init(agate_charger_init);

MODULE_DESCRIPTION("Xiaomi 11T (agate) charging stack");
MODULE_LICENSE("GPL");
