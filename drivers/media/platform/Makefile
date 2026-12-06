# SPDX-License-Identifier: GPL-2.0

# mtk_jpeg was only defined in BUILD.bazel
obj-$(CONFIG_DEVICE_MODULES_VIDEO_MEDIATEK_JPEG)	+= mtk-jpeg/
# Only in BUILD.bazel before: the vcodec (V4L2) and VCU drivers
obj-$(CONFIG_DEVICE_MODULES_VIDEO_MEDIATEK_VCODEC)	+= mtk-vcodec/
obj-$(CONFIG_VIDEO_MEDIATEK_VCU)	+= mtk-vcu/

obj-y					+= mtk-isp/

obj-$(CONFIG_MTK_CAMERA_FD_ISP7S_ISP7SP)	+= mtk-aie/
obj-$(CONFIG_MTK_CAMERA_DPE_ISP7SP)	 += mtk-dpe/
