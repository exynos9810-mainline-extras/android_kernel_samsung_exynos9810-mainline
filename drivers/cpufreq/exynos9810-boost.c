// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 big core boosting.
 *
 * The Mongoose M3 cluster runs up to 1794 MHz with three or four cores on,
 * 2314 MHz with two and 2704 MHz with one (exynos9810-cpufreq enforces this).
 * With only one or two heavy tasks in the system, turn the spare big cores
 * off so those tasks can run faster. The rules and thresholds are those of
 * the vendor kernel's "hotplug governor" (exynos-hotplug_governor.c,
 * Copyright (c) 2015-2016 Samsung Electronics).
 */

#define pr_fmt(fmt) "exynos9810-boost: " fmt

#include <linux/cpu.h>
#include <linux/cpumask.h>
#include <linux/init.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/sched.h>
#include <linux/sched/topology.h>
#include <linux/soc/samsung/exynos9810-cpufreq.h>
#include <linux/topology.h>
#include <linux/workqueue.h>

#include <asm/cputype.h>
#include <asm/smp_plat.h>

/* Utilisation thresholds, on the scheduler's capacity scale (1024) */
#define BIG_HEAVY		600
#define BIG_IDLE		106
#define LITTLE_HEAVY		180
#define LITTLE_IDLE		46
#define CLUSTER_BUSY_PERCENT	65

#define SAMPLE_ACTIVE_MS	16
#define SAMPLE_IDLE_MS		100
/* Samples a smaller core count must hold before cores are turned off */
#define BOOST_HOLD		2

static struct cpumask little_cpus, big_cpus;
/* big cores this driver turned off, so it never revives anyone else's */
static struct cpumask parked_cpus;
static struct workqueue_struct *boost_wq;
static struct delayed_work boost_work;
static bool boost_enabled = true;
static unsigned int mode = 4;	/* big cores wanted on: 1, 2 or 4 */
static unsigned int candidate, held;
static unsigned long switches;
/* protects the core switching state above */
static DEFINE_MUTEX(boost_lock);
static unsigned int holds;

static bool cluster_busy(const struct cpumask *cpus)
{
	unsigned long load = 0, capacity = 0;
	unsigned int cpu;

	for_each_cpu_and(cpu, cpus, cpu_online_mask) {
		unsigned long max = arch_scale_cpu_capacity(cpu);

		load += min(sched_cpu_util(cpu), max);
		capacity += max;
	}

	return load * 100 > capacity * CLUSTER_BUSY_PERCENT;
}

/*
 * Number of CPUs of a cluster that need a core of their own. On the big
 * cluster a moderately loaded core counts too, once there is a heavy one.
 */
static unsigned int heavy_cpus(const struct cpumask *cpus, unsigned int heavy,
			       unsigned int idle, bool count_active)
{
	unsigned int cpu, nr_heavy = 0, nr_active = 0;

	/* While boosted, leave some slack before changing again */
	if (mode != 4) {
		heavy = heavy * 9 / 10;
		idle = idle * 11 / 10;
	}

	for_each_cpu_and(cpu, cpus, cpu_online_mask) {
		unsigned long util = sched_cpu_util(cpu);

		if (util >= heavy)
			nr_heavy++;
		else if (count_active && util >= idle)
			nr_active++;
	}

	return nr_heavy ? nr_heavy + nr_active : 0;
}

static unsigned int pick_mode(void)
{
	unsigned int big, little;

	if (holds || !READ_ONCE(boost_enabled) || !exynos9810_cpufreq_can_boost())
		return 4;

	if (cluster_busy(&big_cpus) && cluster_busy(&little_cpus))
		return 4;

	big = heavy_cpus(&big_cpus, BIG_HEAVY, BIG_IDLE, true);
	little = heavy_cpus(&little_cpus, LITTLE_HEAVY, LITTLE_IDLE, false);

	if (!big && !little)
		return 4;
	if (big == 1 && !little)
		return 1;
	if ((big == 2 && !little) || (big == 1 && little == 1))
		return 2;
	if (big + little > 2)
		return 4;

	return mode;
}

static void set_big_cores(unsigned int wanted)
{
	int cpu;

	/* forget cores that somebody else turned back on */
	cpumask_andnot(&parked_cpus, &parked_cpus, cpu_online_mask);

	/* turn off from the highest number down, never the first big core */
	for (cpu = cpumask_last(&big_cpus); cpu > (int)cpumask_first(&big_cpus); cpu--) {
		if (cpumask_weight_and(&big_cpus, cpu_online_mask) <= wanted)
			break;
		if (cpu_online(cpu) && !remove_cpu(cpu))
			cpumask_set_cpu(cpu, &parked_cpus);
	}

	for_each_cpu(cpu, &parked_cpus) {
		if (cpumask_weight_and(&big_cpus, cpu_online_mask) >= wanted)
			break;
		if (!add_cpu(cpu))
			cpumask_clear_cpu(cpu, &parked_cpus);
	}
}

void exynos9810_boost_hold(void)
{
	mutex_lock(&boost_lock);
	holds++;
	if (mode != 4) {
		mode = 4;
		switches++;
	}
	held = 0;
	set_big_cores(4);
	mutex_unlock(&boost_lock);
}

void exynos9810_boost_release(void)
{
	mutex_lock(&boost_lock);
	if (!WARN_ON(!holds))
		holds--;
	mutex_unlock(&boost_lock);
}

static void boost_work_fn(struct work_struct *work)
{
	unsigned int target;
	bool active;

	mutex_lock(&boost_lock);
	target = pick_mode();
	if (target < mode) {
		held = target == candidate ? held + 1 : 1;
		candidate = target;
		if (held < BOOST_HOLD)
			goto out;
	}
	held = 0;

	if (target != mode) {
		mode = target;
		switches++;
	}
	/* also retries a core that could not be changed last time */
	if (mode == 4 ? !cpumask_empty(&parked_cpus) :
			cpumask_weight_and(&big_cpus, cpu_online_mask) != mode)
		set_big_cores(mode);
out:
	active = mode != 4 || held ||
		 heavy_cpus(&big_cpus, BIG_IDLE, BIG_IDLE, false) ||
		 heavy_cpus(&little_cpus, LITTLE_HEAVY, LITTLE_IDLE, false);
	mutex_unlock(&boost_lock);
	queue_delayed_work(boost_wq, &boost_work,
			   msecs_to_jiffies(active ? SAMPLE_ACTIVE_MS : SAMPLE_IDLE_MS));
}

module_param_named(boost, boost_enabled, bool, 0644);
MODULE_PARM_DESC(boost, "Turn spare big cores off to run the others faster");
module_param_named(cores, mode, uint, 0444);
MODULE_PARM_DESC(cores, "Big cores currently wanted on");
module_param(switches, ulong, 0444);

static int __init exynos9810_boost_init(void)
{
	unsigned int cpu;

	if (!of_machine_is_compatible("samsung,exynos9810"))
		return 0;

	for_each_possible_cpu(cpu) {
		if (MPIDR_AFFINITY_LEVEL(cpu_logical_map(cpu), 1))
			cpumask_set_cpu(cpu, &big_cpus);
		else
			cpumask_set_cpu(cpu, &little_cpus);
	}

	/* freezable: no core changes while the system suspends and resumes */
	boost_wq = alloc_ordered_workqueue("exynos9810_boost", WQ_FREEZABLE);
	if (!boost_wq)
		return -ENOMEM;

	INIT_DELAYED_WORK(&boost_work, boost_work_fn);
	/* leave all cores to the boot */
	queue_delayed_work(boost_wq, &boost_work, msecs_to_jiffies(30000));

	return 0;
}
late_initcall(exynos9810_boost_init);
