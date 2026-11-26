/* SPDX-License-Identifier: GPL-2.0 */
/*
 * The Xiaomi hardware monitor of asm/hwconf_manager.h. agate does not set
 * CONFIG_HWCONF_MANAGER, so the stock kernel built these empty stubs too.
 */
#ifndef _MI_HWCONF_MANAGER_H
#define _MI_HWCONF_MANAGER_H

static inline int register_hw_monitor_info(char *component_name) { return 0; }
static inline int add_hw_monitor_info(char *component_name, char *mon_key,
				      char *mon_value) { return 0; }
static inline int update_hw_monitor_info(char *component_name, char *mon_key,
					 char *mon_value) { return 0; }
static inline int unregister_hw_monitor_info(char *component_name) { return 0; }

#endif
