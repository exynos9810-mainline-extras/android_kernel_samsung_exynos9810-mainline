// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 EL3 monitor support: debug memory, smart exception handler and
 * lock-up reasons.
 *
 * Derived from the Samsung 4.9 exynos-el3_mon driver. The monitor and the
 * loadable firmware (LDFW) services running under it (secure camera, DRM,
 * ...) report their faults to the kernel through three calls:
 *
 *  - SET_DEBUG_MEM hands the monitor two pages to dump registers into,
 *  - SET_SEH_ADDRESS registers the kernel function the monitor jumps to when
 *    an LDFW takes an exception,
 *  - GET_LOCKUP_REASON asks which cores are stuck in the monitor after an
 *    exception it could not report.
 *
 * Without a registered handler, a fault inside an LDFW leaves the monitor
 * spinning and the whole SoC looks dead (this is what the secure camera
 * prepare call did).
 */

#include <linux/arm-smccc.h>
#include <linux/cacheflush.h>
#include <linux/console.h>
#include <linux/init.h>
#include <linux/panic.h>
#include <linux/printk.h>
#include <linux/slab.h>

#define SMC_CMD_SET_DEBUG_MEM		((unsigned long)-120)
#define SMC_CMD_GET_LOCKUP_REASON	((unsigned long)-121)
#define SMC_CMD_SET_SEH_ADDRESS		((unsigned long)-123)

/* the monitor lays its records out for the 8 cores of the SoC */
#define EL3_NR_CPUS			8

static char *smc_debug_mem;

struct el3_exception_info {
	unsigned long exception_type;
	unsigned long sp_el1;
	unsigned long sp_el3;
	unsigned long elr_el3;
	unsigned long esr_el3;
};

struct el3_lockup_info {
	struct el3_exception_info exception_info[EL3_NR_CPUS];
};

static unsigned long el3_smc(unsigned long cmd, unsigned long a1, unsigned long a2, unsigned long a3)
{
	struct arm_smccc_res res;

	arm_smccc_smc(cmd, a1, a2, a3, 0, 0, 0, 0, &res);
	return res.a0;
}

/* The monitor calls this at EL1 when an LDFW with SMC id @id faulted. */
static void __used el3_smart_exception_handler(unsigned int id, unsigned long elr,
					       unsigned long esr, unsigned long sctlr,
					       unsigned long ttbr, unsigned long tcr,
					       unsigned long x6, unsigned int offset)
{
	int i;

	pr_emerg("el3_mon: exception in %s 0x%x\n", id ? "the LDFW with SMC id" : "the EL3 monitor", id);
	pr_emerg("el3_mon: elr 0x%016lx esr 0x%016lx sctlr 0x%016lx\n", elr, esr, sctlr);
	pr_emerg("el3_mon: ttbr 0x%016lx tcr 0x%016lx lr/scr 0x%016lx\n", ttbr, tcr, x6);

	if (!id && smc_debug_mem && offset && offset < PAGE_SIZE * 2 && !(offset % 8)) {
		unsigned long *regs = (unsigned long *)(smc_debug_mem + offset);

		for (i = 0; i < 31; i++)
			pr_emerg("el3_mon: x%02d 0x%016lx\n", i, regs[i]);
	}
	console_flush_on_panic(CONSOLE_FLUSH_PENDING);
	panic("exception reported by the EL3 monitor");
}

static const char * const ename[] = { "sync", "irq", "fiq", "async", "stack corruption", "unknown" };

/* Print which cores the monitor says are stuck in it; returns how many. */
static int el3_report_lockups(void)
{
	struct el3_lockup_info *info;
	unsigned long ret;
	int i, count = 0;

	info = kzalloc(PAGE_SIZE, GFP_KERNEL);
	if (!info)
		return 0;
	dcache_clean_inval_poc((unsigned long)info, (unsigned long)info + PAGE_SIZE);

	ret = el3_smc(SMC_CMD_GET_LOCKUP_REASON, virt_to_phys(info), PAGE_SIZE, 0);
	if (ret) {
		pr_info("el3_mon: no lock-up record (%#lx)\n", ret);
		goto out;
	}
	dcache_inval_poc((unsigned long)info, (unsigned long)info + PAGE_SIZE);

	for (i = 0; i < EL3_NR_CPUS; i++) {
		unsigned long type = info->exception_info[i].exception_type;
		int kind;

		if (!type)
			continue;
		count++;
		kind = (type & 0xf) > 6 ? 5 : ((type & 0xf) ? (type & 0xf) - 2 : 5);
		if (kind < 0)
			kind = 5;
		pr_emerg("el3_mon: core %d stuck in the EL3 monitor: %s exception from EL%d\n",
			 i, ename[kind], (type >> 63) ? 3 : 1);
		pr_emerg("el3_mon: core %d elr 0x%lx sp_el1 0x%lx sp_el3 0x%lx esr_el3 0x%lx type 0x%lx\n",
			 i, info->exception_info[i].elr_el3, info->exception_info[i].sp_el1,
			 info->exception_info[i].sp_el3, info->exception_info[i].esr_el3, type);
	}
out:
	kfree(info);
	return count;
}

static int __init el3_mon_init(void)
{
	unsigned int size = PAGE_SIZE * 2;
	unsigned long ret;

	/* what the monitor recorded about a lock-up before the last reset, if anything */
	el3_report_lockups();

	smc_debug_mem = kzalloc(size, GFP_KERNEL);
	if (smc_debug_mem) {
		dcache_clean_inval_poc((unsigned long)smc_debug_mem, (unsigned long)smc_debug_mem + size);
		ret = el3_smc(SMC_CMD_SET_DEBUG_MEM, virt_to_phys(smc_debug_mem), size, 0);
		if (ret != size) {
			/* retail monitors do not take one */
			pr_info("el3_mon: debug memory refused (%#lx)\n", ret);
			kfree(smc_debug_mem);
			smc_debug_mem = NULL;
		}
	}

	ret = el3_smc(SMC_CMD_SET_SEH_ADDRESS, (unsigned long)el3_smart_exception_handler, 0, 0);
	if (ret)
		pr_err("el3_mon: exception handler refused (%#lx)\n", ret);
	else
		pr_info("el3_mon: exception handler registered\n");
	return 0;
}
arch_initcall(el3_mon_init);
