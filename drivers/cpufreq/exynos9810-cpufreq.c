// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 cpufreq: ask the APM firmware (ACPM) to change the cluster
 * frequency. The firmware also selects the matching voltage, so the OPP tables
 * only carry frequencies. Per-CPU DT property samsung,dvfs-domain gives the
 * ACPM DVFS domain of the CPU's cluster.
 */

#include <linux/clk.h>
#include <linux/cpufreq.h>
#include <linux/cpumask.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/slab.h>
#include <linux/soc/samsung/exynos9810-acpm.h>

struct exynos9810_cpufreq {
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	struct clk *cluster_clk[2];	/* DVFS domain 2 (little) and 3 (big) */
};

static struct exynos9810_cpufreq *cf;

struct policy_priv {
	unsigned int domain;
	struct cpufreq_frequency_table *table;
	struct device *cpu_dev;
};

static unsigned int exynos9810_cpufreq_get(unsigned int cpu)
{
	struct cpufreq_policy *policy = cpufreq_cpu_get_raw(cpu);
	struct policy_priv *p;
	struct clk *clk;

	if (!policy)
		return 0;
	p = policy->driver_data;
	clk = cf->cluster_clk[p->domain - 2];
	return clk ? clk_get_rate(clk) / 1000 : 0;
}

static int exynos9810_cpufreq_target(struct cpufreq_policy *policy, unsigned int index)
{
	struct policy_priv *p = policy->driver_data;

	return exynos9810_acpm_dvfs_set(cf->acpm, cf->channel, p->domain,
					policy->freq_table[index].frequency);
}

static int exynos9810_cpufreq_init(struct cpufreq_policy *policy)
{
	struct device *cpu_dev = get_cpu_device(policy->cpu);
	struct policy_priv *p;
	u32 domain;
	int ret;

	if (!cpu_dev)
		return -ENODEV;
	if (of_property_read_u32(cpu_dev->of_node, "samsung,dvfs-domain", &domain))
		return -ENODEV;
	if (domain < 2 || domain > 3)
		return -EINVAL;

	ret = dev_pm_opp_of_get_sharing_cpus(cpu_dev, policy->cpus);
	if (ret)
		return ret;
	ret = dev_pm_opp_of_cpumask_add_table(policy->cpus);
	if (ret)
		return ret;

	p = kzalloc(sizeof(*p), GFP_KERNEL);
	if (!p) {
		ret = -ENOMEM;
		goto out_opp;
	}
	p->domain = domain;
	p->cpu_dev = cpu_dev;

	ret = dev_pm_opp_init_cpufreq_table(cpu_dev, &p->table);
	if (ret)
		goto out_free;

	policy->driver_data = p;
	policy->freq_table = p->table;
	policy->cpuinfo.transition_latency = 300 * 1000;	/* ns, firmware round trip */

	return 0;

out_free:
	kfree(p);
out_opp:
	dev_pm_opp_of_cpumask_remove_table(policy->cpus);
	return ret;
}

static void exynos9810_cpufreq_exit(struct cpufreq_policy *policy)
{
	struct policy_priv *p = policy->driver_data;

	dev_pm_opp_free_cpufreq_table(p->cpu_dev, &p->table);
	dev_pm_opp_of_cpumask_remove_table(policy->cpus);
	kfree(p);
}

static struct cpufreq_driver exynos9810_cpufreq_driver = {
	.name		= "exynos9810-cpu",
	.flags		= CPUFREQ_NEED_INITIAL_FREQ_CHECK | CPUFREQ_IS_COOLING_DEV,
	.init		= exynos9810_cpufreq_init,
	.exit		= exynos9810_cpufreq_exit,
	.verify		= cpufreq_generic_frequency_table_verify,
	.target_index	= exynos9810_cpufreq_target,
	.get		= exynos9810_cpufreq_get,
};

static int exynos9810_cpufreq_probe(struct platform_device *pdev)
{
	struct exynos9810_acpm *acpm;
	unsigned int ch;

	acpm = exynos9810_acpm_get(pdev->dev.of_node, &ch);
	if (IS_ERR(acpm))
		return dev_err_probe(&pdev->dev, PTR_ERR(acpm), "ACPM not available\n");

	cf = devm_kzalloc(&pdev->dev, sizeof(*cf), GFP_KERNEL);
	if (!cf)
		return -ENOMEM;
	cf->acpm = acpm;
	cf->channel = ch;
	cf->cluster_clk[0] = devm_clk_get_optional(&pdev->dev, "cl0");
	cf->cluster_clk[1] = devm_clk_get_optional(&pdev->dev, "cl1");
	if (IS_ERR(cf->cluster_clk[0]) || IS_ERR(cf->cluster_clk[1]))
		return dev_err_probe(&pdev->dev, -EPROBE_DEFER, "cluster clocks not ready\n");

	return cpufreq_register_driver(&exynos9810_cpufreq_driver);
}

static const struct of_device_id exynos9810_cpufreq_of_match[] = {
	{ .compatible = "samsung,exynos9810-cpufreq" },
	{ }
};

static struct platform_driver exynos9810_cpufreq_platdrv = {
	.probe = exynos9810_cpufreq_probe,
	.driver = {
		.name = "exynos9810-cpufreq",
		.of_match_table = exynos9810_cpufreq_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(exynos9810_cpufreq_platdrv);
