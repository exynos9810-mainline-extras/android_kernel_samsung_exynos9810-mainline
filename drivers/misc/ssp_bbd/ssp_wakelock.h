/* SPDX-License-Identifier: GPL-2.0 */
/* Android's wake locks, which this driver is written for, as wakeup sources */
#ifndef _SSP_WAKELOCK_H
#define _SSP_WAKELOCK_H

#include <linux/jiffies.h>
#include <linux/pm_wakeup.h>

struct wake_lock {
	struct wakeup_source *ws;
};

#define WAKE_LOCK_SUSPEND	0

static inline void wake_lock_init(struct wake_lock *lock, int type, const char *name)
{
	lock->ws = wakeup_source_register(NULL, name);
}

static inline void wake_lock_destroy(struct wake_lock *lock)
{
	wakeup_source_unregister(lock->ws);
	lock->ws = NULL;
}

static inline void wake_lock(struct wake_lock *lock)
{
	__pm_stay_awake(lock->ws);
}

static inline void wake_lock_timeout(struct wake_lock *lock, long timeout)
{
	__pm_wakeup_event(lock->ws, jiffies_to_msecs(timeout));
}

static inline void wake_unlock(struct wake_lock *lock)
{
	__pm_relax(lock->ws);
}

#endif
