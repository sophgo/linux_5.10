// SPDX-License-Identifier: GPL-2.0-only
/*
 * Cvitek Hardware Random Number Generator support
 * Derived from drivers/soc/cvitek/trng/cv184x/cvi_trng.c
 */

#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/hw_random.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>

#ifndef __riscv
#include <linux/arm-smccc.h>

#define OPTEE_SMC_STD_CALL		0
#define OPTEE_SMC_FAST_CALL		1
#define OPTEE_SMC_32			0
#define OPTEE_SMC_OWNER_OEM		3

#define OPTEE_SMC_CALL_VAL(type, calling_convention, owner, func_num) \
	((type) << 31 | (calling_convention) << 30 | (owner) << 24 | (func_num))

#define OPTEE_SMC_FUNID_CV_TRNG_INIT	0x0B
#define OPTEE_SMC_FUNID_CV_TRNG_READ	0x0C

#define OPTEE_SMC_CALL_CV_TRNG_INIT \
	OPTEE_SMC_CALL_VAL(OPTEE_SMC_STD_CALL, OPTEE_SMC_32, \
			   OPTEE_SMC_OWNER_OEM, OPTEE_SMC_FUNID_CV_TRNG_INIT)

#define OPTEE_SMC_CALL_CV_TRNG_READ \
	OPTEE_SMC_CALL_VAL(OPTEE_SMC_STD_CALL, OPTEE_SMC_32, \
			   OPTEE_SMC_OWNER_OEM, OPTEE_SMC_FUNID_CV_TRNG_READ)
#endif

struct cvi_rng_priv {
	struct hwrng rng;
	void __iomem *reg_base;
	struct clk *clk;
	unsigned short saved_quality;
};

#ifdef __riscv
static inline u32 cvi_trng_read_reg(struct cvi_rng_priv *priv, u32 reg)
{
	return ioread32(priv->reg_base + reg);
}

static inline void cvi_trng_write_reg(struct cvi_rng_priv *priv, u32 reg, u32 val)
{
	iowrite32(val, priv->reg_base + reg);
}

static int cvi_trng_wait_done(struct cvi_rng_priv *priv)
{
	u32 status;
	int ret;

	ret = readl_poll_timeout_atomic(priv->reg_base + 0x14, status,
					(status & 0x10), 10, 100000);
	if (ret)
		dev_err(priv->rng.priv ? (struct device *)priv->rng.priv : NULL,
			"TRNG wait done timeout\n");

	return ret;
}
#endif

static void cvi_trng_init_hw(struct cvi_rng_priv *priv)
{
#ifdef __riscv
	u32 data;

	// wait idle
	do {
		data = cvi_trng_read_reg(priv, 0xc);
	} while (data & 0x80000000);

	// start seed generation
	cvi_trng_write_reg(priv, 0x0, 0x1);
	if (cvi_trng_wait_done(priv) == 0)
		cvi_trng_write_reg(priv, 0x14, 0x10); // ack done

	// create state
	cvi_trng_write_reg(priv, 0x0, 0x3);
	if (cvi_trng_wait_done(priv) == 0)
		cvi_trng_write_reg(priv, 0x14, 0x10); // ack done
#else
	struct arm_smccc_res res;

	arm_smccc_smc(OPTEE_SMC_CALL_CV_TRNG_INIT, 0, 0, 0, 0, 0, 0, 0, &res);
#endif
}

static int cvi_rng_init(struct hwrng *rng)
{
	struct cvi_rng_priv *priv = container_of(rng, struct cvi_rng_priv, rng);
	int ret;

	ret = clk_prepare_enable(priv->clk);
	if (ret)
		return ret;

	cvi_trng_init_hw(priv);

	return 0;
}

static void cvi_rng_cleanup(struct hwrng *rng)
{
	struct cvi_rng_priv *priv = container_of(rng, struct cvi_rng_priv, rng);

	clk_disable_unprepare(priv->clk);
}

static int cvi_rng_read(struct hwrng *rng, void *data, size_t max, bool wait)
{
	struct cvi_rng_priv *priv = container_of(rng, struct cvi_rng_priv, rng);
	size_t read_len = 0;

#ifdef __riscv
	int i;
	u32 val;

	while (read_len < max) {
		// generation random number
		cvi_trng_write_reg(priv, 0x0, 0x6);

		if (cvi_trng_wait_done(priv))
			break;

		// ack and clear the done bit flag
		cvi_trng_write_reg(priv, 0x14, 0x10);

		for (i = 0; i < 4 && read_len < max; i++) {
			val = cvi_trng_read_reg(priv, 0x24 + (i * 4));
			size_t todo = min_t(size_t, max - read_len, 4);
			memcpy(data + read_len, &val, todo);
			read_len += todo;
		}

		if (!wait)
			break;
	}
#else
	struct arm_smccc_res res;
	u32 val[3];
	int i;

	while (read_len < max) {
		arm_smccc_smc(OPTEE_SMC_CALL_CV_TRNG_READ, 0, 0, 0, 0, 0, 0, 0, &res);
		val[0] = res.a1;
		val[1] = res.a2;
		val[2] = res.a3;

		for (i = 0; i < 3 && read_len < max; i++) {
			size_t todo = min_t(size_t, max - read_len, 4);
			memcpy(data + read_len, &val[i], todo);
			read_len += todo;
		}

		if (!wait)
			break;
	}
#endif

	return (int)read_len;
}

static int cvi_rng_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct cvi_rng_priv *priv;
	struct resource *res;
	int ret;

	priv = devm_kzalloc(dev, sizeof(*priv), GFP_KERNEL);
	if (!priv)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	priv->reg_base = devm_ioremap_resource(dev, res);
#ifdef __riscv
	if (IS_ERR(priv->reg_base))
		return PTR_ERR(priv->reg_base);
#else
	if (IS_ERR(priv->reg_base)) {
		dev_warn(dev, "failed to ioremap resource, using SMC for TRNG\n");
		priv->reg_base = NULL;
	}
#endif

	/* Try to get clock from DT, fallback to clk_get_sys if needed */
	priv->clk = devm_clk_get(dev, NULL);
	if (IS_ERR(priv->clk)) {
		priv->clk = clk_get_sys(NULL, "clk_efuse_clk");
		if (IS_ERR(priv->clk)) {
			dev_err(dev, "failed to get clock\n");
			return PTR_ERR(priv->clk);
		}
	}

	priv->rng.name = "cvi-rng";
	priv->rng.init = cvi_rng_init;
	priv->rng.cleanup = cvi_rng_cleanup;
	priv->rng.read = cvi_rng_read;
	priv->rng.priv = (unsigned long)dev;
	priv->rng.quality = 1000;

	platform_set_drvdata(pdev, priv);

	ret = devm_hwrng_register(dev, &priv->rng);
	if (ret) {
		dev_err(dev, "failed to register hwrng\n");
		return ret;
	}

	dev_info(dev, "Cvitek HW RNG registered\n");

	return 0;
}

static const struct of_device_id cvi_rng_match[] = {
	{ .compatible = "snps,dw-trng" },
	{ .compatible = "cvitek,trng" },
	{ /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, cvi_rng_match);

#ifdef CONFIG_PM_SLEEP
static int cvi_rng_suspend(struct device *dev)
{
	struct cvi_rng_priv *priv = dev_get_drvdata(dev);

	/* Stop khwrngd to prevent SMC reads during STR */
	if (priv->rng.quality != 0) {
		priv->saved_quality = priv->rng.quality;
		priv->rng.quality = 0;
		/* Trigger hwrng core to stop khwrngd (quality==0 path) */
		hwrng_register(&priv->rng);
	}

	clk_disable_unprepare(priv->clk);

	return 0;
}

static int cvi_rng_resume(struct device *dev)
{
	struct cvi_rng_priv *priv = dev_get_drvdata(dev);
	int ret;

	ret = clk_prepare_enable(priv->clk);
	if (ret) {
		dev_err(dev, "failed to enable clk on resume: %d\n", ret);
		return ret;
	}

	/* Re-init TRNG hardware (state lost during STR) */
	cvi_trng_init_hw(priv);

	/* Restart khwrngd (quality>0 path) */
	if (priv->saved_quality != 0) {
		priv->rng.quality = priv->saved_quality;
		hwrng_register(&priv->rng);
	}

	return 0;
}
#endif

static const struct dev_pm_ops cvi_rng_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(cvi_rng_suspend, cvi_rng_resume)
};

static struct platform_driver cvi_rng_driver = {
	.driver = {
		.name = "cvi-rng",
		.of_match_table = cvi_rng_match,
		.pm = &cvi_rng_pm_ops,
	},
	.probe = cvi_rng_probe,
};

module_platform_driver(cvi_rng_driver);

MODULE_AUTHOR("cvitek");
MODULE_DESCRIPTION("Cvitek Hardware Random Number Generator driver");
MODULE_LICENSE("GPL");
