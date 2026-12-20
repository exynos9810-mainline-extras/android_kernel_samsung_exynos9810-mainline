/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Shared memory shared by the AP and the Exynos9810 modem (CP) / voice DSP.
 *
 * Layout of the reserved region (offsets from its base):
 *   [0, cp_size)                    CP boot/main images (loaded by cbd)
 *   [cp_size, ipc_offset)           VSS (voice) firmware
 *   [ipc_offset, zmb_offset)        IPC rings of the link device
 *   [zmb_offset, +zmb_size)         zero-copy memory
 *   then                            VSS parameters
 */
#ifndef __LINUX_SHM_IPC_H
#define __LINUX_SHM_IPC_H

#include <linux/types.h>

unsigned long shm_get_phys_base(void);
unsigned int shm_get_phys_size(void);
unsigned int shm_get_boot_size(void);
unsigned int shm_get_cp_size(void);
unsigned int shm_get_ipc_rgn_offset(void);
unsigned int shm_get_ipc_rgn_size(void);
unsigned int shm_get_zmb_size(void);
/* the layout came from the memory map of the CP image */
bool shm_get_use_cp_memory_map_flag(void);
unsigned long shm_get_vss_base(void);
unsigned int shm_get_vss_size(void);
unsigned long shm_get_vparam_base(void);
unsigned int shm_get_vparam_size(void);

int shm_get_security_param2(unsigned long mode, u32 bl_size, unsigned long *param);
int shm_get_security_param3(unsigned long mode, u32 main_size, unsigned long *param);

/* write-combined mappings, valid for the lifetime of the kernel */
void __iomem *shm_request_region(unsigned long sh_addr, unsigned int size);
void __iomem *shm_get_boot_region(void);
void __iomem *shm_get_ipc_region(void);
void __iomem *shm_get_zmb_region(void);
void __iomem *shm_get_vss_region(void);
void __iomem *shm_get_vparam_region(void);
void shm_release_region(void __iomem *v_addr);

/* RAM log of the CP, kept after a crash */
unsigned long shm_get_cplog_base(void);
unsigned int shm_get_cplog_size(void);
int shm_get_cplog_flag(void);
void __iomem *shm_get_cplog_region(void);

#endif /* __LINUX_SHM_IPC_H */
