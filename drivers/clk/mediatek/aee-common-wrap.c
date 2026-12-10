// SPDX-License-Identifier: GPL-2.0
/* With MTK_AEE_AED this builds aee-common.c (aee_is_printk_too_much, aee_kernel_*_api_func) for
 * clk-common; without AEE, as on the 4.14 kernel, aee.h has inline stubs for those. The full AEE
 * (aed-main etc., Bazel-only) stays off. */
#if IS_ENABLED(CONFIG_MTK_AEE_AED)
#include "../../misc/mediatek/aee/aed/aee-common.c"
#else
#include "aed.h"
#endif
/* aee_get_mode() lives in aed-main.c, which stays off, and no aee_aedv runs to set the mode. Report
 * what aee_aedv sets on the stock user build, AEE_MODE_CUSTOMER_USER: with AEE_MODE_NOT_INIT, scp_aed()
 * waited SCP_COREDUMP_TIMEOUT_MS (3 min) on every SCP reset after the first for a coredump reader that
 * never comes, holding the SCP reset wakelock all that time. The other users here (adsp_excep,
 * cache-parity) behave the same for both values; the mtk_dsi branch sits behind an option that is off. */
int aee_get_mode(void)
{
	return AEE_MODE_CUSTOMER_USER;
}
EXPORT_SYMBOL(aee_get_mode);

/* mrdump is Bazel-only and stays off too: behave like mrdump_mini_add_extra_file() does before aee is ready.
 * Without MTK_AEE_IPANIC mrdump.h has inline stubs for it and mrdump_set_extra_dump(). */
#if IS_ENABLED(CONFIG_MTK_AEE_IPANIC)
int mrdump_mini_add_extra_file(unsigned long vaddr, unsigned long paddr,
	unsigned long size, const char *name)
{
	return -1;
}
EXPORT_SYMBOL(mrdump_mini_add_extra_file);
#endif

#include <mt-plat/mrdump.h>
#include <linux/soc/mediatek/devapc_public.h>

/* Same story for the other mrdump/devapc/GIC hooks the display chain links against. */
#if IS_ENABLED(CONFIG_MTK_AEE_IPANIC)
void mrdump_set_extra_dump(enum AEE_EXTRA_FILE_ID id,
	void (*fn)(unsigned long *vaddr, unsigned long *size))
{
}
EXPORT_SYMBOL(mrdump_set_extra_dump);
#endif

void register_devapc_vio_callback(struct devapc_vio_callbacks *viocb)
{
}
EXPORT_SYMBOL(register_devapc_vio_callback);

void mt_irq_dump_status(unsigned int irq)
{
}
EXPORT_SYMBOL(mt_irq_dump_status);

#include <linux/module.h>
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("MediaTek aee-common (printk-too-much / warning helpers used by clk-common)");
