// SPDX-License-Identifier: GPL-2.0
/*
 * emi-cen.c calls emimpu_ap_region_init(), but nothing in the snapshot
 * defines it. It only sets up the EMI MPU regions that protect memory
 * from the AP, which a bring-up kernel does not need.
 */
#include <linux/module.h>

int emimpu_ap_region_init(void)
{
	return 0;
}
EXPORT_SYMBOL(emimpu_ap_region_init);
