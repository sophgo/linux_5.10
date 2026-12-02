#include <linux/err.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/thermal.h>
#include <linux/clk.h>
#include <linux/io.h>
#include <linux/bits.h>

/* Clock Bypass Registers */
/*
 * Clock controller base address.
 */
#define CLK_BASE 0x03002000

/*
 * Divider register layout (offsets from CLK_BASE):
 *   bits 16-31 = divider value
 *   bits 8-9   = source (parent) select
 *   bit 3      = use-register-divider flag (else the CCF initval is used)
 *   bit 0      = clock output enable
 * Each clock has two dividers, DIV0 and DIV1, both fed from the same parent
 * PLL. DIV0 keeps the boot (max) frequency; DIV1 is programmed to the
 * throttled frequency.
 */
#define REG_DIV_AP_CPU_CLK_0 0x14 /* CPU DIV0 (boot: max freq) */
#define REG_DIV_AP_CPU_CLK_1 0x18 /* CPU DIV1 (throttled freq) */
#define REG_DIV_TPU_CLK_TPU_0 0x38 /* TPU DIV0 (boot: max freq) */
#define REG_DIV_TPU_CLK_TPU_1 0x3C /* TPU DIV1 (throttled freq) */

/*
 * Clock-select (DIV_SEL) register. One bit per clock:
 *   bit = 1 -> DIV0 (max freq),  bit = 0 -> DIV1 (throttled).
 * This is a glitch-free hardware MUX between two dividers of the SAME parent
 * PLL. Switching it never bypasses or re-locks a PLL, which is what the old
 * PLL-bypass code did and what caused the thermal Oops on this single-core
 * SoC. Flipping this bit is therefore the only safe way to change the live
 * CPU clock.
 */
#define REG_CLK_SEL_0 0x100
#define CLK_SEL_CPU_BIT 0 /* clk_cpu clk_sel */
#define CLK_SEL_TPU_BIT 3 /* clk_tpu clk_sel */

#define DIV_DIVIDER_SHIFT 16
#define DIV_SRCSEL_MASK 0x300 /* bits 8-9: source (parent) select */
#define DIV_USE_DIVIDER BIT(3) /* use register divider, not initval */
#define DIV_CLK_EN BIT(0) /* divider output enable */

struct dev_freq {
	unsigned long cpu_freq;
	unsigned long tpu_freq;
};

struct cv184x_cooling_device {
	struct thermal_cooling_device *cdev;
	struct mutex lock; /* lock to protect the content of this struct */
	unsigned long clk_state;
	unsigned long max_clk_state;
	struct clk *clk_cpu;
	struct clk *clk_tpu;
	struct dev_freq *dev_freqs;
};

static const struct dev_freq default_dev_freqs[] = {
#ifdef __riscv
	{850000000, 500000000},
	{425000000, 250000000},
	{425000000, 125000000},
#else
	{800000000, 500000000},
	{400000000, 250000000},
	{400000000, 125000000},
#endif
};

static const struct dev_freq default_dev_freqs_od[] = {
#ifdef __riscv
	{1050000000, 700000000},
	{450000000, 375000000},
	{450000000, 300000000},
#else
	{1000000000, 700000000},
	{500000000, 375000000},
	{500000000, 300000000},
#endif
};
/* cooling device thermal callback functions are defined below */

/**
 * cv184x_cooling_get_max_state - callback function to get the max cooling state.
 * @cdev: thermal cooling device pointer.
 * @state: fill this variable with the max cooling state.
 *
 * Callback for the thermal cooling device to return the
 * max cooling state.
 *
 * Return: 0 on success, an error code otherwise.
 */
static int cv184x_cooling_get_max_state(struct thermal_cooling_device *cdev,
					unsigned long *state)
{
	struct cv184x_cooling_device *cvcdev = cdev->devdata;

	mutex_lock(&cvcdev->lock);
	*state = cvcdev->max_clk_state;
	mutex_unlock(&cvcdev->lock);

	return 0;
}

/**
 * cv184x_cooling_get_cur_state - function to get the current cooling state.
 * @cdev: thermal cooling device pointer.
 * @state: fill this variable with the current cooling state.
 *
 * Callback for the thermal cooling device to return the current cooling
 * state.
 *
 * Return: 0 (success)
 */
static int cv184x_cooling_get_cur_state(struct thermal_cooling_device *cdev,
					unsigned long *state)
{
	struct cv184x_cooling_device *cvcdev = cdev->devdata;

	mutex_lock(&cvcdev->lock);
	*state = cvcdev->clk_state;
	mutex_unlock(&cvcdev->lock);

	return 0;
}

/**
 * cv184x_cooling_set_cur_state - function to set the current cooling state.
 * @cdev: thermal cooling device pointer.
 * @state: set this variable to the current cooling state.
 *
 * Callback for the thermal cooling device to change the cv184x cooling
 * current cooling state.
 *
 * Return: 0 on success, an error code otherwise.
 */
static int cv184x_cooling_set_cur_state(struct thermal_cooling_device *cdev,
					unsigned long state)
{
	struct cv184x_cooling_device *cvcdev = cdev->devdata;
	void __iomem *sel = NULL;
	void __iomem *cpu_div0 = NULL;
	void __iomem *cpu_div1 = NULL;
	void __iomem *tpu_div0 = NULL;
	void __iomem *tpu_div1 = NULL;
	unsigned long parent_rate, target;
	u32 val, srcsel, divider;
	int ret = 0;

	mutex_lock(&cvcdev->lock);

	if (state > cvcdev->max_clk_state) {
		ret = -EINVAL;
		goto unlock_and_exit;
	}

	/*
	 * No "state == clk_state" early-return: the register writes below are
	 * idempotent, and skipping them lets clk_state drift out of sync with
	 * the hardware under concurrent writers.
	 */
	sel = ioremap(CLK_BASE + REG_CLK_SEL_0, 4);
	if (!sel) {
		dev_err(&cdev->device, "Failed to ioremap CLK_SEL_0\n");
		ret = -ENOMEM;
		goto unlock_and_exit;
	}

	/*
	 * CPU: never write the ACTIVE CPU divider (that glitches the single
	 * core and Oopses). Only the clk_sel MUX bit is flipped.
	 *   state 0        -> select DIV0 (boot max freq)
	 *   state != 0     -> if CPU is still on DIV0, DIV1 is inactive and can
	 *                     be safely programmed to the throttled frequency,
	 *                     then we select it. If CPU is already on DIV1
	 *                     (state1<->state2, same CPU freq), leave it alone.
	 * DIV1 is programmed here at runtime (not probe) so the parent PLL rate
	 * is already stable and the divider math is correct.
	 */
	val = readl(sel);
	if (state == 0) {
		val |= (1 << CLK_SEL_CPU_BIT); /* DIV0: max freq */
		writel(val, sel);
	} else if (val & (1 << CLK_SEL_CPU_BIT)) {
		/* CPU on DIV0 -> DIV1 inactive, safe to program */
		target = cvcdev->dev_freqs[state].cpu_freq;
		parent_rate = clk_get_rate(clk_get_parent(cvcdev->clk_cpu));
		if (target && parent_rate) {
			/*
			 * Round the divider UP so the throttled frequency never
			 * exceeds the requested target: e.g. CPU target 500M off
			 * an 800M parent has no exact integer divider, so we use
			 * /2 = 400M (<= target) rather than /1 = 800M. TPU targets
			 * (375M, 300M off 1500M) divide exactly, so this is a
			 * no-op for them.
			 */
			divider = DIV_ROUND_UP(parent_rate, target);
			if (!divider)
				divider = 1;

			cpu_div0 = ioremap(CLK_BASE + REG_DIV_AP_CPU_CLK_0, 4);
			cpu_div1 = ioremap(CLK_BASE + REG_DIV_AP_CPU_CLK_1, 4);
			if (!cpu_div0 || !cpu_div1) {
				dev_err(&cdev->device,
					"Failed to ioremap CPU div\n");
				ret = -ENOMEM;
				goto unmap_and_exit;
			}

			srcsel = readl(cpu_div0) & DIV_SRCSEL_MASK;
			writel((divider << DIV_DIVIDER_SHIFT) | srcsel |
				       DIV_USE_DIVIDER | DIV_CLK_EN,
			       cpu_div1);

			val &= ~(1 << CLK_SEL_CPU_BIT); /* DIV1: throttled */
			writel(val, sel);
		}
	}

	/*
	 * TPU is not the CPU clock, so writing its active divider is safe.
	 * Throttled states have distinct TPU frequencies, so program DIV1 to
	 * the target divider (copying DIV0's parent select) before selecting
	 * it. state 0 just selects DIV0 (boot max freq).
	 */
	if (state == 0) {
		val = readl(sel);
		val |= (1 << CLK_SEL_TPU_BIT); /* DIV0: max freq */
		writel(val, sel);
	} else {
		target = cvcdev->dev_freqs[state].tpu_freq;
		parent_rate = clk_get_rate(clk_get_parent(cvcdev->clk_tpu));
		if (target && parent_rate) {
			/*
			 * Round the divider UP so the throttled frequency never
			 * exceeds the requested target: e.g. CPU target 500M off
			 * an 800M parent has no exact integer divider, so we use
			 * /2 = 400M (<= target) rather than /1 = 800M. TPU targets
			 * (375M, 300M off 1500M) divide exactly, so this is a
			 * no-op for them.
			 */
			divider = DIV_ROUND_UP(parent_rate, target);
			if (!divider)
				divider = 1;

			tpu_div0 = ioremap(CLK_BASE + REG_DIV_TPU_CLK_TPU_0, 4);
			tpu_div1 = ioremap(CLK_BASE + REG_DIV_TPU_CLK_TPU_1, 4);
			if (!tpu_div0 || !tpu_div1) {
				dev_err(&cdev->device,
					"Failed to ioremap TPU div\n");
				ret = -ENOMEM;
				goto unmap_and_exit;
			}

			srcsel = readl(tpu_div0) & DIV_SRCSEL_MASK;
			writel((divider << DIV_DIVIDER_SHIFT) | srcsel |
				       DIV_USE_DIVIDER | DIV_CLK_EN,
			       tpu_div1);

			val = readl(sel);
			val &= ~(1 << CLK_SEL_TPU_BIT); /* DIV1: throttled */
			writel(val, sel);
		}
	}

	cvcdev->clk_state = state;

	/*
	 * We poked the divider/clk_sel registers directly (bypassing the CCF
	 * set_rate path on purpose, to avoid glitching the live CPU clock), so
	 * the framework's cached rate (core->rate) is now stale. debugfs
	 * clk_rate and clk_get_rate() return that cache without recalculating.
	 * Both clocks carry CLK_GET_RATE_NOCACHE, so a clk_get_rate() here
	 * forces __clk_recalc_rates() to re-read the registers and refresh the
	 * cache. This is a read-only recalc (no hardware write), so it cannot
	 * reintroduce a clock glitch. Without it, clk_rate would keep reporting
	 * the boot frequency even though the hardware is throttled.
	 */
	clk_get_rate(cvcdev->clk_cpu);
	clk_get_rate(cvcdev->clk_tpu);

unmap_and_exit:
	if (cpu_div0)
		iounmap(cpu_div0);
	if (cpu_div1)
		iounmap(cpu_div1);
	if (tpu_div0)
		iounmap(tpu_div0);
	if (tpu_div1)
		iounmap(tpu_div1);
	if (sel)
		iounmap(sel);
unlock_and_exit:
	mutex_unlock(&cvcdev->lock);
	return ret;
}

/* Bind clock callbacks to thermal cooling device ops */
static struct thermal_cooling_device_ops const cv184x_cooling_ops = {
	.get_max_state = cv184x_cooling_get_max_state,
	.get_cur_state = cv184x_cooling_get_cur_state,
	.set_cur_state = cv184x_cooling_set_cur_state,
};

static struct cv184x_cooling_device *
cv184x_cooling_device_register(struct device *dev)
{
	struct thermal_cooling_device *cdev;
	struct cv184x_cooling_device *cvcdev = NULL;
	struct device_node *np = dev->of_node;
	unsigned long clk_cpu_max_freq;
	unsigned long clk_tpu_max_freq;
	unsigned long j;
	int proplen;
	int i;

	cvcdev = devm_kzalloc(dev, sizeof(*cvcdev), GFP_KERNEL);
	if (!cvcdev)
		return ERR_PTR(-ENOMEM);

	mutex_init(&cvcdev->lock);

	/* get clk_cpu */
	cvcdev->clk_cpu = devm_clk_get(dev, "clk_cpu");
	if (IS_ERR(cvcdev->clk_cpu)) {
		dev_err(dev, "failed to get clk_cpu\n");
		return ERR_PTR(-EINVAL);
	}

	cvcdev->clk_tpu = devm_clk_get(dev, "clk_tpu");
	if (IS_ERR(cvcdev->clk_tpu)) {
		dev_err(dev, "failed to get clk_tpu\n");
		return ERR_PTR(-EINVAL);
	}

	/* get device frequency list from device tree */
	proplen = of_property_count_u32_elems(np, "dev-freqs");
	dev_info(dev, "elems of dev-freqs=%d\n", proplen);

	if (proplen < 0 || proplen % 2) {
		dev_info(dev, "No 'dev-freqs' property found, use default value\n");

		cvcdev->dev_freqs = devm_kmemdup(dev, &default_dev_freqs, sizeof(default_dev_freqs), GFP_KERNEL);
		if (!cvcdev->dev_freqs)
			return ERR_PTR(-ENOMEM);

		cvcdev->max_clk_state = ARRAY_SIZE(default_dev_freqs) - 1;
	} else {
		cvcdev->dev_freqs = devm_kzalloc(dev, sizeof(struct dev_freq) * (proplen / 2), GFP_KERNEL);

		if (!cvcdev->dev_freqs)
			return ERR_PTR(-ENOMEM);

		for (i = 0; i < proplen / 2; i++) {
			of_property_read_u32_index(np, "dev-freqs", i * 2,
						   (u32 *)&cvcdev->dev_freqs[i].cpu_freq);
			of_property_read_u32_index(np, "dev-freqs", i * 2 + 1,
						   (u32 *)&cvcdev->dev_freqs[i].tpu_freq);
		}

		cvcdev->max_clk_state = (proplen / 2) - 1;
	}

	/* Get the cpu/tpu original clk freq as max freq */
	clk_cpu_max_freq = clk_get_rate(cvcdev->clk_cpu);
	clk_tpu_max_freq = clk_get_rate(cvcdev->clk_tpu);

	/* if od */
	if ((clk_cpu_max_freq == 1050000000 && clk_tpu_max_freq == 700000000) ||
	    (clk_cpu_max_freq == 1000000000 && clk_tpu_max_freq == 700000000)) {
		cvcdev->dev_freqs = devm_kmemdup(dev, &default_dev_freqs_od, sizeof(default_dev_freqs_od), GFP_KERNEL);
		if (!cvcdev->dev_freqs)
			return ERR_PTR(-ENOMEM);
	}

	/* Check if the cpu/tpu clk freq exceeds max freq */
	for (j = 0; j <= cvcdev->max_clk_state; j++) {
		if (cvcdev->dev_freqs[j].cpu_freq > clk_cpu_max_freq) {
			dev_info(dev, "dev_freqs[%ld].cpu_freq=%ld exceeds max_freq=%ld\n",
				 j, cvcdev->dev_freqs[j].cpu_freq, clk_cpu_max_freq);
			cvcdev->dev_freqs[j].cpu_freq = clk_cpu_max_freq;
		}

		if (cvcdev->dev_freqs[j].tpu_freq > clk_tpu_max_freq) {
			dev_info(dev, "dev_freqs[%ld].tpu_freq=%ld exceeds max_freq=%ld\n",
				 j, cvcdev->dev_freqs[j].tpu_freq, clk_tpu_max_freq);
			cvcdev->dev_freqs[j].tpu_freq = clk_tpu_max_freq;
		}

		dev_info(dev, "dev_freqs[%ld]: %ld %ld\n",
			 j, cvcdev->dev_freqs[j].cpu_freq, cvcdev->dev_freqs[j].tpu_freq);
	}

	cvcdev->clk_state = 0;

	cdev = thermal_of_cooling_device_register(
		dev->of_node, "cv184x_cooling", cvcdev, &cv184x_cooling_ops);
	if (IS_ERR(cdev))
		return ERR_PTR(-EINVAL);

	cvcdev->cdev = cdev;

	return cvcdev;
}

static void cv184x_cooling_device_unregister(struct cv184x_cooling_device
						 *cvcdev)
{
	thermal_cooling_device_unregister(cvcdev->cdev);
}

static int cv184x_cooling_probe(struct platform_device *pdev)
{
	struct cv184x_cooling_device *cvcdev;

	cvcdev = cv184x_cooling_device_register(&pdev->dev);
	if (IS_ERR(cvcdev)) {
		int ret = PTR_ERR(cvcdev);

		if (ret != -EPROBE_DEFER)
			dev_err(&pdev->dev, "Failed to register cooling device %d\n", ret);

		return ret;
	}

	platform_set_drvdata(pdev, cvcdev);
	dev_info(&pdev->dev, "Cooling device registered: %s\n", cvcdev->cdev->type);

	return 0;
}

static int cv184x_cooling_remove(struct platform_device *pdev)
{
	struct cv184x_cooling_device *cvcdev = platform_get_drvdata(pdev);

	if (!IS_ERR(cvcdev))
		cv184x_cooling_device_unregister(cvcdev);

	return 0;
}

static const struct of_device_id cv184x_cooling_match[] = {
	{.compatible = "cvitek,cv184x-cooling"},
	{},
};
MODULE_DEVICE_TABLE(of, cv184x_cooling_match);

static struct platform_driver cv184x_cooling_driver = {
	.driver = {
		.name = "cv184x-cooling",
		.of_match_table = of_match_ptr(cv184x_cooling_match),
	},
	.probe = cv184x_cooling_probe,
	.remove = cv184x_cooling_remove,
};

module_platform_driver(cv184x_cooling_driver);

MODULE_AUTHOR("fisher.cheng@cvitek.com");
MODULE_DESCRIPTION("cv184x cooling driver");
MODULE_LICENSE("GPL");
