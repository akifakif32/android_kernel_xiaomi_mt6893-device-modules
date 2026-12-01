// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2022 MediaTek Inc.
 */

#include <linux/arm-smccc.h>
#include <linux/hw_random.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/random.h>

#define SMC_RET_NUM	4
#define SEC_RND_SIZE	(sizeof(u32) * SMC_RET_NUM)
#define MT67XX_RNG_MAGIC	0x74726e67

#define HWRNG_SMC_FAST_CALL_VAL(func_num) \
	ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_32, \
			   ARM_SMCCC_OWNER_SIP, (func_num))

struct sec_rng_priv {
	const char *method;
	uint16_t func_num;
	struct hwrng rng;
	struct device *dev;
};

static struct sec_rng_priv *priv;

static bool __sec_get_rnd(struct sec_rng_priv *priv, uint32_t *val)
{
	bool ret = false;
	struct arm_smccc_res res;

	if (!strncmp("smc", priv->method, strlen("smc")))
		arm_smccc_smc(HWRNG_SMC_FAST_CALL_VAL(priv->func_num),
				MT67XX_RNG_MAGIC, 0, 0, 0, 0, 0, 0, &res);
	else if (!strncmp("hvc", priv->method, strlen("hvc")))
		arm_smccc_hvc(HWRNG_SMC_FAST_CALL_VAL(priv->func_num),
				MT67XX_RNG_MAGIC, 0, 0, 0, 0, 0, 0, &res);
	else
		goto __end;

	if (!res.a0 && !res.a1 && !res.a2 && !res.a3)
		goto __end;

	val[0] = res.a0;
	val[1] = res.a1;
	val[2] = res.a2;
	val[3] = res.a3;

	ret = true;

__end:

	return ret;
}

/*
 * The SMC ends in ATF's plat_get_rnd_4(), which polls the TRNG ready bit
 * without a timeout while holding its lock. On 6.12 khwrngd called it every
 * few seconds during boot, and a call during the TEE's driver TA loading left
 * the CPU spinning in EL3 with interrupts masked: an RCU stall at 6.5 s
 * (4.14's mt67xx-rng only fed the pool when it ran low). Seed the CRNG from
 * the TRNG once at probe, before the TEE starts, and register no hwrng, so
 * Linux never enters that loop after boot.
 */
#define SEC_RNG_SEED_CALLS	4

static void sec_rng_seed_once(struct sec_rng_priv *priv)
{
	u32 buf[SEC_RNG_SEED_CALLS * SMC_RET_NUM];
	size_t len = 0;
	int i;

	for (i = 0; i < SEC_RNG_SEED_CALLS; i++)
		if (__sec_get_rnd(priv, buf + len / sizeof(u32)))
			len += SEC_RND_SIZE;

	if (!len) {
		dev_warn(priv->dev, "no random data from the TRNG\n");
		return;
	}

	/* credit len * 8 bits scaled by the DT quality, per 1024 bits */
	add_hwgenerator_randomness(buf, len, len * 8 * priv->rng.quality / 1024,
				   false);
	memzero_explicit(buf, sizeof(buf));
	dev_info(priv->dev, "seeded the CRNG with %zu bytes\n", len);
}

static int sec_rng_probe(struct platform_device *pdev)
{
	priv = devm_kzalloc(&pdev->dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	if (of_property_read_string(pdev->dev.of_node, "methods",
				&priv->method))
		return -ENXIO;

	if (of_property_read_u16(pdev->dev.of_node, "method-fid",
				&priv->func_num))
		return -ENXIO;

	if (of_property_read_u16(pdev->dev.of_node, "quality",
				&priv->rng.quality))
		return -ENXIO;

	priv->dev = &pdev->dev;
	sec_rng_seed_once(priv);

	return 0;
}

static const struct of_device_id sec_rng_match[] = {
	{ .compatible = "arm,sec-rng", },
	{}
};
MODULE_DEVICE_TABLE(of, sec_rng_match);

static struct platform_driver sec_rng_driver = {
	.probe = sec_rng_probe,
	.driver = {
		.name = KBUILD_MODNAME,
		.owner = THIS_MODULE,
		.of_match_table = sec_rng_match,
	},
};

module_platform_driver(sec_rng_driver);

MODULE_DESCRIPTION("Security Random Number Generator Driver");
MODULE_AUTHOR("Jackson Chang <jackson-kt.chang@mediatek.com>");
MODULE_LICENSE("GPL");
