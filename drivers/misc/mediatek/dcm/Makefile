# SPDX-License-Identifier: GPL-2.0
#
# DCM (dynamic clock management) was only defined in BUILD.bazel. 4.14 built
# base/power/dcm_v1 in for MT6893 and turned on the ARMCORE, MCUSYS, STALL,
# INFRA and BIG_CORE DCM at boot; mt6885_dcm (the DCM of the MT6885 family,
# DT "mediatek,mt6885-dcm") does the same. Same objects as dcm_ko.bzl and the
# MTK 6.6 Kbuild: the common part and the platform part.
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/dcm/include/

obj-$(CONFIG_MTK_DCM_COMMON) += mtk_dcm.o

obj-$(CONFIG_MTK_DCM_MT6885) += mt6885_dcm.o
mt6885_dcm-objs := mt6885_dcm_internal.o mt6885_dcm_autogen.o
