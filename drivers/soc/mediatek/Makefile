# SPDX-License-Identifier: GPL-2.0-only
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/clk/mediatek/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/cmdq/mailbox
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/vcp/include/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/vcp/rv/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmdvfs/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmdebug/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmp/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/smi/
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/iommu/arm/arm-smmu-v3/
ccflags-y += -I$(srctree)/drivers/soc/mediatek/
obj-$(CONFIG_MTK_CMDQ) += mtk-cmdq-helper.o
obj-$(CONFIG_DEVICE_MODULES_MTK_PMIC_WRAP) += mtk-pmic-wrap.o
obj-$(CONFIG_DEVICE_MODULES_MTK_SCPSYS) += mtk-scpsys.o mtk-scpsys-mt6893.o
ifneq ($(wildcard $(src)/mtk-scpsys-mt6991-ivi.c),)
obj-$(CONFIG_DEVICE_MODULES_MTK_SCPSYS_IVI) += mtk-scpsys-mt6991-ivi.o
endif
#ifneq ($(wildcard $(src)/mt8188-pm-domains.h),)
#obj-$(CONFIG_DEVICE_MODULES_MTK_SCPSYS_PM_DOMAINS) += mtk-pm-domains.o
#endif
obj-$(CONFIG_DEVICE_MODULES_MTK_MMSYS_MMSYS) += mtk-mmsys.o
obj-$(CONFIG_DEVICE_MODULES_MTK_DEVAPC) += devapc/
# obj-$(CONFIG_MTK_DEVMPU) += devmpu/
obj-$(CONFIG_MTK_MMDVFS) += mmdvfs/
obj-$(CONFIG_DEVICE_MODULES_MTK_MMSYS_MUTEX) += mtk-mutex.o

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/mmp
obj-$(CONFIG_MTK_MMDVFS) += mtk-mmdvfs.o
obj-$(CONFIG_MTK_DVFSRC) += mtk-dvfsrc.o
# mtk-dvfsrc-start is only defined in BUILD.bazel. The DVFSRC_INIT call of the
# mtk-dvfsrc probe makes the ATF hold the highest OPP while the frameworks come
# up (MT6893: DVFSRC_SW_REQ4 0x7000, DDR 4266 Mbps / Vcore 750 mV), and only the
# MTK_SIP_DVFSRC_START call of this driver, bound to the "mtk-dvfsrc-start"
# child that mtk-dvfsrc registers, releases it. Without it the DDR never left
# the top OPP. 4.14 never sent DVFSRC_INIT, so it had no hold to release.
obj-$(CONFIG_MTK_DVFSRC) += mtk-dvfsrc-start.o
# mtk-mbox and mtk_tinysys_ipi are only defined in BUILD.bazel, as
# dependencies of the tinysys drivers; the SSPM v2 driver needs them.
obj-$(CONFIG_MTK_TINYSYS_SSPM_SUPPORT) += mtk-mbox.o mtk_tinysys_ipi.o
