// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos9810 modem (CP) power and reset control
 *
 * The CP is powered, held in reset and released through a handful of PMU
 * registers. CP_CTRL_NS and CP_CTRL_S are owned by the secure monitor on this
 * SoC (the bootloader enables CP secure boot) and are read and written
 * through SMC; every other register is accessed directly in the PMU.
 *
 * The sequences are the ones of the Samsung CAL (pmucal_cp_exynos9810.h) and
 * of the 4.9 pmucal_cp.c / pmu-cp.c. The CAL also waits for a GIC pending bit
 * at the end of init and release; that is a side effect of the interrupt
 * controller and not part of the CP power sequencing, so it is not waited for.
 */

#include <linux/arm-smccc.h>
#include <linux/bits.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/export.h>
#include <linux/init.h>
#include <linux/mfd/syscon.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/soc/samsung/exynos9810-cp.h>

/* PMU registers */
#define PMU_CP_CTRL_NS			0x0030
#define PMU_CP_CTRL_S			0x0034
#define PMU_CENTRAL_SEQ_CP_CONFIG	0x0280
#define PMU_CENTRAL_SEQ_CP_STATUS	0x0284
#define PMU_RESET_SEQUENCER_STATUS	0x0504
#define PMU_RESET_AHEAD_CP_SYS_PWR	0x1320
#define PMU_CLEANY_BUS_CP_SYS_PWR	0x1324
#define PMU_LOGIC_RESET_CP_SYS_PWR	0x1328
#define PMU_TCXO_GATE_CP_SYS_PWR	0x132c
#define PMU_CP_DISABLE_ISO_SYS_PWR	0x1330
#define PMU_CP_RESET_ISO_SYS_PWR	0x1334
#define PMU_CP_DUMP_PC_SYS_PWR		0x1338

/* CP_CTRL_NS */
#define CP_PWRON			BIT(1)
#define CP_RESET_SET			BIT(2)
#define CP_ACTIVE_REQ_CLR		BIT(6)
#define CP_RESET_REQ_CLR		BIT(8)
#define CP_DUMP_PC_NO_PG		BIT(17)
/* CP_CTRL_S */
#define CP_START			BIT(3)

#define CENTRAL_SEQ_CP_STATUS_MASK	GENMASK(23, 16)
#define RESET_SEQ_STATUS_MASK		GENMASK(2, 0)
#define CP_SEQ_STATUS_RESET		0x80
#define CP_SEQ_STATUS_RUNNING		0x00
#define RESET_SEQ_STATUS_CP_ON		0x5

/* secure monitor commands for the CP_CTRL registers */
#define SMC_READ_CTRL			0x3
#define SMC_WRITE_CTRL			0x4
#define SMC_CTRL_S			0
#define SMC_CTRL_NS			1

struct exynos9810_cp {
	struct regmap *pmu;
	struct mutex lock;
};

static struct exynos9810_cp *cp;

int exynos9810_cp_smc(unsigned long cmd, unsigned long a1, unsigned long a2,
		      unsigned long a3)
{
	struct arm_smccc_res res;

	arm_smccc_smc(cmd, a1, a2, a3, 0, 0, 0, 0, &res);

	return (int)res.a0;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_smc);

/* CP_CTRL_S/NS are 32 bit but are read by the monitor in two 16 bit halves */
static int cp_ctrl_read(u32 which, u32 *val)
{
	u32 half[2];
	int i, ret;

	for (i = 0; i < 2; i++) {
		ret = exynos9810_cp_smc(EXYNOS9810_CP_SMC_ID, SMC_READ_CTRL, i,
					which);
		if (ret & 0xffff) {
			pr_err("exynos9810-cp: CP_CTRL read failed: %d\n",
			       ret & 0xffff);
			return -EIO;
		}
		half[i] = (u32)ret >> 16;
	}

	*val = half[1] << 16 | half[0];
	return 0;
}

static int cp_ctrl_update(u32 which, u32 mask, u32 val)
{
	u32 cur;
	int ret;

	ret = cp_ctrl_read(which, &cur);
	if (ret)
		return ret;

	cur = (cur & ~mask) | val;
	ret = exynos9810_cp_smc(EXYNOS9810_CP_SMC_ID, SMC_WRITE_CTRL, cur, which);
	if (ret > 0) {
		pr_err("exynos9810-cp: CP_CTRL write failed: %d\n", ret);
		return -EIO;
	}

	return 0;
}

static int cp_wait(unsigned int reg, u32 mask, u32 val)
{
	u32 v;
	int i, ret;

	for (i = 0; i < 1000; i++) {
		ret = regmap_read(cp->pmu, reg, &v);
		if (ret)
			return ret;
		if ((v & mask) == val)
			return 0;
		udelay(1);
	}

	pr_err("exynos9810-cp: timeout waiting for %#x (%#x, want %#x)\n",
	       reg, v & mask, val);
	return -ETIMEDOUT;
}

static int cp_check(void)
{
	return cp ? 0 : -ENODEV;
}

/* Power the CP block on and start the reset sequencer. */
int exynos9810_cp_init(void)
{
	int ret = cp_check();

	if (ret)
		return ret;

	mutex_lock(&cp->lock);
	ret = cp_ctrl_update(SMC_CTRL_NS, CP_PWRON, CP_PWRON);
	if (!ret)
		ret = cp_ctrl_update(SMC_CTRL_S, CP_START, CP_START);
	if (!ret) {
		udelay(0x400);
		ret = cp_wait(PMU_RESET_SEQUENCER_STATUS, RESET_SEQ_STATUS_MASK,
			      RESET_SEQ_STATUS_CP_ON);
	}
	mutex_unlock(&cp->lock);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_init);

/* 1 when the CP is powered on, 0 when not, <0 on error. */
int exynos9810_cp_status(void)
{
	u32 v;
	int ret = cp_check();

	if (ret)
		return ret;

	ret = regmap_read(cp->pmu, PMU_RESET_SEQUENCER_STATUS, &v);
	if (ret)
		return ret;

	return (v & RESET_SEQ_STATUS_MASK) == RESET_SEQ_STATUS_CP_ON;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_status);

int exynos9810_cp_reset_assert(void)
{
	static const struct {
		unsigned int reg;
		u32 mask;
		u32 val;
	} seq[] = {
		{ PMU_RESET_AHEAD_CP_SYS_PWR,	GENMASK(1, 0),	0 },
		{ PMU_CLEANY_BUS_CP_SYS_PWR,	BIT(0),		0 },
		{ PMU_LOGIC_RESET_CP_SYS_PWR,	GENMASK(1, 0),	0 },
		{ PMU_TCXO_GATE_CP_SYS_PWR,	BIT(0),		0 },
		{ PMU_CP_DISABLE_ISO_SYS_PWR,	BIT(0),		BIT(0) },
		{ PMU_CP_RESET_ISO_SYS_PWR,	BIT(0),		0 },
		{ PMU_CP_DUMP_PC_SYS_PWR,	BIT(0),		0 },
	};
	int i, ret = cp_check();

	if (ret)
		return ret;

	mutex_lock(&cp->lock);

	for (i = 0; i < ARRAY_SIZE(seq); i++) {
		ret = regmap_update_bits(cp->pmu, seq[i].reg, seq[i].mask,
					 seq[i].val);
		if (ret)
			goto out;
	}

	ret = cp_ctrl_update(SMC_CTRL_NS, CP_RESET_SET, CP_RESET_SET);
	if (ret)
		goto out;

	ret = regmap_update_bits(cp->pmu, PMU_CENTRAL_SEQ_CP_CONFIG, BIT(16), 0);
	if (ret)
		goto out;

	udelay(0x400);
	ret = cp_wait(PMU_CENTRAL_SEQ_CP_STATUS, CENTRAL_SEQ_CP_STATUS_MASK,
		      CP_SEQ_STATUS_RESET << 16);
out:
	mutex_unlock(&cp->lock);
	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_reset_assert);

int exynos9810_cp_reset_release(void)
{
	int ret = cp_check();

	if (ret)
		return ret;

	mutex_lock(&cp->lock);
	ret = cp_ctrl_update(SMC_CTRL_S, CP_START, CP_START);
	if (!ret)
		ret = cp_wait(PMU_CENTRAL_SEQ_CP_STATUS,
			      CENTRAL_SEQ_CP_STATUS_MASK,
			      CP_SEQ_STATUS_RUNNING << 16);
	mutex_unlock(&cp->lock);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_reset_release);

static int cp_ns_set(u32 bit)
{
	int ret = cp_check();

	if (ret)
		return ret;

	mutex_lock(&cp->lock);
	ret = cp_ctrl_update(SMC_CTRL_NS, bit, bit);
	mutex_unlock(&cp->lock);

	return ret;
}

int exynos9810_cp_active_clear(void)
{
	return cp_ns_set(CP_ACTIVE_REQ_CLR);
}
EXPORT_SYMBOL_GPL(exynos9810_cp_active_clear);

int exynos9810_cp_reset_req_clear(void)
{
	return cp_ns_set(CP_RESET_REQ_CLR);
}
EXPORT_SYMBOL_GPL(exynos9810_cp_reset_req_clear);

int exynos9810_cp_enable_dump_pc_no_pg(void)
{
	return cp_ns_set(CP_DUMP_PC_NO_PG);
}
EXPORT_SYMBOL_GPL(exynos9810_cp_enable_dump_pc_no_pg);

int exynos9810_cp_disable_dump_pc_no_pg(void)
{
	int ret = cp_check();

	if (ret)
		return ret;

	mutex_lock(&cp->lock);
	ret = cp_ctrl_update(SMC_CTRL_NS, CP_DUMP_PC_NO_PG, 0);
	mutex_unlock(&cp->lock);

	return ret;
}
EXPORT_SYMBOL_GPL(exynos9810_cp_disable_dump_pc_no_pg);

static int exynos9810_cp_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct exynos9810_cp *c;

	c = devm_kzalloc(dev, sizeof(*c), GFP_KERNEL);
	if (!c)
		return -ENOMEM;

	c->pmu = syscon_regmap_lookup_by_phandle(dev->of_node,
						 "samsung,pmu-syscon");
	if (IS_ERR(c->pmu))
		return dev_err_probe(dev, PTR_ERR(c->pmu),
				     "failed to get the PMU\n");

	mutex_init(&c->lock);
	cp = c;

	return 0;
}

static const struct of_device_id exynos9810_cp_of_match[] = {
	{ .compatible = "samsung,exynos9810-cp-ctrl" },
	{ }
};
MODULE_DEVICE_TABLE(of, exynos9810_cp_of_match);

static struct platform_driver exynos9810_cp_driver = {
	.probe = exynos9810_cp_probe,
	.driver = {
		.name = "exynos9810-cp-ctrl",
		.of_match_table = exynos9810_cp_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(exynos9810_cp_driver);
