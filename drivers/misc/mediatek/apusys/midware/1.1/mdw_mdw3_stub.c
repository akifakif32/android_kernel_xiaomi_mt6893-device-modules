// SPDX-License-Identifier: GPL-2.0
/*
 * Midware 3.0 interfaces called by the RISC-V APU parts built into the same
 * module (MVPU, HDS, APUMMU). MT6885/MT6893 does not start them, and the
 * 4.14 midware serving this platform has neither sessions nor a command
 * buffer appendix.
 */

#include <linux/errno.h>
#include <linux/types.h>

#include "apusys_device.h"

int apusys_request_cmdbuf_appendix(enum apu_appendix_cb_owner owner,
	cb_apu_appendix_cmdbuf_size cb_size,
	cb_apu_appendix_cmdbuf_process cb_process)
{
	return -EOPNOTSUPP;
}

int apusys_mem_validate_by_cmd(void *session, void *cmd, uint64_t eva,
	uint32_t size)
{
	return -EOPNOTSUPP;
}

void *apusys_mem_query_kva_by_sess(void *session, uint64_t eva)
{
	return NULL;
}

int apusys_mem_get_by_iova(void *session, uint64_t iova)
{
	return -EOPNOTSUPP;
}
