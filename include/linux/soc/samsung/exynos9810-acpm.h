/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Exynos 9810 ACPM (APM firmware) IPC client interface.
 *
 * The APM Cortex-M core runs firmware set up by S-Boot. It owns DVFS and
 * regulator access (speedy bus to the PMICs). The AP talks to it through
 * mailbox registers and message queues in the APM SRAM.
 */
#ifndef __LINUX_SOC_SAMSUNG_EXYNOS9810_ACPM_H
#define __LINUX_SOC_SAMSUNG_EXYNOS9810_ACPM_H

#include <linux/err.h>
#include <linux/types.h>

struct device;
struct device_node;
struct exynos9810_acpm;

/* DVFS domain ids understood by the firmware (index into the vendor ACPM vclk list) */
enum exynos9810_acpm_dvfs_domain {
	ACPM_DVFS_MIF,
	ACPM_DVFS_INT,
	ACPM_DVFS_CPUCL0,	/* LITTLE, Cortex-A55 */
	ACPM_DVFS_CPUCL1,	/* big, Mongoose M3 */
	ACPM_DVFS_G3D,
	ACPM_DVFS_INTCAM,
	ACPM_DVFS_FSYS0,
	ACPM_DVFS_CAM,
	ACPM_DVFS_DISP,
	ACPM_DVFS_AUD,
	ACPM_DVFS_IVA,
	ACPM_DVFS_SCORE,
	ACPM_DVFS_CP,
};

#if IS_ENABLED(CONFIG_EXYNOS9810_ACPM)
/*
 * Look up the firmware interface and IPC channel from a "samsung,acpm = <&acpm CH>"
 * property of @np. Returns -EPROBE_DEFER until the ACPM driver has probed.
 */
struct exynos9810_acpm *exynos9810_acpm_get(struct device_node *np, unsigned int *channel);

/* One synchronous request/response on @channel. @cmd is four words, in and out. */
int exynos9810_acpm_xfer(struct exynos9810_acpm *acpm, unsigned int channel, u32 cmd[4]);
void exynos9810_acpm_dump_log(struct exynos9810_acpm *acpm);

int exynos9810_acpm_dvfs_set(struct exynos9810_acpm *acpm, unsigned int channel,
			     unsigned int domain, unsigned long khz);
/* for restart handlers: no locks, no sleeping */
int exynos9810_acpm_dvfs_set_atomic(struct exynos9810_acpm *acpm, unsigned int channel,
				    unsigned int domain, unsigned long khz);
int exynos9810_acpm_dvfs_get(struct exynos9810_acpm *acpm, unsigned int channel,
			     unsigned int domain, unsigned long *khz);

/* PMIC register access through the firmware (speedy bus); @pmic selects the chip */
int exynos9810_acpm_pmic_read(struct exynos9810_acpm *acpm, unsigned int channel,
			      u8 pmic, u8 reg, u8 *val);
int exynos9810_acpm_pmic_write(struct exynos9810_acpm *acpm, unsigned int channel,
			       u8 pmic, u8 reg, u8 val);
int exynos9810_acpm_pmic_update(struct exynos9810_acpm *acpm, unsigned int channel,
				u8 pmic, u8 reg, u8 val, u8 mask);
#else
static inline struct exynos9810_acpm *exynos9810_acpm_get(struct device_node *np,
							   unsigned int *channel)
{
	return ERR_PTR(-ENODEV);
}
#endif

#endif
