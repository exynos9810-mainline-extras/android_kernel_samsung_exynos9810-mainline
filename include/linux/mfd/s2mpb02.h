/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Samsung S2MPB02 camera PMIC: registers shared by its sub-drivers
 *
 * Based on the Samsung 4.9 driver (include/linux/mfd/s2mpb02-private.h).
 */
#ifndef __LINUX_MFD_S2MPB02_H
#define __LINUX_MFD_S2MPB02_H

#define S2MPB02_REG_ID		0x00
#define S2MPB02_REG_INT1	0x01
#define S2MPB02_REG_INT1M	0x02
#define S2MPB02_REG_ST1		0x03
#define S2MPB02_REG_CTRL	0x04
#define S2MPB02_REG_BBEN_DBT	0x09
#define S2MPB02_REG_B1CTRL1	0x0b
#define S2MPB02_REG_B1CTRL2	0x0c
#define S2MPB02_REG_B2CTRL1	0x0d
#define S2MPB02_REG_B2CTRL2	0x0e
#define S2MPB02_REG_BB1CTRL1	0x0f
#define S2MPB02_REG_BB1CTRL2	0x10
#define S2MPB02_REG_BUCK_RAMP	0x11
#define S2MPB02_REG_FLED_CTRL1	0x12
#define S2MPB02_REG_FLED_CTRL2	0x13
#define S2MPB02_REG_FLED_CUR1	0x14
#define S2MPB02_REG_FLED_TIME1	0x15
#define S2MPB02_REG_FLED_CUR2	0x16
#define S2MPB02_REG_FLED_TIME2	0x17
#define S2MPB02_REG_FLED_IRON1	0x18
#define S2MPB02_REG_FLED_IRON2	0x19
#define S2MPB02_REG_FLED_IRD1	0x1a
#define S2MPB02_REG_FLED_IRD2	0x1b
#define S2MPB02_REG_BST_CTRL1	0x1c
#define S2MPB02_REG_BST_CTRL2	0x1d
#define S2MPB02_REG_L1CTRL	0x1e	/* L<n>CTRL = L1CTRL + n - 1, n = 1..18 */
#define S2MPB02_REG_L18CTRL	0x2f
#define S2MPB02_REG_LDO_DSCH3	0x32

/* The flash LED blocks are reached through the same register file */
#define S2MPB02_REG_MAX		S2MPB02_REG_LDO_DSCH3

#endif /* __LINUX_MFD_S2MPB02_H */
