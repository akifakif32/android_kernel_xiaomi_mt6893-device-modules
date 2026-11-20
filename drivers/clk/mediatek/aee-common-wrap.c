// SPDX-License-Identifier: GPL-2.0
/* Builds only aee-common.c (aee_is_printk_too_much, aee_kernel_*_api_func) for clk-common;
 * the full AEE (aed-main etc., Bazel-only) stays off. */
#include "../../misc/mediatek/aee/aed/aee-common.c"
/* aee_get_mode() lives in aed-main.c, which stays off: report "AEE not initialised" like it would at boot. */
int aee_get_mode(void)
{
	return AEE_MODE_NOT_INIT;
}

#include <linux/module.h>
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek aee-common (printk-too-much / warning helpers used by clk-common)");
