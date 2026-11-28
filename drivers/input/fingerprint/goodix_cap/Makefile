#
# Makefile for the fingerprint device.
#

ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/spi/mediatek
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include
ccflags-y += -I$(DEVICE_MODULES_PATH)/drivers/misc/mediatek/include/mt-plat

obj-$(CONFIG_GOODIX_CAP_FINGERPRINT) += gf_spi.o
gf_spi-y := gf_spi_tee.o gf_spi_factory.o
