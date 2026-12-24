// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 cpufreq: ask the APM firmware (ACPM) to change the cluster
 * frequency. The firmware also selects the matching voltage, so the OPP tables
 * only carry frequencies. Per-CPU DT property samsung,dvfs-domain gives the
 * ACPM DVFS domain of the CPU's cluster.
 *
 * The big cluster's top speed depends on how many of its cores are on. The
 * limit is applied in ->verify, lowered before a core starts and raised only
 * after one has stopped, and held at its lowest over suspend and reboot.
 */

#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/cpu.h>
#include <linux/cpufreq.h>
#include <linux/cpuhotplug.h>
#include <linux/cpumask.h>
#include <linux/err.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_opp.h>
#include <linux/reboot.h>
#include <linux/slab.h>
#include <linux/soc/samsung/exynos9810-acpm.h>
#include <linux/soc/samsung/exynos9810-cpufreq.h>
#include <linux/suspend.h>

#define EXYNOS9810_BIG_DOMAIN		3

/* Top speeds of the big cluster in kHz, from the vendor's tables */
#define BIG_MAX_SHARED			1794000	/* three or four cores */
#define BIG_MAX_DUAL			2314000
#define BIG_MAX_SINGLE			2704000	/* ASV table version 4 on */
#define BIG_MAX_SINGLE_OLD		1924000

/* The chip's ASV table version is in a secure fuse block */
#define EXYNOS9810_ASV_VERSION_REG	0x1000900c
#define EXYNOS9810_SMC_CMD_REG		((u32)-101)
#define EXYNOS9810_SMC_SFR_R(addr)	((0x3U << 30) | ((addr) >> 2))

struct exynos9810_cpufreq {
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	struct clk *cluster_clk[2];	/* DVFS domain 2 (little) and 3 (big) */

	struct mutex limit_lock;
	struct cpumask big_cpus;
	unsigned int single_max;	/* this chip's limit for one core */
	unsigned int big_limit;		/* for the cores on now */
	unsigned int external_max;	/* what thermal and users allow */
	bool hold;			/* suspending or rebooting */

	struct clk *mif;
	struct mutex mif_lock;
	unsigned long mif_vote[2];	/* kHz, per DVFS domain 2 and 3 */
};

/*
 * The lowest memory clock the vendor kernel allows at each CPU speed, highest
 * first. The all-zero entry ends a table.
 */
struct exynos9810_mif_vote {
	unsigned int cpu_khz;
	unsigned int mif_khz;
};

static const struct exynos9810_mif_vote exynos9810_little_mif[] = {
	{ 1690000,  845000 },
	{  949000,  676000 },
	{  715000,  546000 },
	{  598000,  421000 },
	{ }
};

static const struct exynos9810_mif_vote exynos9810_big_mif[] = {
	{ 1794000, 1794000 },
	{ 1690000, 1539000 },
	{ 1586000, 1014000 },
	{ 1469000,  845000 },
	{ 1066000,  676000 },
	{  858000,  546000 },
	{  598000,  421000 },
	{ }
};

static struct exynos9810_cpufreq *cf;

static unsigned int exynos9810_big_limit_for(unsigned int cores)
{
	if (cores <= 1)
		return cf->single_max;
	if (cores == 2)
		return min(BIG_MAX_DUAL, cf->single_max);

	return BIG_MAX_SHARED;
}

static unsigned int exynos9810_big_online(void)
{
	return cpumask_weight_and(&cf->big_cpus, cpu_online_mask);
}

struct policy_priv {
	unsigned int domain;
	struct cpufreq_frequency_table *table;
	struct device *cpu_dev;
};

/* Make the big cluster safe for @cores running cores. */
static int exynos9810_big_apply_limit(unsigned int cores)
{
	unsigned int limit, cpu;

	guard(mutex)(&cf->limit_lock);

	limit = cf->hold ? BIG_MAX_SHARED : exynos9810_big_limit_for(cores);
	WRITE_ONCE(cf->big_limit, limit);

	/* with no big core on there is no policy to update */
	cpu = cpumask_first_and(&cf->big_cpus, cpu_online_mask);
	if (cpu >= nr_cpu_ids)
		return 0;

	cpufreq_update_policy(cpu);

	return cpufreq_quick_get(cpu) > limit ? -EBUSY : 0;
}

static int exynos9810_big_cpu_prepare(unsigned int cpu)
{
	if (!cpumask_test_cpu(cpu, &cf->big_cpus))
		return 0;

	return exynos9810_big_apply_limit(exynos9810_big_online() + 1);
}

static int exynos9810_big_cpu_dead(unsigned int cpu)
{
	if (cpumask_test_cpu(cpu, &cf->big_cpus))
		exynos9810_big_apply_limit(exynos9810_big_online());

	return 0;
}

static void exynos9810_big_hold(bool hold)
{
	cpus_read_lock();
	cf->hold = hold;
	exynos9810_big_apply_limit(exynos9810_big_online());
	cpus_read_unlock();
}

/*
 * Resume brings back every core that was on at suspend, with the governor
 * still stopped, so go down to the shared limit before suspending.
 */
static int exynos9810_cpufreq_pm_notify(struct notifier_block *nb,
					unsigned long event, void *unused)
{
	switch (event) {
	case PM_SUSPEND_PREPARE:
	case PM_HIBERNATION_PREPARE:
		exynos9810_big_hold(true);
		break;
	case PM_POST_SUSPEND:
	case PM_POST_HIBERNATION:
		exynos9810_big_hold(false);
		break;
	}

	return NOTIFY_OK;
}

static struct notifier_block exynos9810_cpufreq_pm_nb = {
	.notifier_call = exynos9810_cpufreq_pm_notify,
};

static int exynos9810_cpufreq_reboot_notify(struct notifier_block *nb,
					    unsigned long event, void *unused)
{
	exynos9810_big_hold(true);

	return NOTIFY_OK;
}

static struct notifier_block exynos9810_cpufreq_reboot_nb = {
	.notifier_call = exynos9810_cpufreq_reboot_notify,
};

bool exynos9810_cpufreq_can_boost(void)
{
	return cf && !READ_ONCE(cf->hold) &&
	       cf->single_max > BIG_MAX_SHARED &&
	       READ_ONCE(cf->external_max) > BIG_MAX_SHARED;
}

static unsigned int exynos9810_read_single_max(struct device *dev)
{
	struct arm_smccc_res res;

	arm_smccc_smc(EXYNOS9810_SMC_CMD_REG,
		      EXYNOS9810_SMC_SFR_R(EXYNOS9810_ASV_VERSION_REG),
		      0, 0, 0, 0, 0, 0, &res);
	if (res.a0) {
		dev_warn(dev, "cannot read the ASV version, no boost\n");
		return BIG_MAX_SHARED;
	}

	dev_info(dev, "ASV table version %lu\n", res.a2 & 0x7f);

	return (res.a2 & 0x7f) >= 4 ? BIG_MAX_SINGLE : BIG_MAX_SINGLE_OLD;
}

static int exynos9810_cpufreq_verify(struct cpufreq_policy_data *data)
{
	if (cpumask_test_cpu(data->cpu, &cf->big_cpus)) {
		WRITE_ONCE(cf->external_max, data->max);
		cpufreq_verify_within_limits(data, 0, READ_ONCE(cf->big_limit));
	}

	return cpufreq_generic_frequency_table_verify(data);
}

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

static void exynos9810_cpufreq_vote_mif(unsigned int domain, unsigned int khz)
{
	const struct exynos9810_mif_vote *v = domain == EXYNOS9810_BIG_DOMAIN ?
		exynos9810_big_mif : exynos9810_little_mif;
	int ret;

	while (v->cpu_khz > khz)
		v++;

	guard(mutex)(&cf->mif_lock);

	cf->mif_vote[domain - 2] = v->mif_khz;
	ret = clk_set_min_rate(cf->mif, max(cf->mif_vote[0], cf->mif_vote[1]) * 1000);
	if (ret)
		pr_warn_ratelimited("exynos9810-cpufreq: MIF vote failed: %d\n", ret);
}

/* Keep the policy while a cluster is off: its limits must survive that */
static int exynos9810_cpufreq_online(struct cpufreq_policy *policy)
{
	struct policy_priv *p = policy->driver_data;

	/* no frequency change follows if the governor keeps the current one */
	exynos9810_cpufreq_vote_mif(p->domain, policy->cur);

	return 0;
}

/* a cluster that is off needs no memory bandwidth */
static int exynos9810_cpufreq_offline(struct cpufreq_policy *policy)
{
	struct policy_priv *p = policy->driver_data;

	exynos9810_cpufreq_vote_mif(p->domain, 0);

	return 0;
}

static int exynos9810_cpufreq_target(struct cpufreq_policy *policy, unsigned int index)
{
	struct policy_priv *p = policy->driver_data;
	unsigned int freq = policy->freq_table[index].frequency;
	int ret;

	/*
	 * Last line of defence: never ask for more than the cores running
	 * right now allow. A core being started is not counted yet, and its
	 * limit was lowered before that.
	 */
	if (p->domain == EXYNOS9810_BIG_DOMAIN &&
	    WARN_ONCE(freq > exynos9810_big_limit_for(exynos9810_big_online()),
		      "%u kHz with %u big cores on\n", freq,
		      exynos9810_big_online()))
		return -EINVAL;

	ret = exynos9810_acpm_dvfs_set(cf->acpm, cf->channel, p->domain, freq);
	if (!ret)
		exynos9810_cpufreq_vote_mif(p->domain, freq);

	return ret;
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

	if (domain == EXYNOS9810_BIG_DOMAIN)
		cpumask_copy(&cf->big_cpus, policy->cpus);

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
	dev_pm_opp_of_cpumask_remove_table(policy->related_cpus);
	kfree(p);
}

static struct cpufreq_driver exynos9810_cpufreq_driver = {
	.name		= "exynos9810-cpu",
	.flags		= CPUFREQ_NEED_INITIAL_FREQ_CHECK | CPUFREQ_IS_COOLING_DEV,
	.init		= exynos9810_cpufreq_init,
	.exit		= exynos9810_cpufreq_exit,
	.verify		= exynos9810_cpufreq_verify,
	.online		= exynos9810_cpufreq_online,
	.offline	= exynos9810_cpufreq_offline,
	.target_index	= exynos9810_cpufreq_target,
	.get		= exynos9810_cpufreq_get,
};

static int exynos9810_cpufreq_probe(struct platform_device *pdev)
{
	struct exynos9810_acpm *acpm;
	unsigned int ch;
	int ret;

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

	cf->mif = devm_clk_get_optional(&pdev->dev, "mif");
	if (IS_ERR(cf->mif))
		return dev_err_probe(&pdev->dev, PTR_ERR(cf->mif), "MIF clock\n");
	mutex_init(&cf->mif_lock);
	mutex_init(&cf->limit_lock);
	cf->single_max = exynos9810_read_single_max(&pdev->dev);
	cf->big_limit = BIG_MAX_SHARED;

	ret = cpufreq_register_driver(&exynos9810_cpufreq_driver);
	if (ret)
		return ret;

	ret = cpuhp_setup_state_nocalls(CPUHP_BP_PREPARE_DYN,
					"cpufreq/exynos9810:limit",
					exynos9810_big_cpu_prepare,
					exynos9810_big_cpu_dead);
	if (ret < 0)
		goto out_driver;

	register_pm_notifier(&exynos9810_cpufreq_pm_nb);
	register_reboot_notifier(&exynos9810_cpufreq_reboot_nb);
	/* apply the limit for the cores that are on now */
	cpus_read_lock();
	exynos9810_big_apply_limit(exynos9810_big_online());
	cpus_read_unlock();

	return 0;

out_driver:
	cpufreq_unregister_driver(&exynos9810_cpufreq_driver);
	return ret;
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
