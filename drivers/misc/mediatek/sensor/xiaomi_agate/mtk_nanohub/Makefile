# The 4.14 build linked mtk_nanohub and the nanohub/ subdirectory into the
# kernel; here they make one module, as the 6.12 sensor 2.0 stack does.
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sensor/xiaomi_agate/core
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/sensor/xiaomi_agate/mtk_nanohub/nanohub
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/scp/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/scp/rv

obj-$(CONFIG_MTK_SENSOR_SUPPORT) += nanohub.o
nanohub-y := mtk_nanohub.o mtk_nanohub_ipi.o sensor_list.o
nanohub-$(CONFIG_NANOHUB) += nanohub/main.o nanohub/bl.o nanohub/comms.o
nanohub-$(CONFIG_NANOHUB_MTK_IPI) += nanohub/nanohub-mtk.o
