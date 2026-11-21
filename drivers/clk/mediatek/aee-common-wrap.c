// SPDX-License-Identifier: GPL-2.0
/* Builds only aee-common.c (aee_is_printk_too_much, aee_kernel_*_api_func) for clk-common;
 * the full AEE (aed-main etc., Bazel-only) stays off. */
#include "../../misc/mediatek/aee/aed/aee-common.c"
/* aee_get_mode() lives in aed-main.c, which stays off: report "AEE not initialised" like it would at boot. */
int aee_get_mode(void)
{
	return AEE_MODE_NOT_INIT;
}
EXPORT_SYMBOL(aee_get_mode);

/* mrdump is Bazel-only and stays off too: behave like mrdump_mini_add_extra_file() does before aee is ready. */
int mrdump_mini_add_extra_file(unsigned long vaddr, unsigned long paddr,
	unsigned long size, const char *name)
{
	return -1;
}
EXPORT_SYMBOL(mrdump_mini_add_extra_file);

#include <linux/module.h>
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek aee-common (printk-too-much / warning helpers used by clk-common)");
