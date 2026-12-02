# SPDX-License-Identifier: GPL-2.0

#obj-$(CONFIG_MT6681_EFUSE)        += nvmem-mt6681-efuse.o
#nvmem-mt6681-efuse-y              := mt6681-efuse.o

# As drivers/nvmem/BUILD.bazel "nvmem_mtk-devinfo": the eFuse cells (mediatek,devinfo)
obj-$(CONFIG_MTK_DEVINFO) += nvmem_mtk-devinfo.o
nvmem_mtk-devinfo-y := mtk-devinfo.o

# As drivers/nvmem/BUILD.bazel "nvmem-mt635x-efuse": the MT6359P PMIC eFuse (mediatek,mt6359p-efuse). The MT6359P
# codec (pmic-hp-efuse) and accdet (mt63xx-accdet-efuse) defer their probe until it is there.
obj-$(CONFIG_MT635X_EFUSE) += nvmem-mt635x-efuse.o
nvmem-mt635x-efuse-y := mt635x-efuse.o
