/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __MTK_PMIC_API_H__
#define __MTK_PMIC_API_H__

struct platform_device;

/* Sets up the 4.14 PMIC API (mtk_pmic_api.c) from the MT6359P gauge device */
int mtk_pmic_api_init(struct platform_device *pdev);

#endif /* __MTK_PMIC_API_H__ */
