// SPDX-License-Identifier: GPL-2.0
/*
 * Helpers for the pieces of the 4.9 kernel API the camera driver relied on
 * that no longer exist.
 */
#include <linux/atomic.h>
#include <linux/clk.h>
#include <linux/cpufreq.h>
#include <linux/pm_qos.h>
#include <linux/dcache.h>
#include <linux/fs.h>
#include <linux/hardirq.h>
#include <linux/kthread.h>
#include <linux/mount.h>
#include <linux/namei.h>
#include <linux/percpu.h>
#include <linux/preempt.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/xarray.h>
#include <linux/timer.h>
#include <asm/fpsimd.h>
#include <asm/neon.h>
#include <asm/processor.h>
#include <asm/simd.h>

int fimc_is_file_access(const char *name)
{
	struct path path;
	int ret;

	ret = kern_path(name, LOOKUP_FOLLOW, &path);
	if (!ret)
		path_put(&path);

	return ret;
}

int fimc_is_file_unlink(const char *name)
{
	struct path path;
	struct dentry *parent;
	int ret;

	ret = kern_path(name, 0, &path);
	if (ret)
		return ret;

	parent = dget_parent(path.dentry);
	ret = mnt_want_write(path.mnt);
	if (!ret) {
		inode_lock_nested(d_inode(parent), I_MUTEX_PARENT);
		ret = vfs_unlink(mnt_idmap(path.mnt), d_inode(parent), path.dentry, NULL);
		inode_unlock(d_inode(parent));
		mnt_drop_write(path.mnt);
	}
	dput(parent);
	path_put(&path);

	return ret;
}

/*
 * FP/SIMD for the ISP library.
 *
 * In task context kernel mode NEON is used. Its state buffer has to stay
 * valid until the matching end, as the scheduler saves the registers into it,
 * so it is allocated with the task's first use and found again through
 * kernel_fpsimd_state; nesting is counted in it.
 *
 * Interrupt handlers and code running with interrupts off cannot use kernel
 * mode NEON. There the registers of whatever was interrupted are saved on a
 * per-CPU stack and put back afterwards.
 */
struct fimc_is_fpsimd_ctx {
	struct user_fpsimd_state state;
	unsigned int depth;
};

#define FIMC_IS_FPSIMD_IRQ_DEPTH	4

struct fimc_is_fpsimd_irq {
	struct user_fpsimd_state state[FIMC_IS_FPSIMD_IRQ_DEPTH];
	unsigned int depth;
};

static DEFINE_PER_CPU(struct fimc_is_fpsimd_irq, fimc_is_fpsimd_irq);

static struct fimc_is_fpsimd_ctx *fimc_is_fpsimd_current(void)
{
	if (in_interrupt() || !test_thread_flag(TIF_KERNEL_FPSTATE) ||
	    !current->thread.kernel_fpsimd_state)
		return NULL;

	return container_of(current->thread.kernel_fpsimd_state,
			    struct fimc_is_fpsimd_ctx, state);
}

static void fimc_is_fpsimd_irq_get(void)
{
	struct fimc_is_fpsimd_irq *irq = this_cpu_ptr(&fimc_is_fpsimd_irq);

	if (WARN_ON_ONCE(irq->depth >= FIMC_IS_FPSIMD_IRQ_DEPTH))
		return;

	fpsimd_save_state(&irq->state[irq->depth++]);
}

static void fimc_is_fpsimd_irq_put(void)
{
	struct fimc_is_fpsimd_irq *irq = this_cpu_ptr(&fimc_is_fpsimd_irq);

	if (WARN_ON_ONCE(!irq->depth))
		return;

	fpsimd_load_state(&irq->state[--irq->depth]);
}

void fimc_is_fpsimd_get(void)
{
	struct fimc_is_fpsimd_ctx *ctx = fimc_is_fpsimd_current();

	if (ctx) {
		ctx->depth++;
		return;
	}

	if (in_interrupt() || irqs_disabled()) {
		fimc_is_fpsimd_irq_get();
		return;
	}

	ctx = kzalloc(sizeof(*ctx), preemptible() ? GFP_KERNEL : GFP_ATOMIC);
	if (WARN_ON(!ctx))
		return;

	ctx->depth = 1;
	kernel_neon_begin(&ctx->state);
}

void fimc_is_fpsimd_put(void)
{
	struct fimc_is_fpsimd_ctx *ctx = fimc_is_fpsimd_current();

	if (!ctx) {
		fimc_is_fpsimd_irq_put();
		return;
	}

	if (--ctx->depth)
		return;

	kernel_neon_end(&ctx->state);
	kfree(ctx);
}

/*
 * kthread_worker_fn() for the threads that run the library all the time keep the registers for their
 * whole life instead of taking them for every call.
 */
void fimc_is_fpsimd_thread_enter(void)
{
	fimc_is_fpsimd_get();
}

void fimc_is_fpsimd_thread_exit(void)
{
	fimc_is_fpsimd_put();
}

int fimc_is_fpsimd_worker_fn(void *worker)
{
	int ret;

	fimc_is_fpsimd_thread_enter();
	ret = kthread_worker_fn(worker);
	fimc_is_fpsimd_thread_exit();

	return ret;
}

static int fimc_is_qos_cpu(enum fimc_is_qos_class class)
{
	switch (class) {
	case PM_QOS_CLUSTER0_FREQ_MIN:
	case PM_QOS_CLUSTER0_FREQ_MAX:
		return 0;
	case PM_QOS_CLUSTER1_FREQ_MIN:
	case PM_QOS_CLUSTER1_FREQ_MAX:
		return 4;
	default:
		return -1;
	}
}

/*
 * Bus and camera domain requests raise the clocks the APM firmware scales. The
 * minimum rate keeps another user's vote (the display's) from undercutting the
 * camera. It cannot lower a clock again, as the framework forgets the rate that
 * was asked for before the minimum raised it, so remember that rate and set it
 * back. Without an earlier vote, fall back to the lowest rate the 4.9 kernel ran
 * the domain at. While the camera has a vote, a domain may also need more than
 * it asks for.
 */
static struct fimc_is_qos_domain {
	const char *name;
	unsigned long floor_khz;
	unsigned long active_khz;
	/* for a clock that takes minimums only, the highest it accepts */
	unsigned long max_khz;
	struct clk *clk;
	unsigned long base;
	bool voted;
} fimc_is_qos_domains[] = {
	[PM_QOS_DEVICE_THROUGHPUT] = { "int", 107000 },
	/* the ISP buses run at 466 MHz: the 4.9 kernel's level for that is 690 */
	[PM_QOS_INTCAM_THROUGHPUT] = { "intcam", 630000, 690000 },
	[PM_QOS_CAM_THROUGHPUT] = { "cam", 590000 },
	[PM_QOS_BUS_THROUGHPUT] = { "mif", .max_khz = 1794000 },
};

int fimc_is_qos_probe(struct device *dev)
{
	struct fimc_is_qos_domain *d;
	int i;

	for (i = 0; i < ARRAY_SIZE(fimc_is_qos_domains); i++) {
		d = &fimc_is_qos_domains[i];
		if (!d->name)
			continue;

		d->clk = devm_clk_get(dev, d->name);
		if (IS_ERR(d->clk))
			return dev_err_probe(dev, PTR_ERR(d->clk), "no %s clock\n",
					     d->name);
	}

	return 0;
}

/* @khz == 0 releases the vote */
static void fimc_is_qos_vote(enum fimc_is_qos_class class, s32 khz)
{
	struct fimc_is_qos_domain *d;
	unsigned long min, rate;
	int ret;

	if (class >= ARRAY_SIZE(fimc_is_qos_domains))
		return;

	d = &fimc_is_qos_domains[class];
	if (IS_ERR_OR_NULL(d->clk))
		return;

	if (!d->voted) {
		if (!khz)
			return;
		d->base = clk_get_rate(d->clk);
		d->voted = true;
	}

	min = khz ? max_t(unsigned long, khz, d->active_khz) * 1000UL : 0;
	rate = max3(min, d->base, d->floor_khz * 1000);
	if (d->max_khz) {
		ret = clk_set_min_rate(d->clk, min(min, d->max_khz * 1000));
	} else {
		ret = clk_set_min_rate(d->clk, min);
		if (!ret)
			ret = clk_set_rate(d->clk, rate);
	}
	if (ret)
		pr_warn("fimc-is: %s clock vote of %d kHz failed: %d\n",
			d->name, khz, ret);

	if (!khz)
		d->voted = false;
}

int fimc_is_qos_add_request(struct fimc_is_qos_request *req,
			    enum fimc_is_qos_class class, s32 value)
{
	int cpu = fimc_is_qos_cpu(class);
	int ret;

	memset(req, 0, sizeof(*req));
	req->class = class;
	req->value = value;

	if (cpu >= 0) {
		req->policy = cpufreq_cpu_get(cpu);
		if (!req->policy)
			return -ENODEV;

		ret = freq_qos_add_request(&req->policy->constraints, &req->freq,
				(class == PM_QOS_CLUSTER0_FREQ_MIN || class == PM_QOS_CLUSTER1_FREQ_MIN) ?
					FREQ_QOS_MIN : FREQ_QOS_MAX, value);
		if (ret < 0) {
			cpufreq_cpu_put(req->policy);
			req->policy = NULL;
			return ret;
		}
	}

	fimc_is_qos_vote(class, value);
	req->active = true;
	return 0;
}

void fimc_is_qos_update_request(struct fimc_is_qos_request *req, s32 value)
{
	if (!req->active)
		return;

	req->value = value;
	if (req->policy)
		freq_qos_update_request(&req->freq, value);
	else
		fimc_is_qos_vote(req->class, value);
}

void fimc_is_qos_remove_request(struct fimc_is_qos_request *req)
{
	if (!req->active)
		return;

	if (req->policy) {
		freq_qos_remove_request(&req->freq);
		cpufreq_cpu_put(req->policy);
	} else {
		fimc_is_qos_vote(req->class, 0);
	}
	memset(req, 0, sizeof(*req));
}

static void fimc_is_timer_expired(struct timer_list *timer)
{
	struct fimc_is_timer *t = container_of(timer, struct fimc_is_timer, timer);

	if (t->function)
		t->function(t->data);
}

void fimc_is_timer_init(struct fimc_is_timer *t)
{
	timer_setup(&t->timer, fimc_is_timer_expired, 0);
}

void fimc_is_timer_setup(struct fimc_is_timer *t, void (*function)(unsigned long),
			 unsigned long data)
{
	fimc_is_timer_init(t);
	t->function = function;
	t->data = data;
}

void fimc_is_timer_add(struct fimc_is_timer *t)
{
	t->timer.expires = t->expires;
	add_timer(&t->timer);
}

int fimc_is_timer_mod(struct fimc_is_timer *t, unsigned long expires)
{
	t->expires = expires;
	return mod_timer(&t->timer, expires);
}

int fimc_is_timer_del(struct fimc_is_timer *t)
{
	return timer_delete(&t->timer);
}

int fimc_is_timer_del_sync(struct fimc_is_timer *t)
{
	return timer_delete_sync(&t->timer);
}

enum hrtimer_restart fimc_is_hrtimer_unset(struct hrtimer *timer)
{
	return HRTIMER_NORESTART;
}

static DEFINE_XARRAY(fimc_is_v4l2_ctrl_ops_map);

void fimc_is_v4l2_set_ctrl_ops(struct v4l2_subdev *sd, const struct fimc_is_v4l2_ctrl_ops *ops)
{
	xa_store(&fimc_is_v4l2_ctrl_ops_map, (unsigned long)sd, (void *)ops, GFP_KERNEL);
}

const struct fimc_is_v4l2_ctrl_ops *fimc_is_v4l2_get_ctrl_ops(struct v4l2_subdev *sd)
{
	return xa_load(&fimc_is_v4l2_ctrl_ops_map, (unsigned long)sd);
}
