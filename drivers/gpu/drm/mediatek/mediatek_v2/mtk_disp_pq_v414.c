// SPDX-License-Identifier: GPL-2.0
/*
 * The PQ ioctls of the 4.14 MediaTek DRM driver, for the vendor PQ and AAL
 * services of the Xiaomi 11T (agate) stock ROM
 * (vendor.mediatek.hardware.pq@2.2, libaalservice).
 *
 * On 4.14 each PQ command was its own ioctl. On 6.12 they are commands of
 * three paths: the PQ proxy ioctl (component ioctl_transact), the virtual PQ
 * type of the proxy, and the PQ frame config (written with the next frame).
 * Each 4.14 ioctl here is its 6.12 command on the primary display, on the
 * path 6.12 takes it. Most commands kept their 4.14 structs on 6.12; the AAL
 * ones that did not are converted field by field.
 */

#include <linux/device.h>
#include <linux/minmax.h>
#include <linux/slab.h>
#include <linux/stddef.h>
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
#define V414_BYPASS_AAL			0x1E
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
#define V414_AAL_INIT_REG		0x30
#define V414_AAL_GET_HIST		0x31
#define V414_AAL_SET_PARAM		0x32
#define V414_AAL_EVENTCTL		0x33
#define V414_AAL_INIT_DRE30		0x34
#define V414_AAL_GET_SIZE		0x35

/*
 * The AAL structs of the vendor AAL service, which are the 4.14 ones but
 * for GET_HIST. 6.12 added fields at the end of DISP_AAL_INITREG
 * and DISP_AAL_DISPLAY_SIZE, and in the middle of DISP_AAL_HIST and
 * DISP_AAL_PARAM.
 */
struct disp_aal_initreg_v414 {
	u8 data[offsetof(struct DISP_AAL_INITREG, act_win_x_start)];
};
static_assert(offsetof(struct DISP_AAL_INITREG, last_tile_y_flag) + sizeof(int) ==
	      sizeof(struct disp_aal_initreg_v414));

struct disp_aal_display_size_v414 {
	u8 data[offsetof(struct DISP_AAL_DISPLAY_SIZE, aaloverhead)];
};

struct disp_aal_hist_v414 {
	unsigned int serviceFlags;
	int backlight;
	int aal0_colorHist;
	int aal1_colorHist;
	unsigned int aal0_maxHist[AAL_HIST_BIN];
	unsigned int aal1_maxHist[AAL_HIST_BIN];
	int requestPartial;
	unsigned long long dre30_hist;
	unsigned int panel_type;
	int essStrengthIndex;
	int ess_enable;
	int dre_enable;
	unsigned int aal0_yHist[AAL_HIST_BIN];
	unsigned int aal1_yHist[AAL_HIST_BIN];
	unsigned int MaxHis_denominator_pipe0[AAL_DRE_BLK_NUM];
	unsigned int MaxHis_denominator_pipe1[AAL_DRE_BLK_NUM];
	/*
	 * Not in the 4.14 kernel header: the vendor AAL service is built with
	 * these two after it (its GET_HIST is 712 bytes), as 6.12 has them.
	 */
	int srcWidth;
	int srcHeight;
};
static_assert(sizeof(struct disp_aal_hist_v414) == 712);

struct disp_aal_param_v414 {
	int DREGainFltStatus[AAL_DRE_POINT_NUM];
	int cabc_fltgain_force;
	int cabc_gainlmt[33];
	int FinalBacklight;
	int silky_bright_flag;
	int allowPartial;
	int refreshLatency;
	unsigned int silky_bright_gain[3];	/* 13-bit ; [1,8192] */
	unsigned long long dre30_gain;
};

#define V414_IOCTL(nr, type) DRM_IOWR(DRM_COMMAND_BASE + (nr), type)

enum pq_v414_path {
	PQ_V414_TRANSACT,	/* proxy, component ioctl_transact */
	PQ_V414_FRAME,		/* frame config */
	PQ_V414_NONE,		/* no 6.12 handler */
};

enum pq_v414_conv {
	PQ_V414_SAME,		/* the 6.12 struct starts with the 4.14 one */
	PQ_V414_AAL_INITREG,
	PQ_V414_AAL_HIST,
	PQ_V414_AAL_PARAM,
};

struct pq_v414_cmd {
	unsigned int ioctl;
	unsigned int pq_type;
	unsigned int pq_cmd;
	unsigned int size;	/* of the 4.14 argument */
	unsigned int ksize;	/* of the 6.12 argument */
	enum pq_v414_path path;
	enum pq_v414_conv conv;
};

#define PQ_V414(nr, type, pqtype, pqcmd, p) \
	{ V414_IOCTL(nr, type), pqtype, pqcmd, sizeof(type), sizeof(type), p, PQ_V414_SAME }

#define PQ_V414_CONV(nr, type, ktype, pqtype, pqcmd, p, c) \
	{ V414_IOCTL(nr, type), pqtype, pqcmd, sizeof(type), sizeof(ktype), p, c }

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
	PQ_V414_CONV(V414_CCORR_GET_IRQ, unsigned int, struct mtk_pq_disp_info,
		     MTK_DISP_VIRTUAL_TYPE, PQ_VIRTUAL_GET_IRQ, PQ_V414_TRANSACT,
		     PQ_V414_SAME),
	PQ_V414(V414_SET_GAMMALUT, struct DISP_GAMMA_LUT_T,
		MTK_DISP_PQ_GAMMA, PQ_GAMMA_SET_GAMMALUT, PQ_V414_FRAME),
	/* SET_PQPARAM, BYPASS_COLOR and BYPASS_AAL have no 6.12 handler */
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
	PQ_V414(V414_BYPASS_AAL, unsigned int,
		MTK_DISP_PQ_AAL, 0, PQ_V414_NONE),
	PQ_V414_CONV(V414_AAL_INIT_REG, struct disp_aal_initreg_v414,
		     struct DISP_AAL_INITREG, MTK_DISP_PQ_AAL, PQ_AAL_INIT_REG,
		     PQ_V414_FRAME, PQ_V414_AAL_INITREG),
	PQ_V414_CONV(V414_AAL_GET_HIST, struct disp_aal_hist_v414,
		     struct DISP_AAL_HIST, MTK_DISP_PQ_AAL, PQ_AAL_GET_HIST,
		     PQ_V414_TRANSACT, PQ_V414_AAL_HIST),
	PQ_V414_CONV(V414_AAL_SET_PARAM, struct disp_aal_param_v414,
		     struct DISP_AAL_PARAM, MTK_DISP_PQ_AAL, PQ_AAL_SET_PARAM,
		     PQ_V414_FRAME, PQ_V414_AAL_PARAM),
	PQ_V414(V414_AAL_EVENTCTL, unsigned int,
		MTK_DISP_PQ_AAL, PQ_AAL_EVENTCTL, PQ_V414_TRANSACT),
	/* 6.12 takes no argument: the DRE 3.0 buffers come with GET_HIST */
	PQ_V414_CONV(V414_AAL_INIT_DRE30, struct DISP_DRE30_INIT, u8 [0],
		     MTK_DISP_PQ_AAL, PQ_AAL_INIT_DRE30, PQ_V414_TRANSACT,
		     PQ_V414_SAME),
	PQ_V414_CONV(V414_AAL_GET_SIZE, struct disp_aal_display_size_v414,
		     struct DISP_AAL_DISPLAY_SIZE, MTK_DISP_PQ_AAL,
		     PQ_AAL_GET_SIZE, PQ_V414_TRANSACT, PQ_V414_SAME),
};

#define PQ_V414_CMD(type, cmd) (((type) << 16) | (cmd))

static struct drm_crtc *pq_v414_primary_crtc(struct drm_device *dev)
{
	return list_first_entry_or_null(&dev->mode_config.crtc_list,
					struct drm_crtc, head);
}

/*
 * 4.14 took the AAL window size from the AAL size: 6.12 takes it from these
 * fields of the init registers, which the 4.14 struct does not have.
 */
static int pq_v414_aal_initreg_in(struct drm_crtc *crtc, struct drm_device *dev,
				  struct drm_file *file_priv,
				  struct DISP_AAL_INITREG *r, const void *u)
{
	struct DISP_AAL_DISPLAY_SIZE size = { };
	int ret;

	memcpy(r, u, sizeof(struct disp_aal_initreg_v414));

	ret = mtk_drm_pq_proxy_kdata(crtc, dev, file_priv,
				     PQ_V414_CMD(MTK_DISP_PQ_AAL, PQ_AAL_GET_SIZE),
				     &size, sizeof(size));
	if (ret < 0)
		return ret;

	r->act_win_x_start = 0;
	r->isdual = size.isdualpipe;
	r->width = size.width;
	r->height = size.height;
	return 0;
}

static void pq_v414_aal_hist_in(struct DISP_AAL_HIST *h,
				const struct disp_aal_hist_v414 *o)
{
	/* the DRE 3.0 histogram is copied to this user buffer */
	h->dre30_hist = o->dre30_hist;
	h->requestPartial = o->requestPartial;
}

static void pq_v414_aal_hist_out(struct disp_aal_hist_v414 *o,
				 const struct DISP_AAL_HIST *h)
{
	o->serviceFlags = h->serviceFlags;
	o->backlight = h->backlight;
	o->aal0_colorHist = h->aal0_colorHist;
	o->aal1_colorHist = h->aal1_colorHist;
	memcpy(o->aal0_maxHist, h->aal0_maxHist, sizeof(o->aal0_maxHist));
	memcpy(o->aal1_maxHist, h->aal1_maxHist, sizeof(o->aal1_maxHist));
	o->requestPartial = h->requestPartial;
	o->dre30_hist = h->dre30_hist;
	o->panel_type = h->panel_type;
	o->essStrengthIndex = h->essStrengthIndex;
	o->ess_enable = h->ess_enable;
	o->dre_enable = h->dre_enable;
	memcpy(o->aal0_yHist, h->aal0_yHist, sizeof(o->aal0_yHist));
	memcpy(o->aal1_yHist, h->aal1_yHist, sizeof(o->aal1_yHist));
	memcpy(o->MaxHis_denominator_pipe0, h->MaxHis_denominator_pipe0,
	       sizeof(o->MaxHis_denominator_pipe0));
	memcpy(o->MaxHis_denominator_pipe1, h->MaxHis_denominator_pipe1,
	       sizeof(o->MaxHis_denominator_pipe1));
	o->srcWidth = h->srcWidth;
	o->srcHeight = h->srcHeight;
}

/*
 * 4.14 applied the global curve, the local (DRE 3.0) curve and the CABC
 * gain with each SET_PARAM: 6.12 applies each only when its trigger is set.
 */
static void pq_v414_aal_param_in(struct DISP_AAL_PARAM *p,
				 const struct disp_aal_param_v414 *o)
{
	memcpy(p->DREGainFltStatus, o->DREGainFltStatus,
	       sizeof(o->DREGainFltStatus));
	p->cabc_fltgain_force = o->cabc_fltgain_force;
	memcpy(p->cabc_gainlmt, o->cabc_gainlmt, sizeof(o->cabc_gainlmt));
	p->FinalBacklight = o->FinalBacklight;
	p->silky_bright_flag = o->silky_bright_flag;
	p->allowPartial = o->allowPartial;
	p->refreshLatency = o->refreshLatency;
	p->silky_gain_range = 8192;	/* the 13-bit gain of 4.14 */
	memcpy(p->silky_bright_gain, o->silky_bright_gain,
	       sizeof(o->silky_bright_gain));
	p->dre30_gain = o->dre30_gain;
	p->global_curve_trigger = true;
	p->local_curve_trigger = true;
	p->cabc_trigger = true;
}

long mtk_drm_pq_ioctl_v414(struct drm_file *file_priv, unsigned int cmd,
			   void __user *arg)
{
	struct drm_device *dev = file_priv->minor->dev;
	const struct pq_v414_cmd *c = NULL;
	struct drm_crtc *crtc;
	void *ubuf = NULL, *kbuf = NULL;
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

	ubuf = kzalloc(c->size, GFP_KERNEL);
	kbuf = kzalloc(max(c->ksize, 1U), GFP_KERNEL);
	if (!ubuf || !kbuf) {
		ret = -ENOMEM;
		goto out;
	}

	if (copy_from_user(ubuf, arg, c->size)) {
		ret = -EFAULT;
		goto out;
	}

	ret = 0;
	switch (c->conv) {
	case PQ_V414_SAME:
		memcpy(kbuf, ubuf, min(c->size, c->ksize));
		break;
	case PQ_V414_AAL_INITREG:
		ret = pq_v414_aal_initreg_in(crtc, dev, file_priv, kbuf, ubuf);
		break;
	case PQ_V414_AAL_HIST:
		pq_v414_aal_hist_in(kbuf, ubuf);
		break;
	case PQ_V414_AAL_PARAM:
		pq_v414_aal_param_in(kbuf, ubuf);
		break;
	}
	if (ret < 0)
		goto out;

	if (c->path == PQ_V414_FRAME) {
		struct mtk_drm_pq_param req = {
			.cmd = PQ_V414_CMD(c->pq_type, c->pq_cmd),
			.size = c->ksize,
			.data = kbuf,
		};
		struct mtk_drm_pq_config_ctl ctl = {
			.crtc_id = crtc->base.id,
			.len = 1,
			.data = &req,
		};

		/*
		 * 4.14 ran SET_PARAM through mtk_crtc_user_cmd(), which returned
		 * 0 while the CRTC slept. The AAL service sends its parameters
		 * again once the screen is on; failing it made the service log
		 * and retry the call for as long as the screen stayed off.
		 */
		if (c->conv == PQ_V414_AAL_PARAM && !to_mtk_crtc(crtc)->enabled)
			ret = 0;
		else
			ret = disp_pq_helper_frame_config_kdata(crtc, &ctl);
	} else {
		ret = mtk_drm_pq_proxy_kdata(crtc, dev, file_priv,
					     PQ_V414_CMD(c->pq_type, c->pq_cmd),
					     kbuf, c->ksize);
	}

	if (ret >= 0 && c->pq_cmd > PQ_GET_CMD_START) {
		if (c->conv == PQ_V414_AAL_HIST)
			pq_v414_aal_hist_out(ubuf, kbuf);
		else
			memcpy(ubuf, kbuf, min(c->size, c->ksize));
		if (copy_to_user(arg, ubuf, c->size))
			ret = -EFAULT;
	}
out:
	if (ret < 0 && ret != -ERESTARTSYS)
		pr_info_ratelimited("pq v414: ioctl 0x%x (type %u cmd %u) failed: %ld\n",
				    _IOC_NR(cmd) - DRM_COMMAND_BASE, c->pq_type,
				    c->pq_cmd, ret);
	kfree(kbuf);
	kfree(ubuf);
	if (ret == -ERESTARTSYS)
		return ret;
	return ret < 0 ? -EINVAL : 0;
}
