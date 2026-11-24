/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __AGATE_CHARGER_INIT_H__
#define __AGATE_CHARGER_INIT_H__

#include <linux/init.h>
#include <linux/types.h>

/* The initcalls of the stock 4.14 charging stack, see agate_charger_init.c */
int __init gauge_class_init(void);
s32 __init mt_charger_det_init(void);
int __init adapter_class_init(void);
int __init mt6359_gauge_init(void);
int __init mt6360_pmu_chg_init(void);
int __init battery_init(void);
int __init bq_fg_init(void);
int __init mtk_pd_adapter_init(void);
int __init xmusb350_charger_init(void);
int __init gauge_timer_service_init(void);
int __init bq25980_init(void);
int __init bq2597x_charger_init(void);
int __init bq25790_charger_init(void);
int __init max77932_init(void);
int __init usbpd_pm_init(void);
int __init ln8000_init(void);
int __init mtk_charger_init(void);
int __init cp_qc30_init(void);

#endif /* __AGATE_CHARGER_INIT_H__ */
