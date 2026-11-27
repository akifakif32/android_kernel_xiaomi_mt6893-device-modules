// SPDX-License-Identifier: GPL-2.0
/*
 * The PQ ioctls of the 4.14 MediaTek DRM driver, for the vendor PQ service
 * of the Xiaomi 11T (agate) stock ROM (vendor.mediatek.hardware.pq@2.2).
 *
 * On 4.14 each PQ command was its own ioctl. On 6.12 they are commands of
 * three paths: the PQ proxy ioctl (component ioctl_transact), the virtual PQ
 * type of the proxy, and the PQ frame config (written with the next frame).
 * Each 4.14 ioctl here is its 6.12 command on the primary display, on the
 * path 6.12 takes it, with the same argument: these commands kept their
 * 4.14 structs on 6.12.
 */

#include <linux/device.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <drm/drm_crtc.h>
#include <drm/drm_device.h>
#include <drm/drm_file.h>
#include <drm/drm_ioctl.h>
#include <uapi/drm/mediatek_drm.h>

#include "mtk_drm_crtc.h"
#include "mtk_disp_pq_helper.h"
#include "mtk_disp_pq_v414.h"

/* 4.14 DRM_MTK_* numbers (include/uapi/drm/mediatek_drm.h of the 4.14 kernel) */
#define V414_PQ_PERSIST_PROPERTY	0x1F
#define V414_SET_CCORR			0x20
#define V414_CCORR_EVENTCTL		0x21
#define V414_CCORR_GET_IRQ		0x22
#define V414_SET_GAMMALUT		0x23
#define V414_SET_PQPARAM		0x24
#define V414_SET_PQINDEX		0x25
#define V414_SET_COLOR_REG		0x26
#define V414_MUTEX_CONTROL		0x27
#define V414_READ_REG			0x28
#define V414_WRITE_REG			0x29
#define V414_BYPASS_COLOR		0x2A
#define V414_PQ_SET_WINDOW		0x2B
#define V414_READ_SW_REG		0x2E
#define V414_WRITE_SW_REG		0x2F

#define V414_IOCTL(nr, type) DRM_IOWR(DRM_COMMAND_BASE + (nr), type)

enum pq_v414_path {
	PQ_V414_TRANSACT,	/* proxy, component ioctl_transact */
	PQ_V414_FRAME,		/* frame config */
	PQ_V414_NONE,		/* no 6.12 handler */
};

struct pq_v414_cmd {
	unsigned int ioctl;
	unsigned int pq_type;
	unsigned int pq_cmd;
	unsigned int size;	/* of the 4.14 argument */
	unsigned int ksize;	/* of the 6.12 buffer, if larger */
	enum pq_v414_path path;
};

#define PQ_V414(nr, type, pqtype, pqcmd, p) \
	{ V414_IOCTL(nr, type), pqtype, pqcmd, sizeof(type), sizeof(type), p }

static const struct pq_v414_cmd pq_v414_cmds[] = {
	/* 4.14: unsigned int [32], the 6.12 command takes the same array */
	PQ_V414(V414_PQ_PERSIST_PROPERTY, unsigned int [32],
		MTK_DISP_VIRTUAL_TYPE, PQ_VIRTUAL_SET_PROPERTY, PQ_V414_TRANSACT),
	PQ_V414(V414_SET_CCORR, struct DRM_DISP_CCORR_COEF_T,
		MTK_DISP_PQ_CCORR, PQ_CCORR_SET_CCORR, PQ_V414_FRAME),
	PQ_V414(V414_CCORR_EVENTCTL, unsigned int,
		MTK_DISP_PQ_CCORR, PQ_CCORR_EVENTCTL, PQ_V414_TRANSACT),
	/*
	 * 6.12 waits for the CCORR IRQ in the virtual GET_IRQ and fills a
	 * struct mtk_pq_disp_info, whose first field is the backlight the
	 * 4.14 ioctl returned as an int.
	 */
	{ V414_IOCTL(V414_CCORR_GET_IRQ, unsigned int), MTK_DISP_VIRTUAL_TYPE,
	  PQ_VIRTUAL_GET_IRQ, sizeof(int), sizeof(struct mtk_pq_disp_info),
	  PQ_V414_TRANSACT },
	PQ_V414(V414_SET_GAMMALUT, struct DISP_GAMMA_LUT_T,
		MTK_DISP_PQ_GAMMA, PQ_GAMMA_SET_GAMMALUT, PQ_V414_FRAME),
	/* SET_PQPARAM and BYPASS_COLOR have no 6.12 handler (pq_cmd_prop) */
	PQ_V414(V414_SET_PQPARAM, struct DISP_PQ_PARAM,
		MTK_DISP_PQ_COLOR, PQ_COLOR_SET_PQPARAM, PQ_V414_NONE),
	PQ_V414(V414_SET_PQINDEX, struct DISPLAY_PQ_T,
		MTK_DISP_PQ_COLOR, PQ_COLOR_SET_PQINDEX, PQ_V414_TRANSACT),
	PQ_V414(V414_SET_COLOR_REG, struct DISPLAY_COLOR_REG,
		MTK_DISP_PQ_COLOR, PQ_COLOR_SET_COLOR_REG, PQ_V414_FRAME),
	PQ_V414(V414_MUTEX_CONTROL, unsigned int,
		MTK_DISP_PQ_COLOR, PQ_COLOR_MUTEX_CONTROL, PQ_V414_TRANSACT),
	/* the register commands are of the virtual PQ type on 6.12 */
	PQ_V414(V414_READ_REG, struct DISP_READ_REG,
		MTK_DISP_VIRTUAL_TYPE, PQ_COLOR_READ_REG, PQ_V414_TRANSACT),
	PQ_V414(V414_WRITE_REG, struct DISP_WRITE_REG,
		MTK_DISP_VIRTUAL_TYPE, PQ_COLOR_WRITE_REG, PQ_V414_TRANSACT),
	PQ_V414(V414_BYPASS_COLOR, unsigned int,
		MTK_DISP_PQ_COLOR, PQ_COLOR_BYPASS, PQ_V414_NONE),
	PQ_V414(V414_PQ_SET_WINDOW, struct DISP_PQ_WIN_PARAM,
		MTK_DISP_PQ_COLOR, PQ_COLOR_SET_WINDOW, PQ_V414_TRANSACT),
	PQ_V414(V414_READ_SW_REG, struct DISP_READ_REG,
		MTK_DISP_VIRTUAL_TYPE, PQ_COLOR_READ_SW_REG, PQ_V414_TRANSACT),
	PQ_V414(V414_WRITE_SW_REG, struct DISP_WRITE_REG,
		MTK_DISP_VIRTUAL_TYPE, PQ_COLOR_WRITE_SW_REG, PQ_V414_TRANSACT),
};

static struct drm_crtc *pq_v414_primary_crtc(struct drm_device *dev)
{
	return list_first_entry_or_null(&dev->mode_config.crtc_list,
					struct drm_crtc, head);
}

long mtk_drm_pq_ioctl_v414(struct drm_file *file_priv, unsigned int cmd,
			   void __user *arg)
{
	struct drm_device *dev = file_priv->minor->dev;
	const struct pq_v414_cmd *c = NULL;
	struct drm_crtc *crtc;
	u8 kdata[256];
	void *buf = kdata;
	unsigned int i;
	long ret;

	for (i = 0; i < ARRAY_SIZE(pq_v414_cmds); i++) {
		if (pq_v414_cmds[i].ioctl == cmd) {
			c = &pq_v414_cmds[i];
			break;
		}
	}
	if (!c)
		return -ENOIOCTLCMD;

	crtc = pq_v414_primary_crtc(dev);
	if (!crtc || !to_mtk_crtc(crtc)->pq_data ||
	    atomic_read(&to_mtk_crtc(crtc)->pq_data->pipe_info_filled) != 1)
		return -EAGAIN;

	if (c->path == PQ_V414_NONE) {
		pr_info_once("pq v414: ioctl 0x%x has no 6.12 handler\n", cmd);
		return 0;
	}

	if (c->ksize > sizeof(kdata)) {
		buf = kzalloc(c->ksize, GFP_KERNEL);
		if (!buf)
			return -ENOMEM;
	} else {
		memset(kdata, 0, c->ksize);
	}

	if (copy_from_user(buf, arg, c->size)) {
		ret = -EFAULT;
		goto out;
	}

	if (c->path == PQ_V414_FRAME) {
		struct mtk_drm_pq_param req = {
			.cmd = (c->pq_type << 16) | c->pq_cmd,
			.size = c->ksize,
			.data = buf,
		};
		struct mtk_drm_pq_config_ctl ctl = {
			.crtc_id = crtc->base.id,
			.len = 1,
			.data = &req,
		};

		ret = disp_pq_helper_frame_config_kdata(crtc, &ctl);
	} else {
		ret = mtk_drm_pq_proxy_kdata(crtc, dev, file_priv,
					     (c->pq_type << 16) | c->pq_cmd,
					     buf, c->ksize);
	}

	if (ret >= 0 && c->pq_cmd > PQ_GET_CMD_START &&
	    copy_to_user(arg, buf, c->size))
		ret = -EFAULT;
out:
	if (buf != kdata)
		kfree(buf);
	return ret < 0 ? -EINVAL : 0;
}
