// SPDX-License-Identifier: GPL-2.0
/*
 * The OPLUS display sources are not part of the snapshot. The MediaTek DRM
 * code calls these three hooks without declaring them, so provide the
 * answers of a panel without OFP/AOD and without PWM pulse control.
 */
#include <linux/module.h>
#include <linux/types.h>

int oplus_display_panel_get_pwm_pulse(bool *mode)
{
	if (mode)
		*mode = false;
	return 0;
}
EXPORT_SYMBOL(oplus_display_panel_get_pwm_pulse);

int oplus_ofp_get_aod_state(void)
{
	return 0;
}
EXPORT_SYMBOL(oplus_ofp_get_aod_state);

int oplus_ofp_need_to_skip_esd_check_after_aod_off(void)
{
	return 0;
}
EXPORT_SYMBOL(oplus_ofp_need_to_skip_esd_check_after_aod_off);
