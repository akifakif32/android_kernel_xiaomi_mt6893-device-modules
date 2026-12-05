#
# Copyright (C) 2019 MediaTek Inc.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License version 2 as
# published by the Free Software Foundation.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#

# 4.14 linked the sensor as a built-in object (obj-y); 6.12 builds imgsensor as the
# imgsensor_isp6s module, so the sensor object goes into its -objs list like the other v1_1 drivers.
ifneq (,$(filter $(CONFIG_MTK_IMGSENSOR), m y))
imgsensor_isp6s-objs += $(subdrv-rpath)/agates5k5e9mipiraw_Sensor.o
endif

