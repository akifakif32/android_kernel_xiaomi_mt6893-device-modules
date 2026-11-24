// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2018 MediaTek Inc.
 *
 * The part of the MediaTek PMIC API that the Xiaomi 11T (agate) charging
 * stack uses, from the stock 4.14 kernel (drivers/misc/mediatek/pmic):
 *
 * - common/upmu.c: register access through the PMIC regmap, by register or
 *   by pmu_flags_table entry (mt6359p/v1/pmic_common.c)
 * - mt6359p/v1/pmic.c: upmu_get_rgs_chrdet()
 * - mt6359p/v1/pmic_irq.c: the legacy interrupt callbacks
 * - mt6359p/v1/pmic_auxadc.c: the legacy AUXADC API on the IIO AUXADC
 *
 * On 4.14 the MediaTek PMIC driver set this up from its mt-pmic node, which
 * the 6.12 MT6359P MFD does not have. Here the gauge device the MFD creates
 * (mt6359p-gauge), the main user of this API, hands over the regmap and the
 * interrupt domain of the MFD and the AUXADC channels of its node. The
 * interrupt numbers are the same: the 4.14 PMIC_IRQ_ENUM matches the 6.12
 * MT6359P_IRQ_* numbering.
 */

#include <linux/interrupt.h>
#include <linux/iio/consumer.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/kernel.h>
#include <linux/mfd/mt6397/core.h>
#include <linux/nvmem-consumer.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/slab.h>

#include <mach/mtk_pmic.h>
#include <mach/upmu_hw.h>
#include <mach/upmu_sw.h>
#include <mt-plat/mtk_auxadc_intf.h>
#include <mt-plat/upmu_common.h>
#include <mt-plat/mtk_battery.h>
#include <mt-plat/mtk_rtc.h>
#include <mtk_battery_internal.h>
#include <pmic.h>

#include "include/pmic_auxadc.h"
#include "mtk_pmic_api.h"

/* common/upmu_debugfs.c: PMICLOG and IRQLOG levels, set from debugfs on 4.14 */
unsigned int gPMICDbgLvl;
unsigned int gPMICIRQDbgLvl;

static struct mt6397_chip *chip;
/* 4.14: the mt-pmic device; here the gauge device */
static struct device *pmic_dev;
/* 4.14 sets this to an IPI regmap with IPIMB, else to chip->regmap */
static struct regmap *pmic_nolock_regmap;

/*****************************************************************************
 * common/upmu.c: PMIC register access
 ******************************************************************************/
static int pmic_read_device(struct regmap *map,
			    unsigned int RegNum,
			    unsigned int *val,
			    unsigned int MASK,
			    unsigned int SHIFT)
{
	int ret = 0;

	if (!map) {
		pr_notice("[%s] regmap not ready\n", __func__);
		return -ENODEV;
	}
	ret = regmap_read(map, RegNum, val);
	if (ret) {
		dev_notice(chip->dev,
			"[%s]ret=%d Reg=0x%x MASK=0x%x SHIFT=%d\n",
			__func__, ret, RegNum, MASK, SHIFT);
		return ret;
	}
	*val &= (MASK << SHIFT);
	*val >>= SHIFT;
	PMICLOG("[%s] (0x%x,0x%x,0x%x,0x%x)\n",
		__func__, RegNum, *val, MASK, SHIFT);

	return ret;
}

static int pmic_write_device(struct regmap *map,
			     unsigned int RegNum,
			     unsigned int val,
			     unsigned int MASK,
			     unsigned int SHIFT)
{
	int ret = 0;

	if (!map) {
		pr_notice("[%s] regmap not ready\n", __func__);
		return -ENODEV;
	}
	ret = regmap_update_bits(map, RegNum, (MASK << SHIFT), (val << SHIFT));
	if (ret) {
		dev_notice(chip->dev,
			"[%s]ret=%d Reg=0x%x val=0x%x MASK=0x%x SHIFT=%d\n",
			__func__, ret, RegNum, val, MASK, SHIFT);
		return ret;
	}
	PMICLOG("[%s] (0x%x,0x%x,0x%x,%d)\n",
		__func__, RegNum, val, MASK, SHIFT);

	return ret;
}

unsigned int pmic_read_interface(unsigned int RegNum,
				 unsigned int *val,
				 unsigned int MASK,
				 unsigned int SHIFT)
{
	int ret;

	if (!chip) {
		pr_notice("[%s] PMIC not ready\n", __func__);
		return -ENODEV;
	}
	ret = pmic_read_device(chip->regmap, RegNum, val, MASK, SHIFT);
	return abs(ret);
}

unsigned int pmic_config_interface_nolock(unsigned int RegNum,
					  unsigned int val,
					  unsigned int MASK,
					  unsigned int SHIFT)
{
	int ret = 0;

	ret = pmic_write_device(pmic_nolock_regmap, RegNum, val, MASK, SHIFT);
	return abs(ret);
}

unsigned int pmic_config_interface(unsigned int RegNum,
				   unsigned int val,
				   unsigned int MASK,
				   unsigned int SHIFT)
{
	int ret;

	if (preempt_count() > 0 ||
	    irqs_disabled() ||
	    system_state != SYSTEM_RUNNING ||
	    oops_in_progress)
		return pmic_config_interface_nolock(RegNum, val, MASK, SHIFT);

	if (!chip) {
		pr_notice("[%s] PMIC not ready\n", __func__);
		return -ENODEV;
	}
	ret = pmic_write_device(chip->regmap, RegNum, val, MASK, SHIFT);
	return ret;
}

unsigned short pmic_set_register_value(PMU_FLAGS_LIST_ENUM flagname,
				       unsigned int val)
{
	const PMU_FLAG_TABLE_ENTRY *pFlag = &pmu_flags_table[flagname];
	unsigned int ret = 0;

	if (pFlag->flagname != flagname) {
		pr_info("[%s]pmic flag idx error\n", __func__);
		return 1;
	}

	ret = pmic_config_interface((unsigned int)(pFlag->offset), val,
		(unsigned int)(pFlag->mask), (unsigned int)(pFlag->shift));
	if (ret != 0) {
		pr_info("[%s] error ret: %d when set Reg[0x%x]=0x%x\n",
			__func__, ret, (pFlag->offset), val);
		return ret;
	}

	return 0;
}

unsigned short pmic_get_register_value(PMU_FLAGS_LIST_ENUM flagname)
{
	const PMU_FLAG_TABLE_ENTRY *pFlag = &pmu_flags_table[flagname];
	unsigned int val = 0;
	unsigned int ret = 0;

	ret = pmic_read_interface((unsigned int)pFlag->offset, &val,
		(unsigned int)(pFlag->mask), (unsigned int)(pFlag->shift));
	if (ret != 0) {
		pr_info("[%s] error ret: %d when get Reg[0x%x]\n", __func__,
			ret, (pFlag->offset));
		return ret;
	}

	return val;
}

unsigned int upmu_get_reg_value(unsigned int reg)
{
	unsigned int reg_val = 0;
	unsigned int ret = 0;

	ret = pmic_read_interface(reg, &reg_val, 0xFFFF, 0x0);
	return reg_val;
}

/*****************************************************************************
 * mt6359p/v1/pmic.c: PMIC charger detection
 ******************************************************************************/
unsigned int upmu_get_rgs_chrdet(void)
{
	unsigned int val = 0;

	val = pmic_get_register_value(PMIC_RGS_CHRDET);
	PMICLOG("[%s] CHRDET status = %d\n", __func__, val);

	return val;
}

/*****************************************************************************
 * mt6359p/v1/pmic_irq.c: PMIC interrupt service
 ******************************************************************************/
struct legacy_pmic_callback {
	bool has_requested;
	void (*callback)(void);
};
static struct legacy_pmic_callback pmic_cbs[300];

static irqreturn_t legacy_pmic_int_handler(int irq, void *data)
{
	struct legacy_pmic_callback *pmic_cb = data;

	pmic_cb->callback();
	return IRQ_HANDLED;
}

/*
 * 4.14 takes the name from the interrupt table of its MFD driver
 * (mt6358_irq_get_name()); the 6.12 MFD names the interrupts it hands to
 * the gauge device instead.
 */
static const char *pmic_irq_get_name(unsigned int irq)
{
	struct platform_device *pdev = to_platform_device(pmic_dev);
	struct resource *res;
	int i;

	for (i = 0; i < pdev->num_resources; i++) {
		res = &pdev->resource[i];
		if (resource_type(res) == IORESOURCE_IRQ && res->start == irq)
			return res->name;
	}
	return NULL;
}

void pmic_enable_interrupt(unsigned int intNo, unsigned int en, char *str)
{
	int ret = 0;
	unsigned int irq = 0;
	const char *name = NULL;
	struct legacy_pmic_callback *pmic_cb = &pmic_cbs[intNo];

	if (intNo == INT_ENUM_MAX) {
		pr_notice(PMICTAG "[%s] disable intNo=%d\n", __func__, intNo);
		return;
	} else if (pmic_cb->callback == NULL) {
		pr_notice(PMICTAG "[%s] No callback at intNo=%d\n",
			__func__, intNo);
		return;
	}
	/* mt6358_irq_get_virq() on 4.14 */
	irq = chip ? irq_create_mapping(chip->irq_domain, intNo) : 0;
	if (!irq) {
		pr_notice(PMICTAG "[%s] fail intNo=%d\n", __func__, intNo);
		return;
	}
	name = pmic_irq_get_name(irq);
	if (name == NULL) {
		pr_notice(PMICTAG "[%s] no irq name at intNo=%d\n",
			__func__, intNo);
		return;
	}
	if (en == 1) {
		if (!(pmic_cb->has_requested)) {
			ret = devm_request_threaded_irq(pmic_dev, irq, NULL,
				legacy_pmic_int_handler, IRQF_TRIGGER_HIGH,
				name, pmic_cb);
			if (ret < 0)
				pr_notice(PMICTAG "[%s] request %s irq fail\n",
					  __func__, name);
			else
				pmic_cb->has_requested = true;
		} else
			enable_irq(irq);
	} else if (en == 0 && pmic_cb->has_requested)
		disable_irq_nosync(irq);
	/* 4.14 also logs the irq_desc depth; irq_to_desc() is not exported */
	IRQLOG("[%s] intNo=%d, en=%d\n", __func__, intNo, en);
}

void pmic_register_interrupt_callback(unsigned int intNo,
		void (EINT_FUNC_PTR) (void))
{
	struct legacy_pmic_callback *pmic_cb = &pmic_cbs[intNo];

	if (intNo == INT_ENUM_MAX) {
		pr_info(PMICTAG "[%s] disable intNo=%d\n", __func__, intNo);
		return;
	}
	pr_info("[%s] intNo=%d, callback=%ps\n",
		__func__, intNo, EINT_FUNC_PTR);
	pmic_cb->callback = EINT_FUNC_PTR;
}

/*****************************************************************************
 * mt6359p/v1/pmic_throttling_dlpt.c: battery OC callbacks. 4.14 records them
 * for the battery OC protection of its PMIC driver; on 6.12 that is the
 * battery OC throttling module, not built for agate yet. Agate's MT6360
 * charger registers only with batoc_notify, which its DT leaves at 0.
 ******************************************************************************/
struct battery_oc_callback_table {
	void (*occb)(BATTERY_OC_LEVEL tag);
};
#define OCCB_NUM 16
static struct battery_oc_callback_table occb_tb[OCCB_NUM];

void register_battery_oc_notify(void (*battery_oc_callback)(BATTERY_OC_LEVEL tag),
				BATTERY_OC_PRIO prio_val)
{
	PMICLOG("[%s] start\n", __func__);

	occb_tb[(unsigned int)prio_val].occb = battery_oc_callback;

	pr_info("[%s] prio_val=%d\n", __func__, prio_val);
}

/*****************************************************************************
 * mt6359p/v1/pmic_auxadc.c: PMIC AUXADC exported API
 ******************************************************************************/
static unsigned int g_pmic_pad_vbif28_vol;

unsigned int pmic_get_vbif28_volt(void)
{
	return g_pmic_pad_vbif28_vol;
}

bool is_isense_supported(void)
{
	/* PMIC MT6359 does not support ISENSE */
	return false;
}

/*
 * Legacy API for getting PMIC AUXADC value. 4.14 looks the channels up by
 * the AUXADC_* names its IIO AUXADC driver mapped; the 6.12 gauge node
 * provides the ones the battery code reads under the names below. The rest
 * are not mapped there and fail the lookup, as AUXADC_VCDT (which MT6359P
 * does not have) did on 4.14.
 */
struct legacy_auxadc_t {
	const char *channel_name;
	struct iio_channel *chan;
};

#define LEGACY_AUXADC_GEN(_name)	\
{	\
	.channel_name = "AUXADC_"#_name,\
}

static struct legacy_auxadc_t legacy_auxadc[] = {
	{ .channel_name = "pmic_battery_voltage" },	/* AUXADC_BATADC */
	LEGACY_AUXADC_GEN(VCDT),
	{ .channel_name = "pmic_battery_temp" },	/* AUXADC_BAT_TEMP */
	LEGACY_AUXADC_GEN(CHIP_TEMP),
	LEGACY_AUXADC_GEN(VCORE_TEMP),
	LEGACY_AUXADC_GEN(VPROC_TEMP),
	LEGACY_AUXADC_GEN(VGPU_TEMP),
	LEGACY_AUXADC_GEN(ACCDET),
	LEGACY_AUXADC_GEN(VDCXO),
	LEGACY_AUXADC_GEN(TSX_TEMP),
	LEGACY_AUXADC_GEN(HPOFS_CAL),
	LEGACY_AUXADC_GEN(DCXO_TEMP),
	{ .channel_name = "pmic_bif_voltage" },		/* AUXADC_VBIF */
};

static void legacy_auxadc_init(struct device *dev)
{
	int i = 0;

	for (i = AUXADC_LIST_START; i <= AUXADC_LIST_END; i++) {
		legacy_auxadc[i].chan =
			devm_iio_channel_get(dev,
					     legacy_auxadc[i].channel_name);
		if (IS_ERR(legacy_auxadc[i].chan))
			pr_notice("%s get fail with list %d, dev_name:%s\n",
				legacy_auxadc[i].channel_name, i,
				dev_name(dev));
	}
}

int pmic_get_auxadc_value(int list)
{
	int bat_cur = 0, is_charging = 0;
	int value = 0, ret = 0;

	if (list < AUXADC_LIST_START || list > AUXADC_LIST_END) {
		pr_notice("[%s] Invalid channel list(%d)\n", __func__, list);
		return -EINVAL;
	}
	if (!(legacy_auxadc[list].chan) || IS_ERR(legacy_auxadc[list].chan)) {
		pr_notice("[%s] iio channel consumer error(%s)\n",
			__func__, legacy_auxadc[list].channel_name);
		return PTR_ERR(legacy_auxadc[list].chan);
	}
	if (list == AUXADC_LIST_BATTEMP) {
		ret = iio_read_channel_processed(
			legacy_auxadc[AUXADC_LIST_VBIF].chan,
			&g_pmic_pad_vbif28_vol);
#if (CONFIG_MTK_GAUGE_VERSION == 30)
		is_charging = gauge_get_current(&bat_cur);
#endif
		if (is_charging == 0)
			bat_cur = 0 - bat_cur;
		pr_debug("[CH3_DBG] bat_cur = %d\n", bat_cur);
	}
	if (list == AUXADC_LIST_HPOFS_CAL) {
		ret = iio_read_channel_raw(
			legacy_auxadc[list].chan, &value);
	} else {
		ret = iio_read_channel_processed(
			legacy_auxadc[list].chan, &value);
	}
	if (ret < 0)
		return ret;
	return value;
}

/*****************************************************************************
 * The FG spare registers of the RTC, RTC_FGSOC (get/set_rtc_spare_fg_value())
 * and RTC_FG_INIT (get/set_rtc_spare0_fg_value()), from the MediaTek RTC
 * driver on 4.14 (mtk_rtc_common.c, mt6358-misc.c). The 6.12 MT6359P RTC
 * gives them as the nvmem cells of the gauge node; these are the bodies of
 * the 6.12 MT6359P gauge driver (mt6359p-gauge.c).
 ******************************************************************************/
static int rtc_fg_cell_read(const char *name)
{
	struct nvmem_cell *cell;
	u8 *buf, data;

	if (!pmic_dev)
		return 0;
	cell = nvmem_cell_get(pmic_dev, name);
	if (IS_ERR(cell)) {
		pr_notice("[%s] get rtc cell %s fail\n", __func__, name);
		return 0;
	}

	buf = nvmem_cell_read(cell, NULL);
	nvmem_cell_put(cell);
	if (IS_ERR(buf)) {
		pr_notice("[%s] read rtc cell %s fail\n", __func__, name);
		return 0;
	}
	data = *buf;
	kfree(buf);

	return data;
}

static void rtc_fg_cell_write(const char *name, u8 val)
{
	struct nvmem_cell *cell;
	u32 length = 1;
	int ret;

	if (!pmic_dev)
		return;
	cell = nvmem_cell_get(pmic_dev, name);
	if (IS_ERR(cell)) {
		pr_notice("[%s] get rtc cell %s fail\n", __func__, name);
		return;
	}

	ret = nvmem_cell_write(cell, &val, length);
	nvmem_cell_put(cell);
	if (ret != length)
		pr_notice("[%s] write rtc cell %s fail\n", __func__, name);
}

int get_rtc_spare_fg_value(void)
{
	return rtc_fg_cell_read("state-of-charge");
}

int set_rtc_spare_fg_value(int val)
{
	rtc_fg_cell_write("state-of-charge", val);
	return 0;
}

int get_rtc_spare0_fg_value(void)
{
	return rtc_fg_cell_read("initialization");
}

int set_rtc_spare0_fg_value(int val)
{
	rtc_fg_cell_write("initialization", val);
	return 0;
}

/*****************************************************************************
 * Setup: pmic_mt_probe() (common/upmu.c) and pmic_auxadc_chip_init()
 * (mt6359p/v1/pmic_auxadc.c) on 4.14
 ******************************************************************************/
int mtk_pmic_api_init(struct platform_device *pdev)
{
	struct iio_channel *chan_vbif = NULL;
	int ret = 0;

	chip = dev_get_drvdata(pdev->dev.parent);
	if (!chip || !chip->regmap || !chip->irq_domain) {
		dev_notice(&pdev->dev, "[%s] MT6359P MFD not ready\n",
			   __func__);
		chip = NULL;
		return -EPROBE_DEFER;
	}
	pmic_nolock_regmap = chip->regmap;
	pmic_dev = &pdev->dev;
	PMICLOG("PMIC CID = 0x%x\n", pmic_get_register_value(PMIC_SWCID));

	legacy_auxadc_init(&pdev->dev);

	/* update VBIF28 by AUXADC */
	chan_vbif = legacy_auxadc[AUXADC_LIST_VBIF].chan;
	if (IS_ERR_OR_NULL(chan_vbif)) {
		pr_notice("[%s] iio channel consumer error(AUXADC_VBIF)\n",
			__func__);
	} else {
		ret = iio_read_channel_processed(chan_vbif,
						 &g_pmic_pad_vbif28_vol);
	}
	pr_info("****[%s] VBIF28 = %d\n", __func__, pmic_get_vbif28_volt());

	return 0;
}
