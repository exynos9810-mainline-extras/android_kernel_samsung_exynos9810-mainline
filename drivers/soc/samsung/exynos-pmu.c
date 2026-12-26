// SPDX-License-Identifier: GPL-2.0
//
// Copyright (c) 2011-2014 Samsung Electronics Co., Ltd.
//		http://www.samsung.com/
//
// Exynos - CPU PMU(Power Management Unit) support

#include <linux/array_size.h>
#include <linux/bitmap.h>
#include <linux/cpuhotplug.h>
#include <linux/cpu_pm.h>
#include <linux/cpumask.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/init.h>
#include <linux/mfd/core.h>
#include <linux/mfd/syscon.h>
#include <linux/mutex.h>
#include <linux/of_platform.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/reboot.h>
#include <linux/percpu.h>
#include <linux/regmap.h>
#include <linux/smp.h>
#include <linux/spinlock.h>
#include <linux/suspend.h>

#include <linux/soc/samsung/exynos-regs-pmu.h>
#include <linux/soc/samsung/exynos-pmu.h>

#include <asm/smp_plat.h>

#include "exynos-pmu.h"

#define EXYNOS9810_PMU_CPU_INFORM_BASE		0x0860
#define EXYNOS9810_PMU_CPU_INFORM_STRIDE	0x0004
#define EXYNOS9810_CPU_INFORM_C2		0x00000001
#define EXYNOS9810_CPU_INFORM_CPD		0x00000002
#define EXYNOS9810_CPU_INFORM_SICD		0x00000003
#define EXYNOS9810_PMU_IDLE_IP_MASK(i)		(0x03f0 + 4 * (i))
#define EXYNOS9810_PMU_WAKEUP_MASK		0x0610
#define EXYNOS9810_PMU_WAKEUP_MASK2		0x0614
#define EXYNOS9810_PMU_WAKEUP_MASK3		0x0618
#define EXYNOS9810_PMU_WAKEUP_MASK4		0x0644
#define EXYNOS9810_PMU_CPUCL1_NONCPU_STATUS	0x2044

/* PSCI power states without the "powerdown" type bit; both lose the context */
#define EXYNOS9810_PSCI_SICD			0x00000001
#define EXYNOS9810_PSCI_CPD			0x01000000

/* Interrupt mask of the APM2AP mailbox, this bit announces a cluster power-off */
#define EXYNOS9810_MBOX_INTMR0			0x0010
#define EXYNOS9810_MBOX_CLUSTER_OFF		BIT(24)

#define EXYNOS9810_PMU_EVENT_ENABLE_GRP2		0x7f08
/* Power state of the CPUCL1 (Mongoose) cores, 0 when off */
#define EXYNOS9810_PMU_CPUCL1_CPU0_STATUS	0x2004
#define EXYNOS9810_PMU_CPU_STATUS_STRIDE	0x0008
#define EXYNOS9810_PMU_CPU_STATUS_ON		0xf
#define EXYNOS9810_GRP1_INTR_BID_UPEND		0x0108
#define EXYNOS9810_GRP1_INTR_BID_CLEAR		0x010c
#define EXYNOS9810_GRP2_INTR_BID_ENABLE		0x0200
#define EXYNOS9810_GRP2_INTR_BID_UPEND		0x0208
#define EXYNOS9810_GRP2_INTR_BID_CLEAR		0x020c

struct exynos_pmu_context {
	struct device *dev;
	const struct exynos_pmu_data *pmu_data;
	struct regmap *pmureg;
	struct regmap *pmuintrgen;
	/*
	 * Serialization lock for CPU hot plug and cpuidle ACPM hint
	 * programming. Also protects in_cpuhp, sys_insuspend & sys_inreboot
	 * flags.
	 */
	raw_spinlock_t cpupm_lock;
	unsigned long *in_cpuhp;
	bool sys_insuspend;
	bool sys_inreboot;
	int cpuhp_prepare_state;
	int cpuhp_online_state;
	/* Serializes Exynos9810 ACPM handshake register updates. */
	struct mutex exynos9810_cpu_lock;
	unsigned long *exynos9810_cpu_ready;
	int exynos9810_prepare_state;
	int exynos9810_online_state;
};

void __iomem *pmu_base_addr;
static struct exynos_pmu_context *pmu_context;
/* forward declaration */
static struct platform_driver exynos_pmu_driver;

void pmu_raw_writel(u32 val, u32 offset)
{
	writel_relaxed(val, pmu_base_addr + offset);
}

u32 pmu_raw_readl(u32 offset)
{
	return readl_relaxed(pmu_base_addr + offset);
}

void exynos_sys_powerdown_conf(enum sys_powerdown mode)
{
	unsigned int i;
	const struct exynos_pmu_data *pmu_data;

	if (!pmu_context || !pmu_context->pmu_data)
		return;

	pmu_data = pmu_context->pmu_data;

	if (pmu_data->powerdown_conf)
		pmu_data->powerdown_conf(mode);

	if (pmu_data->pmu_config) {
		for (i = 0; (pmu_data->pmu_config[i].offset != PMU_TABLE_END); i++)
			pmu_raw_writel(pmu_data->pmu_config[i].val[mode],
					pmu_data->pmu_config[i].offset);
	}

	if (pmu_data->powerdown_conf_extra)
		pmu_data->powerdown_conf_extra(mode);

	if (pmu_data->pmu_config_extra) {
		for (i = 0; pmu_data->pmu_config_extra[i].offset != PMU_TABLE_END; i++)
			pmu_raw_writel(pmu_data->pmu_config_extra[i].val[mode],
				       pmu_data->pmu_config_extra[i].offset);
	}
}

/*
 * Split the data between ARM architectures because it is relatively big
 * and useless on other arch.
 */
#ifdef CONFIG_EXYNOS_PMU_ARM_DRIVERS
#define exynos_pmu_data_arm_ptr(data)	(&data)
#else
#define exynos_pmu_data_arm_ptr(data)	NULL
#endif

static const struct regmap_config regmap_smccfg = {
	.name = "pmu_regs",
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.fast_io = true,
	.use_single_read = true,
	.use_single_write = true,
	.reg_read = tensor_sec_reg_read,
	.reg_write = tensor_sec_reg_write,
	.reg_update_bits = tensor_sec_update_bits,
	.use_raw_spinlock = true,
};

static const struct regmap_config regmap_pmu_intr = {
	.name = "pmu_intr_gen",
	.reg_bits = 32,
	.reg_stride = 4,
	.val_bits = 32,
	.use_raw_spinlock = true,
};

/*
 * PMU platform driver and devicetree bindings.
 */
static const struct of_device_id exynos_pmu_of_device_ids[] = {
	{
		.compatible = "google,gs101-pmu",
		.data = &gs101_pmu_data,
	}, {
		.compatible = "samsung,exynos3250-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos3250_pmu_data),
	}, {
		.compatible = "samsung,exynos4210-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos4210_pmu_data),
	}, {
		.compatible = "samsung,exynos4212-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos4212_pmu_data),
	}, {
		.compatible = "samsung,exynos4412-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos4412_pmu_data),
	}, {
		.compatible = "samsung,exynos5250-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos5250_pmu_data),
	}, {
		.compatible = "samsung,exynos5410-pmu",
	}, {
		.compatible = "samsung,exynos5420-pmu",
		.data = exynos_pmu_data_arm_ptr(exynos5420_pmu_data),
	}, {
		.compatible = "samsung,exynos5433-pmu",
	}, {
		.compatible = "samsung,exynos7-pmu",
	}, {
		.compatible = "samsung,exynos850-pmu",
	},
	{ /*sentinel*/ },
};

static const struct mfd_cell exynos_pmu_devs[] = {
	{ .name = "exynos-clkout", },
};

/**
 * exynos_get_pmu_regmap() - Obtain pmureg regmap
 *
 * Find the pmureg regmap previously configured in probe() and return regmap
 * pointer.
 *
 * Return: A pointer to regmap if found or ERR_PTR error value.
 */
struct regmap *exynos_get_pmu_regmap(void)
{
	struct device_node *np __free(device_node) =
		of_find_matching_node(NULL, exynos_pmu_of_device_ids);
	if (np)
		return exynos_get_pmu_regmap_by_phandle(np, NULL);
	return ERR_PTR(-ENODEV);
}
EXPORT_SYMBOL_GPL(exynos_get_pmu_regmap);

/**
 * exynos_get_pmu_regmap_by_phandle() - Obtain pmureg regmap via phandle
 * @np: Device node holding PMU phandle property
 * @propname: Name of property holding phandle value
 *
 * Find the pmureg regmap previously configured in probe() and return regmap
 * pointer.
 *
 * Return: A pointer to regmap if found or ERR_PTR error value.
 */
struct regmap *exynos_get_pmu_regmap_by_phandle(struct device_node *np,
						const char *propname)
{
	struct device_node *pmu_np;
	struct device *dev;

	if (propname)
		pmu_np = of_parse_phandle(np, propname, 0);
	else
		pmu_np = np;

	if (!pmu_np)
		return ERR_PTR(-ENODEV);

	/*
	 * Determine if exynos-pmu device has probed and therefore regmap
	 * has been created and can be returned to the caller. Otherwise we
	 * return -EPROBE_DEFER.
	 */
	dev = driver_find_device_by_of_node(&exynos_pmu_driver.driver,
					    (void *)pmu_np);

	if (propname)
		of_node_put(pmu_np);

	if (!dev)
		return ERR_PTR(-EPROBE_DEFER);

	put_device(dev);

	return syscon_node_to_regmap(pmu_np);
}
EXPORT_SYMBOL_GPL(exynos_get_pmu_regmap_by_phandle);

#ifdef CONFIG_EXYNOS9810_MONGOOSE_CPUS
struct exynos9810_cpu_reg_update {
	unsigned int reg;
	unsigned int mask;
	unsigned int value;
};

static const struct exynos9810_cpu_reg_update
exynos9810_pmu_cpu_defaults[] = {
	{ 0x1088, GENMASK(31, 24), 0x8d << 24 },
	{ 0x2114, GENMASK(1, 0), 2 },
	{ 0x2180, GENMASK(1, 0), 2 },
	{ 0x21ec, GENMASK(1, 0), 2 },
	{ 0x2258, GENMASK(1, 0), 2 },
	{ 0x2384, GENMASK(1, 0), 2 },
	{ 0x23c8, GENMASK(1, 0), 2 },
	{ 0x2418, GENMASK(1, 0), 2 },
	{ 0x2468, GENMASK(1, 0), 2 },
	{ 0x24b8, GENMASK(1, 0), 2 },
	{ 0x25a0, GENMASK(1, 0), 2 },
};

static const struct exynos9810_cpu_reg_update
exynos9810_core_cmu_defaults[] = {
	{ 0x0850, BIT(0), BIT(0) },
	{ 0x0820, U32_MAX, 1 },
};

static const struct exynos9810_cpu_reg_update
exynos9810_cpucl0_cmu_defaults[] = {
	{ 0x0850, GENMASK(6, 0), 1 },
	{ 0x0840, BIT(0), BIT(0) },
	{ 0x0834, U32_MAX, 1 },
	{ 0x0820, U32_MAX, U32_MAX },
};

static const struct exynos9810_cpu_reg_update
exynos9810_cpucl1_cmu_defaults[] = {
	{ 0x0850, GENMASK(6, 0), 0 },
	{ 0x0838, GENMASK(9, 0), 0x201 },
	{ 0x0820, U32_MAX, U32_MAX },
};

static const struct exynos9810_cpu_reg_update
exynos9810_core_sysreg_defaults[] = {
	{ 0x0104, U32_MAX, 0xfffffff0 },
};

static const struct exynos9810_cpu_reg_update
exynos9810_cluster_sysreg_defaults[] = {
	{ 0x0104, U32_MAX, U32_MAX },
};

static bool exynos9810_cpu_system_initialized;

static int __init
exynos9810_apply_cpu_defaults(struct regmap *map,
			     const struct exynos9810_cpu_reg_update *updates,
			     size_t count)
{
	size_t i;
	int ret;

	for (i = 0; i < count; i++) {
		ret = regmap_update_bits(map, updates[i].reg,
					 updates[i].mask, updates[i].value);
		if (ret)
			return ret;
	}

	return 0;
}

int __init exynos9810_cpu_system_init(void)
{
	struct regmap *cpucl0_cmu;
	struct regmap *cpucl0_sysreg;
	struct regmap *cpucl1_cmu;
	struct regmap *cpucl1_sysreg;
	struct regmap *core_cmu;
	struct regmap *core_sysreg;
	struct device_node *pmu_np;
	struct regmap *pmu;
	unsigned int value;
	int ret;

	if (!of_machine_is_compatible("samsung,exynos9810"))
		return 0;
	if (READ_ONCE(exynos9810_cpu_system_initialized))
		return 0;

	pmu_np = of_find_compatible_node(NULL, NULL,
					 "samsung,exynos9810-pmu");
	if (!pmu_np)
		return -ENODEV;

	pmu = syscon_node_to_regmap(pmu_np);
	core_cmu = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,core-cmu-syscon");
	core_sysreg = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,core-sysreg-syscon");
	cpucl0_cmu = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,cpucl0-cmu-syscon");
	cpucl0_sysreg = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,cpucl0-sysreg-syscon");
	cpucl1_cmu = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,cpucl1-cmu-syscon");
	cpucl1_sysreg = syscon_regmap_lookup_by_phandle(
		pmu_np, "samsung,cpucl1-sysreg-syscon");

	if (IS_ERR(pmu) || IS_ERR(core_cmu) || IS_ERR(core_sysreg) ||
	    IS_ERR(cpucl0_cmu) || IS_ERR(cpucl0_sysreg) ||
	    IS_ERR(cpucl1_cmu) || IS_ERR(cpucl1_sysreg)) {
		ret = -ENODEV;
		goto out_put;
	}

	ret = exynos9810_apply_cpu_defaults(
		pmu, exynos9810_pmu_cpu_defaults,
		ARRAY_SIZE(exynos9810_pmu_cpu_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		core_cmu, exynos9810_core_cmu_defaults,
		ARRAY_SIZE(exynos9810_core_cmu_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		cpucl0_cmu, exynos9810_cpucl0_cmu_defaults,
		ARRAY_SIZE(exynos9810_cpucl0_cmu_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		cpucl1_cmu, exynos9810_cpucl1_cmu_defaults,
		ARRAY_SIZE(exynos9810_cpucl1_cmu_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		core_sysreg, exynos9810_core_sysreg_defaults,
		ARRAY_SIZE(exynos9810_core_sysreg_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		cpucl0_sysreg, exynos9810_cluster_sysreg_defaults,
		ARRAY_SIZE(exynos9810_cluster_sysreg_defaults));
	if (ret)
		goto out_put;
	ret = exynos9810_apply_cpu_defaults(
		cpucl1_sysreg, exynos9810_cluster_sysreg_defaults,
		ARRAY_SIZE(exynos9810_cluster_sysreg_defaults));
	if (ret)
		goto out_put;

	ret = regmap_read(cpucl1_cmu, 0x0820, &value);
	if (!ret) {
		WRITE_ONCE(exynos9810_cpu_system_initialized, true);
		pr_info("Exynos9810 CPU system defaults initialized\n");
	}

out_put:
	of_node_put(pmu_np);
	return ret;
}

static bool exynos9810_is_mongoose_cpu(unsigned int cpu)
{
	return MPIDR_AFFINITY_LEVEL(cpu_logical_map(cpu), 1) == 1;
}

static int exynos9810_cpu_power_ids(unsigned int cpu, unsigned int *inform,
				    u32 *mask)
{
	u64 mpidr = cpu_logical_map(cpu);
	unsigned int cluster = MPIDR_AFFINITY_LEVEL(mpidr, 1);
	unsigned int core = MPIDR_AFFINITY_LEVEL(mpidr, 0);

	if (cluster > 1 || core > 3)
		return -EINVAL;

	/*
	 * CAL numbers CPUCL0 as cores 0-3 and CPUCL1 as cores 4-7,
	 * while the BID registers use bits 4-7 and 0-3 respectively.
	 */
	*inform = (cluster << 2) | core;
	*mask = BIT(core + (cluster ? 0 : 4));

	return 0;
}

bool exynos9810_cpu_power_ready(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);

	if (!exynos9810_is_mongoose_cpu(cpu))
		return true;

	if (context && context->exynos9810_cpu_ready)
		return test_bit(cpu, context->exynos9810_cpu_ready);

	return READ_ONCE(exynos9810_cpu_system_initialized);
}

/*
 * The firmware has no AFFINITY_INFO, so only the PMU knows when a Mongoose
 * core has lost power. Wait for that, as the vendor kernel does, before the
 * core is started again or the other big cores are clocked faster.
 */
int exynos9810_cpu_wait_off(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);
	unsigned int reg, status = 0;
	int ret;

	if (!context)
		return -ENODEV;

	reg = EXYNOS9810_PMU_CPUCL1_CPU0_STATUS +
	      MPIDR_AFFINITY_LEVEL(cpu_logical_map(cpu), 0) *
	      EXYNOS9810_PMU_CPU_STATUS_STRIDE;
	ret = regmap_read_poll_timeout(context->pmureg, reg, status,
				       !(status & EXYNOS9810_PMU_CPU_STATUS_ON),
				       10, 500000);
	if (ret)
		dev_err(context->dev, "CPU%u still powered, status %#x\n",
			cpu, status);

	return ret;
}

static int __exynos9810_cpu_power_on(struct exynos_pmu_context *context,
				     unsigned int cpu)
{
	u32 enable;
	u32 event;
	unsigned int inform;
	u32 mask;
	u32 pending;
	int ret;

	ret = exynos9810_cpu_power_ids(cpu, &inform, &mask);
	if (ret)
		return ret;

	ret = regmap_write(context->pmureg,
			   EXYNOS9810_PMU_CPU_INFORM_BASE +
			   inform * EXYNOS9810_PMU_CPU_INFORM_STRIDE, 0);
	if (ret)
		return ret;

	ret = regmap_update_bits(context->pmuintrgen,
				 EXYNOS9810_GRP2_INTR_BID_ENABLE, mask, 0);
	if (ret)
		return ret;

	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP2_INTR_BID_UPEND, &pending);
	if (ret)
		return ret;

	if (pending & mask) {
		ret = regmap_write(context->pmuintrgen,
				   EXYNOS9810_GRP2_INTR_BID_CLEAR, mask);
		if (ret)
			return ret;
	}

	ret = regmap_update_bits(context->pmureg,
				 EXYNOS9810_PMU_EVENT_ENABLE_GRP2, mask, 0);
	if (ret)
		return ret;

	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP2_INTR_BID_ENABLE, &enable);
	if (ret)
		return ret;
	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP2_INTR_BID_UPEND, &pending);
	if (ret)
		return ret;
	ret = regmap_read(context->pmureg,
			  EXYNOS9810_PMU_EVENT_ENABLE_GRP2, &event);
	if (ret)
		return ret;

	set_bit(cpu, context->exynos9810_cpu_ready);
	dev_dbg(context->dev,
		 "CPU%u power-on handshake: enable=%#x pending=%#x event=%#x\n",
		 cpu, enable, pending, event);

	return 0;
}

static int __exynos9810_cpu_power_off(struct exynos_pmu_context *context,
				      unsigned int cpu)
{
	u32 enable;
	u32 event;
	unsigned int inform;
	u32 mask;
	u32 pending;
	int ret;

	ret = exynos9810_cpu_power_ids(cpu, &inform, &mask);
	if (ret)
		return ret;

	ret = regmap_write(context->pmureg,
			   EXYNOS9810_PMU_CPU_INFORM_BASE +
			   inform * EXYNOS9810_PMU_CPU_INFORM_STRIDE,
			   EXYNOS9810_CPU_INFORM_C2);
	if (ret)
		return ret;

	ret = regmap_update_bits(context->pmuintrgen,
				 EXYNOS9810_GRP2_INTR_BID_ENABLE, mask, mask);
	if (ret)
		return ret;

	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP1_INTR_BID_UPEND, &pending);
	if (ret)
		return ret;

	if (pending & mask) {
		ret = regmap_write(context->pmuintrgen,
				   EXYNOS9810_GRP1_INTR_BID_CLEAR, mask);
		if (ret)
			return ret;
	}

	ret = regmap_update_bits(context->pmureg,
				 EXYNOS9810_PMU_EVENT_ENABLE_GRP2,
				 mask, mask);
	if (ret)
		return ret;

	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP2_INTR_BID_ENABLE, &enable);
	if (ret)
		return ret;
	ret = regmap_read(context->pmuintrgen,
			  EXYNOS9810_GRP1_INTR_BID_UPEND, &pending);
	if (ret)
		return ret;
	ret = regmap_read(context->pmureg,
			  EXYNOS9810_PMU_EVENT_ENABLE_GRP2, &event);
	if (ret)
		return ret;

	clear_bit(cpu, context->exynos9810_cpu_ready);
	dev_dbg(context->dev,
		 "CPU%u power-off handshake: enable=%#x pending=%#x event=%#x\n",
		 cpu, enable, pending, event);

	return 0;
}

static int exynos9810_cpuhp_prepare(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);
	int ret;

	if (!context || !context->pmuintrgen ||
	    !context->exynos9810_cpu_ready)
		return -ENODEV;

	mutex_lock(&context->exynos9810_cpu_lock);
	ret = __exynos9810_cpu_power_on(context, cpu);
	mutex_unlock(&context->exynos9810_cpu_lock);
	if (ret)
		dev_err(context->dev,
			"CPU%u power-on handshake failed: %d\n", cpu, ret);

	return ret;
}

static int exynos9810_cpuhp_online(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);

	if (!context || !context->pmuintrgen ||
	    !context->exynos9810_cpu_ready)
		return -ENODEV;

	if (test_bit(cpu, context->exynos9810_cpu_ready))
		return 0;

	return exynos9810_cpuhp_prepare(cpu);
}

/*
 * Runs on the dying CPU with interrupts off. Once CPU_INFORM says C2 and the
 * PMU event is enabled, the next WFI cuts the core's power. Only the WFI in
 * PSCI CPU_OFF may be that one, because the firmware cleans the caches first.
 * Armed any earlier, an idling core loses its dirty lines.
 */
static int exynos9810_cpuhp_dying(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);
	int ret;

	if (!context || !context->pmuintrgen ||
	    !context->exynos9810_cpu_ready)
		return 0;

	ret = __exynos9810_cpu_power_off(context, cpu);
	WARN(ret, "CPU%u power-off handshake failed: %d\n", cpu, ret);

	return 0;
}

static int exynos9810_cpuhp_unprepare(unsigned int cpu)
{
	struct exynos_pmu_context *context = READ_ONCE(pmu_context);

	if (context && context->exynos9810_cpu_ready)
		clear_bit(cpu, context->exynos9810_cpu_ready);

	return 0;
}

/*
 * Two states below C2, entered only from suspend-to-idle, when all devices are
 * suspended and no timer is due:
 *
 * CPD:  the last big core takes the rest of its cluster down with it.
 * SICD: all cores are in C2 and the power management firmware stops the PLLs
 *       and buses. The memory goes into self refresh as well if no other
 *       master (audio, modem) asked for it. Everything keeps its state.
 *
 * The firmware refuses SICD while the big cluster has power.
 */
static bool exynos9810_sicd = true;
module_param_named(sicd, exynos9810_sicd, bool, 0644);
MODULE_PARM_DESC(sicd, "Exynos 9810: enter the system idle state in suspend-to-idle");

static DEFINE_RAW_SPINLOCK(exynos9810_c2_lock);
static struct cpumask exynos9810_c2_mask;
static bool exynos9810_cpd;
static void __iomem *exynos9810_apm2ap;
/* PSCI power state to use instead of the one of C2 */
static DEFINE_PER_CPU(u32, exynos9810_psci_state);

static const struct {
	unsigned int reg;
	u32 val;
} exynos9810_sicd_regs[] = {
	/* wait for the DVFS firmware only; the drivers are suspended */
	{ EXYNOS9810_PMU_IDLE_IP_MASK(0), 0xffffffff },
	{ EXYNOS9810_PMU_IDLE_IP_MASK(1), 0xffffffff },
	{ EXYNOS9810_PMU_IDLE_IP_MASK(2), 0xffffffff },
	{ EXYNOS9810_PMU_IDLE_IP_MASK(3), 0xfffffffe },
	{ EXYNOS9810_PMU_WAKEUP_MASK, 0x400001e0 },
	{ EXYNOS9810_PMU_WAKEUP_MASK2, 0 },
	{ EXYNOS9810_PMU_WAKEUP_MASK3, 0 },
	{ EXYNOS9810_PMU_WAKEUP_MASK4, 0 },
};

static int exynos9810_cpu_inform(struct exynos_pmu_context *context,
				 unsigned int cpu, u32 val)
{
	unsigned int inform;
	u32 mask;
	int ret;

	ret = exynos9810_cpu_power_ids(cpu, &inform, &mask);
	if (ret)
		return ret;

	return regmap_write(context->pmureg, EXYNOS9810_PMU_CPU_INFORM_BASE +
			    inform * EXYNOS9810_PMU_CPU_INFORM_STRIDE, val);
}

static void exynos9810_apm2ap_cluster_off(bool off)
{
	u32 val = readl(exynos9810_apm2ap + EXYNOS9810_MBOX_INTMR0);

	if (off)
		val |= EXYNOS9810_MBOX_CLUSTER_OFF;
	else
		val &= ~EXYNOS9810_MBOX_CLUSTER_OFF;
	writel(val, exynos9810_apm2ap + EXYNOS9810_MBOX_INTMR0);
}

static void exynos9810_cpd_prepare(struct exynos_pmu_context *context,
				   unsigned int cpu)
{
	unsigned int i;

	for_each_online_cpu(i)
		if (exynos9810_is_mongoose_cpu(i) &&
		    !cpumask_test_cpu(i, &exynos9810_c2_mask))
			return;

	if (exynos9810_cpu_inform(context, cpu, EXYNOS9810_CPU_INFORM_CPD))
		return;

	exynos9810_apm2ap_cluster_off(true);
	exynos9810_cpd = true;
	this_cpu_write(exynos9810_psci_state, EXYNOS9810_PSCI_CPD);
}

static void exynos9810_sicd_prepare(struct exynos_pmu_context *context,
				    unsigned int cpu)
{
	unsigned int status = 0, i;

	/*
	 * CPU0 is the one to enter SICD. The interrupts of the LITTLE cluster
	 * are not held back for a big core.
	 */
	if (cpu) {
		arch_smp_send_reschedule(0);
		return;
	}

	if (!exynos9810_cpd)
		return;

	/*
	 * The last big core may still be on its way down. Timekeeping is
	 * suspended here, which rules out the helpers that poll with a timeout.
	 */
	for (i = 0; ; i++) {
		if (regmap_read(context->pmureg,
				EXYNOS9810_PMU_CPUCL1_NONCPU_STATUS, &status))
			return;
		if (!(status & EXYNOS9810_PMU_CPU_STATUS_ON))
			break;
		if (i == 400)
			return;
		udelay(5);
	}

	for (i = 0; i < ARRAY_SIZE(exynos9810_sicd_regs); i++)
		if (regmap_write(context->pmureg, exynos9810_sicd_regs[i].reg,
				 exynos9810_sicd_regs[i].val))
			return;

	if (exynos9810_cpu_inform(context, cpu, EXYNOS9810_CPU_INFORM_SICD))
		return;

	this_cpu_write(exynos9810_psci_state, EXYNOS9810_PSCI_SICD);
}

static void exynos9810_deep_prepare(struct exynos_pmu_context *context,
				    unsigned int cpu)
{
	lockdep_assert_held(&exynos9810_c2_lock);

	if (!exynos9810_sicd || !exynos9810_apm2ap || !idle_should_enter_s2idle())
		return;

	if (exynos9810_is_mongoose_cpu(cpu))
		exynos9810_cpd_prepare(context, cpu);

	if (cpumask_subset(cpu_online_mask, &exynos9810_c2_mask))
		exynos9810_sicd_prepare(context, cpu);
}

static void exynos9810_deep_exit(unsigned int cpu)
{
	lockdep_assert_held(&exynos9810_c2_lock);

	if (exynos9810_cpd && exynos9810_is_mongoose_cpu(cpu)) {
		exynos9810_apm2ap_cluster_off(false);
		exynos9810_cpd = false;
	}
	this_cpu_write(exynos9810_psci_state, 0);
}

/* The state to ask the firmware for, called with the context already saved */
noinstr u32 exynos9810_cpu_suspend_state(u32 state)
{
	return raw_cpu_read(exynos9810_psci_state) ?: state;
}

static void exynos9810_unmap_apm2ap(void *data)
{
	iounmap(exynos9810_apm2ap);
	exynos9810_apm2ap = NULL;
}

/* The mailbox belongs to the ACPM driver, which leaves this register alone */
static int exynos9810_map_apm2ap(struct device *dev)
{
	struct device_node *np __free(device_node) =
		of_parse_phandle(dev->of_node, "samsung,acpm", 0);

	if (!np)
		return 0;

	exynos9810_apm2ap = of_iomap(np, 0);
	if (!exynos9810_apm2ap)
		return -ENOMEM;

	return devm_add_action_or_reset(dev, exynos9810_unmap_apm2ap, NULL);
}

/*
 * C2 cuts the core's power with the same hand-shake as hotplug. Nothing may
 * idle between this and the PSCI call, which cpuidle makes with interrupts off.
 * A core whose hand-shake fails must not enter C2.
 */
static int exynos9810_cpu_pm_notify(struct notifier_block *nb,
				    unsigned long action, void *v)
{
	struct exynos_pmu_context *context = pmu_context;
	unsigned int cpu = smp_processor_id();
	int ret;

	guard(raw_spinlock_irqsave)(&exynos9810_c2_lock);

	switch (action) {
	case CPU_PM_ENTER:
		if (READ_ONCE(context->sys_inreboot))
			return NOTIFY_BAD;
		ret = __exynos9810_cpu_power_off(context, cpu);
		if (ret) {
			__exynos9810_cpu_power_on(context, cpu);
			return NOTIFY_BAD;
		}
		cpumask_set_cpu(cpu, &exynos9810_c2_mask);
		exynos9810_deep_prepare(context, cpu);
		return NOTIFY_OK;
	case CPU_PM_ENTER_FAILED:
	case CPU_PM_EXIT:
		__exynos9810_cpu_power_on(context, cpu);
		cpumask_clear_cpu(cpu, &exynos9810_c2_mask);
		exynos9810_deep_exit(cpu);
		return NOTIFY_OK;
	}

	return NOTIFY_DONE;
}

static struct notifier_block exynos9810_cpu_pm_nb = {
	.notifier_call = exynos9810_cpu_pm_notify,
	/* The last to run before the core sleeps, so nothing can fail later */
	.priority = INT_MIN,
};

static int exynos9810_reboot_notify(struct notifier_block *nb,
				    unsigned long event, void *v)
{
	/* The firmware resets the chip, all cores have to be up for that */
	WRITE_ONCE(pmu_context->sys_inreboot, true);

	return NOTIFY_OK;
}

static struct notifier_block exynos9810_reboot_nb = {
	.notifier_call = exynos9810_reboot_notify,
	.priority = INT_MAX,
};

static void exynos9810_remove_cpuhp(void *data)
{
	struct exynos_pmu_context *context = data;

	unregister_reboot_notifier(&exynos9810_reboot_nb);
	cpu_pm_unregister_notifier(&exynos9810_cpu_pm_nb);
	cpuhp_remove_state_nocalls(context->exynos9810_online_state);
	cpuhp_remove_state_nocalls(CPUHP_AP_EXYNOS9810_CPU_POWER_STARTING);
	cpuhp_remove_state_nocalls(context->exynos9810_prepare_state);
}

static int exynos9810_setup_cpuhp(struct device *dev)
{
	struct exynos_pmu_context *context = pmu_context;
	int ret;

	context->pmuintrgen =
		syscon_regmap_lookup_by_phandle(dev->of_node,
						"samsung,pmu-intr-gen-syscon");
	if (IS_ERR(context->pmuintrgen))
		return dev_err_probe(dev, PTR_ERR(context->pmuintrgen),
				     "failed to get PMU interrupt generator\n");

	context->exynos9810_cpu_ready =
		devm_bitmap_zalloc(dev, num_possible_cpus(), GFP_KERNEL);
	if (!context->exynos9810_cpu_ready)
		return -ENOMEM;

	mutex_init(&context->exynos9810_cpu_lock);

	ret = exynos9810_map_apm2ap(dev);
	if (ret)
		return ret;

	ret = cpuhp_setup_state_nocalls(CPUHP_BP_PREPARE_DYN,
					"soc/exynos9810:prepare",
					exynos9810_cpuhp_prepare,
					exynos9810_cpuhp_unprepare);
	if (ret < 0)
		return ret;
	context->exynos9810_prepare_state = ret;

	ret = cpuhp_setup_state_nocalls(CPUHP_AP_EXYNOS9810_CPU_POWER_STARTING,
					"soc/exynos9810:dying",
					NULL, exynos9810_cpuhp_dying);
	if (ret < 0) {
		cpuhp_remove_state_nocalls(context->exynos9810_prepare_state);
		return ret;
	}

	ret = cpuhp_setup_state(CPUHP_AP_ONLINE_DYN,
				"soc/exynos9810:online",
				exynos9810_cpuhp_online, NULL);
	if (ret < 0) {
		cpuhp_remove_state_nocalls(CPUHP_AP_EXYNOS9810_CPU_POWER_STARTING);
		cpuhp_remove_state_nocalls(context->exynos9810_prepare_state);
		return ret;
	}
	context->exynos9810_online_state = ret;

	/* cpuidle starts after this driver, no core is in C2 yet */
	cpu_pm_register_notifier(&exynos9810_cpu_pm_nb);
	register_reboot_notifier(&exynos9810_reboot_nb);

	ret = devm_add_action_or_reset(dev, exynos9810_remove_cpuhp, context);
	if (ret)
		return ret;

	dev_info(dev, "Exynos9810 CPU power handshake registered\n");
	return 0;
}
#endif

/*
 * CPU_INFORM register "hint" values are required to be programmed in addition to
 * the standard PSCI calls to have functional CPU hotplug and CPU idle states.
 * This is required to workaround limitations in the el3mon/ACPM firmware.
 */
#define CPU_INFORM_CLEAR	0
#define CPU_INFORM_C2		1

/*
 * __gs101_cpu_pmu_ prefix functions are common code shared by CPU PM notifiers
 * (CPUIdle) and CPU hotplug callbacks. Functions should be called with IRQs
 * disabled and cpupm_lock held.
 */
static int __gs101_cpu_pmu_online(unsigned int cpu)
	__must_hold(&pmu_context->cpupm_lock)
{
	unsigned int cpuhint = smp_processor_id();
	u32 reg, mask;

	/* clear cpu inform hint */
	regmap_write(pmu_context->pmureg, GS101_CPU_INFORM(cpuhint),
		     CPU_INFORM_CLEAR);

	mask = BIT(cpu);

	regmap_update_bits(pmu_context->pmuintrgen, GS101_GRP2_INTR_BID_ENABLE,
			   mask, (0 << cpu));

	regmap_read(pmu_context->pmuintrgen, GS101_GRP2_INTR_BID_UPEND, &reg);

	regmap_write(pmu_context->pmuintrgen, GS101_GRP2_INTR_BID_CLEAR,
		     reg & mask);

	return 0;
}

/* Called from CPU PM notifier (CPUIdle code path) with IRQs disabled */
static int gs101_cpu_pmu_online(void)
{
	int cpu;

	raw_spin_lock(&pmu_context->cpupm_lock);

	if (pmu_context->sys_inreboot) {
		raw_spin_unlock(&pmu_context->cpupm_lock);
		return NOTIFY_OK;
	}

	cpu = smp_processor_id();
	__gs101_cpu_pmu_online(cpu);
	raw_spin_unlock(&pmu_context->cpupm_lock);

	return NOTIFY_OK;
}

/* Called from CPU hot plug callback with IRQs enabled */
static int gs101_cpuhp_pmu_online(unsigned int cpu)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&pmu_context->cpupm_lock, flags);

	__gs101_cpu_pmu_online(cpu);
	/*
	 * Mark this CPU as having finished the hotplug.
	 * This means this CPU can now enter C2 idle state.
	 */
	clear_bit(cpu, pmu_context->in_cpuhp);
	raw_spin_unlock_irqrestore(&pmu_context->cpupm_lock, flags);

	return 0;
}

/* Common function shared by both CPU hot plug and CPUIdle */
static int __gs101_cpu_pmu_offline(unsigned int cpu)
	__must_hold(&pmu_context->cpupm_lock)
{
	unsigned int cpuhint = smp_processor_id();
	u32 reg, mask;

	/* set cpu inform hint */
	regmap_write(pmu_context->pmureg, GS101_CPU_INFORM(cpuhint),
		     CPU_INFORM_C2);

	mask = BIT(cpu);
	regmap_update_bits(pmu_context->pmuintrgen, GS101_GRP2_INTR_BID_ENABLE,
			   mask, BIT(cpu));

	regmap_read(pmu_context->pmuintrgen, GS101_GRP1_INTR_BID_UPEND, &reg);
	regmap_write(pmu_context->pmuintrgen, GS101_GRP1_INTR_BID_CLEAR,
		     reg & mask);

	mask = (BIT(cpu + 8));
	regmap_read(pmu_context->pmuintrgen, GS101_GRP1_INTR_BID_UPEND, &reg);
	regmap_write(pmu_context->pmuintrgen, GS101_GRP1_INTR_BID_CLEAR,
		     reg & mask);

	return 0;
}

/* Called from CPU PM notifier (CPUIdle code path) with IRQs disabled */
static int gs101_cpu_pmu_offline(void)
{
	int cpu;

	raw_spin_lock(&pmu_context->cpupm_lock);
	cpu = smp_processor_id();

	if (test_bit(cpu, pmu_context->in_cpuhp)) {
		raw_spin_unlock(&pmu_context->cpupm_lock);
		return NOTIFY_BAD;
	}

	/* Ignore CPU_PM_ENTER event in reboot or suspend sequence. */
	if (pmu_context->sys_insuspend || pmu_context->sys_inreboot) {
		raw_spin_unlock(&pmu_context->cpupm_lock);
		return NOTIFY_OK;
	}

	__gs101_cpu_pmu_offline(cpu);
	raw_spin_unlock(&pmu_context->cpupm_lock);

	return NOTIFY_OK;
}

/* Called from CPU hot plug callback with IRQs enabled */
static int gs101_cpuhp_pmu_offline(unsigned int cpu)
{
	unsigned long flags;

	raw_spin_lock_irqsave(&pmu_context->cpupm_lock, flags);
	/*
	 * Mark this CPU as entering hotplug. So as not to confuse
	 * ACPM the CPU entering hotplug should not enter C2 idle state.
	 */
	set_bit(cpu, pmu_context->in_cpuhp);
	__gs101_cpu_pmu_offline(cpu);

	raw_spin_unlock_irqrestore(&pmu_context->cpupm_lock, flags);

	return 0;
}

static int gs101_cpu_pm_notify_callback(struct notifier_block *self,
					unsigned long action, void *v)
{
	switch (action) {
	case CPU_PM_ENTER:
		return gs101_cpu_pmu_offline();

	case CPU_PM_EXIT:
		return gs101_cpu_pmu_online();
	}

	return NOTIFY_OK;
}

static struct notifier_block gs101_cpu_pm_notifier = {
	.notifier_call = gs101_cpu_pm_notify_callback,
	/*
	 * We want to be called first, as the ACPM hint and handshake is what
	 * puts the CPU into C2.
	 */
	.priority = INT_MAX
};

static int exynos_cpupm_reboot_notifier(struct notifier_block *nb,
					unsigned long event, void *v)
{
	unsigned long flags;

	switch (event) {
	case SYS_POWER_OFF:
	case SYS_RESTART:
		raw_spin_lock_irqsave(&pmu_context->cpupm_lock, flags);
		pmu_context->sys_inreboot = true;
		raw_spin_unlock_irqrestore(&pmu_context->cpupm_lock, flags);
		break;
	}

	return NOTIFY_OK;
}

static struct notifier_block exynos_cpupm_reboot_nb = {
	.priority = INT_MAX,
	.notifier_call = exynos_cpupm_reboot_notifier,
};

static int setup_cpuhp_and_cpuidle(struct device *dev)
{
	struct device_node *intr_gen_node __free(device_node) =
		of_parse_phandle(dev->of_node, "google,pmu-intr-gen-syscon", 0);
	struct resource intrgen_res;
	void __iomem *virt_addr;
	int ret, cpu;

	if (!intr_gen_node) {
		/*
		 * To maintain support for older DTs that didn't specify syscon
		 * phandle just issue a warning rather than fail to probe.
		 */
		dev_warn(dev, "pmu-intr-gen syscon unavailable\n");
		return 0;
	}

	/*
	 * To avoid lockdep issues (CPU PM notifiers use raw spinlocks) create
	 * a mmio regmap for pmu-intr-gen that uses raw spinlocks instead of
	 * syscon provided regmap.
	 */
	ret = of_address_to_resource(intr_gen_node, 0, &intrgen_res);
	virt_addr = devm_ioremap(dev, intrgen_res.start,
				 resource_size(&intrgen_res));
	if (!virt_addr)
		return -ENOMEM;

	pmu_context->pmuintrgen = devm_regmap_init_mmio(dev, virt_addr,
							&regmap_pmu_intr);
	if (IS_ERR(pmu_context->pmuintrgen)) {
		dev_err(dev, "failed to initialize pmu-intr-gen regmap\n");
		return PTR_ERR(pmu_context->pmuintrgen);
	}

	/* register custom mmio regmap with syscon */
	ret = of_syscon_register_regmap(intr_gen_node,
					pmu_context->pmuintrgen);
	if (ret)
		return ret;

	pmu_context->in_cpuhp = devm_bitmap_zalloc(dev, num_possible_cpus(),
						   GFP_KERNEL);
	if (!pmu_context->in_cpuhp)
		return -ENOMEM;

	/* set PMU to power on */
	for_each_online_cpu(cpu)
		gs101_cpuhp_pmu_online(cpu);

	/* register CPU hotplug callbacks */
	pmu_context->cpuhp_prepare_state = CPUHP_INVALID;
	pmu_context->cpuhp_online_state = CPUHP_INVALID;

	ret = cpuhp_setup_state(CPUHP_BP_PREPARE_DYN, "soc/exynos-pmu:prepare",
				gs101_cpuhp_pmu_online, NULL);
	if (ret < 0)
		return ret;

	pmu_context->cpuhp_prepare_state = ret;

	ret = cpuhp_setup_state(CPUHP_AP_ONLINE_DYN, "soc/exynos-pmu:online",
				NULL, gs101_cpuhp_pmu_offline);
	if (ret < 0)
		goto clean_cpuhp_state_prepare;

	pmu_context->cpuhp_online_state = ret;

	/* register CPU PM notifiers for cpuidle */
	ret = cpu_pm_register_notifier(&gs101_cpu_pm_notifier);
	if (ret)
		goto clean_cpuhp_states;

	ret = register_reboot_notifier(&exynos_cpupm_reboot_nb);
	if (!ret)
		/* Success */
		return ret;

	cpu_pm_unregister_notifier(&gs101_cpu_pm_notifier);

clean_cpuhp_states:
	cpuhp_remove_state(pmu_context->cpuhp_online_state);
	pmu_context->cpuhp_online_state = CPUHP_INVALID;

clean_cpuhp_state_prepare:
	cpuhp_remove_state(pmu_context->cpuhp_prepare_state);
	pmu_context->cpuhp_prepare_state = CPUHP_INVALID;

	return ret;
}

static void destroy_cpuhp_and_cpuidle(void)
{
	cpu_pm_unregister_notifier(&gs101_cpu_pm_notifier);
	unregister_reboot_notifier(&exynos_cpupm_reboot_nb);

	if (pmu_context->cpuhp_prepare_state != CPUHP_INVALID)
		cpuhp_remove_state(pmu_context->cpuhp_prepare_state);
	if (pmu_context->cpuhp_online_state != CPUHP_INVALID)
		cpuhp_remove_state(pmu_context->cpuhp_online_state);
}

static int exynos_pmu_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct regmap_config pmu_regmcfg;
	struct regmap *regmap;
	struct resource *res;
	int ret;

	pmu_base_addr = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(pmu_base_addr))
		return PTR_ERR(pmu_base_addr);

	pmu_context = devm_kzalloc(&pdev->dev,
			sizeof(struct exynos_pmu_context),
			GFP_KERNEL);
	if (!pmu_context)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -ENODEV;

	pmu_context->pmu_data = of_device_get_match_data(dev);

	/* For SoCs that secure PMU register writes use custom regmap */
	if (pmu_context->pmu_data && pmu_context->pmu_data->pmu_secure) {
		pmu_regmcfg = regmap_smccfg;
		pmu_regmcfg.max_register = resource_size(res) -
					   pmu_regmcfg.reg_stride;
		pmu_regmcfg.wr_table = pmu_context->pmu_data->wr_table;
		pmu_regmcfg.rd_table = pmu_context->pmu_data->rd_table;

		/* Need physical address for SMC call */
		regmap = devm_regmap_init(dev, NULL,
					  (void *)(uintptr_t)res->start,
					  &pmu_regmcfg);

		if (IS_ERR(regmap))
			return dev_err_probe(&pdev->dev, PTR_ERR(regmap),
					     "regmap init failed\n");

		ret = of_syscon_register_regmap(dev->of_node, regmap);
		if (ret)
			return ret;
	} else {
		/* let syscon create mmio regmap */
		regmap = syscon_node_to_regmap(dev->of_node);
		if (IS_ERR(regmap))
			return dev_err_probe(&pdev->dev, PTR_ERR(regmap),
					     "syscon_node_to_regmap failed\n");
	}

	pmu_context->pmureg = regmap;
	pmu_context->dev = dev;
	raw_spin_lock_init(&pmu_context->cpupm_lock);
	pmu_context->sys_inreboot = false;
	pmu_context->sys_insuspend = false;

#ifdef CONFIG_EXYNOS9810_MONGOOSE_CPUS
	if (of_device_is_compatible(dev->of_node, "samsung,exynos9810-pmu")) {
		ret = exynos9810_setup_cpuhp(dev);
		if (ret)
			return dev_err_probe(dev, ret,
					     "failed to register CPU power handshake\n");
	}
#endif

	if (pmu_context->pmu_data && pmu_context->pmu_data->pmu_cpuhp) {
		ret = setup_cpuhp_and_cpuidle(dev);
		if (ret)
			return ret;
	}

	if (pmu_context->pmu_data && pmu_context->pmu_data->pmu_init)
		pmu_context->pmu_data->pmu_init();

	platform_set_drvdata(pdev, pmu_context);

	ret = devm_mfd_add_devices(dev, PLATFORM_DEVID_NONE, exynos_pmu_devs,
				   ARRAY_SIZE(exynos_pmu_devs), NULL, 0, NULL);
	if (ret) {
		if (pmu_context->pmu_data && pmu_context->pmu_data->pmu_cpuhp)
			destroy_cpuhp_and_cpuidle();

		return ret;
	}

	if (devm_of_platform_populate(dev))
		dev_err(dev, "Error populating children, reboot and poweroff might not work properly\n");

	dev_dbg(dev, "Exynos PMU Driver probe done\n");
	return 0;
}

static int exynos_cpupm_suspend_noirq(struct device *dev)
{
	raw_spin_lock(&pmu_context->cpupm_lock);
	pmu_context->sys_insuspend = true;
	raw_spin_unlock(&pmu_context->cpupm_lock);
	return 0;
}

static int exynos_cpupm_resume_noirq(struct device *dev)
{
	raw_spin_lock(&pmu_context->cpupm_lock);
	pmu_context->sys_insuspend = false;
	raw_spin_unlock(&pmu_context->cpupm_lock);
	return 0;
}

static const struct dev_pm_ops cpupm_pm_ops = {
	NOIRQ_SYSTEM_SLEEP_PM_OPS(exynos_cpupm_suspend_noirq,
				  exynos_cpupm_resume_noirq)
};

static struct platform_driver exynos_pmu_driver = {
	.driver  = {
		.name   = "exynos-pmu",
		.of_match_table = exynos_pmu_of_device_ids,
		.pm = pm_sleep_ptr(&cpupm_pm_ops),
	},
	.probe = exynos_pmu_probe,
};

static int __init exynos_pmu_init(void)
{
	return platform_driver_register(&exynos_pmu_driver);

}
postcore_initcall(exynos_pmu_init);
