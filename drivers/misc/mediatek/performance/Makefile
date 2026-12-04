MTK_PM_BUILD_FOLDER=$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/performance

subdir-ccflags-y += \
	-I$(MTK_PM_BUILD_FOLDER)/perf_ioctl/ \
	-I$(MTK_PM_BUILD_FOLDER)/include/\
	-I$(MTK_PM_BUILD_FOLDER)/powerhal_cpu_ctrl/\
	-I$(MTK_PM_BUILD_FOLDER)/pelt_hint/include/

# mtk_game
# obj-$(CONFIG_MTK_GAME) += game/

#Generic subdir build
# obj-$(CONFIG_MTK_FPSGO_V8) += fpsgo_v8/
#obj-$(CONFIG_MTK_FPSGO_V3) += fpsgo_v3/
obj-$(CONFIG_MTK_FRS) += frs/
obj-$(CONFIG_MTK_SBE) += sbe/

# powerhal_cpu_ctrl and mtk_ioctl_powerhal were only defined in BUILD.bazel. The MTK
# scheduler (sched/eas/eas_adpf.c) needs adpf_register_callback from powerhal_cpu_ctrl.
obj-$(CONFIG_MTK_PERFORMANCE_MODULE) += mtk_ioctl_powerhal.o
mtk_ioctl_powerhal-y += perf_ioctl/ioctl_powerhal.o
obj-$(CONFIG_MTK_PERFORMANCE_MODULE) += powerhal_cpu_ctrl/
