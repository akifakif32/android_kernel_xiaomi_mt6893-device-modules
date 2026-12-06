// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (c) 2019 MediaTek Inc.
 */

#include <linux/workqueue.h>
#include <linux/delay.h>
#include <linux/cpumask.h>
#include <linux/module.h>

/*
 * 6.12 adaptation: the 4.14 SSPM mailbox write is commented out even in 4.14
 * (see apmcu_sspm_mailbox_write), so no SSPM header is included here.
 * CONFIG_MTK_TINYSYS_MCUPM_SUPPORT is =m in this tree, hence IS_ENABLED().
 * mcupm/include/mcupm_driver.h would shadow the name, so use the v1/ one that
 * declares mcupm_mbox_read/write.
 */
#include <k6893/mtk_lp_plat_apmcu_mbox.h>
#if IS_ENABLED(CONFIG_MTK_TINYSYS_MCUPM_SUPPORT)
#include <v1/mcupm_driver.h>
#endif

struct mbox_ops {
	void (*write)(int id, int *buf, unsigned int len);
	void (*read)(int id, int *buf, unsigned int len);
};

static void apmcu_sspm_mailbox_write(int id, int *buf, unsigned int len)
{
	/* no-op, as in 4.14 (the sspm_mbox_write call is commented out there) */
}

static void apmcu_sspm_mailbox_read(int id, int *buf, unsigned int len)
{
	/* no-op, as in 4.14 */
}

static void apmcu_mcupm_mailbox_write(int id, int *buf, unsigned int len)
{
#if IS_ENABLED(CONFIG_MTK_TINYSYS_MCUPM_SUPPORT)
	int ret = mcupm_mbox_write(APMCU_MCUPM_MBOX_ID, id, (void *)buf, len);

	/* 6.12 debug: 4.14 ignored the return value, so a busy pin was silent */
	if (ret)
		pr_info("[agate-lpm] mcupm_mbox_write slot %d failed: %d\n",
			id, ret);
#endif
}

static void apmcu_mcupm_mailbox_read(int id, int *buf, unsigned int len)
{
#if IS_ENABLED(CONFIG_MTK_TINYSYS_MCUPM_SUPPORT)
	int ret = mcupm_mbox_read(APMCU_MCUPM_MBOX_ID, id, (void *)buf, len);

	if (ret)
		pr_info("[agate-lpm] mcupm_mbox_read slot %d failed: %d\n",
			id, ret);
#endif
}

static struct mbox_ops mbox[NF_MBOX] = {
	[MBOX_SSPM] = {
		.write = apmcu_sspm_mailbox_write,
		.read = apmcu_sspm_mailbox_read
	},
	[MBOX_MCUPM] = {
		.write = apmcu_mcupm_mailbox_write,
		.read = apmcu_mcupm_mailbox_read
	},
};


void mtk_set_sspm_lp_cmd(void *buf)
{
	mbox[MBOX_SSPM].write(APMCU_SSPM_MBOX_SPM_CMD,
			(int *)buf,
			APMCU_SSPM_MBOX_SPM_CMD_SIZE);
}

void mtk_clr_sspm_lp_cmd(void)
{
	int buf[APMCU_SSPM_MBOX_SPM_CMD_SIZE] = {0};

	mbox[MBOX_SSPM].write(APMCU_SSPM_MBOX_SPM_CMD,
			(int *)buf,
			APMCU_SSPM_MBOX_SPM_CMD_SIZE);
}

static void mtk_mcupm_pwr_ctrl_setting(int dev)
{
	mbox[MBOX_MCUPM].write(APMCU_MCUPM_MBOX_PWR_CTRL_EN, &dev, 1);
}

bool mtk_mcupm_cm_is_notified(void)
{
	unsigned int en_mask = 0;

	mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_PWR_CTRL_EN, &en_mask, 1);

	return !!(en_mask & MCUPM_CM_CTRL);
}
EXPORT_SYMBOL(mtk_mcupm_cm_is_notified);


void mtk_set_mcupm_pll_mode(unsigned int mode)
{
	if (mode < NF_MCUPM_ARMPLL_MODE)
		mbox[MBOX_MCUPM].write(APMCU_MCUPM_MBOX_ARMPLL_MODE, &mode, 1);
}
EXPORT_SYMBOL(mtk_set_mcupm_pll_mode);

int mtk_get_mcupm_pll_mode(void)
{
	int mode = 0;

	mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_ARMPLL_MODE, &mode, 1);

	return mode;
}
EXPORT_SYMBOL(mtk_get_mcupm_pll_mode);

void mtk_set_mcupm_buck_mode(unsigned int mode)
{
	if (mode < NF_MCUPM_BUCK_MODE)
		mbox[MBOX_MCUPM].write(APMCU_MCUPM_MBOX_BUCK_MODE, &mode, 1);
}
EXPORT_SYMBOL(mtk_set_mcupm_buck_mode);

int mtk_get_mcupm_buck_mode(void)
{
	int mode = 0;

	mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_BUCK_MODE, &mode, 1);

	return mode;
}
EXPORT_SYMBOL(mtk_get_mcupm_buck_mode);

void mtk_set_preferred_cpu_wakeup(int cpu)
{
	if (cpu_online(cpu))
		mbox[MBOX_MCUPM].write(APMCU_MCUPM_MBOX_WAKEUP_CPU, &cpu, 1);
}

int mtk_get_preferred_cpu_wakeup(void)
{
	int cpu = -1;

	mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_WAKEUP_CPU, &cpu, 1);

	return cpu;
}

int mtk_mcupm_mbox_peek(int slot)
{
	int val = -1;

	mbox[MBOX_MCUPM].read(slot, &val, 1);

	return val;
}

bool mtk_mcupm_is_ready(void)
{
	int sta = MCUPM_TASK_INIT_FINISH;

	mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_TASK_STA, &sta, 1);

	return sta == MCUPM_TASK_WAIT || sta == MCUPM_TASK_INIT_FINISH;
}

#define MCUPM_INIT_WAIT_SEC	60

void mtk_wait_mbox_init_done(void)
{
	int sta = MCUPM_TASK_INIT;
	int waited;

	/*
	 * 6.12 adaptation: 4.14 polled forever; here the wait is bounded and
	 * TASK_STA is printed every second, because this code may run from a
	 * module that is loaded by hand long after boot (MCUPM then never
	 * shows INIT again). On timeout the slot setup below is skipped
	 * since the firmware never signalled INIT.
	 */
	for (waited = 0; ; waited++) {
		mbox[MBOX_MCUPM].read(APMCU_MCUPM_MBOX_TASK_STA, &sta, 1);

		if (sta == MCUPM_TASK_INIT)
			break;

		pr_info("[agate-lpm] waiting MCUPM INIT: TASK_STA=%d (%d s)\n",
			sta, waited);

		if (waited >= MCUPM_INIT_WAIT_SEC) {
			pr_err("[agate-lpm] MCUPM TASK_STA never reached INIT (last=%d), giving up\n",
			       sta);
			return;
		}

		msleep(1000);
	}

	mtk_set_mcupm_pll_mode(MCUPM_ARMPLL_OFF);
	mtk_set_mcupm_buck_mode(MCUPM_BUCK_OFF_MODE);

	/*
	 * MCUPM_CM_CTRL lets the MCUPM feed the CPU stall counters to the CM
	 * of the SSPM. 4.14 set it under CONFIG_MTK_CM_MGR, which MT6893 had
	 * (cm_mgr_v1). In 6.12 that option is the new CM manager and the
	 * MT6893 one is CONFIG_MTK_CM_MGR_LEGACY_V1, so the bit was dropped:
	 * PWR_CTRL_EN read 0x7 and the SSPM CM saw zero stall on every CPU
	 * (QoS SRAM CM_STALL_RATIO all 0, the DRAM never raised for a CPU
	 * stalled on memory). MTK's 6.6 tree sets it unconditionally.
	 */
	mtk_mcupm_pwr_ctrl_setting(
			 MCUPM_MCUSYS_CTRL |
			 MCUPM_CM_CTRL |
			 MCUPM_BUCK_CTRL |
			 MCUPM_ARMPLL_CTRL);
}

void mtk_notify_subsys_ap_ready(void)
{
	int ready = 1;

	mbox[MBOX_SSPM].write(APMCU_SSPM_MBOX_AP_READY, &ready, 1);
	mbox[MBOX_MCUPM].write(APMCU_MCUPM_MBOX_AP_READY, &ready, 1);
}

