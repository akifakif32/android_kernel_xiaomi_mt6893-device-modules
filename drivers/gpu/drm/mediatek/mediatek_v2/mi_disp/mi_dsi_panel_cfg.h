/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Xiaomi panel state kept in struct mtk_dsi (mi_cfg). Split out of
 * mi_dsi_panel.h, which carried its own copy of the 4.14 struct mtk_dsi:
 * on 6.12 mtk_dsi.h holds the struct and includes this.
 */
#ifndef _MI_DSI_PANEL_CFG_H_
#define _MI_DSI_PANEL_CFG_H_

#include <linux/types.h>
#include <uapi/drm/mi_disp.h>
#include "mi_disp_feature_id.h"

struct mtk_dsi;

enum bkl_dimming_state {
	STATE_NONE,
	STATE_DIM_BLOCK,
	STATE_DIM_RESTORE,
	STATE_ALL
};

enum dsi_gamma_cmd_set_type {
	DSI_CMD_SET_MI_GAMMA_SWITCH_60HZ = 0,
	DSI_CMD_SET_MI_GAMMA_SWITCH_90HZ,
	DSI_CMD_SET_MI_GAMMA_SWITCH_MAX
};

struct mi_dsi_panel_cfg {
	struct mtk_dsi *dsi;

	/* xiaomi panel id */
	u64 panel_id;

	/* xiaomi feature values */
	int feature_val[DISP_FEATURE_MAX];

	/* bl_is_big_endian indicate brightness value
	 * high byte to 1st parameter, low byte to 2nd parameter
	 * eg: 0x51 { 0x03, 0xFF } ->
	 * u8 payload[2] = { brightness >> 8, brightness & 0xff}
	 */
	bool bl_is_big_endian;
	u32 last_bl_level;

	/* indicate refresh frequency Fps gpio */
	int disp_rate_gpio;

	/* gamma read */
	bool gamma_update_flag;

	/* indicate esd check gpio and config irq */
	int esd_err_irq_gpio;
	int esd_err_irq;
	int esd_err_irq_flags;
	bool esd_err_enabled;

	u32 doze_brightness;
	/* Some panel nolp command is different according to current doze brightness set,
	 * But sometimes doze brightness change to DOZE_TO_NORMAL before nolp. So this
	 * doze_brightness_backup will save doze_brightness and only change to DOZE_TO_NORMAL by nolp.
	 */
	u32 doze_brightness_backup;

	bool hbm_51_ctl_flag;
	int hbm_on_51_index;
	int hbm_off_51_index;
	int hbm_fod_on_51_index;
	int hbm_fod_off_51_index;
	int hbm_fod_bl_lvl;
	int hbm_bl_min_lvl;
	int hbm_bl_max_lvl;
	int hbm_brightness_flag;

	bool in_fod_calibration;

	u32 panel_on_dimming_delay;

	u32 dimming_state;

	u32 dc_type;
	u32 dc_threshold;

	/* AOD Nolp code customized*/
	bool aod_nolp_command_enabled;

	bool fod_hbm_layer_enabled;
	bool fod_anim_layer_enabled;
	u32 fod_ui_ready;

	bool delay_before_fod_hbm_on;
	bool delay_before_fod_hbm_off;

	bool aod_bl_51ctl;
	bool dfps_bl_ctrl;
	u32 dfps_bl_threshold;
	u32 brightness_clone;
	u32 real_brightness_clone;
	u32 max_brightness_clone;
	u32 thermal_max_brightness_clone;

	bool local_hbm_enabled;
	int local_hbm_on_1000nit_51_index;
	int local_hbm_off_to_hbm_51_index;
	u32 fod_low_brightness_clone_threshold;
	u32 fod_low_brightness_lux_threshold;
	int local_hbm_target;

	int doze_hbm_dbv_level;
	int doze_lbm_dbv_level;

	bool fod_backlight_flag;
	bool fod_hbm_flag;
	bool normal_hbm_flag;
	bool dc_flag;
#if defined (CONFIG_DRM_PANEL_K16_38_0C_0A_DSC_VDO) || defined (CONFIG_DRM_PANEL_K16_38_0E_0B_DSC_VDO)
	bool bl_wait_frame;
	bool bl_enable;
#endif
	enum crc_mode crc_state;
	enum gir_mode gir_state;
};
#endif /* _MI_DSI_PANEL_CFG_H_ */
