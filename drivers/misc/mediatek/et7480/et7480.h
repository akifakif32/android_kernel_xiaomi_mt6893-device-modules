/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __ET7480_H__
#define __ET7480_H__

#include <linux/errno.h>
#include <linux/kconfig.h>

struct device_node;

enum et_function {
	ET_MIC_GND_SWAP,
	ET_USBC_ORIENTATION_CC1,
	ET_USBC_ORIENTATION_CC2,
	ET_USBC_DISPLAYPORT_DISCONNECTED,
	ET_EVENT_MAX,
};

#if IS_ENABLED(CONFIG_USB_SWITCH_ET7480)
/* handler(1): the switch connected a headset, handler(0): it was pulled out */
void et7480_set_plug_handler(void (*handler)(unsigned int plug_status));
int et7480_switch_event(struct device_node *node, enum et_function event);
int get_type_c_hph_direction(void);
#else
static inline void et7480_set_plug_handler(void (*handler)(unsigned int plug_status))
{
}

static inline int et7480_switch_event(struct device_node *node, enum et_function event)
{
	return -ENODEV;
}

static inline int get_type_c_hph_direction(void)
{
	return 0;
}
#endif

#endif /* __ET7480_H__ */
