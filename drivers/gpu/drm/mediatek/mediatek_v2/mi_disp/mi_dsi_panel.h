/*
 * Copyright (c) 2019, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#ifndef _DSI_PANEL_MI_H_
#define _DSI_PANEL_MI_H_

#include <linux/of_device.h>
#include <linux/types.h>
#include <linux/bitops.h>
#include <linux/errno.h>
#include <linux/backlight.h>

#include <drm/drm_device.h>
#include <drm/drm_drv.h>
#include <drm/drm_file.h>
#include <drm/drm_print.h>
#include <drm/drm_vblank.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>
#include <drm/drm_crtc_helper.h>
#include <linux/clk.h>
#include <linux/sched.h>
#include <linux/sched/clock.h>
#include <linux/component.h>
#include <linux/irq.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/of_graph.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <video/mipi_display.h>
#include <video/videomode.h>
#include "mtk-cmdq-ext.h"
#include <linux/completion.h>
#if defined(CONFIG_MACH_MT6873)
#include <linux/ratelimit.h>
#endif

#include "mtk_drm_ddp_comp.h"
#include "mtk_drm_crtc.h"
#include "mtk_drm_drv.h"
#include "mtk_drm_helper.h"
#include "mtk_mipi_tx.h"
#include "mtk_dump.h"
#include "mtk_log.h"
#include "mtk_drm_lowpower.h"
#include "mtk_drm_mmp.h"

#include "mi_disp_feature.h"
#include "../mtk_dsi.h"

#define DSI_READ_WRITE_PANEL_DEBUG 1

#define DEFAULT_FOD_OFF_DIMMING_DELAY     170
#define DEFAULT_FOD_OFF_ENTER_AOD_DELAY   300

struct dsi_cmd_desc {
	struct mipi_dsi_msg msg;
	bool last_command;
	u32  post_wait_ms;
};






/* Enter/Exit DC_LUT info */
struct dc_cfg {
	bool read_done;
	bool update_done;
	u32 update_d2_index;
	u8 enter_dc_lut[75];
	u8 exit_dc_lut[75];
};

struct greenish_gamma_cfg {
	u32 index_1st_param;
	u32 index_2nd_param;
	u32 index_3rd_param;
	u32 index_4th_param;
	u32 index_5th_param;
	u32 index_6th_param;

	u32 greenish_gamma_update_offset;
	u32 greenish_gamma_update_param_count;

	bool gamma_update_done;
};

typedef struct brightness_alpha {
	uint32_t brightness;
	uint32_t alpha;
} brightness_alpha;

#define to_mtk_dsi(x)  container_of(x, struct mtk_dsi, conn)

bool dsi_panel_initialized(struct drm_panel *panel);
struct mtk_panel_ext *mtk_dsi_get_panel_ext(struct mtk_ddp_comp *comp);
void display_utc_time_marker(char *annotation);
ssize_t dsi_panel_write_mipi_reg(char *buf, size_t count);
ssize_t  dsi_panel_read_mipi_reg(char *buf);


ssize_t led_i2c_reg_write(struct drm_connector *connector, char *buf, size_t count);
ssize_t led_i2c_reg_read(struct drm_connector *connector, char *buf);

ssize_t dsi_display_get_panel_info(struct drm_connector *connector, char *buf);
ssize_t dsi_panel_set_disp_param(struct drm_connector* connector, u32 param);
ssize_t dsi_panel_get_disp_param(char *buf);
ssize_t dsi_display_get_dynamic_fps(struct drm_connector *connector, char *buf);
ssize_t dsi_display_set_doze_brightness(struct drm_connector *connector,
			int doze_brightness);

int mi_dsi_panel_get_fps(struct mtk_dsi *dsi,
			u32 *fps);

int mi_dsi_panel_get_panel_info(struct mtk_dsi *dsi, char *buf);

int dsi_panel_get_wpinfo_from_cmdline(char *buf, size_t size);

int mi_panel_wpinfo_read(char *buf, size_t size);

int mi_dsi_panel_set_disp_param(struct mtk_dsi *dsi, struct disp_feature_ctl *ctl);

ssize_t mi_dsi_panel_get_disp_param(struct mtk_dsi *dsi,
			char *buf, size_t size);

int mi_dsi_panel_set_doze_brightness(struct mtk_dsi *dsi,
			int doze_brightness);
int mi_dsi_panel_get_doze_brightness(struct mtk_dsi *dsi,
			u32 *doze_brightness);
int mi_dsi_panel_set_brightness(struct mtk_dsi *dsi,
			int brightness);
int mi_dsi_panel_get_brightness(struct mtk_dsi *dsi,
			u32 *brightness);
int mi_dsi_panel_set_disp_param(struct mtk_dsi *dsi, struct disp_feature_ctl *ctl);

ssize_t mi_dsi_panel_write_mipi_reg(char *buf);

ssize_t mi_dsi_panel_enable_calib(struct mtk_dsi *dsi, char *buf);

ssize_t mi_dsi_panel_get_calib_status(char *buf);

ssize_t mi_dsi_panel_enable_gir(struct mtk_dsi *dsi, char *buf);

ssize_t mi_dsi_panel_disable_gir(struct mtk_dsi *dsi, char *buf);

ssize_t  mi_dsi_panel_read_mipi_reg(char *buf);

ssize_t  mi_dsi_panel_read_mipi_reg_cp(char *exitbuf, char *enterbuf,  int read_buf_pos);

int mi_dsi_panel_write_dsi_cmd(struct dsi_cmd_rw_ctl *ctl);

bool is_backlight_set_skip(struct mtk_dsi *dsi, u32 bl_lvl);

int mi_dsi_panel_get_max_brightness_clone(struct mtk_dsi *dsi,
			u32 *max_brightness_clone);

void mi_dsi_panel_mi_cfg_state_update(struct mtk_dsi *dsi, int power_state);

void mi_disp_cfg_init(struct mtk_dsi *dsi);

void  mi_dsi_panel_rewrite_enterDClut(char *exitDClut, char *enterDClut, int count);

ssize_t mi_dsi_panel_read_and_update_dc_param(struct mtk_dsi *dsi);

#if defined (CONFIG_DRM_PANEL_K16_38_0C_0A_DSC_VDO) || defined (CONFIG_DRM_PANEL_K16_38_0E_0B_DSC_VDO)
bool is_backlight_set_block(struct mtk_dsi *dsi, u32 bl_lvl);
#endif

#endif /* _DSI_PANEL_MI_H_ */
