/*
 * Copyright (C) 2019 MediaTek Inc.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 */

#ifdef pr_fmt
#undef pr_fmt
#endif
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/printk.h>
#include <linux/types.h>
#include <linux/kobject.h>
#include <linux/workqueue.h>
#include "mt-plat/mtk_thermal_monitor.h"
#include "gpufreq_v2_legacy.h"

#define mtk_cooler_gpu_dprintk(fmt, args...)	\
	pr_notice("thermal/cooler/gpu " fmt, ##args)

/*
 * 4.14 limited the GPU with mt_gpufreq_thermal_protect(power) of the v1
 * gpufreq, by the power of OPP (state + gpu_max_opp) of the table the
 * gpufreq handed to the CPU zone (mtk_gpufreq_register). MT6893 on 6.12
 * runs the v2_legacy gpufreq, whose counterpart is
 * gpufreq_set_limit_by_power() with the thermal AP limiter; its working
 * table already starts at the top OPP of the segment.
 */
static struct thermal_cooling_device
*cl_gpu_dev = { 0 };
static unsigned int g_cl_id;
static unsigned int g_gpu_level;
static int g_gpu_opp_num;

static int mtk_cl_gpu_get_max_state
(struct thermal_cooling_device *cdev, unsigned long *state)
{
	*state = g_gpu_opp_num - 1;
	return 0;
}

	static int mtk_cl_gpu_get_cur_state
(struct thermal_cooling_device *cdev, unsigned long *state)
{
	*state = g_gpu_level;
	return 0;
}

static int mtk_cl_gpu_set_cur_state
(struct thermal_cooling_device *cdev, unsigned long state)
{
	unsigned int power;

	if (state < g_gpu_opp_num) {
		g_gpu_level = state;
		if (g_gpu_level == 0) {
			mtk_cooler_gpu_dprintk("%d\n", g_gpu_level);
			/* 4.14: mt_gpufreq_thermal_protect(0), no limit */
			gpufreq_set_limit_by_power(TARGET_DEFAULT,
				LIMIT_THERMAL_AP, GPUPPM_RESET_IDX,
				GPUPPM_KEEP_IDX);
		} else {
			power = gpufreq_get_power_by_idx(TARGET_DEFAULT,
				g_gpu_level);
			mtk_cooler_gpu_dprintk("%d %u %u\n", g_gpu_level,
				gpufreq_get_freq_by_idx(TARGET_DEFAULT,
					g_gpu_level), power);
			gpufreq_set_limit_by_power(TARGET_DEFAULT,
				LIMIT_THERMAL_AP, power, GPUPPM_KEEP_IDX);
		}
	} else {
		mtk_cooler_gpu_dprintk(
			"%s: state=%ld, GPU_OPP=%d\n",
			__func__, state, g_gpu_opp_num);
	}

	return 0;
}

/*
 * The 4.14 .get_available hook (a Xiaomi addition to the cooling device
 * ops, listing the OPPs) has no 6.12 counterpart; the table is in the
 * gpufreq procfs.
 */
static struct thermal_cooling_device_ops mtk_cl_gpu_ops = {
	.get_max_state = mtk_cl_gpu_get_max_state,
	.get_cur_state = mtk_cl_gpu_get_cur_state,
	.set_cur_state = mtk_cl_gpu_set_cur_state,
};

/*
 * 6.12 reads max_state once, at registration, and the gpufreq platform
 * module (mtk_gpufreq_mt6893) loads after this one: register the cooler
 * when its working table is there, well before mi_thermald starts.
 */
#define MTK_CL_GPU_RETRY_MAX	60
static int g_retry;
static void mtk_cooler_gpu_register_work(struct work_struct *work);
static DECLARE_DELAYED_WORK(mtk_cl_gpu_work, mtk_cooler_gpu_register_work);

static void mtk_cooler_gpu_register_work(struct work_struct *work)
{
	int num = gpufreq_get_opp_num(TARGET_DEFAULT);

	if (num <= 0) {
		if (++g_retry < MTK_CL_GPU_RETRY_MAX)
			schedule_delayed_work(&mtk_cl_gpu_work, HZ);
		else
			mtk_cooler_gpu_dprintk("%s: no gpufreq table\n",
				__func__);
		return;
	}

	g_gpu_opp_num = num;
	g_cl_id = 0;
	cl_gpu_dev = mtk_thermal_cooling_device_register
		("mtk-cl-gpu", (void *)&g_cl_id,
		 &mtk_cl_gpu_ops);
	mtk_cooler_gpu_dprintk("%s: %d OPPs\n", __func__, num);
}

static int mtk_cooler_gpu_register_ltf(void)
{
	mtk_cooler_gpu_dprintk("%s\n", __func__);
	g_retry = 0;
	schedule_delayed_work(&mtk_cl_gpu_work, 2 * HZ);
	return 0;
}

static void mtk_cooler_gpu_unregister_ltf(void)
{
	mtk_cooler_gpu_dprintk("%s\n", __func__);
	cancel_delayed_work_sync(&mtk_cl_gpu_work);
	if (cl_gpu_dev) {
		mtk_thermal_cooling_device_unregister(cl_gpu_dev);
		cl_gpu_dev = NULL;
	}
}

/* Part of thermal_monitor.ko: called from thermal_monitor_init()/exit() */
int mtk_cooler_gpu_init(void)
{
	int err = 0;

	err = mtk_cooler_gpu_register_ltf();
	if (err)
		goto err_unreg;

	return 0;

err_unreg:
	mtk_cooler_gpu_unregister_ltf();
	return err;
}

void mtk_cooler_gpu_exit(void)
{
	mtk_cooler_gpu_unregister_ltf();
}
//module_init(mtk_cooler_gpu_init);
//module_exit(mtk_cooler_gpu_exit);
