/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __MTK_DISP_PQ_V414_H__
#define __MTK_DISP_PQ_V414_H__

#include <linux/types.h>

struct drm_file;

/* -ENOIOCTLCMD when cmd is not a 4.14 PQ ioctl */
long mtk_drm_pq_ioctl_v414(struct drm_file *file_priv, unsigned int cmd,
			   void __user *arg);

#endif
