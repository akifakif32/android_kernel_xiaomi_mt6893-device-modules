// SPDX-License-Identifier: GPL-2.0
/*
 * Xiaomi 11T (agate) panel: k11t 42 02 0a, 1080x2400 DSC command mode AMOLED.
 *
 * Copyright (c) 2015 MediaTek Inc.
 * Copyright (c) Xiaomi Inc.
 *
 * Ported from the 4.14 driver (panel-k11t-42-02-0a-dsc-cmd.c): the power
 * sequence, the initialisation table, the 60 and 120 Hz modes, the backlight
 * command, the ESD check and the Xiaomi display features of mi_disp (HBM,
 * doze, CRC, DC dimming, GIR, BIST), whose functions are the stock ones.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_graph.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>

#include <video/mipi_display.h>

#include "../mediatek/mediatek_v2/mtk_panel_ext.h"
#include "../mediatek/mediatek_v2/mtk_drm_graphics_base.h"
#include "../mediatek/mediatek_v2/mtk_log.h"
#include "../mediatek/mediatek_v2/mtk_debug.h"
#include "../mediatek/mediatek_v2/mi_disp/mi_disp_calib.h"
#include "../mediatek/mediatek_v2/mi_disp/mi_disp_feature.h"
#include <drm/mi_disp_notifier.h>
#include <linux/vmalloc.h>
#include <linux/of_gpio.h>

#define REGFLAG_DELAY		0xFFFC
#define REGFLAG_END_OF_TABLE	0xFFFD

struct k11t_lcm_cmd {
	unsigned int cmd;
	unsigned int count;
	unsigned char para_list[128];
};

struct lcm {
	struct device *dev;
	struct drm_panel panel;
	struct gpio_desc *reset_gpio;
	struct gpio_desc *dvdd_gpio;
	struct regulator *vddi;	/* PMIC VM18, 1.8 V */
	struct regulator *vci;	/* PMIC VIBR, 3.0 V */

	bool prepared;
	bool enabled;
	int error;

	/* Xiaomi display features, stock 4.14 */
	const char *panel_info;
	int dynamic_fps;
	u32 doze_brightness_state;
	struct pinctrl *pinctrl_gpios;
	struct pinctrl_state *err_flag_irq;
	bool bist_mode_enabled;
	bool round_enable;
};

static inline struct lcm *panel_to_lcm(struct drm_panel *panel)
{
	return container_of(panel, struct lcm, panel);
}

/* Stock 4.14 globals of the Xiaomi display features */

bool gir_status;

static char enter_dc_lut_setting_60hz[] = {
			0xD2, 0x10, 0x10, 0x10, 0x10, 0x10,
			0x0E, 0x0E, 0x0E, 0x0E, 0x0A,
			0x11, 0x11, 0x11, 0x11, 0x0E,
			0x18, 0x18, 0x18, 0x18, 0x14,
			0x12, 0x12, 0x12, 0x12, 0x0D,
			0x2A, 0x2A, 0x2A, 0x2A, 0x1A,
			0x1A, 0x1A, 0x1A, 0x1A, 0x1A,
			0x1A, 0x1A, 0x1A, 0x1A, 0x12,
			0x25, 0x25, 0x25, 0x25, 0x19,
			0x25, 0x25, 0x25, 0x25, 0x20,
			0x05, 0x05, 0x05, 0x05, 0x10,
			0x0B, 0x0B, 0x0B, 0x0B, 0x0A,
			0x10, 0x10, 0x10, 0x10, 0x0C,
			0x16, 0x16, 0x16, 0x16, 0x16,
			0x11, 0x11, 0x11, 0x11, 0x11};
static char exit_dc_lut_setting_60hz[] = {
			0xD2, 0x48, 0x45, 0x0C, 0x10, 0x10,
			0x48, 0x45, 0x16, 0x0E, 0x0A,
			0x48, 0x23, 0x16, 0x11, 0x0E,
			0x44, 0x20, 0x16, 0x18, 0x14,
			0x44, 0x20, 0x16, 0x12, 0x0D,
			0x90, 0x80, 0x50, 0x2A, 0x1A,
			0x90, 0x60, 0x30, 0x1A, 0x1A,
			0x90, 0x40, 0x30, 0x1A, 0x12,
			0xA0, 0x40, 0x30, 0x25, 0x19,
			0x6A, 0x30, 0x30, 0x25, 0x20,
			0x40, 0x40, 0x12, 0x05, 0x10,
			0x40, 0x40, 0x10, 0x0B, 0x0A,
			0x40, 0x13, 0x10, 0x10, 0x0C,
			0x30, 0x1A, 0x10, 0x16, 0x16,
			0x30, 0x1A, 0x10, 0x11, 0x11};
static char enter_dc_lut_setting_120hz[] = {
			0xD4, 0x0A, 0x0A, 0x0A, 0x0A, 0x09,
			0x12, 0x12, 0x12, 0x12, 0x16,
			0x17, 0x17, 0x17, 0x17, 0x0C,
			0x32, 0x32, 0x32, 0x32, 0x30,
			0x2E, 0x2E, 0x2E, 0x2E, 0x13,
			0x35, 0x35, 0x35, 0x35, 0x17,
			0x18, 0x18, 0x18, 0x18, 0x18,
			0x20, 0x20, 0x20, 0x20, 0x1F,
			0x3A, 0x3A, 0x3A, 0x3A, 0x22,
			0x30, 0x30, 0x30, 0x30, 0x30,
			0x0A, 0x0A, 0x0A, 0x0A, 0x05,
			0x0D, 0x0D, 0x0D, 0x0D, 0x09,
			0x1C, 0x1C, 0x1C, 0x1C, 0x09,
			0x0E, 0x0E, 0x0E, 0x0E, 0x0B,
			0x20, 0x20, 0x20, 0x20, 0x0C};
static char exit_dc_lut_setting_120hz[] = {
			0xD4, 0x29, 0x20, 0x20, 0x0A, 0x09,
			0x29, 0x20, 0x10, 0x12, 0x16,
			0x40, 0x20, 0x10, 0x17, 0x0C,
			0x40, 0x1F, 0x1F, 0x32, 0x30,
			0x5f, 0x76, 0x44, 0x2E, 0x13,
			0x58, 0x58, 0x58, 0x35, 0x17,
			0x6A, 0x6A, 0x58, 0x18, 0x18,
			0x8D, 0x68, 0x50, 0x20, 0x1F,
			0xF0, 0x68, 0x50, 0x3A, 0x22,
			0x90, 0x54, 0x50, 0x30, 0x30,
			0x30, 0x30, 0x24, 0x0A, 0x05,
			0x32, 0x20, 0x20, 0x0D, 0x09,
			0x40, 0x20, 0x20, 0x1C, 0x09,
			0x30, 0x2C, 0x18, 0x0E, 0x0B,
			0xB5, 0x88, 0x38, 0x20, 0x0C};




const char *panel_name = "panel_name=mdss_dsi_k11t_42_02_0a_dsc_cmd";
static char bl_tb0[] = {0x51, 0x3, 0xff};
struct mtk_ddic_dsi_msg cmd_msg = {0};

extern struct panel_package_cmd_set gcmd;
char gir_on_write_cmd3[5] = {0xB9, 0x00, 0x00, 0x00, 0x3D};


/*
 * Initialisation sequence of the panel (from the 4.14 driver), in two parts:
 * the 3D LUT banks, which k11t_load_lut() sends again after the panel is
 * taken over from LK, then the rest.
 */
static struct k11t_lcm_cmd lut_setting[] = {

	//acnormal
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xC0} },
	{0x6F, 01, {0x1A} },
	{0xD4, 01, {0x50} },
	{0x6F, 01, {0x1B} },
	{0xD4, 12, {0x07, 0xFF, 0x07, 0xFF, 0x07, 0xFF, 0x07, 0xFF, 0x07, 0xFF, 0x07, 0xFF} },
	{0x6F, 01, {0x29} },
	{0xD4, 01, {0x80} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xCC} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xCD} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xCE} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xCF} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xD0} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0xD1} },
	{0x6F, 01, {0x00} },
	{0xD5, 24, {0x00, 0x0D, 0x1C, 0x2B, 0x3A, 0x13, 0x18, 0x21, 0x2F, 0x3E, 0x2A, 0x2C, 0x30, 0x3C, 0x4E, 0x44, 0x45, 0x4B, 0x53, 0x60, 0x5D, 0x5E, 0x62, 0x6A} },
	{0x6F, 01, {0x18} },
	{0xD5, 24, {0x75, 0x39, 0x3D, 0x42, 0x49, 0x54, 0x3E, 0x40, 0x41, 0x4A, 0x58, 0x48, 0x49, 0x4E, 0x56, 0x61, 0x58, 0x59, 0x5D, 0x64, 0x6F, 0x6B, 0x6C, 0x70} },
	{0x6F, 01, {0x30} },
	{0xD5, 24, {0x77, 0x80, 0x70, 0x76, 0x79, 0x7E, 0x86, 0x76, 0x77, 0x7B, 0x7F, 0x88, 0x7B, 0x7C, 0x7F, 0x85, 0x8E, 0x85, 0x86, 0x89, 0x8E, 0x96, 0x92, 0x93} },
	{0x6F, 01, {0x48} },
	{0xD5, 24, {0x95, 0x9B, 0xA3, 0xA8, 0xAA, 0xAD, 0xB2, 0xBA, 0xAB, 0xAB, 0xAE, 0xB3, 0xBA, 0xAE, 0xAF, 0xB2, 0xB7, 0xBE, 0xB4, 0xB6, 0xB9, 0xBE, 0xC5, 0xBF} },
	{0x6F, 01, {0x60} },
	{0xD5, 24, {0xC1, 0xC3, 0xC8, 0xD0, 0xD9, 0xDB, 0xDE, 0xE4, 0xE9, 0xDB, 0xDC, 0xE0, 0xE4, 0xEB, 0xDE, 0xDF, 0xE3, 0xE8, 0xEE, 0xE5, 0xE5, 0xE9, 0xED, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD5, 24, {0xEE, 0xEF, 0xF1, 0xF6, 0xFD, 0x00, 0x0B, 0x17, 0x23, 0x31, 0x3F, 0x3F, 0x42, 0x49, 0x52, 0x7A, 0x7B, 0x7E, 0x83, 0x8B, 0xB1, 0xB2, 0xB7, 0xBC} },
	{0x6F, 01, {0x90} },
	{0xD5, 24, {0xC2, 0xE5, 0xE6, 0xEB, 0xF0, 0xF8, 0x01, 0x0E, 0x18, 0x24, 0x32, 0x3F, 0x40, 0x42, 0x4A, 0x53, 0x7A, 0x7D, 0x7F, 0x85, 0x8B, 0xB1, 0xB4, 0xB7} },
	{0x6F, 01, {0xA8} },
	{0xD5, 24, {0xBC, 0xC3, 0xE6, 0xE9, 0xEC, 0xF1, 0xF8, 0x07, 0x12, 0x1C, 0x28, 0x38, 0x41, 0x42, 0x45, 0x4D, 0x56, 0x7C, 0x7D, 0x81, 0x85, 0x8D, 0xB3, 0xB3} },
	{0x6F, 01, {0xC0} },
	{0xD5, 24, {0xB9, 0xBD, 0xC4, 0xE7, 0xEA, 0xED, 0xF2, 0xF9, 0x14, 0x1D, 0x23, 0x2F, 0x47, 0x43, 0x43, 0x4A, 0x51, 0x5A, 0x7E, 0x7F, 0x84, 0x87, 0x8F, 0xB4} },
	{0x6F, 01, {0xD8} },
	{0xD5, 24, {0xB7, 0xBB, 0xC0, 0xC6, 0xE9, 0xEC, 0xF0, 0xF4, 0xFC, 0x22, 0x25, 0x2D, 0x3C, 0x48, 0x48, 0x4C, 0x4F, 0x56, 0x5F, 0x81, 0x82, 0x87, 0x8C, 0x93} },
	{0x6F, 01, {0x00} },
	{0xD6, 24, {0xB7, 0xBA, 0xBE, 0xC3, 0xC9, 0xED, 0xF1, 0xF3, 0xF7, 0xFF, 0x00, 0x3F, 0x7C, 0xB7, 0xEF, 0x0B, 0x3F, 0x7D, 0xB7, 0xF0, 0x10, 0x41, 0x7F, 0xB8} },
	{0x6F, 01, {0x18} },
	{0xD6, 24, {0xF1, 0x13, 0x42, 0x81, 0xBC, 0xF3, 0x16, 0x44, 0x84, 0xBF, 0xF8, 0x00, 0x3F, 0x7D, 0xB7, 0xEF, 0x0B, 0x40, 0x7D, 0xB8, 0xEF, 0x12, 0x41, 0x7E} },
	{0x6F, 01, {0x30} },
	{0xD6, 24, {0xB9, 0xF1, 0x13, 0x43, 0x81, 0xBC, 0xF4, 0x15, 0x4B, 0x85, 0xC0, 0xF8, 0x00, 0x40, 0x7D, 0xB8, 0xF0, 0x0F, 0x41, 0x7F, 0xB9, 0xF0, 0x12, 0x42} },
	{0x6F, 01, {0x48} },
	{0xD6, 24, {0x80, 0xBA, 0xF2, 0x14, 0x41, 0x82, 0xBC, 0xF5, 0x15, 0x4C, 0x86, 0xC0, 0xF9, 0x02, 0x41, 0x7E, 0xB9, 0xF2, 0x0A, 0x42, 0x80, 0xBA, 0xF2, 0x10} },
	{0x6F, 01, {0x60} },
	{0xD6, 24, {0x3F, 0x81, 0xBC, 0xF4, 0x0C, 0x46, 0x84, 0xBF, 0xF6, 0x12, 0x43, 0x88, 0xC2, 0xFB, 0x04, 0x41, 0x80, 0xBB, 0xF4, 0x0C, 0x45, 0x82, 0xBC, 0xF5} },
	{0x6F, 01, {0x78} },
	{0xD6, 24, {0x11, 0x3E, 0x83, 0xBE, 0xF6, 0x0C, 0x3C, 0x85, 0xC1, 0xF9, 0x15, 0x47, 0x8C, 0xC4, 0xFE, 0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x48, 0x50} },
	{0x6F, 01, {0x90} },
	{0xD6, 24, {0x58, 0x60, 0x68, 0x70, 0x78, 0x87, 0x8F, 0x97, 0x9E, 0xA6, 0xAE, 0xB6, 0xC6, 0xCE, 0xD6, 0xDD, 0xE5, 0xEE, 0xF6, 0x08, 0x10, 0x18, 0x20, 0x28} },
	{0x6F, 01, {0xA8} },
	{0xD6, 24, {0x30, 0x38, 0x49, 0x51, 0x59, 0x61, 0x69, 0x71, 0x79, 0x89, 0x91, 0x99, 0xA0, 0xA8, 0xB0, 0xB8, 0xC7, 0xCF, 0xD7, 0xDF, 0xE7, 0xF0, 0xF8, 0x08} },
	{0x6F, 01, {0xC0} },
	{0xD6, 24, {0x10, 0x18, 0x20, 0x28, 0x30, 0x38, 0x49, 0x51, 0x58, 0x60, 0x68, 0x70, 0x78, 0x88, 0x90, 0x98, 0x9F, 0xA7, 0xAF, 0xB7, 0xC6, 0xCE, 0xD6, 0xDE} },
	{0x6F, 01, {0xD8} },
	{0xD6, 24, {0xE6, 0xEF, 0xF7, 0x10, 0x10, 0x06, 0x1E, 0x15, 0x13, 0x10, 0x00, 0x10, 0x10, 0x20, 0x13, 0x01, 0x0F, 0x10, 0x10, 0x13, 0x20, 0x00, 0x00, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0x80} },

	//close 3d lut dimming
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0x6F, 01, {0x1A} },
	{0xD4, 01, {0x00} },
};

static struct k11t_lcm_cmd init_setting[] = {

	//caliberate round cmds
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x07} },
	{0xC0, 01, {0x08} },
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0x00} },
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x07} },
	{0xC0, 01, {0x02} },

	/* DSC Setting  */
	{0x90, 01, {0x01} },
	{0x91, 18, {0x89, 0x28, 0x00, 0x28, 0xC2, 0x00, 0x03, 0x1C, 0x05, 0x2D, 0x00, 0x0F, 0x02, 0x77, 0x01, 0x46, 0x10, 0xF0} },
	{0x03, 01, {0x01} },
	{0x2C, 00, {} },
	/* Brightness Setting, Normal */
	//{0x51, 04, {0x03, 0xFF, 0x0F, 0xFF} },
	/* Dimming ON Setting  */
	{0x53, 01, {0x28} },
	/*Adusting dimming speed*/
	{0xF0,05,{0x55,0xAA,0x52,0x08,0x00}},
	{0x6F,01,{0x02}},
	{0xB2,02,{0x08,0x08}},

	/* TE ON Setting  */
	{0x35, 00, {} },
	/* CASET/RASET Setting */
	{0x2A, 04, {0x00, 0x00, 0x04, 0x37} },
	{0x2B, 04, {0x00, 0x00, 0x09, 0x5F} },
	/* Frame Rate 60Hz*/
	{0x2F, 01, {0x01} },
	/* MIPI Speed = 416Mbps @osc 127.9525Mhz */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x01} },
	{0xC3, 07, {0x8A, 0x01, 0x8C, 0xD0, 0x20, 0x81, 0x00} },
	/* Round ON */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x07} },
	{0xC0, 02, {0x01, 0x02} },
	/* Err Flag Setting  Active Low */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0XBE, 02, {0x0E, 0x0B} },
	{0x6F, 01, {0x05} },
	{0XBE, 01, {0x88} },
	/* DDIC FD EN */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x01}},
	{0xCE, 01, {0x0C}},
	/* Sleep Out */
	{0x11, 00, {} },
	{REGFLAG_DELAY, 120, {} },
	/* Display On */
	{0x29, 00, {} },
	{REGFLAG_END_OF_TABLE, 0x00, {} }
};

static struct k11t_lcm_cmd bist_init_setting[] = {
	/* DSC Setting  */
	{0x90, 01, {0x01} },
	{0x91, 18, {0x89, 0x28, 0x00, 0x28, 0xC2, 0x00, 0x03, 0x1C, 0x05, 0x2D, 0x00, 0x0F, 0x02, 0x77, 0x01, 0x46, 0x10, 0xF0} },
	{0x2C, 00, {} },
	/* Dimming ON Setting  */
	{0x53, 01, {0x28} },
	/* TE ON Setting  */
	{0x35, 00, {} },
	/* CASET/RASET Setting */
	{0x2A, 04, {0x00, 0x00, 0x04, 0x37} },
	{0x2B, 04, {0x00, 0x00, 0x09, 0x5F} },
	/* Frame Rate 60Hz*/
	{0x2F, 01, {0x01} },
	/* Err Flag Setting  Active Low */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0XBE, 02, {0x0E, 0x0B} },
	{0x6F, 01, {0x05} },
	{0XBE, 01, {0x88} },
	/* BIST MODE enable */
	{0xF0, 05, {0x55, 0xAA, 0x52, 0x08, 0x00} },
	{0x6F, 01, {0x19} },
	{0xD4, 01, {0x00} },
	{0xEF, 07, {0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x17, 0xFF} },
	{0xEE, 04, {0x87, 0x78, 0x02, 0x40} },
	{REGFLAG_END_OF_TABLE, 0x00, {} }
};


static void lcm_dcs_write(struct lcm *ctx, const void *data, size_t len)
{
	struct mipi_dsi_device *dsi = to_mipi_dsi_device(ctx->dev);
	const u8 *addr = data;
	ssize_t ret;

	if (ctx->error < 0)
		return;

	if (addr[0] < 0xB0)
		ret = mipi_dsi_dcs_write_buffer(dsi, data, len);
	else
		ret = mipi_dsi_generic_write(dsi, data, len);
	if (ret < 0) {
		dev_err(ctx->dev, "error %zd writing seq: %*ph\n", ret, (int)len, data);
		ctx->error = ret;
	}
}

#define lcm_dcs_write_seq_static(ctx, seq...)				\
	({								\
		static const u8 d[] = { seq };				\
		lcm_dcs_write(ctx, d, ARRAY_SIZE(d));			\
	})

static void push_table(struct lcm *ctx, struct k11t_lcm_cmd *table,
		       unsigned int count)
{
	unsigned char temp[129];
	unsigned int i;

	for (i = 0; i < count; i++) {
		unsigned int cmd = table[i].cmd;

		switch (cmd) {
		case REGFLAG_DELAY:
			msleep(table[i].count);
			break;
		case REGFLAG_END_OF_TABLE:
			break;
		default:
			temp[0] = cmd;
			memcpy(&temp[1], table[i].para_list, table[i].count);
			lcm_dcs_write(ctx, temp, table[i].count + 1);
		}
	}
}

static int mi_panel_send_package_dsi_cmd(struct lcm *ctx, struct panel_package_cmd_set cmd)
{
	int rc = 0, i = 0;
	struct panel_package_dsi_cmd_desc *cmds;
	u32 count;

	cmds = cmd.cmds;
	count = cmd.count;
	pr_err("panel_send_cmds: mi_panel_send_package_dsi_cmd cmd.count = %d\n", cmd.count);

	if (count == 0) {
		pr_err("panel_send_cmds: No commands to be sent\n");
		goto error;
	}

	for (i = 0; i < count; i++) {
		lcm_dcs_write(ctx, cmds->msg.tx_buf, cmds->msg.tx_len);

		if (cmds->post_wait_ms)
			usleep_range(cmds->post_wait_ms*1000,
					((cmds->post_wait_ms*1000)+10));
		cmds++;
	}
error:
	return rc;
}

static int mi_panel_send_package_dsi_cmd_panel(struct drm_panel *panel)
{
	int rc = 0;
	struct lcm *ctx = panel_to_lcm(panel);
	if (!ctx->enabled)
		return 0;

	rc = mi_panel_send_package_dsi_cmd(ctx, gcmd);
	return rc;
}

static void lcm_panel_reset(struct lcm *ctx)
{
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(10 * 1000, 10 * 1000 + 10);
	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(1 * 1000, 1 * 1000 + 10);
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(30, 30 + 10);
	gpiod_set_value(ctx->reset_gpio, 1);
	usleep_range(10 * 1000, 10 * 1000 + 10);
}

static int lcm_power_on(struct lcm *ctx)
{
	int ret;

	ret = regulator_enable(ctx->vddi);
	if (ret)
		return ret;
	usleep_range(1000, 1010);

	gpiod_set_value(ctx->dvdd_gpio, 1);
	usleep_range(1000, 1010);

	ret = regulator_enable(ctx->vci);
	if (ret) {
		gpiod_set_value(ctx->dvdd_gpio, 0);
		regulator_disable(ctx->vddi);
	}

	return ret;
}

static void lcm_power_off(struct lcm *ctx)
{
	gpiod_set_value(ctx->reset_gpio, 0);
	usleep_range(10, 20);

	regulator_disable(ctx->vci);
	usleep_range(2000, 2010);

	gpiod_set_value(ctx->dvdd_gpio, 0);
	usleep_range(2000, 2010);

	regulator_disable(ctx->vddi);
}

static int lcm_disable(struct drm_panel *panel)
{
	struct lcm *ctx = panel_to_lcm(panel);

	ctx->enabled = false;

	return 0;
}

/*
 * The sRGB and P3 color modes turn on the 3D LUT of the panel. It has a bank of
 * 480 bytes, D5 and D6, for each of six brightness ranges in each of the color
 * sets of register 57: C0-C5 for sRGB, C6-CB for P3 D65 and CC-D1 for P3.
 *
 * At boot the panel is taken over from LK without lcm_prepare(), and LK leaves
 * the banks broken: its table holds 128 parameter bytes per command but sends
 * D5 and D6 as 240 byte packets, so the end of its only bank is the next table
 * entries, and that is yellow. Before a mode with the LUT, when the panel has
 * not been powered on by this driver, load what lcm_prepare() sends: the
 * calibration package, then lut_setting.
 *
 * The panel takes and returns a bank only while the LUT is on, and then it shows
 * the image through the LUT too. So write and read each bank with one message
 * in the vertical blanking, which turns the LUT on just for that long: nothing
 * of the loading is seen. A frame, the ESD check, a brightness or a refresh rate
 * switch can go out between two messages and leave another page selected, so
 * each message selects the page and the bank again.
 *
 * Sending reports no error when the panel misses a message. Read the banks back
 * before they are used, and leave the LUT off when they are not right.
 */
#define K11T_LUT_SETS		3
#define K11T_LUT_RANGES		6
#define K11T_LUT_BANK		0xC0
#define K11T_LUT_BANKS		(K11T_LUT_SETS * K11T_LUT_RANGES)
#define K11T_LUT_HALF		240
#define K11T_LUT_REGS		4
#define K11T_LUT_READ		10

/* the color sets whose banks are in the panel, one bit each */
static unsigned long k11t_lut_loaded;

struct k11t_lut {
	struct mtk_ddic_dsi_msg msg;
	/* the short commands and the long one of the message */
	u8 small[MAX_TX_CMD_NUM][6];
	u8 data[1 + K11T_LUT_HALF];
	/* D5 and D6 of each bank, and how much of them there is */
	u8 bank[K11T_LUT_BANKS][2][K11T_LUT_HALF];
	unsigned int size[K11T_LUT_BANKS];
	/* the other parameters of D4, with the command in front */
	struct {
		u8 offset;
		u8 len;
		u8 data[1 + 12];
	} reg[K11T_LUT_REGS];
	unsigned int regs;
	/* where the next command writes to */
	u8 page;
	u8 sel;
	u8 offset;
};

/*
 * Follow a command of the package or the table as the panel does. Returns
 * whether it is one for the LUT, all of which are on page 0.
 */
static bool k11t_lut_store(struct k11t_lut *lut, const u8 *data, size_t len)
{
	unsigned int bank = lut->sel - K11T_LUT_BANK;
	unsigned int i, offset = lut->offset;

	if (data[0] == 0xF0 && len == 6) {
		lut->page = data[5];
		lut->offset = 0;
		return true;
	}
	if (lut->page || len < 2)
		return false;
	if (data[0] == 0x6F) {
		lut->offset = data[1];
		return true;
	}
	lut->offset = 0;

	switch (data[0]) {
	case 0xD4:
		if (offset == 0x19) {
			lut->sel = data[1];
			return true;
		}
		for (i = 0; i < lut->regs; i++)
			if (lut->reg[i].offset == offset)
				break;
		if (i == K11T_LUT_REGS || len > sizeof(lut->reg[i].data))
			return false;
		lut->regs = max(lut->regs, i + 1);
		lut->reg[i].offset = offset;
		lut->reg[i].len = len;
		memcpy(lut->reg[i].data, data, len);
		return true;
	case 0xD5:
	case 0xD6:
		if (bank >= K11T_LUT_BANKS || offset + len - 1 > K11T_LUT_HALF)
			return false;
		memcpy(&lut->bank[bank][data[0] - 0xD5][offset], &data[1], len - 1);
		lut->size[bank] += len - 1;
		return true;
	}

	return false;
}

/* Collect the banks, and check that those of a color set are all there */
static int k11t_lut_parse(struct k11t_lut *lut, unsigned int set)
{
	struct panel_package_dsi_cmd_desc *cmds = gcmd.cmds;
	unsigned int bank, skipped = 0;
	u8 temp[129];
	u32 i;

	for (i = 0; i < gcmd.count; i++)
		skipped += !k11t_lut_store(lut, cmds[i].msg.tx_buf, cmds[i].msg.tx_len);

	for (i = 0; i < ARRAY_SIZE(lut_setting); i++) {
		temp[0] = lut_setting[i].cmd;
		memcpy(&temp[1], lut_setting[i].para_list, lut_setting[i].count);
		skipped += !k11t_lut_store(lut, temp, lut_setting[i].count + 1);
	}
	if (skipped)
		pr_info("%s: skipped %u commands that are not for the 3D LUT\n", __func__,
			skipped);

	for (bank = set * K11T_LUT_RANGES; bank < (set + 1) * K11T_LUT_RANGES; bank++)
		if (lut->size[bank] < 2 * K11T_LUT_HALF)
			return -ENODATA;

	return 0;
}

static void k11t_lut_add(struct k11t_lut *lut, const u8 *data, size_t len)
{
	struct mtk_ddic_dsi_msg *msg = &lut->msg;

	msg->type[msg->tx_cmd_num] = len > 2 ? MIPI_DSI_DCS_LONG_WRITE :
					       MIPI_DSI_DCS_SHORT_WRITE_PARAM;
	msg->tx_buf[msg->tx_cmd_num] = data;
	msg->tx_len[msg->tx_cmd_num] = len;
	msg->tx_cmd_num++;
}

static void k11t_lut_add_small(struct k11t_lut *lut, u8 cmd, u8 value)
{
	u8 *data = lut->small[lut->msg.tx_cmd_num];

	data[0] = cmd;
	data[1] = value;
	k11t_lut_add(lut, data, 2);
}

/* Start a message on a bank, which also turns the LUT on */
static void k11t_lut_begin(struct k11t_lut *lut, u8 bank)
{
	static const u8 page0[] = { 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00 };

	memset(&lut->msg, 0, sizeof(lut->msg));
	k11t_lut_add(lut, page0, sizeof(page0));
	k11t_lut_add_small(lut, 0x6F, 0x19);
	k11t_lut_add_small(lut, 0xD4, K11T_LUT_BANK + bank);
}

/* Turn the LUT off again and send the message in the vertical blanking */
static int k11t_lut_end(struct k11t_lut *lut, u16 flags)
{
	k11t_lut_add_small(lut, 0x6F, 0x19);
	k11t_lut_add_small(lut, 0xD4, 0x00);
	lut->msg.flags = flags | MTK_DDIC_DSI_MSG_PACK;

	return mtk_ddic_dsi_wait_te_send_cmd(&lut->msg, true);
}

static int k11t_lut_write(struct k11t_lut *lut, unsigned int set,
			  unsigned int size, u16 flags)
{
	unsigned int i, bank, half, offset;
	int ret;

	k11t_lut_begin(lut, set * K11T_LUT_RANGES);
	for (i = 0; i < lut->regs; i++) {
		k11t_lut_add_small(lut, 0x6F, lut->reg[i].offset);
		k11t_lut_add(lut, lut->reg[i].data, lut->reg[i].len);
	}
	ret = k11t_lut_end(lut, flags);

	for (i = 0; i < K11T_LUT_RANGES * 2 * K11T_LUT_HALF && !ret; i += size) {
		bank = set * K11T_LUT_RANGES + i / (2 * K11T_LUT_HALF);
		half = i / K11T_LUT_HALF % 2;
		offset = i % K11T_LUT_HALF;

		k11t_lut_begin(lut, bank);
		k11t_lut_add_small(lut, 0x6F, offset);
		lut->data[0] = 0xD5 + half;
		memcpy(&lut->data[1], &lut->bank[bank][half][offset], size);
		k11t_lut_add(lut, lut->data, 1 + size);
		ret = k11t_lut_end(lut, flags);
	}

	return ret;
}

/* Compare a few bytes of a bank with what was sent there */
static int k11t_lut_compare(struct k11t_lut *lut, unsigned int bank,
			    unsigned int half, unsigned int offset)
{
	const u8 *data = &lut->bank[bank][half][offset];
	struct mtk_ddic_dsi_msg *msg = &lut->msg;
	u8 rx[K11T_LUT_READ];
	unsigned int try;
	int ret = 0;

	/* the panel can answer with an error report instead */
	for (try = 0; try < 3; try++) {
		memset(rx, 0, sizeof(rx));
		k11t_lut_begin(lut, bank);
		k11t_lut_add_small(lut, 0x6F, offset);
		lut->data[0] = 0xD5 + half;
		k11t_lut_add(lut, lut->data, 1);
		msg->type[msg->tx_cmd_num - 1] = MIPI_DSI_DCS_READ;
		msg->rx_buf[0] = rx;
		msg->rx_len[0] = sizeof(rx);
		msg->rx_cmd_num = 1;
		ret = k11t_lut_end(lut, 0);
		if (!ret && !memcmp(rx, data, sizeof(rx)))
			return 0;
		if (ret == -EINVAL)
			return ret;
	}

	pr_err("%s: bank %02X %02X+%02X is %*ph, not %*ph (%d)\n", __func__,
	       K11T_LUT_BANK + bank, 0xD5 + half, offset,
	       (int)sizeof(rx), rx, (int)sizeof(rx), data, ret);

	return ret ? ret : -EIO;
}

/* Check the start of each write and the end of each bank */
static int k11t_lut_check(struct k11t_lut *lut, unsigned int set, unsigned int size)
{
	unsigned int bank, half, offset;
	int ret;

	for (bank = set * K11T_LUT_RANGES; bank < (set + 1) * K11T_LUT_RANGES; bank++) {
		for (half = 0; half < 2; half++) {
			for (offset = 0; offset < K11T_LUT_HALF; offset += size) {
				ret = k11t_lut_compare(lut, bank, half, offset);
				if (ret)
					return ret;
			}
			ret = k11t_lut_compare(lut, bank, half,
					       K11T_LUT_HALF - K11T_LUT_READ);
			if (ret)
				return ret;
		}
	}

	return 0;
}

static int k11t_load_lut(unsigned int set)
{
	/* the last one is how lcm_prepare() sends the banks */
	static const struct {
		unsigned int size;
		u16 flags;
	} how[] = {
		{ K11T_LUT_HALF, 0 },
		{ K11T_LUT_HALF, 0 },
		{ 24, MIPI_DSI_MSG_USE_LPM },
	};
	struct k11t_lut *lut;
	unsigned int try;
	int ret;

	if (!gcmd.count) {
		pr_err("%s: no calibration package, leaving the 3D LUT off\n", __func__);
		return -ENODATA;
	}

	lut = vzalloc(sizeof(*lut));
	if (!lut)
		return -ENOMEM;

	ret = k11t_lut_parse(lut, set);
	if (ret) {
		pr_err("%s: the calibration package has no complete table, leaving the 3D LUT off\n",
		       __func__);
		goto out;
	}

	for (try = 0; try < ARRAY_SIZE(how); try++) {
		ret = k11t_lut_write(lut, set, how[try].size, how[try].flags);
		if (!ret)
			ret = k11t_lut_check(lut, set, how[try].size);
		/* -EINVAL: the display went off, lcm_prepare() sends all of it */
		if (!ret || ret == -EINVAL)
			break;
		pr_err("%s: loading the 3D LUT failed: %d\n", __func__, ret);
	}
	if (!ret)
		pr_info("%s: loaded banks %02X-%02X of the 3D LUT (try %u)\n", __func__,
			K11T_LUT_BANK + set * K11T_LUT_RANGES,
			K11T_LUT_BANK + (set + 1) * K11T_LUT_RANGES - 1, try + 1);
out:
	vfree(lut);

	return ret;
}

/*
 * The panel color mode (CRC) set last through disp_param. The init table
 * resets it at each power on and leaves the 3D LUT off, and the stock kernel
 * left setting it again to the Xiaomi display feature HAL, which did so once
 * the panel was on. Setting it at the end of lcm_prepare() turned the LUT on
 * before the panel showed its first frame; with the Natural and Boosted modes
 * some panels then drew the round corner mask too far right, a black wedge in
 * both left corners that stayed until the screen was turned off and on in a
 * mode without the LUT.
 *
 * Set it again with the first brightness after power on, before sending that
 * brightness: Android sends it once the first frame is drawn, and the panel is
 * dark until then, so the colors of the init table never show. A delayed work
 * covers power ons that get no brightness, and the ones where lcm_prepare()
 * restores the brightness itself.
 */
enum k11t_crc {
	K11T_CRC_NONE = -1,
	K11T_CRC_OFF,
	K11T_CRC_SRGB,
	K11T_CRC_P3_D65,
	K11T_CRC_P3,
};

static int k11t_crc = K11T_CRC_NONE;

static void k11t_lut_load_work(struct work_struct *work);
static DECLARE_WORK(k11t_lut_work, k11t_lut_load_work);

/*
 * Returns whether the LUT has the banks of a color mode. If not, load them in
 * the background, which sets the mode afterwards: it takes some 40 frames, and
 * at boot init waits for the mode to be set.
 */
static bool k11t_lut_ready(enum k11t_crc mode)
{
	if (test_bit(mode - K11T_CRC_SRGB, &k11t_lut_loaded))
		return true;
	queue_work(system_unbound_wq, &k11t_lut_work);

	return false;
}

/* set by lcm_prepare() until the color mode is set again */
#define K11T_CRC_PENDING	0
/* set by lcm_prepare() until DC dimming is set again */
#define K11T_DC_PENDING		1
static unsigned long k11t_crc_flags;

#define K11T_CRC_LIT_DELAY_MS		100
#define K11T_CRC_FALLBACK_DELAY_MS	1000

/*
 * DC dimming is lost with the panel reset in lcm_prepare() too. The stock
 * displayfeature service set it again after each power on, once the panel
 * was lit; keep it here and restore it after the first brightness. Sent
 * just before that brightness, it left the panel at brightness 0.
 */
static bool k11t_dc;

static void k11t_crc_apply(void);
static void k11t_dc_restore(void);
static void panel_set_dc(struct drm_panel *panel, bool enable);
static void k11t_crc_restore(struct work_struct *work);
static DECLARE_DELAYED_WORK(k11t_crc_work, k11t_crc_restore);

static int lcm_unprepare(struct drm_panel *panel)
{
	struct lcm *ctx = panel_to_lcm(panel);

	if (!ctx->prepared)
		return 0;

	clear_bit(K11T_CRC_PENDING, &k11t_crc_flags);
	clear_bit(K11T_DC_PENDING, &k11t_crc_flags);
	cancel_delayed_work(&k11t_crc_work);
	lcm_dcs_write_seq_static(ctx, MIPI_DCS_SET_DISPLAY_OFF);
	usleep_range(10 * 1000, 10 * 1000 + 10);
	lcm_dcs_write_seq_static(ctx, MIPI_DCS_ENTER_SLEEP_MODE);
	usleep_range(120 * 1000, 120 * 1000 + 10);

	lcm_power_off(ctx);
	WRITE_ONCE(k11t_lut_loaded, 0);

	ctx->error = 0;
	ctx->prepared = false;
	ctx->doze_brightness_state = DOZE_TO_NORMAL;

	return 0;
}

/*
 * Last level sent with DCS 0x51. The panel forgets it when it is powered down
 * and the init sequence does not set one, so it is restored after the init
 * sequence: an ESD recovery re-initializes the panel without telling anyone
 * who would set the brightness again.
 */
static unsigned int lcm_bl_level;

extern bool get_dsi_doze_state(void);

/*
 * High brightness: DCS 0x51 goes on from 0x7FF, the top of the normal range,
 * to 0xFFF. The stock driver sent 0xFFF once and the next brightness Android
 * set ended it. Keep the request instead and let it stand in for every level
 * until it is taken back. The level Android dims to before the screen goes off
 * (2 of 255) and a dozing panel keep their own, and the thermal daemon can veto
 * it, see thermal_hbm_disabled.
 */
#define K11T_BL_HBM	0xFFF
#define K11T_BL_DIM	16
static bool k11t_hbm;
static bool k11t_hbm_hot;
static unsigned int k11t_bl_sent;

static unsigned int k11t_bl_level(unsigned int level)
{
	if (level <= K11T_BL_DIM || !READ_ONCE(k11t_hbm) ||
	    READ_ONCE(k11t_hbm_hot) || get_dsi_doze_state())
		return level;
	return K11T_BL_HBM;
}

/* Sends the level in force again when HBM or the heat has changed it. */
static void k11t_bl_refresh(void)
{
	struct mtk_ddic_dsi_msg *msg;
	char bl_tb[] = {0x51, 0x00, 0x00};
	unsigned int level;

	/* off and doze: the next brightness takes the change into account */
	level = READ_ONCE(lcm_bl_level);
	if (!level || get_dsi_doze_state() ||
	    k11t_bl_level(level) == READ_ONCE(k11t_bl_sent))
		return;

	msg = vzalloc(sizeof(*msg));
	if (!msg)
		return;
	msg->tx_cmd_num = 1;
	msg->type[0] = 0x39;
	msg->tx_buf[0] = bl_tb;
	msg->tx_len[0] = ARRAY_SIZE(bl_tb);

	/* again if a new brightness came in meanwhile */
	while ((level = k11t_bl_level(READ_ONCE(lcm_bl_level))) !=
	       READ_ONCE(k11t_bl_sent)) {
		bl_tb[1] = (level >> 8) & 0xFF;
		bl_tb[2] = level & 0xFF;
		if (mtk_ddic_dsi_send_cmd(msg, false)) {
			pr_err("%s: failed to send level %u\n", __func__, level);
			break;
		}
		WRITE_ONCE(k11t_bl_sent, level);
		pr_info("%s: level %u\n", __func__, level);
	}
	vfree(msg);
}

/*
 * The thermal profiles of mi_thermald turn HBM off at 40 C and allow it again
 * at 38 C through a node of this name, which the stock agate kernel lacks and
 * those of other Xiaomi phones have.
 */
static ssize_t thermal_hbm_disabled_show(struct device *dev,
					 struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n", READ_ONCE(k11t_hbm_hot));
}

static ssize_t thermal_hbm_disabled_store(struct device *dev,
					  struct device_attribute *attr,
					  const char *buf, size_t count)
{
	bool hot;

	if (kstrtobool(buf, &hot))
		return -EINVAL;

	if (hot != READ_ONCE(k11t_hbm_hot)) {
		WRITE_ONCE(k11t_hbm_hot, hot);
		dev_info(dev, "HBM %s\n", hot ? "off, too hot" : "allowed again");
		k11t_bl_refresh();
	}

	return count;
}
static DEVICE_ATTR_RW(thermal_hbm_disabled);

static struct attribute *lcm_attrs[] = {
	&dev_attr_thermal_hbm_disabled.attr,
	NULL
};
ATTRIBUTE_GROUPS(lcm);

static int lcm_prepare(struct drm_panel *panel)
{
	struct lcm *ctx = panel_to_lcm(panel);
	int ret;

	if (ctx->prepared)
		return 0;

	ret = lcm_power_on(ctx);
	if (ret) {
		dev_err(ctx->dev, "power on failed: %d\n", ret);
		return ret;
	}

	lcm_panel_reset(ctx);
	/* stock lcm_panel_init(): calibration package, then the init table */
	mi_panel_send_package_dsi_cmd(ctx, gcmd);
	if (ctx->bist_mode_enabled) {
		push_table(ctx, bist_init_setting, ARRAY_SIZE(bist_init_setting));
	} else {
		push_table(ctx, lut_setting, ARRAY_SIZE(lut_setting));
		push_table(ctx, init_setting, ARRAY_SIZE(init_setting));
	}
	WRITE_ONCE(k11t_lut_loaded, gcmd.count && !ctx->bist_mode_enabled ?
				    GENMASK(K11T_LUT_SETS - 1, 0) : 0);
	if (READ_ONCE(k11t_dc))
		set_bit(K11T_DC_PENDING, &k11t_crc_flags);
	if (READ_ONCE(k11t_crc) != K11T_CRC_NONE) {
		set_bit(K11T_CRC_PENDING, &k11t_crc_flags);
		schedule_delayed_work(&k11t_crc_work, msecs_to_jiffies(lcm_bl_level ?
				      K11T_CRC_LIT_DELAY_MS : K11T_CRC_FALLBACK_DELAY_MS));
	}

	if (lcm_bl_level) {
		unsigned int level = k11t_bl_level(lcm_bl_level);
		u8 bl[] = { MIPI_DCS_SET_DISPLAY_BRIGHTNESS,
			    (level >> 8) & 0xff, level & 0xff };

		lcm_dcs_write(ctx, bl, ARRAY_SIZE(bl));
		k11t_bl_sent = level;
		dev_info(ctx->dev, "restored brightness %u\n", level);
	}

	ret = ctx->error;
	if (ret < 0) {
		lcm_unprepare(panel);
		return ret;
	}

	ctx->prepared = true;

	return 0;
}

static int lcm_enable(struct drm_panel *panel)
{
	struct lcm *ctx = panel_to_lcm(panel);

	ctx->enabled = true;

	return 0;
}

static const struct drm_display_mode default_mode = {
	.clock = 167670,
	.hdisplay = 1080,
	.hsync_start = 1080 + 40,
	.hsync_end = 1080 + 40 + 10,
	.htotal = 1080 + 40 + 10 + 20,
	.vdisplay = 2400,
	.vsync_start = 2400 + 20,
	.vsync_end = 2400 + 20 + 2,
	.vtotal = 2400 + 20 + 2 + 8,
};

/*
 * The same timings at twice the pixel clock. The stock driver used 327060
 * and a separate 120 Hz refresh field, which no longer exists: the rate is
 * now derived from the clock.
 */
static const struct drm_display_mode performance_mode = {
	.clock = 335340,
	.hdisplay = 1080,
	.hsync_start = 1080 + 40,
	.hsync_end = 1080 + 40 + 10,
	.htotal = 1080 + 40 + 10 + 20,
	.vdisplay = 2400,
	.vsync_start = 2400 + 20,
	.vsync_end = 2400 + 20 + 2,
	.vtotal = 2400 + 20 + 2 + 8,
};

static struct mtk_panel_params ext_params = {
	/*
	 * Check the DCS power mode: booster on, sleep out, normal mode, display
	 * on. The stock driver also checked 0xFA and 0x91, which it read only
	 * after setting a Novatek command page and parameter offset.
	 */
	.cust_esd_check = 1,
	.esd_check_enable = 1,
	.lcm_esd_check_table[0] = {
		.cmd = 0x0A, .count = 1, .para_list[0] = 0x9C,
	},
	.lcm_color_mode = MTK_DRM_COLOR_MODE_DISPLAY_P3,
	.physical_width_um = 70200,
	.physical_height_um = 152100,
	.output_mode = MTK_PANEL_DSC_SINGLE_PORT,
	.dsc_params = {
		.enable = 1,
		.ver = 17,
		.slice_mode = 0,
		.rgb_swap = 0,
		.dsc_cfg = 34,
		.rct_on = 1,
		.bit_per_channel = 8,
		.dsc_line_buf_depth = 9,
		.bp_enable = 1,
		.bit_per_pixel = 128,
		.pic_height = 2400,
		.pic_width = 1080,
		.slice_height = 40,
		.slice_width = 1080,
		.chunk_size = 1080,
		.xmit_delay = 512,
		.dec_delay = 796,
		.scale_value = 32,
		.increment_interval = 1325,
		.decrement_interval = 15,
		.line_bpg_offset = 12,
		.nfl_bpg_offset = 631,
		.slice_bpg_offset = 326,
		.initial_offset = 6144,
		.final_offset = 4336,
		.flatness_minqp = 3,
		.flatness_maxqp = 12,
		.rc_model_size = 8192,
		.rc_edge_factor = 6,
		.rc_quant_incr_limit0 = 11,
		.rc_quant_incr_limit1 = 11,
		.rc_tgt_offset_hi = 3,
		.rc_tgt_offset_lo = 3,
	},
	.data_rate = 416,
	.fps_switch_en_time = 1,
};

static int lcm_setbacklight_cmdq(void *dsi, dcs_write_gce cb, void *handle,
				 unsigned int level)
{
	char bl_tb[] = { 0x51, 0x07, 0xff };

	if (!cb)
		return -1;

	/*
	 * The color mode waits for the first brightness, see k11t_crc. This
	 * runs under the CRTC lock the color mode commands take, so leave
	 * them to the work.
	 */
	if (level && (test_bit(K11T_CRC_PENDING, &k11t_crc_flags) ||
		      test_bit(K11T_DC_PENDING, &k11t_crc_flags)))
		mod_delayed_work(system_wq, &k11t_crc_work, 0);

	/* stock: bl_tb0 keeps the last non-zero level for ESD restore */
	if (level) {
		bl_tb0[1] = (level >> 8) & 0xFF;
		bl_tb0[2] = level & 0xFF;
	}
	lcm_bl_level = level;
	level = k11t_bl_level(level);
	bl_tb[1] = (level >> 8) & 0xFF;
	bl_tb[2] = level & 0xFF;
	cb(dsi, handle, bl_tb, ARRAY_SIZE(bl_tb));
	k11t_bl_sent = level;

	return 0;
}

static int panel_ext_reset(struct drm_panel *panel, int on)
{
	struct lcm *ctx = panel_to_lcm(panel);

	gpiod_set_value(ctx->reset_gpio, on);

	return 0;
}

/* 120 Hz is ext_params with a faster link, filled in at probe. */
static struct mtk_panel_params ext_params_120hz;

/* Mode indices follow lcm_get_modes(): 0 is 60 Hz, 1 is 120 Hz. */
static struct mtk_panel_params *lcm_mode_params(unsigned int mode)
{
	switch (mode) {
	case 0:
		return &ext_params;
	case 1:
		return &ext_params_120hz;
	default:
		return NULL;
	}
}

static int mtk_panel_ext_param_set(struct drm_panel *panel,
				   struct drm_connector *connector,
				   unsigned int mode)
{
	struct mtk_panel_ext *ext = find_panel_ext(panel);
	struct mtk_panel_params *params = lcm_mode_params(mode);

	if (!ext || !params)
		return 1;

	ext->params = params;

	return 0;
}

static int mtk_panel_ext_param_get(struct drm_panel *panel,
				   struct drm_connector *connector,
				   struct mtk_panel_params **ext_param,
				   unsigned int mode)
{
	struct mtk_panel_params *params = lcm_mode_params(mode);

	if (!params)
		return 1;

	*ext_param = params;

	return 0;
}

/*
 * The panel picks its refresh rate from DCS 0x2F (1: 60 Hz, 2: 120 Hz; 3 and
 * 4 in the stock driver are the same with GIR on) and needs matching timing
 * in page 1 register 0xC3. The stock driver sends both once the link runs at
 * the new rate.
 */
static int mode_switch(struct drm_panel *panel, struct drm_connector *connector,
		       unsigned int cur_mode, unsigned int dst_mode,
		       enum MTK_PANEL_MODE_SWITCH_STAGE stage)
{
	struct lcm *ctx = panel_to_lcm(panel);

	if (cur_mode == dst_mode || !lcm_mode_params(dst_mode))
		return 1;

	if (stage != AFTER_DSI_POWERON)
		return 0;

	if (dst_mode == 1) {
		if (gir_status)
			lcm_dcs_write_seq_static(ctx, 0x2F, 0x04);
		else
			lcm_dcs_write_seq_static(ctx, 0x2F, 0x02);
		lcm_dcs_write_seq_static(ctx, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01);
		lcm_dcs_write_seq_static(ctx, 0xC3, 0x94, 0x01, 0x90, 0xD0, 0x20, 0x01, 0x00);
	} else {
		if (gir_status)
			lcm_dcs_write_seq_static(ctx, 0x2F, 0x03);
		else
			lcm_dcs_write_seq_static(ctx, 0x2F, 0x01);
		/*
		 * As the stock driver, let the panel run a frame at 60 Hz before
		 * its timing in 0xC3 changes; without it the top lines flashed
		 * when going down from 120 Hz.
		 */
		mtk_drm_crtc_fps_switch_mode_wait(connector && connector->state ?
						  connector->state->crtc : NULL);
		lcm_dcs_write_seq_static(ctx, 0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01);
		lcm_dcs_write_seq_static(ctx, 0xC3, 0x8A, 0x01, 0x8C, 0xD0, 0x20, 0x01, 0x00);
	}
	dev_info(ctx->dev, "switched to %u Hz\n", dst_mode == 1 ? 120 : 60);

	/* stock: tell the Xiaomi display layer and its dynamic_fps node */
	ctx->dynamic_fps = dst_mode == 1 ? 120 : 60;
	g_notify_data.disp_id = MI_DISPLAY_PRIMARY;
	g_notify_data.data = &ctx->dynamic_fps;
	mi_disp_notifier_call_chain(MI_DISP_CHANGE_FPS, &g_notify_data);
	mi_disp_feature_sysfs_notify(MI_SYSFS_DYNAMIC_FPS);

	return 0;
}

static int lcm_setbacklight_control(struct drm_panel *panel, unsigned int level)
{

	char bl_tb[] = {0x51, 0x07, 0xff};
	unsigned int last = lcm_bl_level;
	int ret = 0;

	/* the color mode waits for the first brightness, see k11t_crc */
	if (level && test_and_clear_bit(K11T_CRC_PENDING, &k11t_crc_flags)) {
		cancel_delayed_work(&k11t_crc_work);
		k11t_crc_apply();
	}

	/* the stock check of panel->connector is gone: drm_panel has none on 6.12 */
	if (level > 8) {
		bl_tb0[1] = (level >> 8) & 0xFF;
		bl_tb0[2] = level & 0xFF;
	}
	/* 6.12: restored after the init sequence (lcm_prepare) */
	lcm_bl_level = level;
	level = k11t_bl_level(level);
	bl_tb[1] = (level >> 8) & 0xFF;
	bl_tb[2] = level & 0xFF;

	cmd_msg.channel = 0;
	cmd_msg.flags = 0;
	cmd_msg.tx_cmd_num = 1;

	cmd_msg.type[0] = 0x39;
	cmd_msg.tx_buf[0] = bl_tb;
	cmd_msg.tx_len[0] = 3;

	ret = mtk_ddic_dsi_send_cmd(&cmd_msg, false);
	if (ret != 0) {
		pr_err("%s mtk_ddic_dsi_send_cmd error\n", __func__);
		lcm_bl_level = last;
	} else {
		WRITE_ONCE(k11t_bl_sent, level);
		k11t_bl_refresh();
		if (level && test_and_clear_bit(K11T_DC_PENDING, &k11t_crc_flags))
			k11t_dc_restore();
	}

	pr_info("%s level = %d, high_bl = 0x%x, low_bl = 0x%x \n", __func__, level, bl_tb[1], bl_tb[2]);

	return ret;
}


static int lcm_fps_switch_mode_set_cmdq(struct drm_panel *panel, void *dsi,
			      dcs_write_gce cb, void *handle)
{
	char fps_switch_mode_tb[] = {0x2F, 0x01};

	if (!cb)
		return -1;

	pr_info("%s+, fps switch mode begin\n", __func__);
	cb(dsi, handle, fps_switch_mode_tb, ARRAY_SIZE(fps_switch_mode_tb));
	pr_info("%s+, fps switch mode end\n", __func__);
	return 0;
}



static int panel_hbm_fod_control(struct drm_panel *panel, bool en)
{
	pr_info("%s: %d\n", __func__, en);
	WRITE_ONCE(k11t_hbm, en);
	k11t_bl_refresh();

	return 0;
}

static int panel_get_panel_info(struct drm_panel *panel, char *buf)
{
	int count = 0;
	struct lcm *ctx;

	if (!panel) {
		pr_err("invalid params\n");
		return -EAGAIN;
	}

	ctx = panel_to_lcm(panel);
	count = snprintf(buf, PAGE_SIZE, "%s\n", ctx->panel_info);

	return count;
}

static int panel_get_dynamic_fps(struct drm_panel *panel, u32 *fps)
{
	int count = 0;
	struct lcm *ctx;

	if (!panel) {
		pr_err("invalid params\n");
		return -EAGAIN;
	}

	ctx = panel_to_lcm(panel);
	*fps = ctx->dynamic_fps;

	return count;
}

static int panel_doze_enable(struct drm_panel *panel,
	void *dsi, dcs_write_gce cb, void *handle)
{
	struct lcm *ctx = panel_to_lcm(panel);
	int fps = 30;

	char fps_tb[] = {0x2F, 0x01};
	char gir_page_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x08};
	char gir_value_tb[] = {0x6F, 0X07};
	char gir_off_tb[] = {0xB9, 0x00, 0x00, 0x00, 0x3D};
	char page_tb0[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char doze_brightness_cmd1[] = {0xB2, 0x08};

	char page_tb1[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01};
	char doze_brightness_cmd2[] = {0xCE, 0x08};

	char doze_brightness_cmd3[] = {0x39};
	char doze_brightness_cmd4[] = {0x65, 0x01};
	char doze_brightness_cmd5[] = {0x2C};
	char bl_tb[] = {0x51, 0x07, 0xFF, 0x01, 0x55};
	// char bl_tb[] = {0x51, 0x00, 0x00, 0x01, 0x55};

	pr_info("%s +\n", __func__);

	cb(dsi, handle, fps_tb, ARRAY_SIZE(fps_tb));
	usleep_range(20 * 1000, 20 * 1000 + 10);
	cb(dsi, handle, gir_page_tb, ARRAY_SIZE(gir_page_tb));
	cb(dsi, handle, gir_value_tb, ARRAY_SIZE(gir_value_tb));
	cb(dsi, handle, gir_off_tb, ARRAY_SIZE(gir_off_tb));
	cb(dsi, handle, page_tb0, ARRAY_SIZE(page_tb0));
	cb(dsi, handle, doze_brightness_cmd1, ARRAY_SIZE(doze_brightness_cmd1));
	cb(dsi, handle, page_tb1, ARRAY_SIZE(page_tb1));
	cb(dsi, handle, doze_brightness_cmd2, ARRAY_SIZE(doze_brightness_cmd2));
	cb(dsi, handle, doze_brightness_cmd3, ARRAY_SIZE(doze_brightness_cmd3));
	cb(dsi, handle, doze_brightness_cmd4, ARRAY_SIZE(doze_brightness_cmd4));
	cb(dsi, handle, doze_brightness_cmd5, ARRAY_SIZE(doze_brightness_cmd5));
	cb(dsi, handle, bl_tb, ARRAY_SIZE(bl_tb));
	k11t_bl_sent = 0x7FF;

	ctx->doze_brightness_state = DOZE_BRIGHTNESS_LBM;

	g_notify_data.disp_id = MI_DISPLAY_PRIMARY;
	g_notify_data.data = &fps;
	mi_disp_notifier_call_chain(MI_DISP_CHANGE_FPS, &g_notify_data);

	pr_info("%s -\n", __func__);
	return 0;
}

static int panel_doze_disable(struct drm_panel *panel,
	void *dsi, dcs_write_gce cb, void *handle)
{
	struct lcm *ctx = panel_to_lcm(panel);
	/*
	 * The stock driver always left the doze mode at 60 Hz. When the switch
	 * to 120 Hz came before this, the panel lost it and stayed at 60 Hz
	 * while everything else counted on 120.
	 */
	int fps = ctx->dynamic_fps;

	char fps_tb[] = {0x2F, fps != 120 ? 0x01 : gir_status ? 0x04 : 0x02};
	char page_tb0[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char doze_brightness_cmd1[] = {0xB2, 0x18};
	char doze_brightness_cmd2[] = {0x65, 0x00};
	char doze_brightness_cmd3[] = {0x38};
	char doze_brightness_cmd4[] = {0x2C};
	char bl_tb[] = {0x51, bl_tb0[1], bl_tb0[2]};

	char page_tb1[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x01};
	char doze_brightness_cmd5[] = {0xCE, 0x0C};

	pr_info("%s +\n", __func__);

	cb(dsi, handle, page_tb0, ARRAY_SIZE(page_tb0));
	cb(dsi, handle, doze_brightness_cmd1, ARRAY_SIZE(doze_brightness_cmd1));
	cb(dsi, handle, doze_brightness_cmd2, ARRAY_SIZE(doze_brightness_cmd2));
	cb(dsi, handle, doze_brightness_cmd3, ARRAY_SIZE(doze_brightness_cmd3));
	cb(dsi, handle, doze_brightness_cmd4, ARRAY_SIZE(doze_brightness_cmd4));
	cb(dsi, handle, fps_tb, ARRAY_SIZE(fps_tb));
	usleep_range(20 * 1000, 20 * 1000 + 10);
	cb(dsi, handle, bl_tb, ARRAY_SIZE(bl_tb));
	k11t_bl_sent = bl_tb[1] << 8 | bl_tb[2];
	cb(dsi, handle, page_tb1, ARRAY_SIZE(page_tb1));
	cb(dsi, handle, doze_brightness_cmd5, ARRAY_SIZE(doze_brightness_cmd5));

	ctx->doze_brightness_state = DOZE_TO_NORMAL;
	/* B2 0x18 leaves DC dimming too: restore it after the brightness, see k11t_dc */
	if (READ_ONCE(k11t_dc)) {
		set_bit(K11T_DC_PENDING, &k11t_crc_flags);
		mod_delayed_work(system_wq, &k11t_crc_work,
				 msecs_to_jiffies(K11T_CRC_LIT_DELAY_MS));
	}

	g_notify_data.disp_id = MI_DISPLAY_PRIMARY;
	g_notify_data.data = &fps;
	mi_disp_notifier_call_chain(MI_DISP_CHANGE_FPS, &g_notify_data);

	pr_info("%s -\n", __func__);

	return 0;
}


int panel_set_doze_brightness(struct drm_panel *panel, int doze_brightness)
{
	struct lcm *ctx;
	int ret = 0;
	char bl_tb[] = {0x51, 0x07, 0xFF, 0x0F, 0xFF};

	struct mtk_ddic_dsi_msg *cmd_msg = NULL;

	if (!panel) {
		pr_err("invalid params\n");
		return -1;
	}

	cmd_msg = vmalloc(sizeof(struct mtk_ddic_dsi_msg));
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return -1;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	ctx = panel_to_lcm(panel);

	if (ctx->doze_brightness_state == doze_brightness) {
		pr_info("%s skip same doze_brightness set:%d\n", __func__, doze_brightness);
		return 0;
	}
	pr_info("%s+ doze_brightness:%d\n", __func__, doze_brightness);

	if (DOZE_BRIGHTNESS_HBM == doze_brightness) {
		bl_tb[3] = 0x0F;
		bl_tb[4] = 0xFF;
	}
	else if(DOZE_BRIGHTNESS_LBM == doze_brightness) {
		bl_tb[3] = 0x01;
		bl_tb[4] = 0x55;
	}
	else {
		bl_tb[1] = bl_tb0[1];
		bl_tb[2] = bl_tb0[2];
	}

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 1;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = bl_tb;
	cmd_msg->tx_len[0] = ARRAY_SIZE(bl_tb);

	ret = mtk_ddic_dsi_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
	} else {
		k11t_bl_sent = bl_tb[1] << 8 | bl_tb[2];
	}

	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);

	return 0;
}

int panel_get_doze_brightness(struct drm_panel *panel, u32 *doze_brightness)
{
	int count = 0;
	struct lcm *ctx = panel_to_lcm(panel);
	if (!panel) {
		pr_err("invalid params\n");
		return -EAGAIN;
	}

	*doze_brightness = ctx->doze_brightness_state;
	return count;
}

static void lcm_esd_restore_backlight(struct drm_panel *panel)
{
	struct lcm *ctx = panel_to_lcm(panel);
	unsigned int level = k11t_bl_level(bl_tb0[1] << 8 | bl_tb0[2]);
	char bl_tb[] = {0x51, (level >> 8) & 0xFF, level & 0xFF};

	lcm_dcs_write(ctx, bl_tb, ARRAY_SIZE(bl_tb));
	k11t_bl_sent = level;

	pr_info("%s high_bl = 0x%x, low_bl = 0x%x \n", __func__, bl_tb[1], bl_tb[2]);

	return;
}

static struct mtk_ddic_dsi_msg *get_esd_check_read_prepare_cmdmesg(void)
{
	static char page_tb[] = {0xFF, 0xAA, 0x55, 0xA5, 0x81};
	static char page_tb1[] = {0x6F, 0x0F};
	struct mtk_ddic_dsi_msg *cmd_msg = NULL;

	cmd_msg = vmalloc(sizeof(struct mtk_ddic_dsi_msg));
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return NULL;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 2;
	cmd_msg->tx_cmd_num = 2;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page_tb;
	cmd_msg->tx_len[0] = ARRAY_SIZE(page_tb);

	cmd_msg->type[1] = 0x15;
	cmd_msg->tx_buf[1] = page_tb1;
	cmd_msg->tx_len[1] = ARRAY_SIZE(page_tb1);

	return cmd_msg;
}

static void panel_set_gir_on_read_B8reg(void)
{
	int ret = 0, j = 0;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char gir_on_write_cmd1[] = {0x6F, 0x3F};
	char gir_on_read_cmd1[] = {0xB8};

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 1;
	cmd_msg->flags = 2;
	cmd_msg->tx_cmd_num = 2;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page0_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x15;
	cmd_msg->tx_buf[1] = gir_on_write_cmd1;
	cmd_msg->tx_len[1] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, true);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));
	cmd_msg->channel = 0;
	cmd_msg->tx_cmd_num = 1;

	cmd_msg->type[0] = 0x06;
	cmd_msg->tx_buf[0] = gir_on_read_cmd1;
	cmd_msg->tx_len[0] = 1;

	cmd_msg->rx_cmd_num = 1;
	cmd_msg->rx_len[0] = 4;
	cmd_msg->rx_buf[0] = kzalloc(cmd_msg->rx_len[0] * sizeof(unsigned char), GFP_KERNEL);
	if (!cmd_msg->rx_buf[0]) {
		pr_err("%s: memory allocation failed\n", __func__);
		goto done;
	} else {
		pr_info("%s memory allocation success", __func__);
	}

	ret = mtk_ddic_dsi_read_cmd(cmd_msg);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

	for (j = 0; j < cmd_msg->rx_len[0]; j++) {
		gir_on_write_cmd3[j+1] = *(char *)(cmd_msg->rx_buf[0] + j);
		pr_info("%s read lcm addr:%pad--byte:%d,val:%pad gir_on_write_cmd3:%x\n", __func__,
			&(*(char *)(cmd_msg->tx_buf[0])), j,
			&(*(char *)(cmd_msg->rx_buf[0] + j)), gir_on_write_cmd3[j+1]);
	}

	pr_info("%s:cmd_msg->rx_len[0] = %zu cmd_msg->rx_buf %02x%02x%02x%02x\n", __func__, cmd_msg->rx_len[0],
		*(unsigned char *)(cmd_msg->rx_buf[0]), *(unsigned char *)(cmd_msg->rx_buf[0] + 1),
		*(unsigned char *)(cmd_msg->rx_buf[0] + 2), *(unsigned char *)(cmd_msg->rx_buf[0] + 3));
	pr_info("%s read lcm gir_on_write_cmd3 %x %x %x %x %x\n", __func__,
		gir_on_write_cmd3[0], gir_on_write_cmd3[1], gir_on_write_cmd3[2], gir_on_write_cmd3[3], gir_on_write_cmd3[4]);

done:
	kfree(cmd_msg->rx_buf[0]);
	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);
}

static void panel_set_gir_on(struct drm_panel *panel)
{
	int ret = 0;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char gir_on_fs_60_cmd[] = {0x2F, 0x03};
	char gir_on_fs_120_cmd[] = {0x2F, 0x04};
	char page8_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x08};
	char gir_on_write_cmd2[] = {0x6F, 0x07};
	char gir_on_write_cmd4[] = {0x6F, 0x08};
	char gir_on_write_demura_cmd[] = {0xC0, 0x44};
	struct lcm *ctx = panel_to_lcm(panel);

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}

	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 1;
	cmd_msg->flags = 2;
	cmd_msg->tx_cmd_num = 7;

	cmd_msg->type[0] = 0x15;
	if (ctx->dynamic_fps == 60) {
		pr_info("%s fps == 60", __func__);
		cmd_msg->tx_buf[0] = gir_on_fs_60_cmd;
	} else {
		pr_info("%s fps == 120", __func__);
		cmd_msg->tx_buf[0] = gir_on_fs_120_cmd;
	}
	cmd_msg->tx_len[0] = 2;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = page8_enable_tb;
	cmd_msg->tx_len[1] = 6;

	cmd_msg->type[2] = 0x15;
	cmd_msg->tx_buf[2] = gir_on_write_cmd2;
	cmd_msg->tx_len[2] = 2;

	cmd_msg->type[3] = 0x39;
	cmd_msg->tx_buf[3] = gir_on_write_cmd3;
	cmd_msg->tx_len[3] = 5;

	cmd_msg->type[4] = 0x39;
	cmd_msg->tx_buf[4] = page0_enable_tb;
	cmd_msg->tx_len[4] = 6;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = gir_on_write_cmd4;
	cmd_msg->tx_len[5] = 2;

	cmd_msg->type[6] = 0x15;
	cmd_msg->tx_buf[6] = gir_on_write_demura_cmd;
	cmd_msg->tx_len[6] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, true);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	kfree(cmd_msg->rx_buf[0]);
	gir_status = true;
	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);
}

static void panel_set_gir_off(struct drm_panel *panel)
{
	int ret;
	char gir_off_fs_60_cmd[] = {0x2F, 0x01};
	char gir_off_fs_120_cmd[] = {0x2F, 0x02};
	char page8_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x08};
	char gir_off_write_cmd1[] = {0x6F, 0x07};
	char gir_off_write_cmd2[] = {0xB9, 0x00, 0x00, 0x00, 0x3D};
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char gir_off_write_cmd3[] = {0x6F, 0x08};
	char gir_off_write_demura_cmd[] = {0xC0, 0x40};
	struct lcm *ctx = panel_to_lcm(panel);

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 1;
	cmd_msg->flags = 2;
	cmd_msg->tx_cmd_num = 7;

	cmd_msg->type[0] = 0x15;
	if (ctx->dynamic_fps == 60) {
		pr_info("%s fps == 60", __func__);
		cmd_msg->tx_buf[0] = gir_off_fs_60_cmd;
	} else {
		pr_info("%s fps == 120", __func__);
		cmd_msg->tx_buf[0] = gir_off_fs_120_cmd;
	}
	cmd_msg->tx_len[0] = 2;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = page8_enable_tb;
	cmd_msg->tx_len[1] = 6;

	cmd_msg->type[2] = 0x15;
	cmd_msg->tx_buf[2] = gir_off_write_cmd1;
	cmd_msg->tx_len[2] = 2;

	cmd_msg->type[3] = 0x39;
	cmd_msg->tx_buf[3] = gir_off_write_cmd2;
	cmd_msg->tx_len[3] = 5;

	cmd_msg->type[4] = 0x39;
	cmd_msg->tx_buf[4] = page0_enable_tb;
	cmd_msg->tx_len[4] = 6;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = gir_off_write_cmd3;
	cmd_msg->tx_len[5] = 2;

	cmd_msg->type[6] = 0x15;
	cmd_msg->tx_buf[6] = gir_off_write_demura_cmd;
	cmd_msg->tx_len[6] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	gir_status = false;
	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);
}

static void panel_set_crc_off(struct drm_panel *panel)
{
	int ret;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char crc_off1_tb[] = {0x6F, 0x19};
	char crc_off2_tb[] = {0xD4, 0x00};
	char crc_off3_tb[] = {0x57, 0x02};
	char page7_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07};
	char crc_round_conner_tb[] = {0xC0, 0x01, 0x02};

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	WRITE_ONCE(k11t_crc, K11T_CRC_OFF);
	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 6;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page7_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = crc_round_conner_tb;
	cmd_msg->tx_len[1] = 3;

	cmd_msg->type[2] = 0x39;
	cmd_msg->tx_buf[2] = page0_enable_tb;
	cmd_msg->tx_len[2] = 6;

	cmd_msg->type[3] = 0x15;
	cmd_msg->tx_buf[3] = crc_off1_tb;
	cmd_msg->tx_len[3] = 2;

	cmd_msg->type[4] = 0x15;
	cmd_msg->tx_buf[4] = crc_off2_tb;
	cmd_msg->tx_len[4] = 2;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = crc_off3_tb;
	cmd_msg->tx_len[5] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);
}

static void panel_set_crc_srgb(struct drm_panel *panel)
{
	int ret;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char crc_off1_tb[] = {0x6F, 0x19};
	char crc_off2_tb[] = {0xD4, 0x80};
	char crc_off3_tb[] = {0x57, 0x00};
	char page7_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07};
	char crc_round_conner_tb[] = {0xC0, 0x01, 0x08};
	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	WRITE_ONCE(k11t_crc, K11T_CRC_SRGB);
	if (!k11t_lut_ready(K11T_CRC_SRGB)) {
		vfree(cmd_msg);
		return;
	}
	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 6;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page7_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = crc_round_conner_tb;
	cmd_msg->tx_len[1] = 3;

	cmd_msg->type[2] = 0x39;
	cmd_msg->tx_buf[2] = page0_enable_tb;
	cmd_msg->tx_len[2] = 6;

	/* the color set before the LUT: the others can be without banks */
	cmd_msg->type[3] = 0x15;
	cmd_msg->tx_buf[3] = crc_off3_tb;
	cmd_msg->tx_len[3] = 2;

	cmd_msg->type[4] = 0x15;
	cmd_msg->tx_buf[4] = crc_off1_tb;
	cmd_msg->tx_len[4] = 2;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = crc_off2_tb;
	cmd_msg->tx_len[5] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	vfree(cmd_msg);
	pr_info("%s end -\n", __func__);
}

static void panel_set_crc_p3_d65(struct drm_panel *panel)
{
	int ret;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char crc_off1_tb[] = {0x6F, 0x19};
	char crc_off2_tb[] = {0xD4, 0x80};
	char crc_off3_tb[] = {0x57, 0x01};
	char page7_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07};
	char crc_round_conner_tb[] = {0xC0, 0x01, 0x08};

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	WRITE_ONCE(k11t_crc, K11T_CRC_P3_D65);
	if (!k11t_lut_ready(K11T_CRC_P3_D65)) {
		vfree(cmd_msg);
		return;
	}
	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 6;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page7_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = crc_round_conner_tb;
	cmd_msg->tx_len[1] = 3;

	cmd_msg->type[2] = 0x39;
	cmd_msg->tx_buf[2] = page0_enable_tb;
	cmd_msg->tx_len[2] = 6;

	/* the color set before the LUT: the others can be without banks */
	cmd_msg->type[3] = 0x15;
	cmd_msg->tx_buf[3] = crc_off3_tb;
	cmd_msg->tx_len[3] = 2;

	cmd_msg->type[4] = 0x15;
	cmd_msg->tx_buf[4] = crc_off1_tb;
	cmd_msg->tx_len[4] = 2;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = crc_off2_tb;
	cmd_msg->tx_len[5] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	vfree(cmd_msg);

	pr_info("%s end -\n", __func__);
}

static void panel_set_crc_p3(struct drm_panel *panel)
{
	int ret;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char crc_off1_tb[] = {0x6F, 0x19};
	char crc_off2_tb[] = {0xD4, 0x80};
	char crc_off3_tb[] = {0x57, 0x02};
	char page7_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07};
	char crc_round_conner_tb[] = {0xC0, 0x01, 0x08};
	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	WRITE_ONCE(k11t_crc, K11T_CRC_P3);
	if (!k11t_lut_ready(K11T_CRC_P3)) {
		vfree(cmd_msg);
		return;
	}
	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 6;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page7_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x39;
	cmd_msg->tx_buf[1] = crc_round_conner_tb;
	cmd_msg->tx_len[1] = 3;

	cmd_msg->type[2] = 0x39;
	cmd_msg->tx_buf[2] = page0_enable_tb;
	cmd_msg->tx_len[2] = 6;

	/* the color set before the LUT: the others can be without banks */
	cmd_msg->type[3] = 0x15;
	cmd_msg->tx_buf[3] = crc_off3_tb;
	cmd_msg->tx_len[3] = 2;

	cmd_msg->type[4] = 0x15;
	cmd_msg->tx_buf[4] = crc_off1_tb;
	cmd_msg->tx_len[4] = 2;

	cmd_msg->type[5] = 0x15;
	cmd_msg->tx_buf[5] = crc_off2_tb;
	cmd_msg->tx_len[5] = 2;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	vfree(cmd_msg);
	pr_info("%s end -\n", __func__);
}

static void k11t_crc_restore(struct work_struct *work)
{
	if (test_and_clear_bit(K11T_CRC_PENDING, &k11t_crc_flags))
		k11t_crc_apply();
	/* only once the brightness is out, see k11t_dc */
	if (READ_ONCE(lcm_bl_level) &&
	    test_and_clear_bit(K11T_DC_PENDING, &k11t_crc_flags))
		k11t_dc_restore();
}

static void k11t_crc_apply(void)
{
	int mode = READ_ONCE(k11t_crc);

	switch (mode) {
	case K11T_CRC_OFF:
		panel_set_crc_off(NULL);
		break;
	case K11T_CRC_SRGB:
		panel_set_crc_srgb(NULL);
		break;
	case K11T_CRC_P3_D65:
		panel_set_crc_p3_d65(NULL);
		break;
	case K11T_CRC_P3:
		panel_set_crc_p3(NULL);
		break;
	default:
		return;
	}
	pr_info("%s: restored color mode (CRC) %d\n", __func__, mode);
}

static void k11t_lut_load_work(struct work_struct *work)
{
	int mode = READ_ONCE(k11t_crc), now;

	if (mode < K11T_CRC_SRGB)
		return;
	if (!test_bit(mode - K11T_CRC_SRGB, &k11t_lut_loaded) &&
	    !k11t_load_lut(mode - K11T_CRC_SRGB))
		set_bit(mode - K11T_CRC_SRGB, &k11t_lut_loaded);

	/*
	 * Set the mode requested last, which can be another one by now. Without
	 * its banks leave the LUT off: the next request loads them again.
	 */
	now = READ_ONCE(k11t_crc);
	if (now != mode || test_bit(mode - K11T_CRC_SRGB, &k11t_lut_loaded))
		k11t_crc_apply();
}

static void k11t_dc_restore(void)
{
	if (READ_ONCE(k11t_dc)) {
		panel_set_dc(NULL, true);
		pr_info("%s: restored DC mode\n", __func__);
	}
}

static void panel_set_dc(struct drm_panel *panel, bool enable)
{
	int ret = -1;
	char page0_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char page4_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x04};
	char enter_dc_gain_setting1[] = {0xB2, 0x98};
	char enter_dc_gain_setting2[] = {0x6F, 0x0F};
	char enter_dc_gain_setting3[] = {0xB2, 0x00, 0x00, 0x01, 0x47, 0x01, 0x47, 0x00, 0x00};
	char enter_dc_gain_setting4[] = {
				0xB3, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x00, 0x00,
				0x00, 0x00, 0x00, 0x07, 0xFF,
				0x0F, 0xFF};
	char enter_dc_gain_setting5[] = {0x6F, 0xAC};
	char enter_dc_gain_setting6[] = {
				0xB2, 0x00, 0x00, 0x01, 0x0A,
				0x01, 0x6C, 0x01, 0xB6, 0x01,
				0xF3, 0x02, 0x28, 0x02, 0x58,
				0x02, 0x84, 0x02, 0xAC, 0x02,
				0xD2, 0x02, 0xF5, 0x03, 0x17,
				0x03, 0x37, 0x04, 0xE0, 0x06,
				0x09, 0x06, 0xFA, 0x07, 0xC9,
				0x08, 0x81, 0x09, 0x28, 0x09,
				0xC1, 0x0A, 0x51, 0x0A, 0xD7,
				0x0B, 0x56, 0x0B, 0xCF, 0x0C,
				0x42, 0x0C, 0xB0, 0x0D, 0x1A,
				0x0D, 0x80, 0x0D, 0xE3, 0x0E,
				0x42, 0x0E, 0x9F, 0x0E, 0xF9,
				0x0F, 0x50, 0x0F, 0xA5, 0x0F,
				0xFF};
	char enter_dc_gain_setting7[] = {0x6F, 0x52};
	char enter_dc_gain_setting8[] = {
				0xB3, 0x00, 0x05, 0x00, 0x0A,
				0x00, 0x0F, 0x00, 0x14, 0x00,
				0x19, 0x00, 0x1E, 0x00, 0x23,
				0x00, 0x28, 0x00, 0x2D, 0x00,
				0x32, 0x00, 0x37, 0x00, 0x3C,
				0x00, 0x96, 0x00, 0xF0, 0x01,
				0x4A, 0x01, 0xA4, 0x01, 0xFE,
				0x02, 0x58, 0x02, 0xB2, 0x03,
				0x0C, 0x03, 0x66, 0x03, 0xC0,
				0x04, 0x1A, 0x04, 0x74, 0x04,
				0xCE, 0x05, 0x28, 0x05, 0x82,
				0x05, 0xDC, 0x06, 0x36, 0x06,
				0x90, 0x06, 0xEA, 0x07, 0x44,
				0x07, 0x9E, 0x07, 0xFF};

	char enter_normal_gain_setting1[] = {0xB2, 0x18};
	char enter_normal_gain_setting2[] = {0x6F, 0x0F};
	char enter_normal_gain_setting3[] = {0xB2, 0x20, 0x20, 0x21, 0x47, 0x21, 0x47, 0x20, 0x00};
	char enter_normal_gain_setting4[] = {
				0xB3, 0x00, 0x08, 0x00, 0x18,
				0x00, 0x18, 0x00, 0x31, 0x00,
				0x31, 0x00, 0x62, 0x00, 0x62,
				0x00, 0xC0, 0x00, 0xC0, 0x01,
				0x32, 0x01, 0x32, 0x01, 0x47,
				0x01, 0x47, 0x03, 0x33, 0x03,
				0x33, 0x07, 0xFF, 0x07, 0xFF,
				0x0F, 0xFF};

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	WRITE_ONCE(k11t_dc, enable);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}

	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 2;

	pr_info("%s begin + enable = %d\n", __func__, enable);

	if (enable) {
		cmd_msg->tx_cmd_num = 12;

		cmd_msg->type[0] = 0x39;
		cmd_msg->tx_buf[0] = page0_enable_tb;
		cmd_msg->tx_len[0] = sizeof(page0_enable_tb)/sizeof(char);

		cmd_msg->type[1] = 0x15;
		cmd_msg->tx_buf[1] = enter_dc_gain_setting1;
		cmd_msg->tx_len[1] = sizeof(enter_dc_gain_setting1)/sizeof(char);

		cmd_msg->type[2] = 0x15;
		cmd_msg->tx_buf[2] = enter_dc_gain_setting2;
		cmd_msg->tx_len[2] = sizeof(enter_dc_gain_setting2)/sizeof(char);

		cmd_msg->type[3] = 0x39;
		cmd_msg->tx_buf[3] = enter_dc_gain_setting3;
		cmd_msg->tx_len[3] = sizeof(enter_dc_gain_setting3)/sizeof(char);

		cmd_msg->type[4] = 0x39;
		cmd_msg->tx_buf[4] = enter_dc_gain_setting4;
		cmd_msg->tx_len[4] = sizeof(enter_dc_gain_setting4)/sizeof(char);

		cmd_msg->type[5] = 0x15;
		cmd_msg->tx_buf[5] = enter_dc_gain_setting5;
		cmd_msg->tx_len[5] = sizeof(enter_dc_gain_setting5)/sizeof(char);

		cmd_msg->type[6] = 0x39;
		cmd_msg->tx_buf[6] = enter_dc_gain_setting6;
		cmd_msg->tx_len[6] = sizeof(enter_dc_gain_setting6)/sizeof(char);

		cmd_msg->type[7] = 0x15;
		cmd_msg->tx_buf[7] = enter_dc_gain_setting7;
		cmd_msg->tx_len[7] = sizeof(enter_dc_gain_setting7)/sizeof(char);

		cmd_msg->type[8] = 0x39;
		cmd_msg->tx_buf[8] = enter_dc_gain_setting8;
		cmd_msg->tx_len[8] = sizeof(enter_dc_gain_setting8)/sizeof(char);

		cmd_msg->type[9] = 0x39;
		cmd_msg->tx_buf[9] = page4_enable_tb;
		cmd_msg->tx_len[9] = sizeof(page4_enable_tb)/sizeof(char);

		cmd_msg->type[10] = 0x39;
		cmd_msg->tx_buf[10] = enter_dc_lut_setting_60hz;
		cmd_msg->tx_len[10] = sizeof(enter_dc_lut_setting_60hz)/sizeof(char);

		cmd_msg->type[11] = 0x39;
		cmd_msg->tx_buf[11] = enter_dc_lut_setting_120hz;
		cmd_msg->tx_len[11] = sizeof(enter_dc_lut_setting_120hz)/sizeof(char);

		pr_info("%s DC enable\n", __func__);
	} else {
		cmd_msg->tx_cmd_num = 8;

		cmd_msg->type[0] = 0x39;
		cmd_msg->tx_buf[0] = page0_enable_tb;
		cmd_msg->tx_len[0] = sizeof(page0_enable_tb)/sizeof(char);

		cmd_msg->type[1] = 0x15;
		cmd_msg->tx_buf[1] = enter_normal_gain_setting1;
		cmd_msg->tx_len[1] = sizeof(enter_normal_gain_setting1)/sizeof(char);

		cmd_msg->type[2] = 0x15;
		cmd_msg->tx_buf[2] = enter_normal_gain_setting2;
		cmd_msg->tx_len[2] = sizeof(enter_normal_gain_setting2)/sizeof(char);

		cmd_msg->type[3] = 0x39;
		cmd_msg->tx_buf[3] = enter_normal_gain_setting3;
		cmd_msg->tx_len[3] = sizeof(enter_normal_gain_setting3)/sizeof(char);

		cmd_msg->type[4] = 0x39;
		cmd_msg->tx_buf[4] = enter_normal_gain_setting4;
		cmd_msg->tx_len[4] = sizeof(enter_normal_gain_setting4)/sizeof(char);

		cmd_msg->type[5] = 0x39;
		cmd_msg->tx_buf[5] = page4_enable_tb;
		cmd_msg->tx_len[5] = sizeof(page4_enable_tb)/sizeof(char);

		cmd_msg->type[6] = 0x39;
		cmd_msg->tx_buf[6] = exit_dc_lut_setting_60hz;
		cmd_msg->tx_len[6] = sizeof(exit_dc_lut_setting_60hz)/sizeof(char);

		cmd_msg->type[7] = 0x39;
		cmd_msg->tx_buf[7] = exit_dc_lut_setting_120hz;
		cmd_msg->tx_len[7] = sizeof(exit_dc_lut_setting_120hz)/sizeof(char);

		pr_info("%s DC disable\n", __func__);
	}

	ret = mtk_ddic_dsi_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s mtk_ddic_dsi_send_cmd error\n", __func__);
	}

	vfree(cmd_msg);
	pr_info("%s end -\n", __func__);
	return;
}

static void panel_set_bist_enable(struct drm_panel *panel, bool enable)
{
	struct lcm *ctx;

	if (!panel) {
		pr_err("invalid params\n");
		return;
	}

	ctx = panel_to_lcm(panel);

	ctx->bist_mode_enabled = enable;

	pr_info("%s %s\n", __func__, enable ? "enable" : "disable");

	return;
}

static void panel_set_round_enable(struct drm_panel *panel, bool enable)
{
	struct lcm *ctx;
	char page7_enable_tb[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x07};
	char crc_round_conner_close[] = {0xC0, 0x00, 0x02};
	char crc_round_conner_open[] = {0xC0, 0x01, 0x02};
	int ret = 0;

	struct mtk_ddic_dsi_msg *cmd_msg =
		vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	if (!panel) {
		pr_err("invalid params\n");
		vfree(cmd_msg);
		return;
	}
	ctx = panel_to_lcm(panel);
	ctx->round_enable = enable;

	pr_info("%s begin +\n", __func__);
	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		vfree(cmd_msg);
		return;
	}
	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	cmd_msg->channel = 0;
	cmd_msg->flags = 0;
	cmd_msg->tx_cmd_num = 2;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = page7_enable_tb;
	cmd_msg->tx_len[0] = 6;

	cmd_msg->type[1] = 0x39;
	if(enable)
		cmd_msg->tx_buf[1] = crc_round_conner_open;
	else
		cmd_msg->tx_buf[1] = crc_round_conner_close;
	cmd_msg->tx_len[1] = 3;

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s error\n", __func__);
		goto  done;
	}

done:
	vfree(cmd_msg);
	pr_info("%s %s\n", __func__, enable ? "enable" : "disable");

	return;
}

static void panel_set_bist_color(struct drm_panel *panel, u8 *rgb)
{
	struct lcm *ctx;
	char bist_page[] = {0xF0, 0x55, 0xAA, 0x52, 0x08, 0x00};
	char offset_3d_lut[] = {0x6F, 0x19};
	char disable_3d_lut[] = {0xD4, 0x00};
	char bist_color[] = {0xEF, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0x17, 0xFF};
	char bist_enable[] = {0xEE, 0x87, 0x78, 0x02, 0x40};
	struct mtk_ddic_dsi_msg *cmd_msg = NULL;
	int ret = 0;

	if (!panel) {
		pr_err("invalid params\n");
		return;
	}

	ctx = panel_to_lcm(panel);

	if (!ctx->bist_mode_enabled)
			pr_info("%s skip bist color set as bist mode is disabled\n", __func__);

	cmd_msg = vmalloc(sizeof(struct mtk_ddic_dsi_msg));

	if (unlikely(!cmd_msg)) {
		pr_err("%s vmalloc mtk_ddic_dsi_msg is failed, return\n", __func__);
		return;
	}

	memset(cmd_msg, 0, sizeof(struct mtk_ddic_dsi_msg));

	bist_color[3] = rgb[0]; /* red */
	bist_color[4] = rgb[1]; /* green */
	bist_color[5] = rgb[2]; /* blue*/

	cmd_msg->channel = 0;
	cmd_msg->flags = 2;
	cmd_msg->tx_cmd_num = 5;

	cmd_msg->type[0] = 0x39;
	cmd_msg->tx_buf[0] = bist_page;
	cmd_msg->tx_len[0] = sizeof(bist_page)/sizeof(char);

	cmd_msg->type[1] = 0x15;
	cmd_msg->tx_buf[1] = offset_3d_lut;
	cmd_msg->tx_len[1] = sizeof(offset_3d_lut)/sizeof(char);

	cmd_msg->type[2] = 0x15;
	cmd_msg->tx_buf[2] = disable_3d_lut;
	cmd_msg->tx_len[2] = sizeof(disable_3d_lut)/sizeof(char);

	cmd_msg->type[3] = 0x39;
	cmd_msg->tx_buf[3] = bist_color;
	cmd_msg->tx_len[3] = sizeof(bist_color)/sizeof(char);

	cmd_msg->type[4] = 0x39;
	cmd_msg->tx_buf[4] = bist_enable;
	cmd_msg->tx_len[4] = sizeof(bist_enable)/sizeof(char);

	ret = mtk_ddic_dsi_wait_te_send_cmd(cmd_msg, false);
	if (ret != 0) {
		DDPPR_ERR("%s mtk_ddic_dsi_send_cmd error\n", __func__);
	}

	vfree(cmd_msg);
	pr_info("%s R:%d G:%d B:%d\n", __func__, rgb[0], rgb[1], rgb[2]);

	return;
}

static void panel_set_dc_lut_params(struct drm_panel *panel, char *exitDClut60, char *enterDClut60, char *exitDClut120, char *enterDClut120, int count)
{
	int i = 0;

	if (!panel) {
		pr_err("invalid params\n");
		return;
	}

	for(i = 0; i < count; i++) {
		enter_dc_lut_setting_60hz[i + 1] = enterDClut60[i];
		exit_dc_lut_setting_60hz[i + 1] = exitDClut60[i];
		enter_dc_lut_setting_120hz[i + 1] = enterDClut120[i];
		exit_dc_lut_setting_120hz[i + 1] = exitDClut120[i];
		pr_debug("%s enterDClut60[%d] = %x exitDClut60[%d] = %x enterDClut120[%d] = %x exitDClut120[%d] = %x\n", __func__, i, enterDClut60[i], i, exitDClut60[i], i, enterDClut120[i], i, exitDClut120[i]);
		pr_debug("%s enter_dc_lut_setting_60hz[%d] = %x exit_dc_lut_setting_60hz[%d] = %x enter_dc_lut_setting_120hz[%d] = %x exit_dc_lut_setting_120hz[%d] = %x\n", __func__, i, enter_dc_lut_setting_60hz[i + 1], i, exit_dc_lut_setting_60hz[i + 1], i, enter_dc_lut_setting_120hz[i + 1], i, exit_dc_lut_setting_120hz[i + 1]);
	}
	return;
}


static struct mtk_panel_funcs ext_funcs = {
	.reset = panel_ext_reset,
	.set_backlight_cmdq = lcm_setbacklight_cmdq,
	.ext_param_set = mtk_panel_ext_param_set,
	.ext_param_get = mtk_panel_ext_param_get,
	.mode_switch = mode_switch,
	/* Xiaomi display features, stock 4.14 */
	.hbm_fod_control = panel_hbm_fod_control,
	.get_panel_info = panel_get_panel_info,
	.get_panel_dynamic_fps =  panel_get_dynamic_fps,
	.doze_enable = panel_doze_enable,
	.doze_disable = panel_doze_disable,
	.set_doze_brightness = panel_set_doze_brightness,
	.get_doze_brightness = panel_get_doze_brightness,
	.setbacklight_control = lcm_setbacklight_control,
	.esd_restore_backlight = lcm_esd_restore_backlight,
	.fps_switch_mode_set_cmdq = lcm_fps_switch_mode_set_cmdq,
	.panel_set_crc_off = panel_set_crc_off,
	.panel_set_crc_srgb = panel_set_crc_srgb,
	.panel_set_crc_p3_d65 = panel_set_crc_p3_d65,
	.panel_set_crc_p3 = panel_set_crc_p3,
	.panel_set_dc = panel_set_dc,
	.get_esd_check_read_prepare_cmdmesg = get_esd_check_read_prepare_cmdmesg,
	.mi_panel_send_package_dsi_cmd_panel = mi_panel_send_package_dsi_cmd_panel,
	.panel_set_gir_on = panel_set_gir_on,
	.panel_set_gir_off = panel_set_gir_off,
	.panel_set_bist_enable = panel_set_bist_enable,
	.panel_set_bist_color = panel_set_bist_color,
	.panel_set_round_enable = panel_set_round_enable,
	.panel_set_gir_on_read_B8reg = panel_set_gir_on_read_B8reg,
	.panel_set_dc_lut_params = panel_set_dc_lut_params,
};

static int lcm_get_modes(struct drm_panel *panel, struct drm_connector *connector)
{
	static const struct drm_display_mode *const modes[] = {
		&default_mode, &performance_mode,
	};
	struct drm_display_mode *mode;
	unsigned int i;

	for (i = 0; i < ARRAY_SIZE(modes); i++) {
		mode = drm_mode_duplicate(connector->dev, modes[i]);
		if (!mode) {
			dev_err(panel->dev, "failed to add mode %ux%u@%d\n",
				modes[i]->hdisplay, modes[i]->vdisplay,
				drm_mode_vrefresh(modes[i]));
			return -ENOMEM;
		}

		drm_mode_set_name(mode);
		mode->type = DRM_MODE_TYPE_DRIVER;
		if (i == 0)
			mode->type |= DRM_MODE_TYPE_PREFERRED;
		drm_mode_probed_add(connector, mode);
	}

	connector->display_info.width_mm = 71;
	connector->display_info.height_mm = 153;

	return ARRAY_SIZE(modes);
}

static const struct drm_panel_funcs lcm_drm_funcs = {
	.disable = lcm_disable,
	.unprepare = lcm_unprepare,
	.prepare = lcm_prepare,
	.enable = lcm_enable,
	.get_modes = lcm_get_modes,
};

static int lcm_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct device_node *dsi_node, *endpoint, *remote_node = NULL;
	struct lcm *ctx;
	int ret;

	dsi_node = of_get_parent(dev->of_node);
	if (dsi_node) {
		endpoint = of_graph_get_next_endpoint(dsi_node, NULL);
		if (endpoint) {
			remote_node = of_graph_get_remote_port_parent(endpoint);
			of_node_put(endpoint);
		}
		of_node_put(dsi_node);
	}
	if (remote_node != dev->of_node) {
		of_node_put(remote_node);
		return -ENODEV;
	}
	of_node_put(remote_node);

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	mipi_dsi_set_drvdata(dsi, ctx);
	ctx->dev = dev;

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_LPM | MIPI_DSI_CLOCK_NON_CONTINUOUS;

	ctx->vddi = devm_regulator_get(dev, "vddi");
	if (IS_ERR(ctx->vddi))
		return dev_err_probe(dev, PTR_ERR(ctx->vddi), "vddi supply\n");

	ctx->vci = devm_regulator_get(dev, "vci");
	if (IS_ERR(ctx->vci))
		return dev_err_probe(dev, PTR_ERR(ctx->vci), "vci supply\n");

	regulator_set_voltage(ctx->vddi, 1800000, 1800000);
	regulator_set_voltage(ctx->vci, 3000000, 3000000);

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio), "reset-gpios\n");

	ctx->dvdd_gpio = devm_gpiod_get(dev, "dvdd", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->dvdd_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->dvdd_gpio), "dvdd-gpios\n");

	/*
	 * Xiaomi ESD error flag pin. The stock driver used
	 * of_get_named_gpio_flags(), gone on 6.12: take the GPIO and the raw
	 * flags cell of the specifier, which mi_disp uses as the IRQ trigger.
	 */
	{
		struct of_phandle_args args;

		ext_params.err_flag_irq_gpio = of_get_named_gpio(dev->of_node,
						"mi,esd-err-irq-gpio", 0);
		if (!of_parse_phandle_with_args(dev->of_node, "mi,esd-err-irq-gpio",
						"#gpio-cells", 0, &args)) {
			if (args.args_count > 1)
				ext_params.err_flag_irq_flags = args.args[1];
			of_node_put(args.np);
		}
	}

	ext_params_120hz = ext_params;
	ext_params_120hz.data_rate = 820;

	ctx->panel_info = panel_name;
	ctx->dynamic_fps = 60;

	drm_panel_init(&ctx->panel, dev, &lcm_drm_funcs, DRM_MODE_CONNECTOR_DSI);
	drm_panel_add(&ctx->panel);

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return ret;
	}

	ret = mtk_panel_ext_create(dev, &ext_params, &ext_funcs, &ctx->panel);
	if (ret < 0) {
		mipi_dsi_detach(dsi);
		drm_panel_remove(&ctx->panel);
		return ret;
	}

	/*
	 * The LK leaves the panel powered and initialized, and the MediaTek DRM
	 * driver takes it over without calling prepare. Take over that state:
	 * hold the supplies so they are not switched off as unused, and let
	 * unprepare power the panel down and balance them. Done last so that no
	 * error path above drops a supply the panel is running on.
	 */
	ret = regulator_enable(ctx->vddi);
	if (!ret) {
		ret = regulator_enable(ctx->vci);
		if (ret)
			regulator_disable(ctx->vddi);
	}
	if (ret) {
		dev_warn(dev, "cannot take over the panel supplies: %d\n", ret);
	} else {
		ctx->prepared = true;
		ctx->enabled = true;
	}

	return 0;
}

static void lcm_remove(struct mipi_dsi_device *dsi)
{
	struct lcm *ctx = mipi_dsi_get_drvdata(dsi);

	cancel_delayed_work_sync(&k11t_crc_work);
	cancel_work_sync(&k11t_lut_work);
	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);
	if (ctx->prepared)
		lcm_power_off(ctx);
}

static const struct of_device_id lcm_of_match[] = {
	{ .compatible = "k11t_42_02_0a_dsc_cmd,lcm" },
	{ }
};
MODULE_DEVICE_TABLE(of, lcm_of_match);

static struct mipi_dsi_driver lcm_driver = {
	.probe = lcm_probe,
	.remove = lcm_remove,
	.driver = {
		.name = "panel-k11t-42-02-0a-dsc-cmd",
		.of_match_table = lcm_of_match,
		.dev_groups = lcm_groups,
	},
};
module_mipi_dsi_driver(lcm_driver);

MODULE_DESCRIPTION("Xiaomi k11t 42 02 0a DSC command mode panel");
MODULE_LICENSE("GPL");
