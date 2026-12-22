// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2014 Samsung Electronics Co., Ltd.
 * Author: Tomasz Figa <t.figa@samsung.com>
 *
 * Clock driver for Exynos clock output
 */

#include <linux/slab.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/module.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_device.h>
#include <linux/platform_device.h>
#include <linux/pm.h>

#define DRV_NAME			"exynos-clkout"

#define EXYNOS_CLKOUT_NR_CLKS		2
#define EXYNOS_CLKOUT_PARENTS		32

#define EXYNOS_PMU_DEBUG_REG		0xa00
#define EXYNOS_CLKOUT_DISABLE_SHIFT	0
#define EXYNOS_CLKOUT_MUX_SHIFT		8
#define EXYNOS4_CLKOUT_MUX_MASK		0xf
#define EXYNOS5_CLKOUT_MUX_MASK		0x1f
/* CLKOUT1 of Exynos9810, wired to the NFC controller on Galaxy S9 */
#define EXYNOS9810_CLKOUT1_REG		0xa0c
/*
 * CLKOUT0 of the same SoC, wired to the audio codec as its master clock. The
 * oscillator is source 1 on this output and source 0 on CLKOUT1.
 */
#define EXYNOS9810_CLKOUT0_REG		0xa00
#define EXYNOS9810_CLKOUT0_TCXO		1
#define EXYNOS9810_CLKOUT_MUX_MASK	0x3f

struct exynos_clkout {
	struct clk_gate gate;
	struct clk_mux mux;
	struct clk_gate aux_gate;
	struct clk_mux aux_mux;
	spinlock_t slock;
	void __iomem *reg;
	struct device_node *np;
	u32 pmu_debug_save;
	u32 reg_offset;
	u32 aux_reg_offset;
	u32 aux_save;
	struct clk_hw_onecell_data data;
};

struct exynos_clkout_variant {
	u32 mux_mask;
	u32 reg;	/* offset in the PMU, 0: EXYNOS_PMU_DEBUG_REG */
	u32 aux_reg;	/* offset of a second output, 0: there is none */
	u32 aux_sel;	/* source the second output is set to */
};

static const struct exynos_clkout_variant exynos_clkout_exynos4 = {
	.mux_mask	= EXYNOS4_CLKOUT_MUX_MASK,
};

static const struct exynos_clkout_variant exynos_clkout_exynos5 = {
	.mux_mask	= EXYNOS5_CLKOUT_MUX_MASK,
};

static const struct exynos_clkout_variant exynos_clkout_exynos9810 = {
	.mux_mask	= EXYNOS9810_CLKOUT_MUX_MASK,
	.reg		= EXYNOS9810_CLKOUT1_REG,
	.aux_reg	= EXYNOS9810_CLKOUT0_REG,
	.aux_sel	= EXYNOS9810_CLKOUT0_TCXO,
};

static const struct of_device_id exynos_clkout_ids[] = {
	{
		.compatible = "samsung,exynos3250-pmu",
		.data = &exynos_clkout_exynos4,
	}, {
		.compatible = "samsung,exynos4210-pmu",
		.data = &exynos_clkout_exynos4,
	}, {
		.compatible = "samsung,exynos4212-pmu",
		.data = &exynos_clkout_exynos4,
	}, {
		.compatible = "samsung,exynos4412-pmu",
		.data = &exynos_clkout_exynos4,
	}, {
		.compatible = "samsung,exynos5250-pmu",
		.data = &exynos_clkout_exynos5,
	}, {
		.compatible = "samsung,exynos5410-pmu",
		.data = &exynos_clkout_exynos5,
	}, {
		.compatible = "samsung,exynos5420-pmu",
		.data = &exynos_clkout_exynos5,
	}, {
		.compatible = "samsung,exynos5433-pmu",
		.data = &exynos_clkout_exynos5,
	}, {
		.compatible = "samsung,exynos9810-pmu",
		.data = &exynos_clkout_exynos9810,
	}, { }
};

/*
 * Device will be instantiated as child of PMU device without its own
 * device node.  Therefore match compatibles against parent.
 */
static const struct exynos_clkout_variant *
exynos_clkout_match_parent_dev(struct device *dev)
{
	const struct of_device_id *match;

	if (!dev->parent) {
		dev_err(dev, "not instantiated from MFD\n");
		return ERR_PTR(-EINVAL);
	}

	/*
	 * 'exynos_clkout_ids' arrays is not the ids array matched by
	 * the dev->parent driver, so of_device_get_match_data() or
	 * device_get_match_data() cannot be used here.
	 */
	match = of_match_device(exynos_clkout_ids, dev->parent);
	if (!match) {
		dev_err(dev, "cannot match parent device\n");
		return ERR_PTR(-EINVAL);
	}
	return match->data;
}

static int exynos_clkout_probe(struct platform_device *pdev)
{
	const char *parent_names[EXYNOS_CLKOUT_PARENTS];
	struct clk *parents[EXYNOS_CLKOUT_PARENTS];
	const struct exynos_clkout_variant *variant;
	struct exynos_clkout *clkout;
	int parent_count, ret, i;

	clkout = devm_kzalloc(&pdev->dev,
			      struct_size(clkout, data.hws, EXYNOS_CLKOUT_NR_CLKS),
			      GFP_KERNEL);
	if (!clkout)
		return -ENOMEM;

	variant = exynos_clkout_match_parent_dev(&pdev->dev);
	if (IS_ERR(variant))
		return PTR_ERR(variant);

	clkout->reg_offset = variant->reg ?: EXYNOS_PMU_DEBUG_REG;
	clkout->aux_reg_offset = variant->aux_reg;

	clkout->np = pdev->dev.of_node;
	if (!clkout->np) {
		/*
		 * pdev->dev.parent was checked by exynos_clkout_match_parent_dev()
		 * so it is not NULL.
		 */
		clkout->np = pdev->dev.parent->of_node;
	}

	platform_set_drvdata(pdev, clkout);

	spin_lock_init(&clkout->slock);

	parent_count = 0;
	for (i = 0; i < EXYNOS_CLKOUT_PARENTS; ++i) {
		char name[] = "clkoutXX";

		snprintf(name, sizeof(name), "clkout%d", i);
		parents[i] = of_clk_get_by_name(clkout->np, name);
		if (IS_ERR(parents[i])) {
			parent_names[i] = "none";
			continue;
		}

		parent_names[i] = __clk_get_name(parents[i]);
		parent_count = i + 1;
	}

	if (!parent_count)
		return -EINVAL;

	clkout->reg = of_iomap(clkout->np, 0);
	if (!clkout->reg) {
		ret = -ENODEV;
		goto clks_put;
	}

	clkout->gate.reg = clkout->reg + clkout->reg_offset;
	clkout->gate.bit_idx = EXYNOS_CLKOUT_DISABLE_SHIFT;
	clkout->gate.flags = CLK_GATE_SET_TO_DISABLE;
	clkout->gate.lock = &clkout->slock;

	clkout->mux.reg = clkout->reg + clkout->reg_offset;
	clkout->mux.mask = variant->mux_mask;
	clkout->mux.shift = EXYNOS_CLKOUT_MUX_SHIFT;
	clkout->mux.lock = &clkout->slock;

	clkout->data.num = clkout->aux_reg_offset ? EXYNOS_CLKOUT_NR_CLKS : 1;
	clkout->data.hws[0] = clk_hw_register_composite(NULL, "clkout",
				parent_names, parent_count, &clkout->mux.hw,
				&clk_mux_ops, NULL, NULL, &clkout->gate.hw,
				&clk_gate_ops, CLK_SET_RATE_PARENT
				| CLK_SET_RATE_NO_REPARENT);
	if (IS_ERR(clkout->data.hws[0])) {
		ret = PTR_ERR(clkout->data.hws[0]);
		goto err_unmap;
	}

	if (clkout->aux_reg_offset) {
		void __iomem *reg = clkout->reg + clkout->aux_reg_offset;
		u32 val;

		val = readl(reg);
		val &= ~(variant->mux_mask << EXYNOS_CLKOUT_MUX_SHIFT);
		val |= variant->aux_sel << EXYNOS_CLKOUT_MUX_SHIFT;
		writel(val, reg);

		clkout->aux_gate = clkout->gate;
		clkout->aux_gate.reg = reg;
		clkout->aux_mux = clkout->mux;
		clkout->aux_mux.reg = reg;

		clkout->data.hws[1] = clk_hw_register_composite(NULL, "clkout_aux",
					parent_names, parent_count,
					&clkout->aux_mux.hw, &clk_mux_ops,
					NULL, NULL, &clkout->aux_gate.hw,
					&clk_gate_ops, CLK_SET_RATE_PARENT
					| CLK_SET_RATE_NO_REPARENT);
		if (IS_ERR(clkout->data.hws[1])) {
			ret = PTR_ERR(clkout->data.hws[1]);
			goto err_clk_unreg;
		}
	}

	ret = of_clk_add_hw_provider(clkout->np, of_clk_hw_onecell_get, &clkout->data);
	if (ret)
		goto err_aux_unreg;

	return 0;

err_aux_unreg:
	if (clkout->aux_reg_offset)
		clk_hw_unregister(clkout->data.hws[1]);
err_clk_unreg:
	clk_hw_unregister(clkout->data.hws[0]);
err_unmap:
	iounmap(clkout->reg);
clks_put:
	for (i = 0; i < EXYNOS_CLKOUT_PARENTS; ++i)
		if (!IS_ERR(parents[i]))
			clk_put(parents[i]);

	dev_err(&pdev->dev, "failed to register clkout clock\n");

	return ret;
}

static void exynos_clkout_remove(struct platform_device *pdev)
{
	struct exynos_clkout *clkout = platform_get_drvdata(pdev);

	of_clk_del_provider(clkout->np);
	if (clkout->aux_reg_offset)
		clk_hw_unregister(clkout->data.hws[1]);
	clk_hw_unregister(clkout->data.hws[0]);
	iounmap(clkout->reg);
}

static int __maybe_unused exynos_clkout_suspend(struct device *dev)
{
	struct exynos_clkout *clkout = dev_get_drvdata(dev);

	clkout->pmu_debug_save = readl(clkout->reg + clkout->reg_offset);
	if (clkout->aux_reg_offset)
		clkout->aux_save = readl(clkout->reg + clkout->aux_reg_offset);

	return 0;
}

static int __maybe_unused exynos_clkout_resume(struct device *dev)
{
	struct exynos_clkout *clkout = dev_get_drvdata(dev);

	writel(clkout->pmu_debug_save, clkout->reg + clkout->reg_offset);
	if (clkout->aux_reg_offset)
		writel(clkout->aux_save, clkout->reg + clkout->aux_reg_offset);

	return 0;
}

static SIMPLE_DEV_PM_OPS(exynos_clkout_pm_ops, exynos_clkout_suspend,
			 exynos_clkout_resume);

static struct platform_driver exynos_clkout_driver = {
	.driver = {
		.name = DRV_NAME,
		.pm = &exynos_clkout_pm_ops,
	},
	.probe = exynos_clkout_probe,
	.remove = exynos_clkout_remove,
};
module_platform_driver(exynos_clkout_driver);

MODULE_AUTHOR("Krzysztof Kozlowski <krzk@kernel.org>");
MODULE_AUTHOR("Tomasz Figa <tomasz.figa@gmail.com>");
MODULE_DESCRIPTION("Samsung Exynos clock output driver");
MODULE_ALIAS("platform:" DRV_NAME);
MODULE_LICENSE("GPL");
