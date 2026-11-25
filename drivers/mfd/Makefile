# SPDX-License-Identifier: GPL-2.0

ifdef CONFIG_GRT_HYPERVISOR
obj-$(CONFIG_MFD_MT6685)	+= hyp-mt6685-core.o
obj-$(CONFIG_MFD_MTK_SPMI_PMIC)	+= hyp-mtk-spmi-pmic.o
else
# As BUILD.bazel "mtk-spmi-pmic" without the hypervisor
obj-$(CONFIG_MFD_MTK_SPMI_PMIC)	+= mtk-spmi-pmic.o
endif

obj-$(CONFIG_REGULATOR_MT6362)	+= mt6362-core.o
obj-$(CONFIG_DEVICE_MODULES_MFD_MT6360)	+= mt6360-core.o
obj-$(CONFIG_DEVICE_MODULES_MFD_MT6397)	+= mt6397.o
mt6397-objs := mt6397-core.o mt6397-irq.o mt6358-irq.o
