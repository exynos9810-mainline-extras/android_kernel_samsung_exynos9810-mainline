/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Renames and moved declarations between the 4.9 kernel this driver was written
 * for and the current one. Included into every file of the driver by the Makefile.
 */
#ifndef FIMC_IS_COMPAT_H
#define FIMC_IS_COMPAT_H

#include <linux/io.h>
#include <linux/ktime.h>
#include <linux/pinctrl/consumer.h>
#include <linux/printk.h>
#include <linux/random.h>
#include <linux/sched/clock.h>
#include <linux/timekeeping.h>
#include <linux/vmalloc.h>

/* 4.9: ioremap_nocache() was the device mapping, ioremap() is it now */
#define ioremap_nocache		ioremap
#define devm_ioremap_nocache	devm_ioremap

#define pr_warning		pr_warn

/* the driver uses struct timeval for microsecond time stamps and statistics */
#define timeval			__kernel_old_timeval

static inline void do_gettimeofday(struct timeval *tv)
{
	struct timespec64 ts;

	ktime_get_real_ts64(&ts);
	tv->tv_sec = ts.tv_sec;
	tv->tv_usec = ts.tv_nsec / NSEC_PER_USEC;
}

static inline struct timeval ktime_to_timeval(const ktime_t kt)
{
	struct timeval tv = {
		.tv_sec = div_s64(kt, NSEC_PER_SEC),
		.tv_usec = div_s64(kt % NSEC_PER_SEC, NSEC_PER_USEC),
	};

	return tv;
}

/*
 * Kernel file access. The address limit is gone: kernel_read()/kernel_write()
 * take kernel buffers, so set_fs() is a no-op and the saved value is unused.
 */
typedef int mm_segment_t;
#define KERNEL_DS		0
#define get_fs()		0
#define set_fs(fs)		((void)(fs))

int fimc_is_file_access(const char *name);
int fimc_is_file_unlink(const char *name);

#define sys_access(name, mode)	fimc_is_file_access(name)
#define sys_unlink(name)	fimc_is_file_unlink(name)
#define sys_umask(mask)		0

/*
 * 4.9 had no FP/SIMD in kernel threads without help from the arch code; the
 * ISP library is native code using it. Use kernel mode NEON, which is
 * preemptible and context switched, around every call into it.
 */
struct task_struct;

void fimc_is_fpsimd_get(void);
void fimc_is_fpsimd_put(void);
void fimc_is_fpsimd_thread_enter(void);
void fimc_is_fpsimd_thread_exit(void);
int fimc_is_fpsimd_worker_fn(void *worker);

#define fpsimd_get()		fimc_is_fpsimd_get()
#define fpsimd_put()		fimc_is_fpsimd_put()
/* the worker threads keep the registers for good, see fimc_is_fpsimd_worker_fn() */
#define fpsimd_set_task_using(t)	((void)(t))
#define fpsimd_clr_task_using(t)	((void)(t))

/*
 * Performance requests. The 4.9 Exynos pm_qos classes had no mainline
 * equivalent: CPU frequency limits map to frequency QoS of the cluster's
 * cpufreq policy, bus and camera domain throughput to minimum rates of the
 * ACPM DVFS clocks. CPU hotplug requests have no provider and are only
 * recorded.
 */
#include <linux/cpufreq.h>
#include <linux/pm_qos.h>

enum fimc_is_qos_class {
	PM_QOS_CLUSTER0_FREQ_MIN,
	PM_QOS_CLUSTER0_FREQ_MAX,
	PM_QOS_CLUSTER1_FREQ_MIN,
	PM_QOS_CLUSTER1_FREQ_MAX,
	PM_QOS_DEVICE_THROUGHPUT,
	PM_QOS_INTCAM_THROUGHPUT,
	PM_QOS_CAM_THROUGHPUT,
	PM_QOS_BUS_THROUGHPUT,
	PM_QOS_CPU_ONLINE_MIN,
};

struct fimc_is_qos_request {
	bool active;
	enum fimc_is_qos_class class;
	s32 value;
	struct cpufreq_policy *policy;
	struct freq_qos_request freq;
};

struct device;

int fimc_is_qos_probe(struct device *dev);
int fimc_is_qos_add_request(struct fimc_is_qos_request *req,
			    enum fimc_is_qos_class class, s32 value);
void fimc_is_qos_update_request(struct fimc_is_qos_request *req, s32 value);
void fimc_is_qos_remove_request(struct fimc_is_qos_request *req);

static inline bool fimc_is_qos_request_active(struct fimc_is_qos_request *req)
{
	return req->active;
}

/* Secure monitor calls: command in x0, arguments in x1..x3, result in x0 */
#include <linux/arm-smccc.h>

static inline int exynos_smc(unsigned long cmd, unsigned long arg1,
			     unsigned long arg2, unsigned long arg3)
{
	struct arm_smccc_res res;

	arm_smccc_smc(cmd, arg1, arg2, arg3, 0, 0, 0, 0, &res);

	return res.a0;
}

#include <asm/cacheflush.h>
#include <linux/gpio.h>
#include <linux/random.h>
#include <linux/string.h>

#define V4L2_SUBDEV_NAME_SIZE	32
/* routed an interrupt to all CPUs of the group; the GIC here has no such flag */
#define IRQF_GIC_MULTI_TARGET	0

#define __gpio_set_value(gpio, value)	gpio_set_value(gpio, value)
static inline unsigned int get_random_int(void)
{
	return get_random_u32();
}
#define strlcpy(dst, src, size)	strscpy(dst, src, size)
#define __flush_dcache_area(addr, len)	\
	dcache_clean_inval_poc((unsigned long)(addr), (unsigned long)(addr) + (len))

/* exact strncpy() semantics, the library function is gone */
static inline char *strncpy(char *dst, const char *src, size_t n)
{
	size_t i;

	for (i = 0; i < n && src[i]; i++)
		dst[i] = src[i];
	for (; i < n; i++)
		dst[i] = '\0';

	return dst;
}

/*
 * 4.9 timers took an unsigned long argument that struct timer_list kept in its
 * data field, and the library creates them with an arbitrary callback. Keep
 * that interface on top of the current timers.
 */
#include <linux/hrtimer.h>
#include <linux/timer.h>

struct fimc_is_timer {
	struct timer_list timer;
	unsigned long expires;
	unsigned long data;
	void (*function)(unsigned long data);
};

void fimc_is_timer_init(struct fimc_is_timer *t);
void fimc_is_timer_setup(struct fimc_is_timer *t, void (*function)(unsigned long),
			 unsigned long data);
void fimc_is_timer_add(struct fimc_is_timer *t);
int fimc_is_timer_mod(struct fimc_is_timer *t, unsigned long expires);
int fimc_is_timer_del(struct fimc_is_timer *t);
int fimc_is_timer_del_sync(struct fimc_is_timer *t);

enum hrtimer_restart fimc_is_hrtimer_unset(struct hrtimer *timer);

/* the callback is assigned afterwards through timer->function */
#define hrtimer_init(timer, clock, mode)	\
	hrtimer_setup(timer, fimc_is_hrtimer_unset, clock, mode)

#include <linux/semaphore.h>

/* tasks sleeping on a semaphore */
#define fimc_is_sema_waiting(sem)	(!!READ_ONCE((sem)->first_waiter))

/*
 * The sub-device operations the V4L2 core dropped (controls, extended
 * controls and stream parameters). The driver's sub-devices (CSI, sensor
 * modules, PDP, actuator, flash) keep implementing them; they are looked up by
 * sub-device.
 */
#include <media/v4l2-subdev.h>

struct fimc_is_v4l2_ctrl_ops {
	int (*g_ctrl)(struct v4l2_subdev *sd, struct v4l2_control *ctrl);
	int (*s_ctrl)(struct v4l2_subdev *sd, struct v4l2_control *ctrl);
	int (*g_ext_ctrls)(struct v4l2_subdev *sd, struct v4l2_ext_controls *ctrls);
	int (*s_ext_ctrls)(struct v4l2_subdev *sd, struct v4l2_ext_controls *ctrls);
	int (*s_parm)(struct v4l2_subdev *sd, struct v4l2_streamparm *param);
};

void fimc_is_v4l2_set_ctrl_ops(struct v4l2_subdev *sd, const struct fimc_is_v4l2_ctrl_ops *ops);
const struct fimc_is_v4l2_ctrl_ops *fimc_is_v4l2_get_ctrl_ops(struct v4l2_subdev *sd);

#define fimc_is_v4l2_call(sd, op, args...)				\
({									\
	struct v4l2_subdev *__sd = (sd);				\
	const struct fimc_is_v4l2_ctrl_ops *__ops =			\
		__sd ? fimc_is_v4l2_get_ctrl_ops(__sd) : NULL;		\
	int __ret;							\
									\
	if (!__sd)							\
		__ret = -ENODEV;					\
	else if (!__ops || !__ops->op)					\
		__ret = -ENOIOCTLCMD;					\
	else								\
		__ret = __ops->op(__sd, ##args);			\
	__ret;								\
})

#include <media/v4l2-dev.h>

#define VFL_TYPE_GRABBER	VFL_TYPE_VIDEO

/*
 * The probe functions of the sub-drivers run before the core driver has
 * probed (they are deferred then), when fimc_is_dev is still NULL.
 */
#define fimc_is_get_core()	((struct fimc_is_core *)(fimc_is_dev ? dev_get_drvdata(fimc_is_dev) : NULL))

#endif /* FIMC_IS_COMPAT_H */
