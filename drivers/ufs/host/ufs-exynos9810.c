// SPDX-License-Identifier: GPL-2.0-only
/*
 * UFS host controller driver for the Samsung Exynos 9810 (S5E9810)
 *
 * Ported to the current UFS core from the Samsung downstream 4.9 vendor
 * driver (drivers/scsi/ufs/ufs-exynos.c and ufs-cal-9810.c).
 *
 * Copyright (C) 2013-2018 Samsung Electronics Co., Ltd.
 * Authors of the original: Seungwon Jeon, Kiwoong Kim
 *
 * The PHY (M-PHY PMA) and UniPro tuning tables below are the vendor "CAL"
 * values for this SoC. They are applied through DME attributes and the PMA
 * register window, so no generic PHY driver is involved.
 *
 * Not ported (see bringup notes): inline encryption through FMP (the PRDT is
 * switched to the FMP layout and left in bypass), the vendor debug/log
 * facilities, PM QoS and the CPUIDLE hooks.
 */

#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>

#include <ufs/ufshcd.h>
#include <ufs/ufshci.h>
#include <ufs/unipro.h>
#include "ufshcd-pltfrm.h"

#define DATA_UNIT_SIZE		4096

/* Vendor specific HCI registers */
#define HCI_TXPRDT_ENTRY_SIZE	0x00
#define PRDT_PREFETCH_EN	BIT(31)
#define PRDT_SET_SIZE(x)	((x) & 0x1F)
#define HCI_RXPRDT_ENTRY_SIZE	0x04
#define HCI_1US_TO_CNT_VAL	0x0C
#define CNT_VAL_1US_MASK	0x3FF
#define HCI_UTRL_NEXUS_TYPE	0x40
#define HCI_UTMRL_NEXUS_TYPE	0x44
#define HCI_SW_RST		0x50
#define UFS_LINK_SW_RST		BIT(0)
#define UFS_UNIPRO_SW_RST	BIT(1)
#define UFS_SW_RST_MASK		(UFS_UNIPRO_SW_RST | UFS_LINK_SW_RST)
#define HCI_DATA_REORDER	0x60
#define HCI_AXIDMA_RWDATA_BURST_LEN	0x6C
#define WLU_EN			BIT(31)
#define BURST_LEN(x)		(((x) << 27) | (x))
#define HCI_GPIO_OUT		0x70
#define HCI_ERR_EN_DL_LAYER	0x7C
#define HCI_ERR_EN_N_LAYER	0x80
#define HCI_ERR_EN_T_LAYER	0x84
#define HCI_V2P1_CTRL		0x8C
#define IA_TICK_SEL		BIT(16)
#define HCI_CLKSTOP_CTRL	0xB0
#define REFCLKOUT_STOP		BIT(4)
#define MPHY_APBCLK_STOP	BIT(3)
#define REFCLK_STOP		BIT(2)
#define UNIPRO_MCLK_STOP	BIT(1)
#define UNIPRO_PCLK_STOP	BIT(0)
#define CLK_STOP_ALL		(REFCLKOUT_STOP | REFCLK_STOP | \
				 UNIPRO_MCLK_STOP | UNIPRO_PCLK_STOP)
#define HCI_FORCE_HCS		0xB4
#define REFCLKOUT_STOP_EN	BIT(11)
#define MPHY_APBCLK_STOP_EN	BIT(10)
#define UFSP_DRCG_EN		BIT(8)
#define REFCLK_STOP_EN		BIT(7)
#define UNIPRO_PCLK_STOP_EN	BIT(6)
#define UNIPRO_MCLK_STOP_EN	BIT(5)
#define HCI_CORECLK_STOP_EN	BIT(4)
#define CLK_STOP_CTRL_EN_ALL	(UFSP_DRCG_EN | MPHY_APBCLK_STOP_EN | \
				 REFCLKOUT_STOP_EN | REFCLK_STOP_EN | \
				 UNIPRO_PCLK_STOP_EN | UNIPRO_MCLK_STOP_EN)
#define HCI_UFS_ACG_DISABLE	0xFC
#define HCI_UFS_ACG_DISABLE_EN	BIT(0)
#define HCI_IOP_ACG_DISABLE	0x100
#define HCI_IOP_ACG_DISABLE_EN	BIT(0)

/* Device fatal error enables */
#define DFES_ERR_EN		BIT(31)
#define DFES_DEF_DL_ERRS	(UIC_DATA_LINK_LAYER_ERROR_RX_BUF_OF | \
				 UIC_DATA_LINK_LAYER_ERROR_PA_INIT)
#define DFES_DEF_N_ERRS		(UIC_NETWORK_UNSUPPORTED_HEADER_TYPE | \
				 UIC_NETWORK_BAD_DEVICEID_ENC | \
				 UIC_NETWORK_LHDR_TRAP_PACKET_DROPPING)
#define DFES_DEF_T_ERRS		(UIC_TRANSPORT_UNSUPPORTED_HEADER_TYPE | \
				 UIC_TRANSPORT_UNKNOWN_CPORTID | \
				 UIC_TRANSPORT_NO_CONNECTION_RX | \
				 UIC_TRANSPORT_BAD_TC)

/* FMP / SMU secure monitor calls (SiP, fast, SMC64) */
#define SMC_CMD_FMP_SECURITY	\
	ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_64, \
			   ARM_SMCCC_OWNER_SIP, 0x1810)
#define SMC_CMD_SMU		\
	ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_64, \
			   ARM_SMCCC_OWNER_SIP, 0x1850)
#define SMC_CMD_FMP_SMU_RESUME	\
	ARM_SMCCC_CALL_VAL(ARM_SMCCC_FAST_CALL, ARM_SMCCC_SMC_64, \
			   ARM_SMCCC_OWNER_SIP, 0x1860)
#define SMU_EMBEDDED		0
#define SMU_INIT		0
#define CFG_DESCTYPE_3		3

/* IO coherency (sysreg) bits */
#define UFS_IOCC_BITS		0x300

/*
 * PRDT entry layout once FMP is switched to descriptor type 3. All the
 * encryption fields stay zero, which leaves the data path in bypass.
 */
struct fmp_sg_entry {
	struct ufshcd_sg_entry base;
	__be64 file_iv[2];
	__be64 file_enckey[4];
	__be64 file_twkey[4];
	__be64 disk_iv[2];
	__be64 reserved[2];
};

/* ------------------------------------------------------------------ */
/* UFS CAL tables (from the vendor ufs-cal-9810.c)                    */
/* ------------------------------------------------------------------ */

#define PA_HS_MODE_A_	1
#define PA_HS_MODE_B_	2

#define CAL_FAST_MODE		1
#define CAL_SLOW_MODE		2
#define CAL_FASTAUTO_MODE	4
#define CAL_SLOWAUTO_MODE	5

#define IS_PWR_MODE_HS(m)	((m) == CAL_FAST_MODE || (m) == CAL_FASTAUTO_MODE)
#define IS_PWR_MODE_PWM(m)	((m) == CAL_SLOW_MODE || (m) == CAL_SLOWAUTO_MODE)

#define PHY_PMA_TRSV_ADDR(reg, lane)	((reg) + (0x140 * (lane)))

enum cal_layer {
	CAL_NONE = 0,
	PHY_PCS_COMN,
	PHY_PCS_RXTX,
	PHY_PMA_COMN,
	PHY_PMA_TRSV,
	PHY_PLL_WAIT,
	PHY_CDR_WAIT,
	PHY_CDR_AFC_WAIT,
	UNIPRO_STD_MIB,
	UNIPRO_DBG_MIB,
	UNIPRO_DBG_APB,
	PHY_PCS_RX,
	PHY_PCS_TX,
	PHY_PCS_RX_PRD,
	PHY_PCS_TX_PRD,
	UNIPRO_DBG_PRD,
	PHY_PMA_TRSV_LANE1_SQ_OFF,
	COMMON_WAIT,
};

enum {
	TX_LANE_0 = 0,
	RX_LANE_0 = 4,
};

enum {
	__PMD_PWM_G1_L1, __PMD_PWM_G1_L2,
	__PMD_PWM_G2_L1, __PMD_PWM_G2_L2,
	__PMD_PWM_G3_L1, __PMD_PWM_G3_L2,
	__PMD_PWM_G4_L1, __PMD_PWM_G4_L2,
	__PMD_PWM_G5_L1, __PMD_PWM_G5_L2,
	__PMD_HS_G1_L1, __PMD_HS_G1_L2,
	__PMD_HS_G2_L1, __PMD_HS_G2_L2,
	__PMD_HS_G3_L1, __PMD_HS_G3_L2,
};

#define PMD_PWM_G1_L1	(1U << __PMD_PWM_G1_L1)
#define PMD_PWM_G1_L2	(1U << __PMD_PWM_G1_L2)
#define PMD_PWM_G2_L1	(1U << __PMD_PWM_G2_L1)
#define PMD_PWM_G2_L2	(1U << __PMD_PWM_G2_L2)
#define PMD_PWM_G3_L1	(1U << __PMD_PWM_G3_L1)
#define PMD_PWM_G3_L2	(1U << __PMD_PWM_G3_L2)
#define PMD_PWM_G4_L1	(1U << __PMD_PWM_G4_L1)
#define PMD_PWM_G4_L2	(1U << __PMD_PWM_G4_L2)
#define PMD_PWM_G5_L1	(1U << __PMD_PWM_G5_L1)
#define PMD_PWM_G5_L2	(1U << __PMD_PWM_G5_L2)
#define PMD_HS_G1_L1	(1U << __PMD_HS_G1_L1)
#define PMD_HS_G1_L2	(1U << __PMD_HS_G1_L2)
#define PMD_HS_G2_L1	(1U << __PMD_HS_G2_L1)
#define PMD_HS_G2_L2	(1U << __PMD_HS_G2_L2)
#define PMD_HS_G3_L1	(1U << __PMD_HS_G3_L1)
#define PMD_HS_G3_L2	(1U << __PMD_HS_G3_L2)

#define PMD_ALL		(PMD_HS_G3_L2 - 1)
#define PMD_PWM		(PMD_PWM_G4_L2 - 1)
#define PMD_HS		(PMD_ALL ^ PMD_PWM)

struct cal_cfg {
	u32 addr;
	u32 val;
	u32 flg;
	u32 lyr;
};

#define for_each_cal_cfg(cfg) for (; (cfg)->lyr != CAL_NONE; (cfg)++)

static const struct cal_cfg init_cfg[] = {
	{0x9514, 0x00, PMD_ALL, UNIPRO_DBG_PRD},
	{0x200, 0x40, PMD_ALL, PHY_PCS_COMN},
	{0x12, 0x00, PMD_ALL, PHY_PCS_RX_PRD},
	{0xAA, 0x00, PMD_ALL, PHY_PCS_TX_PRD},
	{0x5C, 0x38, PMD_ALL, PHY_PCS_RX},
	{0x0F, 0x0, PMD_ALL, PHY_PCS_RX},
	{0x65, 0x01, PMD_ALL, PHY_PCS_RX},
	{0x69, 0x01, PMD_ALL, PHY_PCS_RX},
	{0x21, 0x00, PMD_ALL, PHY_PCS_RX},
	{0x22, 0x00, PMD_ALL, PHY_PCS_RX},
	{0x84, 0x01, PMD_ALL, PHY_PCS_RX},
	{0x04, 0x01, PMD_ALL, PHY_PCS_TX},
	{0x8F, 0x3E, PMD_ALL, PHY_PCS_TX},
	{0x200, 0x0, PMD_ALL, PHY_PCS_COMN},
	{0x9536, 0x4E20, PMD_ALL, UNIPRO_DBG_MIB},
	{0x9564, 0x2e820183, PMD_ALL, UNIPRO_DBG_MIB},
	{0x155E, 0x0, PMD_ALL, UNIPRO_STD_MIB},
	{0x3000, 0x0, PMD_ALL, UNIPRO_STD_MIB},
	{0x3001, 0x1, PMD_ALL, UNIPRO_STD_MIB},
	{0x4021, 0x1, PMD_ALL, UNIPRO_STD_MIB},
	{0x4020, 0x1, PMD_ALL, UNIPRO_STD_MIB},
	{0x8C, 0x80, PMD_ALL, PHY_PMA_COMN},
	{0x74, 0x10, PMD_ALL, PHY_PMA_COMN},
	{0x110, 0xB5, PMD_ALL, PHY_PMA_TRSV},
	{0x134, 0x43, PMD_ALL, PHY_PMA_TRSV},
	{0x16C, 0x20, PMD_ALL, PHY_PMA_TRSV},
	{0x178, 0xC0, PMD_ALL, PHY_PMA_TRSV},
	{0xE0, 0x12, PMD_ALL, PHY_PMA_TRSV},
	{0x164, 0x58, PMD_ALL, PHY_PMA_TRSV},
	{0x1B0, 0x18, PMD_ALL, PHY_PMA_TRSV},
	{0x8C, 0xC0, PMD_ALL, PHY_PMA_COMN},
	{0x8C, 0x00, PMD_ALL, PHY_PMA_COMN},
	{0x00, 0xC8, PMD_ALL, COMMON_WAIT},
	{},
};

static const struct cal_cfg post_init_cfg[] = {
	{0x9529, 0x01, PMD_ALL, UNIPRO_DBG_MIB},
	{0x15A4, 0xFA, PMD_ALL, UNIPRO_STD_MIB},
	{0x9529, 0x00, PMD_ALL, UNIPRO_DBG_MIB},
	{0x200, 0x40, PMD_ALL, PHY_PCS_COMN},
	{0x35, 0x05, PMD_ALL, PHY_PCS_RX},
	{0x73, 0x01, PMD_ALL, PHY_PCS_RX},
	{0x41, 0x02, PMD_ALL, PHY_PCS_RX},
	{0x42, 0xAC, PMD_ALL, PHY_PCS_RX},
	{0x200, 0x00, PMD_ALL, PHY_PCS_COMN},
	{},
};

static const struct cal_cfg calib_of_pwm[] = {
	{0x2041, 8064, PMD_PWM, UNIPRO_STD_MIB},
	{0x2042, 28224, PMD_PWM, UNIPRO_STD_MIB},
	{0x2043, 20160, PMD_PWM, UNIPRO_STD_MIB},
	{0x15B0, 12000, PMD_PWM, UNIPRO_STD_MIB},
	{0x15B1, 32000, PMD_PWM, UNIPRO_STD_MIB},
	{0x15B2, 16000, PMD_PWM, UNIPRO_STD_MIB},

	{0x7888, 8064, PMD_PWM, UNIPRO_DBG_APB},
	{0x788C, 28224, PMD_PWM, UNIPRO_DBG_APB},
	{0x7890, 20160, PMD_PWM, UNIPRO_DBG_APB},
	{0x78B8, 12000, PMD_PWM, UNIPRO_DBG_APB},
	{0x78BC, 32000, PMD_PWM, UNIPRO_DBG_APB},
	{0x78C0, 16000, PMD_PWM, UNIPRO_DBG_APB},

	/* MPHY tuning value */
	{0xC8, 0x40, PMD_PWM, PHY_PMA_TRSV},
	{0xF0, 0x77, PMD_PWM, PHY_PMA_TRSV},
	{0x120, 0x80, PMD_PWM, PHY_PMA_TRSV},
	{0x128, 0x00, PMD_PWM, PHY_PMA_TRSV},
	{0x12C, 0x00, PMD_PWM, PHY_PMA_TRSV},
	{0x134, 0x43, PMD_PWM, PHY_PMA_TRSV},
	{},
};

static const struct cal_cfg post_calib_of_pwm[] = {
	{},
};

/* Rate A and rate B tables are identical on this SoC */
static const struct cal_cfg calib_of_hs[] = {
	{0x2041, 8064, PMD_HS, UNIPRO_STD_MIB},
	{0x2042, 28224, PMD_HS, UNIPRO_STD_MIB},
	{0x2043, 20160, PMD_HS, UNIPRO_STD_MIB},
	{0x15B0, 12000, PMD_HS, UNIPRO_STD_MIB},
	{0x15B1, 32000, PMD_HS, UNIPRO_STD_MIB},
	{0x15B2, 16000, PMD_HS, UNIPRO_STD_MIB},

	{0x7888, 8064, PMD_HS, UNIPRO_DBG_APB},
	{0x788C, 28224, PMD_HS, UNIPRO_DBG_APB},
	{0x7890, 20160, PMD_HS, UNIPRO_DBG_APB},
	{0x78B8, 12000, PMD_HS, UNIPRO_DBG_APB},
	{0x78BC, 32000, PMD_HS, UNIPRO_DBG_APB},
	{0x78C0, 16000, PMD_HS, UNIPRO_DBG_APB},

	/* MPHY tuning value */
	{0xC8, 0xBC, PMD_HS, PHY_PMA_TRSV},
	{0xF0, 0x7F, PMD_HS, PHY_PMA_TRSV},
	{0x120, 0xC0, PMD_HS, PHY_PMA_TRSV},
	{0x128, 0x08, PMD_HS_G1_L2, PHY_PMA_TRSV},
	{0x128, 0x02, PMD_HS_G2_L2, PHY_PMA_TRSV},
	{0x128, 0x00, PMD_HS_G3_L2, PHY_PMA_TRSV},
	{0x12C, 0x00, PMD_HS_G2_L2, PHY_PMA_TRSV},
	{0x134, 0xd3, PMD_HS_G1_L2, PHY_PMA_TRSV},
	{0x134, 0x73, PMD_HS_G2_L2, PHY_PMA_TRSV},
	{0x134, 0x63, PMD_HS_G3_L2, PHY_PMA_TRSV},
	{},
};

static const struct cal_cfg post_calib_of_hs[] = {
	{0x1fc, 0x40, PMD_HS, PHY_CDR_AFC_WAIT},
	{},
};

static const struct cal_cfg lane1_sq_off[] = {
	{0x0C4, 0x19, PMD_ALL, PHY_PMA_TRSV_LANE1_SQ_OFF},
	{0x0E8, 0xFF, PMD_ALL, PHY_PMA_TRSV_LANE1_SQ_OFF},
	{},
};

static const struct cal_cfg post_h8_enter[] = {
	{0x0C4, 0x99, PMD_ALL, PHY_PMA_TRSV},
	{0x0E8, 0x7F, PMD_ALL, PHY_PMA_TRSV},
	{0x0F0, 0x7F, PMD_ALL, PHY_PMA_TRSV},
	{0x004, 0x02, PMD_ALL, PHY_PMA_COMN},
	{},
};

static const struct cal_cfg pre_h8_exit[] = {
	{0x004, 0x3F, PMD_HS, PHY_PMA_COMN},
	{0x0C4, 0xD9, PMD_ALL, PHY_PMA_TRSV},
	{0x0E8, 0x77, PMD_ALL, PHY_PMA_TRSV},
	{0x00, 0x0A, PMD_HS, COMMON_WAIT},
	{0x0F0, 0xFF, PMD_HS, PHY_PMA_TRSV},
	{0x1fc, 0x01, PMD_HS, PHY_CDR_AFC_WAIT},
	{},
};

/* ------------------------------------------------------------------ */

struct exynos9810_ufs_pmd {
	u8 mode;
	u8 gear;
	u8 lane;
	u8 hs_series;
};

struct exynos9810_ufs {
	struct ufs_hba *hba;

	void __iomem *reg_hci;		/* vendor HCI registers */
	void __iomem *reg_unipro;	/* UniPro SFRs */
	void __iomem *reg_pma;		/* M-PHY PMA window */
	void __iomem *reg_phy_iso;	/* PMU: PHY isolation bypass */
	void __iomem *reg_ioc;		/* sysreg: IO coherency */

	struct clk *clk_hci;
	struct clk *clk_unipro;
	u32 mclk_rate;

	u32 avail_lanes;		/* rx == tx on this SoC */
	struct exynos9810_ufs_pmd req_pmd;	/* from DT */
	struct exynos9810_ufs_pmd act_pmd;	/* negotiated */
};

static inline void hci_writel(struct exynos9810_ufs *ufs, u32 val, u32 reg)
{
	writel(val, ufs->reg_hci + reg);
}

static inline u32 hci_readl(struct exynos9810_ufs *ufs, u32 reg)
{
	return readl(ufs->reg_hci + reg);
}

static inline void unipro_writel(struct exynos9810_ufs *ufs, u32 val, u32 reg)
{
	writel(val, ufs->reg_unipro + reg);
}

/* The PMA window is only reachable while its APB clock is running */
static void pma_write(struct exynos9810_ufs *ufs, u32 val, u32 reg)
{
	u32 stop = hci_readl(ufs, HCI_CLKSTOP_CTRL);

	hci_writel(ufs, stop & ~MPHY_APBCLK_STOP, HCI_CLKSTOP_CTRL);
	writel(val, ufs->reg_pma + reg);
	hci_writel(ufs, stop | MPHY_APBCLK_STOP, HCI_CLKSTOP_CTRL);
}

static u32 pma_read(struct exynos9810_ufs *ufs, u32 reg)
{
	u32 stop = hci_readl(ufs, HCI_CLKSTOP_CTRL);
	u32 val;

	hci_writel(ufs, stop & ~MPHY_APBCLK_STOP, HCI_CLKSTOP_CTRL);
	val = readl(ufs->reg_pma + reg);
	hci_writel(ufs, stop | MPHY_APBCLK_STOP, HCI_CLKSTOP_CTRL);

	return val;
}

static u32 mclk_period_ns(struct exynos9810_ufs *ufs)
{
	return 1000000000UL / ufs->mclk_rate;
}

static bool cal_match_mode(const struct exynos9810_ufs_pmd *pmd, u32 mask)
{
	u32 bit_l1, bit_l2;

	if (mask == PMD_ALL)
		return true;
	if (IS_PWR_MODE_HS(pmd->mode) && mask == PMD_HS)
		return true;
	if (IS_PWR_MODE_PWM(pmd->mode) && mask == PMD_PWM)
		return true;

	if (pmd->lane != 1 && pmd->lane != 2)
		return false;

	/* A gear entry matches either lane count (as in the vendor CAL) */
	if (IS_PWR_MODE_HS(pmd->mode)) {
		if (pmd->gear < 1 || pmd->gear > 3)
			return false;
		bit_l1 = __PMD_HS_G1_L1 + (pmd->gear - 1) * 2;
	} else if (IS_PWR_MODE_PWM(pmd->mode)) {
		if (pmd->gear < 1 || pmd->gear > 5)
			return false;
		bit_l1 = __PMD_PWM_G1_L1 + (pmd->gear - 1) * 2;
	} else {
		return false;
	}
	bit_l2 = bit_l1 + 1;

	return mask & (BIT(bit_l1) | BIT(bit_l2));
}

static int cal_wait_cdr_afc(struct exynos9810_ufs *ufs, u32 addr, u32 mask,
			    int lane)
{
	u32 reg;
	int i;

	for (i = 0; i < 100; i++) {
		usleep_range(40, 40);

		reg = pma_read(ufs, PHY_PMA_TRSV_ADDR(addr, lane));
		if (mask == (reg & mask))
			return 0;

		usleep_range(1, 1);
		pma_write(ufs, 0x7F, PHY_PMA_TRSV_ADDR(0xF0, lane));
		pma_write(ufs, 0xFF, PHY_PMA_TRSV_ADDR(0xF0, lane));
	}

	return -ETIMEDOUT;
}

static int cal_config_uic(struct exynos9810_ufs *ufs, const struct cal_cfg *cfg,
			  const struct exynos9810_ufs_pmd *pmd, u32 lanes)
{
	struct ufs_hba *hba = ufs->hba;
	u32 i;

	for_each_cal_cfg(cfg) {
		for (i = 0; i < lanes; i++) {
			if (pmd && !cal_match_mode(pmd, cfg->flg))
				continue;

			switch (cfg->lyr) {
			case PHY_PCS_COMN:
			case UNIPRO_STD_MIB:
			case UNIPRO_DBG_MIB:
				if (i == 0)
					ufshcd_dme_set(hba,
						UIC_ARG_MIB(cfg->addr), cfg->val);
				break;
			case PHY_PCS_RXTX:
				ufshcd_dme_set(hba,
					UIC_ARG_MIB_SEL(cfg->addr, i), cfg->val);
				break;
			case UNIPRO_DBG_PRD:
				if (i == 0)
					ufshcd_dme_set(hba, UIC_ARG_MIB(cfg->addr),
						       mclk_period_ns(ufs));
				break;
			case PHY_PCS_RX:
				ufshcd_dme_set(hba,
					UIC_ARG_MIB_SEL(cfg->addr, RX_LANE_0 + i),
					cfg->val);
				break;
			case PHY_PCS_TX:
				ufshcd_dme_set(hba,
					UIC_ARG_MIB_SEL(cfg->addr, TX_LANE_0 + i),
					cfg->val);
				break;
			case PHY_PCS_RX_PRD:
				ufshcd_dme_set(hba,
					UIC_ARG_MIB_SEL(cfg->addr, RX_LANE_0 + i),
					mclk_period_ns(ufs));
				break;
			case PHY_PCS_TX_PRD:
				ufshcd_dme_set(hba,
					UIC_ARG_MIB_SEL(cfg->addr, TX_LANE_0 + i),
					mclk_period_ns(ufs));
				break;
			case PHY_PMA_COMN:
				if (i == 0)
					pma_write(ufs, cfg->val, cfg->addr);
				break;
			case PHY_PMA_TRSV:
				pma_write(ufs, cfg->val,
					  PHY_PMA_TRSV_ADDR(cfg->addr, i));
				break;
			case PHY_PMA_TRSV_LANE1_SQ_OFF:
				if (i == 1)
					pma_write(ufs, cfg->val,
						  PHY_PMA_TRSV_ADDR(cfg->addr, i));
				break;
			case UNIPRO_DBG_APB:
				if (i == 0)
					unipro_writel(ufs, cfg->val, cfg->addr);
				break;
			case PHY_CDR_AFC_WAIT:
				if (cal_wait_cdr_afc(ufs, cfg->addr, cfg->val, i))
					return -ETIMEDOUT;
				break;
			case COMMON_WAIT:
				if (i == 0)
					udelay(cfg->val);
				break;
			default:
				break;
			}
		}
	}

	return 0;
}

/*
 * Recommendation from the UFS device vendor: host activate time < device,
 * host hibern8 time > device.
 */
static void cal_calib_hibern8_values(struct exynos9810_ufs *ufs)
{
	struct ufs_hba *hba = ufs->hba;
	u32 hw_cap_min_tactivate, peer_rx_min_actv_time_cap, max_rx_hibern8_time_cap;

	ufshcd_dme_get(hba, UIC_ARG_MIB_SEL(0x8F, RX_LANE_0),
		       &hw_cap_min_tactivate);
	ufshcd_dme_get(hba, UIC_ARG_MIB(PA_TACTIVATE),
		       &peer_rx_min_actv_time_cap);
	ufshcd_dme_get(hba, UIC_ARG_MIB(PA_HIBERN8TIME),
		       &max_rx_hibern8_time_cap);

	if (peer_rx_min_actv_time_cap >= hw_cap_min_tactivate)
		ufshcd_dme_peer_set(hba, UIC_ARG_MIB(PA_TACTIVATE),
				    peer_rx_min_actv_time_cap + 1);
	ufshcd_dme_set(hba, UIC_ARG_MIB(PA_HIBERN8TIME),
		       max_rx_hibern8_time_cap + 1);
}

/* ------------------------------------------------------------------ */
/* Controller helpers                                                  */
/* ------------------------------------------------------------------ */

static void exynos9810_ufs_phy_iso(struct exynos9810_ufs *ufs, bool on)
{
	u32 reg = readl(ufs->reg_phy_iso);

	if (on)
		writel(reg | BIT(0), ufs->reg_phy_iso);
	else
		writel(reg & ~BIT(0), ufs->reg_phy_iso);
}

static void exynos9810_ufs_iocc(struct exynos9810_ufs *ufs)
{
	u32 reg;

	if (!ufs->reg_ioc || !of_dma_is_coherent(ufs->hba->dev->of_node))
		return;

	reg = readl(ufs->reg_ioc);
	writel(reg | UFS_IOCC_BITS, ufs->reg_ioc);
}

static void exynos9810_ufs_hwacg(struct exynos9810_ufs *ufs, bool enable)
{
	u32 reg = hci_readl(ufs, HCI_UFS_ACG_DISABLE);

	/* The bit disables the hardware automatic clock gating */
	if (enable)
		reg &= ~HCI_UFS_ACG_DISABLE_EN;
	else
		reg |= HCI_UFS_ACG_DISABLE_EN;
	hci_writel(ufs, reg, HCI_UFS_ACG_DISABLE);
}

static void exynos9810_ufs_auto_hci_clk(struct exynos9810_ufs *ufs, bool en)
{
	u32 reg = hci_readl(ufs, HCI_FORCE_HCS);

	if (en)
		reg |= HCI_CORECLK_STOP_EN;
	else
		reg &= ~HCI_CORECLK_STOP_EN;
	hci_writel(ufs, reg, HCI_FORCE_HCS);
}

/*
 * Stop or restart the clocks of the controller, UniPro and the PHY while the
 * link hibernates. The block's clock gates follow by themselves (HWACG).
 */
static void exynos9810_ufs_gate_clocks(struct exynos9810_ufs *ufs, bool gate)
{
	u32 reg;

	if (!gate)
		exynos9810_ufs_auto_hci_clk(ufs, false);

	reg = hci_readl(ufs, HCI_CLKSTOP_CTRL);
	if (gate)
		reg |= CLK_STOP_ALL;
	else
		reg &= ~CLK_STOP_ALL;
	hci_writel(ufs, reg, HCI_CLKSTOP_CTRL);

	if (gate)
		exynos9810_ufs_auto_hci_clk(ufs, true);
	exynos9810_ufs_hwacg(ufs, gate);
}

static void exynos9810_ufs_config_intr(struct exynos9810_ufs *ufs, u32 errs,
				       u32 reg)
{
	hci_writel(ufs, DFES_ERR_EN | errs, reg);
}

/*
 * FMP descriptor type and SMU, as the vendor kernel did on every init.
 * Returns true when the PRDT now uses the larger FMP layout.
 */
static bool exynos9810_ufs_fmp_config(struct exynos9810_ufs *ufs, bool init)
{
	struct ufs_hba *hba = ufs->hba;
	struct arm_smccc_res res;

	arm_smccc_smc(SMC_CMD_FMP_SECURITY, 0, SMU_EMBEDDED, CFG_DESCTYPE_3,
		      0, 0, 0, 0, &res);
	if (res.a0) {
		dev_warn(hba->dev, "SMC_CMD_FMP_SECURITY failed: %ld\n", res.a0);
		return false;
	}

	if (init)
		arm_smccc_smc(SMC_CMD_SMU, SMU_INIT, SMU_EMBEDDED, 0,
			      0, 0, 0, 0, &res);
	else
		arm_smccc_smc(SMC_CMD_FMP_SMU_RESUME, 0, SMU_EMBEDDED, 0,
			      0, 0, 0, 0, &res);
	if (res.a0)
		dev_warn(hba->dev, "FMP SMU %s failed: %ld\n",
			 init ? "init" : "resume", res.a0);

	return true;
}

/* ------------------------------------------------------------------ */
/* Variant operations                                                  */
/* ------------------------------------------------------------------ */

static int exynos9810_ufs_get_pwr_mode(struct device *dev,
				       struct exynos9810_ufs *ufs)
{
	struct exynos9810_ufs_pmd *pmd = &ufs->req_pmd;
	struct device_node *np = dev->of_node;

	pmd->mode = CAL_FAST_MODE;
	pmd->hs_series = PA_HS_MODE_B_;

	if (of_property_read_u8(np, "ufs,pmd-attr-lane", &pmd->lane))
		pmd->lane = 1;
	if (of_property_read_u8(np, "ufs,pmd-attr-gear", &pmd->gear))
		pmd->gear = 1;

	return 0;
}

static void __iomem *exynos9810_ufs_map_named(struct platform_device *pdev,
					      const char *name, bool request)
{
	struct resource *res;

	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, name);
	if (!res)
		return IOMEM_ERR_PTR(-ENODEV);

	if (request)
		return devm_ioremap_resource(&pdev->dev, res);

	/* Shared register blocks (PMU, sysreg) are mapped without claiming them */
	return devm_ioremap(&pdev->dev, res->start, resource_size(res));
}

static int exynos9810_ufs_init(struct ufs_hba *hba)
{
	struct device *dev = hba->dev;
	struct platform_device *pdev = to_platform_device(dev);
	struct exynos9810_ufs *ufs;

	ufs = devm_kzalloc(dev, sizeof(*ufs), GFP_KERNEL);
	if (!ufs)
		return -ENOMEM;
	ufs->hba = hba;

	ufs->reg_hci = exynos9810_ufs_map_named(pdev, "vs_hci", true);
	if (IS_ERR(ufs->reg_hci))
		return dev_err_probe(dev, PTR_ERR(ufs->reg_hci),
				     "vendor HCI registers\n");
	ufs->reg_unipro = exynos9810_ufs_map_named(pdev, "unipro", true);
	if (IS_ERR(ufs->reg_unipro))
		return dev_err_probe(dev, PTR_ERR(ufs->reg_unipro),
				     "UniPro registers\n");
	ufs->reg_pma = exynos9810_ufs_map_named(pdev, "phy-pma", true);
	if (IS_ERR(ufs->reg_pma))
		return dev_err_probe(dev, PTR_ERR(ufs->reg_pma),
				     "PHY PMA registers\n");
	ufs->reg_phy_iso = exynos9810_ufs_map_named(pdev, "phy-iso", false);
	if (IS_ERR(ufs->reg_phy_iso))
		return dev_err_probe(dev, PTR_ERR(ufs->reg_phy_iso),
				     "PHY isolation register\n");
	ufs->reg_ioc = exynos9810_ufs_map_named(pdev, "ioc", false);
	if (IS_ERR(ufs->reg_ioc))
		ufs->reg_ioc = NULL;

	ufs->clk_hci = devm_clk_get_enabled(dev, "hci");
	if (IS_ERR(ufs->clk_hci))
		return dev_err_probe(dev, PTR_ERR(ufs->clk_hci), "hci clock\n");
	ufs->clk_unipro = devm_clk_get_enabled(dev, "unipro");
	if (IS_ERR(ufs->clk_unipro))
		return dev_err_probe(dev, PTR_ERR(ufs->clk_unipro),
				     "unipro clock\n");
	ufs->mclk_rate = clk_get_rate(ufs->clk_unipro);
	if (!ufs->mclk_rate)
		return dev_err_probe(dev, -EINVAL, "unipro clock rate is 0\n");

	exynos9810_ufs_get_pwr_mode(dev, ufs);

	hba->priv = ufs;

	hba->quirks = UFSHCD_QUIRK_PRDT_BYTE_GRAN |
		      UFSHCI_QUIRK_BROKEN_REQ_LIST_CLR |
		      UFSHCI_QUIRK_SKIP_RESET_INTR_AGGR |
		      UFSHCD_QUIRK_BROKEN_OCS_FATAL_ERROR |
		      /* the CAL tables program the UniPro timeouts */
		      UFSHCD_QUIRK_SKIP_DEF_UNIPRO_TIMEOUT_SETTING;

	hba->caps = UFSHCD_CAP_CLK_GATING | UFSHCD_CAP_HIBERN8_WITH_CLK_GATING;

	/*
	 * The PHY loses its state when isolated, so a link left in Hibern8
	 * cannot be woken up again. Use the vendor levels: keep the link active
	 * for runtime PM and turn it off over system suspend.
	 */
	hba->rpm_lvl = UFS_PM_LVL_2;
	hba->spm_lvl = UFS_PM_LVL_5;

	/* PHY isolation bypass and IO coherency */
	exynos9810_ufs_phy_iso(ufs, true);
	exynos9810_ufs_iocc(ufs);

	/* Switch the PRDT to the larger FMP layout (left in bypass) */
	BUILD_BUG_ON(sizeof(struct fmp_sg_entry) != 128);
	if (exynos9810_ufs_fmp_config(ufs, true))
		ufshcd_set_sg_entry_size(hba, sizeof(struct fmp_sg_entry));

	hba->host->dma_alignment = DATA_UNIT_SIZE - 1;

	return 0;
}

static void exynos9810_ufs_exit(struct ufs_hba *hba)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);

	exynos9810_ufs_phy_iso(ufs, false);
}

static int exynos9810_ufs_host_reset(struct exynos9810_ufs *ufs)
{
	struct ufs_hba *hba = ufs->hba;
	unsigned long timeout = jiffies + msecs_to_jiffies(1);

	exynos9810_ufs_auto_hci_clk(ufs, false);

	hci_writel(ufs, UFS_SW_RST_MASK, HCI_SW_RST);
	do {
		if (!(hci_readl(ufs, HCI_SW_RST) & UFS_SW_RST_MASK))
			return 0;
	} while (time_before(jiffies, timeout));

	dev_err(hba->dev, "timeout host sw-reset\n");
	return -ETIMEDOUT;
}

static void exynos9810_ufs_init_host(struct exynos9810_ufs *ufs)
{
	u32 reg;

	/* period for interrupt aggregation: tick = 1us at the mclk rate */
	reg = hci_readl(ufs, HCI_V2P1_CTRL);
	hci_writel(ufs, reg | IA_TICK_SEL, HCI_V2P1_CTRL);
	hci_writel(ufs, (ufs->mclk_rate / 1000000) & CNT_VAL_1US_MASK,
		   HCI_1US_TO_CNT_VAL);

	/* misc HCI configurations */
	hci_writel(ufs, 0xA, HCI_DATA_REORDER);
	hci_writel(ufs, PRDT_PREFETCH_EN | PRDT_SET_SIZE(ilog2(DATA_UNIT_SIZE)),
		   HCI_TXPRDT_ENTRY_SIZE);
	hci_writel(ufs, PRDT_SET_SIZE(ilog2(DATA_UNIT_SIZE)),
		   HCI_RXPRDT_ENTRY_SIZE);
	hci_writel(ufs, 0xFFFFFFFF, HCI_UTRL_NEXUS_TYPE);
	hci_writel(ufs, 0xFFFFFFFF, HCI_UTMRL_NEXUS_TYPE);
	hci_writel(ufs, WLU_EN | BURST_LEN(3), HCI_AXIDMA_RWDATA_BURST_LEN);

	/* HWACG of the IOP is controlled through UFS_ACG_DISABLE */
	reg = hci_readl(ufs, HCI_IOP_ACG_DISABLE);
	hci_writel(ufs, reg & ~HCI_IOP_ACG_DISABLE_EN, HCI_IOP_ACG_DISABLE);
}

static void exynos9810_ufs_dev_hw_reset(struct exynos9810_ufs *ufs)
{
	hci_writel(ufs, 0, HCI_GPIO_OUT);
	udelay(5);
	hci_writel(ufs, 1, HCI_GPIO_OUT);
}

static int exynos9810_ufs_hce_enable_notify(struct ufs_hba *hba,
					    enum ufs_notify_change_status status)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	int ret;

	if (status == PRE_CHANGE) {
		hba->host->max_segment_size = DATA_UNIT_SIZE;

		ret = exynos9810_ufs_host_reset(ufs);
		if (ret)
			return ret;

		exynos9810_ufs_init_host(ufs);
		exynos9810_ufs_dev_hw_reset(ufs);
	}

	return 0;
}

static int exynos9810_ufs_link_startup_notify(struct ufs_hba *hba,
					      enum ufs_notify_change_status status)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	u32 reg, lanes;
	int ret;

	switch (status) {
	case PRE_CHANGE:
		exynos9810_ufs_config_intr(ufs, DFES_DEF_DL_ERRS,
					   HCI_ERR_EN_DL_LAYER);
		exynos9810_ufs_config_intr(ufs, DFES_DEF_N_ERRS,
					   HCI_ERR_EN_N_LAYER);
		exynos9810_ufs_config_intr(ufs, DFES_DEF_T_ERRS,
					   HCI_ERR_EN_T_LAYER);

		/* all clocks run while the link is brought up */
		reg = hci_readl(ufs, HCI_FORCE_HCS);
		hci_writel(ufs, reg | CLK_STOP_CTRL_EN_ALL, HCI_FORCE_HCS);
		reg = hci_readl(ufs, HCI_CLKSTOP_CTRL);
		hci_writel(ufs, reg & ~CLK_STOP_ALL, HCI_CLKSTOP_CTRL);
		exynos9810_ufs_hwacg(ufs, false);

		if (!ufs->avail_lanes) {
			ufshcd_dme_get(hba, UIC_ARG_MIB(PA_AVAILRXDATALANES),
				       &ufs->avail_lanes);
			ufshcd_dme_get(hba, UIC_ARG_MIB(PA_AVAILTXDATALANES),
				       &lanes);
			if (lanes != ufs->avail_lanes)
				dev_warn(hba->dev,
					 "available data lanes differ (rx:%u, tx:%u)\n",
					 ufs->avail_lanes, lanes);
		}

		ufs->mclk_rate = clk_get_rate(ufs->clk_unipro);

		/*
		 * To wake a sleeping device the core starts the link twice
		 * without a reset in between. The table cannot set the peer ID
		 * on the connection the first start left open.
		 */
		ufshcd_dme_set(hba, UIC_ARG_MIB(T_CONNECTIONSTATE), 0);

		ret = cal_config_uic(ufs, init_cfg, NULL, ufs->avail_lanes);
		if (ret)
			dev_err(hba->dev, "CAL pre-link failed: %d\n", ret);
		return ret;
	case POST_CHANGE:
		cal_calib_hibern8_values(ufs);
		ret = cal_config_uic(ufs, post_init_cfg, NULL, ufs->avail_lanes);
		if (ret)
			dev_err(hba->dev, "CAL post-link failed: %d\n", ret);
		return ret;
	}

	return 0;
}

static int exynos9810_ufs_negotiate_pwr_mode(struct ufs_hba *hba,
					     const struct ufs_pa_layer_attr *dev_max_params,
					     struct ufs_pa_layer_attr *dev_req_params)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	struct ufs_host_params hp;

	ufshcd_init_host_params(&hp);

	hp.hs_tx_gear = ufs->req_pmd.gear;
	hp.hs_rx_gear = ufs->req_pmd.gear;
	hp.tx_lanes = ufs->req_pmd.lane;
	hp.rx_lanes = ufs->req_pmd.lane;
	hp.hs_rate = ufs->req_pmd.hs_series;

	return ufshcd_negotiate_pwr_params(&hp, dev_max_params, dev_req_params);
}

static int exynos9810_ufs_pre_pwr_change(struct exynos9810_ufs *ufs,
					 struct ufs_pa_layer_attr *pwr)
{
	struct exynos9810_ufs_pmd *pmd = &ufs->act_pmd;
	const struct cal_cfg *cfg;
	u32 target_lane;
	int ret = 0;

	/* the lane count is what was negotiated, the vendor code used rx */
	pmd->gear = min_t(u8, pwr->gear_rx, pwr->gear_tx);
	pmd->lane = min_t(u8, pwr->lane_rx, pwr->lane_tx);
	pmd->mode = pwr->pwr_rx;
	pmd->hs_series = pwr->hs_rate;

	target_lane = pmd->lane;

	if (pmd->mode == CAL_SLOW_MODE || pmd->mode == CAL_SLOWAUTO_MODE)
		cfg = calib_of_pwm;
	else if (pmd->hs_series == PA_HS_MODE_A_ || pmd->hs_series == PA_HS_MODE_B_)
		cfg = calib_of_hs;
	else
		return -EINVAL;

	/* If only one of two available lanes is used, power off lane #1 */
	if (ufs->avail_lanes == 2 && target_lane == 1)
		ret = cal_config_uic(ufs, lane1_sq_off, NULL, 2);
	if (ret)
		return ret;

	return cal_config_uic(ufs, cfg, pmd, target_lane);
}

static int exynos9810_ufs_post_pwr_change(struct exynos9810_ufs *ufs)
{
	struct exynos9810_ufs_pmd *pmd = &ufs->act_pmd;
	const struct cal_cfg *cfg;

	if (pmd->mode == CAL_SLOW_MODE || pmd->mode == CAL_SLOWAUTO_MODE)
		cfg = post_calib_of_pwm;
	else if (pmd->hs_series == PA_HS_MODE_A_ || pmd->hs_series == PA_HS_MODE_B_)
		cfg = post_calib_of_hs;
	else
		return -EINVAL;

	return cal_config_uic(ufs, cfg, pmd, pmd->lane);
}

static int exynos9810_ufs_pwr_change_notify(struct ufs_hba *hba,
					    enum ufs_notify_change_status status,
					    struct ufs_pa_layer_attr *dev_req_params)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	int ret;

	switch (status) {
	case PRE_CHANGE:
		if (!dev_req_params)
			return -EINVAL;
		ret = exynos9810_ufs_pre_pwr_change(ufs, dev_req_params);
		if (ret)
			dev_err(hba->dev, "CAL pre-pmc failed: %d\n", ret);
		return ret;
	case POST_CHANGE:
		ret = exynos9810_ufs_post_pwr_change(ufs);
		if (ret)
			dev_err(hba->dev, "CAL post-pmc failed: %d\n", ret);
		dev_info(hba->dev, "Power mode changed: M(%d) G(%d) L(%d) HS-series(%d)\n",
			 ufs->act_pmd.mode, ufs->act_pmd.gear, ufs->act_pmd.lane,
			 ufs->act_pmd.hs_series);
		return ret;
	}

	return 0;
}

static void exynos9810_ufs_setup_xfer_req(struct ufs_hba *hba, int tag,
					  bool is_scsi_cmd)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	u32 type = hci_readl(ufs, HCI_UTRL_NEXUS_TYPE);

	if (is_scsi_cmd)
		type |= BIT(tag);
	else
		type &= ~BIT(tag);
	hci_writel(ufs, type, HCI_UTRL_NEXUS_TYPE);
}

static void exynos9810_ufs_setup_task_mgmt(struct ufs_hba *hba, int tag,
					   u8 func)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	u32 type = hci_readl(ufs, HCI_UTMRL_NEXUS_TYPE);

	switch (func) {
	case UFS_ABORT_TASK:
	case UFS_QUERY_TASK:
		type |= BIT(tag);
		break;
	case UFS_ABORT_TASK_SET:
	case UFS_CLEAR_TASK_SET:
	case UFS_LOGICAL_RESET:
	case UFS_QUERY_TASK_SET:
		type &= ~BIT(tag);
		break;
	}
	hci_writel(ufs, type, HCI_UTMRL_NEXUS_TYPE);
}

static void exynos9810_ufs_hibern8_notify(struct ufs_hba *hba,
					  enum uic_cmd_dme cmd,
					  enum ufs_notify_change_status status)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);
	int ret = 0;

	if (status == PRE_CHANGE && cmd == UIC_CMD_DME_HIBER_EXIT) {
		exynos9810_ufs_gate_clocks(ufs, false);
		ret = cal_config_uic(ufs, pre_h8_exit, &ufs->act_pmd,
				     ufs->act_pmd.lane ?: 1);
	} else if (status == POST_CHANGE && cmd == UIC_CMD_DME_HIBER_ENTER) {
		ret = cal_config_uic(ufs, post_h8_enter, &ufs->act_pmd,
				     ufs->act_pmd.lane ?: 1);
		exynos9810_ufs_gate_clocks(ufs, true);
	}

	if (ret)
		dev_err(hba->dev, "CAL hibern8 sequence failed: %d\n", ret);
}

static int exynos9810_ufs_suspend(struct ufs_hba *hba, enum ufs_pm_op pm_op,
				  enum ufs_notify_change_status status)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);

	if (status == PRE_CHANGE)
		return 0;

	if (ufshcd_is_link_off(hba)) {
		/* hold the device in reset until the next link startup */
		hci_writel(ufs, 0, HCI_GPIO_OUT);
		exynos9810_ufs_phy_iso(ufs, false);
	}

	return 0;
}

static int exynos9810_ufs_resume(struct ufs_hba *hba, enum ufs_pm_op pm_op)
{
	struct exynos9810_ufs *ufs = ufshcd_get_variant(hba);

	exynos9810_ufs_phy_iso(ufs, true);
	exynos9810_ufs_iocc(ufs);
	exynos9810_ufs_fmp_config(ufs, false);

	return 0;
}

static const struct ufs_hba_variant_ops exynos9810_ufs_ops = {
	.name			= "exynos9810",
	.init			= exynos9810_ufs_init,
	.exit			= exynos9810_ufs_exit,
	.hce_enable_notify	= exynos9810_ufs_hce_enable_notify,
	.link_startup_notify	= exynos9810_ufs_link_startup_notify,
	.negotiate_pwr_mode	= exynos9810_ufs_negotiate_pwr_mode,
	.pwr_change_notify	= exynos9810_ufs_pwr_change_notify,
	.setup_xfer_req		= exynos9810_ufs_setup_xfer_req,
	.setup_task_mgmt	= exynos9810_ufs_setup_task_mgmt,
	.hibern8_notify		= exynos9810_ufs_hibern8_notify,
	.suspend		= exynos9810_ufs_suspend,
	.resume			= exynos9810_ufs_resume,
};

static int exynos9810_ufs_probe(struct platform_device *pdev)
{
	return ufshcd_pltfrm_init(pdev, &exynos9810_ufs_ops);
}

static void exynos9810_ufs_remove(struct platform_device *pdev)
{
	ufshcd_pltfrm_remove(pdev);
}

static const struct of_device_id exynos9810_ufs_of_match[] = {
	{ .compatible = "samsung,exynos9810-ufs" },
	{},
};
MODULE_DEVICE_TABLE(of, exynos9810_ufs_of_match);

static const struct dev_pm_ops exynos9810_ufs_pm_ops = {
	SET_SYSTEM_SLEEP_PM_OPS(ufshcd_system_suspend, ufshcd_system_resume)
	SET_RUNTIME_PM_OPS(ufshcd_runtime_suspend, ufshcd_runtime_resume, NULL)
	.prepare	= ufshcd_suspend_prepare,
	.complete	= ufshcd_resume_complete,
};

static struct platform_driver exynos9810_ufs_driver = {
	.probe	= exynos9810_ufs_probe,
	.remove	= exynos9810_ufs_remove,
	.driver	= {
		.name		= "exynos9810-ufshc",
		.pm		= &exynos9810_ufs_pm_ops,
		.of_match_table	= exynos9810_ufs_of_match,
	},
};
module_platform_driver(exynos9810_ufs_driver);

MODULE_AUTHOR("Samsung Electronics Co., Ltd.");
MODULE_DESCRIPTION("Exynos 9810 UFS HCI driver (port of the vendor 4.9 driver)");
MODULE_LICENSE("GPL");
