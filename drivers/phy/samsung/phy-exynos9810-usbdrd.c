// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung Exynos 9810 USB DRD PHY
 *
 * Ported from the Samsung downstream 4.9 vendor driver
 * (drivers/phy/phy-exynos-usbdrd.c and the "usb3p1" and "usbdp" PHY CAL).
 *
 * PHY 0 is the UTMI (USB 2.0) side, PHY 1 the SuperSpeed side of the USB/DP
 * combo PHY. DisplayPort is not supported.
 *
 * Copyright (c) 2017 Samsung Electronics Co., Ltd.
 */

#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>
#include <linux/usb/typec_mux.h>

/* USBCON (link + PHY control) registers */
#define USBCON_LINK_CTRL		0x04
#define LINKCTRL_PIPE3_FORCE_RX_ELEC_IDLE	BIT(18)
#define LINKCTRL_PIPE3_FORCE_PHY_STATUS		BIT(17)
#define LINKCTRL_PIPE3_FORCE_EN			BIT(16)
#define LINKCTRL_DIS_QACT_LINKGATE		BIT(12)
#define LINKCTRL_DIS_QACT_ID0			BIT(11)
#define LINKCTRL_DIS_QACT_VBUS_VALID		BIT(10)
#define LINKCTRL_DIS_QACT_BVALID		BIT(9)
#define LINKCTRL_FORCE_QACT			BIT(8)
#define LINKCTRL_BUS_FILTER_BYPASS_MASK		GENMASK(7, 4)

#define USBCON_LINK_PORT		0x08
#define LINKPORT_HUB_PORT_SEL_OCD_U3		BIT(3)
#define LINKPORT_HUB_PORT_SEL_OCD_U2		BIT(2)

#define USBCON_CLKRST			0x20
#define CLKRST_LINK_PCLK_SEL		BIT(7)
#define CLKRST_PHY_SW_RST		BIT(3)
#define CLKRST_PHY_RST_SEL		BIT(2)
#define CLKRST_PORT_RST			BIT(1)
#define CLKRST_LINK_SW_RST		BIT(0)

#define USBCON_COMBO_PMA_CTRL		0x48
#define PMA_PLL_REF_REQ			GENMASK(11, 10)
#define PMA_REF_FREQ			GENMASK(9, 8)
#define PMA_LOW_PWRN			BIT(4)
#define PMA_TRSV_SW_RST			BIT(3)
#define PMA_CMN_SW_RST			BIT(2)
#define PMA_INIT_SW_RST			BIT(1)
#define PMA_APB_SW_RST			BIT(0)

#define USBCON_UTMI			0x50
#define UTMI_FORCE_VBUSVALID		BIT(5)
#define UTMI_FORCE_BVALID		BIT(4)
#define UTMI_DP_PULLDOWN		BIT(3)
#define UTMI_DM_PULLDOWN		BIT(2)
#define UTMI_FORCE_SUSPEND		BIT(1)
#define UTMI_FORCE_SLEEP		BIT(0)

#define USBCON_HSP			0x54
#define HSP_VBUSVLDEXTSEL		BIT(13)
#define HSP_VBUSVLDEXT			BIT(12)
#define HSP_EN_UTMISUSPEND		BIT(9)
#define HSP_COMMONONN			BIT(8)

#define USBCON_HSP_TUNE			0x58
#define HSP_TUNE_TXVREF			GENMASK(31, 28)
#define HSP_TUNE_TXRISE			GENMASK(25, 24)
#define HSP_TUNE_TXRES			GENMASK(22, 21)
#define HSP_TUNE_TXPREEMPA_PLUS		BIT(20)
#define HSP_TUNE_TXPREEMPA		GENMASK(19, 18)
#define HSP_TUNE_HSXV			GENMASK(17, 16)
#define HSP_TUNE_TXFSLS			GENMASK(15, 12)
#define HSP_TUNE_SQRX			GENMASK(10, 8)
#define HSP_TUNE_OTG			GENMASK(6, 4)
#define HSP_TUNE_COMPDIS		GENMASK(2, 0)

#define USBCON_HSP_TEST			0x5c
#define HSP_TEST_SIDDQ			BIT(24)

/* PMU: PHY isolation (bit 0 set = PHY active) */
#define PMU_USB2_PHY_CONTROL_MASK	BIT(0)
#define PMU_USBDP_PHY_CONTROL_MASK	BIT(0)

/* USB/DP combo PHY, PMA registers. All of them are 8 bits wide. */
#define PMA_CMN_R0E			0x0038
#define PMA_CMN_R0F			0x003c
#define PMA_CMN_R10			0x0040
#define PMA_CMN_R24			0x0090
#define CMN24_SSC_EN			BIT(0)
#define PMA_CMN_R25			0x0094
#define PMA_CMN_R26			0x0098
#define PMA_CMN_R27			0x009c
#define PMA_CMN_R2C			0x00b0
#define CMN2C_MAN_USBDP_MODE		GENMASK(2, 1)
#define CMN2C_MAN_USBDP_MODE_EN		BIT(0)
#define PMA_CMN_R2D			0x00b4
#define CMN2D_USB_TX1_SEL		BIT(5)
#define CMN2D_USB_TX3_SEL		BIT(4)
#define CMN2D_LCPLL_SSCDIV		GENMASK(3, 0)
#define PMA_CMN_R2F			0x00bc
#define CMN2F_PLL_LOCK_DONE		BIT(0)
#define PMA_TRSV_R01			0x00c4
#define TRSV01_LEQ_ISEL_GEN2		GENMASK(7, 6)
#define TRSV01_CTLE_SEL			GENMASK(3, 2)
#define PMA_TRSV_R02			0x00c8
#define TRSV02_LEQ_CSEL_GEN2		GENMASK(7, 4)
#define PMA_TRSV_R03			0x00cc
#define TRSV03_LEQ_RSEL_GEN2		GENMASK(5, 3)
#define TRSV03_LEQ_RSEL_GEN1		GENMASK(2, 0)
#define PMA_TRSV_R0A			0x00e8
#define TRSV0A_CAL_OFFSET_DIFP		GENMASK(7, 4)
#define PMA_TRSV_R0B			0x00ec
#define TRSV0B_CAL_OFFSET_DIFN		GENMASK(3, 0)
#define PMA_TRSV_R0C			0x00f0
#define TRSV0C_TX_DE_EMP_LVL		GENMASK(7, 4)
#define TRSV0C_TX_DRVR_LVL		GENMASK(3, 0)
#define PMA_TRSV_R0D			0x00f4
#define TRSV0D_MAN_DE_EMP_EN		BIT(0)
#define PMA_TRSV_R1F			0x013c
#define TRSV1F_FBB_MAN_SEL		BIT(0)
#define PMA_TRSV_R21			0x0144
#define PMA_TRSV_R23			0x014c
#define PMA_TRSV_R24			0x0150
#define TRSV24_MAN_TX_RCV_DET_EN	BIT(7)
#define PMA_TRSV_R34			0x0190
#define PMA_TRSV_R38			0x01a0
#define PMA_TRSV_R3D			0x01b4
#define PMA_TRSV_R4B			0x01ec
#define TRSV4B_CDR_FLD_PLL_MODE_DONE	BIT(3)
#define PMA_TRSV_R56			0x0218
#define TRSV56_LFPS_IUP_CTRL		GENMASK(7, 5)
#define TRSV56_LFPS_IUP_CTRL_EN		BIT(0)
#define PMA_TRSV_R59			0x0224
#define TRSV59_TX_IUP_CTRL		GENMASK(5, 3)
#define PMA_DP_R16			0x0858
#define PMA_DP_R1A			0x0868
#define PMA_DP_R56			0x0958
#define PMA_DP_R5A			0x0968
#define PMA_DP_RB3			0x0acc
#define DPB3_LANE_PORT1			BIT(7)
#define DPB3_LANE_PORT0			(BIT(6) | BIT(1) | BIT(0))

/* USB/DP combo PHY, PCS registers */
#define PCS_FRONT_END_MODE_VEC		0x0200
#define PCS_EN_REALIGN			BIT(0)
#define PCS_EBUF_PARAM			0x0204
#define PCS_NUM_INIT_BUFFERING		GENMASK(20, 16)
#define PCS_SKP_INSERT_TH		GENMASK(12, 8)
#define PCS_SKP_REMOVE_TH		GENMASK(4, 0)
#define PCS_BACK_END_MODE_VEC		0x020c
#define PCS_DISABLE_DATA_MASK		BIT(0)
#define PCS_DET_COMP_EN_SET		0x0300
#define PCS_COMP_EN_ASSERT		GENMASK(5, 0)
#define PCS_OUT_VEC_3			0x042c
#define PCS_DYN_CON_BGR_BIAS		BIT(1)
#define PCS_SEL_OUT_BGR_BIAS		BIT(0)

struct exynos9810_usb_tune {
	u8 tx_vref;
	u8 tx_pre_emp;
	u8 tx_res;
	u8 tx_rise;
	u8 rx_sqrx;
	u8 compdis;
};

struct exynos9810_usbdrd_phy {
	struct device *dev;
	void __iomem *regs;
	struct regmap *pmu;
	u32 pmu_offset;
	struct clk *clk_ref;
	struct clk *clk_bus;
	struct phy *phy;

	bool common_block_disable;
	bool not_used_vbus_pad;
	bool use_io_for_ovc;

	/* index 0: device mode, 1: host mode */
	struct exynos9810_usb_tune tune[2];
	bool host;

	/* SuperSpeed side */
	void __iomem *pma;
	void __iomem *pcs;
	u32 pmu_offset_dp;
	struct phy *ss_phy;
	struct gpio_desc *port_gpio;
	struct mutex ss_lock;		/* protects the fields below */
	enum typec_orientation orientation;
	bool ss_init;
	bool ss_on;
};

static u32 rd(struct exynos9810_usbdrd_phy *p, u32 off)
{
	return readl(p->regs + off);
}

static void wr(struct exynos9810_usbdrd_phy *p, u32 val, u32 off)
{
	writel(val, p->regs + off);
}

static void exynos9810_usb_qch(struct exynos9810_usbdrd_phy *p, bool enable)
{
	u32 v = rd(p, USBCON_LINK_CTRL);

	if (enable) {
		/* WA for Q-channel: disable all q-act from usb */
		v |= LINKCTRL_DIS_QACT_ID0 | LINKCTRL_DIS_QACT_VBUS_VALID |
		     LINKCTRL_DIS_QACT_BVALID | LINKCTRL_DIS_QACT_LINKGATE;
		v &= ~LINKCTRL_FORCE_QACT;
		udelay(500);
		wr(p, v, USBCON_LINK_CTRL);
		udelay(500);
		v = rd(p, USBCON_LINK_CTRL);
		v |= LINKCTRL_FORCE_QACT;
		udelay(500);
		wr(p, v, USBCON_LINK_CTRL);
	} else {
		v &= ~LINKCTRL_FORCE_QACT;
		v |= LINKCTRL_DIS_QACT_ID0 | LINKCTRL_DIS_QACT_VBUS_VALID |
		     LINKCTRL_DIS_QACT_BVALID | LINKCTRL_DIS_QACT_LINKGATE;
		wr(p, v, USBCON_LINK_CTRL);
	}
}

static void exynos9810_usb_vbus_filter(struct exynos9810_usbdrd_phy *p,
				       bool enable)
{
	u32 v = rd(p, USBCON_LINK_CTRL);

	if (enable)
		v &= ~LINKCTRL_BUS_FILTER_BYPASS_MASK;
	else
		v |= LINKCTRL_BUS_FILTER_BYPASS_MASK;
	wr(p, v, USBCON_LINK_CTRL);
}

static void exynos9810_usb_power_en(struct exynos9810_usbdrd_phy *p, bool en)
{
	u32 v = rd(p, USBCON_HSP_TEST);

	if (en)
		v &= ~HSP_TEST_SIDDQ;
	else
		v |= HSP_TEST_SIDDQ;
	wr(p, v, USBCON_HSP_TEST);
}

static void exynos9810_usb_tune_hs(struct exynos9810_usbdrd_phy *p)
{
	const struct exynos9810_usb_tune *t = &p->tune[p->host];
	u32 v = rd(p, USBCON_HSP_TUNE);

	v &= ~(HSP_TUNE_COMPDIS | HSP_TUNE_SQRX | HSP_TUNE_TXRES |
	       HSP_TUNE_TXRISE | HSP_TUNE_TXPREEMPA | HSP_TUNE_TXVREF);
	v |= FIELD_PREP(HSP_TUNE_COMPDIS, t->compdis);
	v |= FIELD_PREP(HSP_TUNE_SQRX, t->rx_sqrx);
	v |= FIELD_PREP(HSP_TUNE_TXRES, t->tx_res);
	v |= FIELD_PREP(HSP_TUNE_TXRISE, t->tx_rise);
	v |= FIELD_PREP(HSP_TUNE_TXPREEMPA, t->tx_pre_emp);
	v |= FIELD_PREP(HSP_TUNE_TXVREF, t->tx_vref);
	wr(p, v, USBCON_HSP_TUNE);
}

/* Equivalent of phy_exynos_usb_v3p1_enable() */
static void exynos9810_usb_enable(struct exynos9810_usbdrd_phy *p)
{
	u32 v, hsp;

	/* force q-channel */
	exynos9810_usb_qch(p, true);

	/* link reset */
	v = rd(p, USBCON_CLKRST);
	wr(p, v | CLKRST_LINK_SW_RST, USBCON_CLKRST);
	udelay(10);
	wr(p, v & ~CLKRST_LINK_SW_RST, USBCON_CLKRST);

	/* PHY reset high */
	v = rd(p, USBCON_CLKRST);
	v |= CLKRST_PHY_SW_RST | CLKRST_PHY_RST_SEL;
	wr(p, v, USBCON_CLKRST);

	exynos9810_usb_power_en(p, true);

	v = rd(p, USBCON_UTMI);
	v &= ~(UTMI_FORCE_SUSPEND | UTMI_FORCE_SLEEP | UTMI_DP_PULLDOWN |
	       UTMI_DM_PULLDOWN);
	wr(p, v, USBCON_UTMI);

	hsp = rd(p, USBCON_HSP);
	hsp |= HSP_EN_UTMISUSPEND;
	if (p->common_block_disable)
		hsp |= HSP_COMMONONN;
	else
		hsp &= ~HSP_COMMONONN;
	wr(p, hsp, USBCON_HSP);

	udelay(100);

	/* PHY reset low */
	v = rd(p, USBCON_CLKRST);
	v |= CLKRST_PHY_RST_SEL;
	v &= ~(CLKRST_PHY_SW_RST | CLKRST_PORT_RST);
	wr(p, v, USBCON_CLKRST);

	/* VBUS valid and DP pull-up control by VBUS pad usage */
	v = rd(p, USBCON_UTMI);
	hsp = rd(p, USBCON_HSP);
	if (p->not_used_vbus_pad) {
		exynos9810_usb_vbus_filter(p, false);
		v |= UTMI_FORCE_BVALID | UTMI_FORCE_VBUSVALID;
		hsp |= HSP_VBUSVLDEXTSEL | HSP_VBUSVLDEXT;
	} else {
		exynos9810_usb_vbus_filter(p, true);
		v &= ~(UTMI_FORCE_BVALID | UTMI_FORCE_VBUSVALID);
		hsp &= ~(HSP_VBUSVLDEXTSEL | HSP_VBUSVLDEXT);
	}
	wr(p, v, USBCON_UTMI);
	wr(p, hsp, USBCON_HSP);

	/* OVC io usage */
	v = rd(p, USBCON_LINK_PORT);
	if (p->use_io_for_ovc)
		v &= ~(LINKPORT_HUB_PORT_SEL_OCD_U3 | LINKPORT_HUB_PORT_SEL_OCD_U2);
	else
		v |= LINKPORT_HUB_PORT_SEL_OCD_U3 | LINKPORT_HUB_PORT_SEL_OCD_U2;
	wr(p, v, USBCON_LINK_PORT);

	/* Force the pipe3 signals for the link until the SuperSpeed side is up */
	v = rd(p, USBCON_LINK_CTRL);
	v |= LINKCTRL_PIPE3_FORCE_EN | LINKCTRL_PIPE3_FORCE_RX_ELEC_IDLE;
	v &= ~LINKCTRL_PIPE3_FORCE_PHY_STATUS;
	wr(p, v, USBCON_LINK_CTRL);
	v = rd(p, USBCON_CLKRST);
	wr(p, v & ~CLKRST_LINK_PCLK_SEL, USBCON_CLKRST);

	/* PMA disable */
	v = rd(p, USBCON_COMBO_PMA_CTRL);
	v |= PMA_LOW_PWRN;
	wr(p, v, USBCON_COMBO_PMA_CTRL);
}

static void exynos9810_usb_disable(struct exynos9810_usbdrd_phy *p)
{
	u32 v = rd(p, USBCON_UTMI);

	v |= UTMI_FORCE_SUSPEND | UTMI_FORCE_SLEEP;
	wr(p, v, USBCON_UTMI);

	exynos9810_usb_power_en(p, false);
	exynos9810_usb_qch(p, false);
}

static void exynos9810_usb_host_config(struct exynos9810_usbdrd_phy *p)
{
	u32 v = rd(p, USBCON_UTMI);

	v |= UTMI_DP_PULLDOWN | UTMI_DM_PULLDOWN;
	v &= ~(UTMI_FORCE_BVALID | UTMI_FORCE_VBUSVALID);
	wr(p, v, USBCON_UTMI);

	v = rd(p, USBCON_HSP);
	v &= ~(HSP_VBUSVLDEXTSEL | HSP_VBUSVLDEXT);
	wr(p, v, USBCON_HSP);
}

static int exynos9810_usbdrd_phy_init(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);
	int ret;

	dev_info(p->dev, "phy init\n");
	ret = clk_prepare_enable(p->clk_bus);
	if (ret)
		return ret;

	exynos9810_usb_enable(p);
	if (p->host)
		exynos9810_usb_host_config(p);
	exynos9810_usb_tune_hs(p);

	return 0;
}

static int exynos9810_usbdrd_phy_exit(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);

	exynos9810_usb_disable(p);
	clk_disable_unprepare(p->clk_bus);

	return 0;
}

static int exynos9810_usbdrd_phy_power_on(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);

	dev_info(p->dev, "phy power_on\n");
	/* release the isolation */
	return regmap_update_bits(p->pmu, p->pmu_offset,
				  PMU_USB2_PHY_CONTROL_MASK,
				  PMU_USB2_PHY_CONTROL_MASK);
}

static int exynos9810_usbdrd_phy_power_off(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);

	return regmap_update_bits(p->pmu, p->pmu_offset,
				  PMU_USB2_PHY_CONTROL_MASK, 0);
}

static int exynos9810_usbdrd_phy_set_mode(struct phy *phy, enum phy_mode mode,
					  int submode)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);

	switch (mode) {
	case PHY_MODE_USB_HOST:
		p->host = true;
		exynos9810_usb_host_config(p);
		break;
	case PHY_MODE_USB_DEVICE:
		p->host = false;
		break;
	default:
		return 0;
	}

	exynos9810_usb_tune_hs(p);

	return 0;
}

static const struct phy_ops exynos9810_usbdrd_phy_ops = {
	.init		= exynos9810_usbdrd_phy_init,
	.exit		= exynos9810_usbdrd_phy_exit,
	.power_on	= exynos9810_usbdrd_phy_power_on,
	.power_off	= exynos9810_usbdrd_phy_power_off,
	.set_mode	= exynos9810_usbdrd_phy_set_mode,
	.owner		= THIS_MODULE,
};

static void exynos9810_ss_rmw(void __iomem *reg, u32 clear, u32 set)
{
	writel((readl(reg) & ~clear) | set, reg);
}

/* Receiver and transmitter settings of the board (vendor "ss_tune" table) */
static void exynos9810_ss_tune(struct exynos9810_usbdrd_phy *p)
{
	void __iomem *pma = p->pma;

	/* transmitter: de-emphasis 7, amplitude 0, current boost 3 (code 1) */
	writel(FIELD_PREP(TRSV0C_TX_DE_EMP_LVL, 7) |
	       FIELD_PREP(TRSV0C_TX_DRVR_LVL, 0), pma + PMA_TRSV_R0C);
	exynos9810_ss_rmw(pma + PMA_TRSV_R59, TRSV59_TX_IUP_CTRL,
			  FIELD_PREP(TRSV59_TX_IUP_CTRL, 1));
	exynos9810_ss_rmw(pma + PMA_TRSV_R56, TRSV56_LFPS_IUP_CTRL,
			  FIELD_PREP(TRSV56_LFPS_IUP_CTRL, 1));

	/* receiver: squelch threshold, then the equaliser */
	exynos9810_ss_rmw(pma + PMA_TRSV_R0A, TRSV0A_CAL_OFFSET_DIFP,
			  FIELD_PREP(TRSV0A_CAL_OFFSET_DIFP, 4));
	exynos9810_ss_rmw(pma + PMA_TRSV_R0B, TRSV0B_CAL_OFFSET_DIFN,
			  FIELD_PREP(TRSV0B_CAL_OFFSET_DIFN, 4));
	exynos9810_ss_rmw(pma + PMA_TRSV_R02, TRSV02_LEQ_CSEL_GEN2,
			  FIELD_PREP(TRSV02_LEQ_CSEL_GEN2, 7));
	exynos9810_ss_rmw(pma + PMA_TRSV_R03,
			  TRSV03_LEQ_RSEL_GEN1 | TRSV03_LEQ_RSEL_GEN2,
			  FIELD_PREP(TRSV03_LEQ_RSEL_GEN2, 5));
	exynos9810_ss_rmw(pma + PMA_TRSV_R01,
			  TRSV01_LEQ_ISEL_GEN2 | TRSV01_CTLE_SEL,
			  FIELD_PREP(TRSV01_CTLE_SEL, 3));
}

static void exynos9810_ss_pcs_setup(struct exynos9810_usbdrd_phy *p)
{
	void __iomem *pcs = p->pcs;

	/* avoid false receiver detection */
	exynos9810_ss_rmw(pcs + PCS_FRONT_END_MODE_VEC, 0, PCS_EN_REALIGN);

	/* elastic buffer thresholds */
	writel(FIELD_PREP(PCS_SKP_REMOVE_TH, 0x13) |
	       FIELD_PREP(PCS_SKP_INSERT_TH, 0xa) |
	       FIELD_PREP(PCS_NUM_INIT_BUFFERING, 0xb), pcs + PCS_EBUF_PARAM);

	exynos9810_ss_rmw(pcs + PCS_BACK_END_MODE_VEC, PCS_DISABLE_DATA_MASK, 0);
	writel(FIELD_PREP(PCS_COMP_EN_ASSERT, 0x3f), pcs + PCS_DET_COMP_EN_SET);

	/* keep the bandgap on in P3 */
	exynos9810_ss_rmw(pcs + PCS_OUT_VEC_3, PCS_DYN_CON_BGR_BIAS,
			  PCS_SEL_OUT_BGR_BIAS);
}

static void exynos9810_ss_pma_setup(struct exynos9810_usbdrd_phy *p, bool port1)
{
	void __iomem *pma = p->pma;

	/* receiver detection off while the PHY is being set up */
	exynos9810_ss_rmw(pma + PMA_TRSV_R24, 0, TRSV24_MAN_TX_RCV_DET_EN);

	exynos9810_ss_pcs_setup(p);

	/* PLL */
	writel(0x44, pma + PMA_CMN_R0E);
	writel(0xff, pma + PMA_CMN_R0F);
	writel(0xc8, pma + PMA_CMN_R10);
	writel(0x30, pma + PMA_CMN_R25);
	writel(0x4f, pma + PMA_CMN_R26);
	writel(0xdc, pma + PMA_CMN_R27);
	writel(0x85, pma + PMA_TRSV_R23);
	exynos9810_ss_rmw(pma + PMA_CMN_R24, 0, CMN24_SSC_EN);

	/* the lanes in use depend on which way round the plug is */
	if (!port1) {
		writel(0, pma + PMA_DP_R16);
		writel(0, pma + PMA_DP_R1A);
		exynos9810_ss_rmw(pma + PMA_CMN_R2C, 0,
				  CMN2C_MAN_USBDP_MODE | CMN2C_MAN_USBDP_MODE_EN);
		exynos9810_ss_rmw(pma + PMA_CMN_R2D,
				  CMN2D_USB_TX3_SEL | CMN2D_LCPLL_SSCDIV,
				  CMN2D_USB_TX1_SEL |
				  FIELD_PREP(CMN2D_LCPLL_SSCDIV, 1));
		exynos9810_ss_rmw(pma + PMA_DP_RB3, DPB3_LANE_PORT1,
				  DPB3_LANE_PORT0);
	} else {
		writel(0, pma + PMA_DP_R56);
		writel(0, pma + PMA_DP_R5A);
		exynos9810_ss_rmw(pma + PMA_CMN_R2C, CMN2C_MAN_USBDP_MODE,
				  CMN2C_MAN_USBDP_MODE_EN);
		exynos9810_ss_rmw(pma + PMA_CMN_R2D,
				  CMN2D_USB_TX1_SEL | CMN2D_LCPLL_SSCDIV,
				  CMN2D_USB_TX3_SEL |
				  FIELD_PREP(CMN2D_LCPLL_SSCDIV, 1));
		exynos9810_ss_rmw(pma + PMA_DP_RB3, DPB3_LANE_PORT0,
				  DPB3_LANE_PORT1);
	}

	/* LFPS receiver threshold and enable */
	writel(0x49, pma + PMA_TRSV_R38);

	/* manual CDR bandwidth */
	exynos9810_ss_rmw(pma + PMA_TRSV_R1F, 0, TRSV1F_FBB_MAN_SEL);
	writel(0x12, pma + PMA_TRSV_R21);

	/* manual de-emphasis, transmitter current boost */
	exynos9810_ss_rmw(pma + PMA_TRSV_R0D, 0, TRSV0D_MAN_DE_EMP_EN);
	exynos9810_ss_rmw(pma + PMA_TRSV_R56, 0, TRSV56_LFPS_IUP_CTRL_EN);

	exynos9810_ss_tune(p);

	/* debounce of the signal valid output */
	writel(0x0f, pma + PMA_TRSV_R34);

	exynos9810_ss_rmw(pma + PMA_TRSV_R24, TRSV24_MAN_TX_RCV_DET_EN, 0);
	writel(0x78, pma + PMA_TRSV_R3D);
}

/* Give the controller a quiet PIPE3 interface and power the PMA down */
static void exynos9810_ss_stop(struct exynos9810_usbdrd_phy *p)
{
	u32 v;

	v = rd(p, USBCON_LINK_CTRL);
	v |= LINKCTRL_PIPE3_FORCE_EN | LINKCTRL_PIPE3_FORCE_RX_ELEC_IDLE;
	v &= ~LINKCTRL_PIPE3_FORCE_PHY_STATUS;
	wr(p, v, USBCON_LINK_CTRL);

	v = rd(p, USBCON_CLKRST);
	wr(p, v & ~CLKRST_LINK_PCLK_SEL, USBCON_CLKRST);
	udelay(10);

	v = rd(p, USBCON_COMBO_PMA_CTRL);
	wr(p, v | PMA_LOW_PWRN, USBCON_COMBO_PMA_CTRL);

	p->ss_on = false;
}

static void exynos9810_ss_start(struct exynos9810_usbdrd_phy *p)
{
	bool port1 = gpiod_get_value_cansleep(p->port_gpio);
	u32 v, cmn, trsv;
	int ret;

	/* power up, then reset everything */
	v = rd(p, USBCON_COMBO_PMA_CTRL);
	v &= ~PMA_LOW_PWRN;
	wr(p, v, USBCON_COMBO_PMA_CTRL);
	udelay(1);
	v |= PMA_APB_SW_RST | PMA_INIT_SW_RST | PMA_CMN_SW_RST | PMA_TRSV_SW_RST;
	wr(p, v, USBCON_COMBO_PMA_CTRL);
	udelay(1);
	/* registers reachable, 26 MHz reference from the clock core */
	v &= ~(PMA_APB_SW_RST | PMA_INIT_SW_RST | PMA_PLL_REF_REQ | PMA_REF_FREQ);
	v |= FIELD_PREP(PMA_REF_FREQ, 1);
	wr(p, v, USBCON_COMBO_PMA_CTRL);

	v = rd(p, USBCON_LINK_CTRL);
	wr(p, v & ~LINKCTRL_PIPE3_FORCE_EN, USBCON_LINK_CTRL);

	exynos9810_ss_pma_setup(p, port1);

	v = rd(p, USBCON_COMBO_PMA_CTRL);
	v &= ~(PMA_CMN_SW_RST | PMA_TRSV_SW_RST);
	wr(p, v, USBCON_COMBO_PMA_CTRL);
	udelay(200);

	/* run the link from the PIPE3 clock */
	v = rd(p, USBCON_CLKRST);
	wr(p, v | CLKRST_LINK_PCLK_SEL, USBCON_CLKRST);

	p->ss_on = true;

	ret = readl_poll_timeout(p->pma + PMA_CMN_R2F, cmn,
				 cmn & CMN2F_PLL_LOCK_DONE, 10, 1000);
	trsv = readl(p->pma + PMA_TRSV_R4B);
	if (ret)
		dev_warn(p->dev, "SuperSpeed PLL not locked: cmn %#x trsv %#x\n",
			 cmn, trsv);
	else
		dev_info(p->dev, "SuperSpeed on, port %d (plug %s)\n", port1,
			 p->orientation == TYPEC_ORIENTATION_REVERSE ?
			 "reversed" : "normal");
}

/*
 * The plug orientation is only known, and the combo PHY only needed, while
 * something is plugged in.
 */
static void exynos9810_ss_update(struct exynos9810_usbdrd_phy *p)
{
	lockdep_assert_held(&p->ss_lock);

	if (p->ss_on)
		exynos9810_ss_stop(p);
	if (p->ss_init && p->orientation != TYPEC_ORIENTATION_NONE)
		exynos9810_ss_start(p);
}

static int exynos9810_ss_phy_init(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);
	int ret;

	ret = clk_prepare_enable(p->clk_bus);
	if (ret)
		return ret;

	/* the PMA and PCS registers need the isolation released */
	ret = regmap_update_bits(p->pmu, p->pmu_offset_dp,
				 PMU_USBDP_PHY_CONTROL_MASK,
				 PMU_USBDP_PHY_CONTROL_MASK);
	if (ret) {
		clk_disable_unprepare(p->clk_bus);
		return ret;
	}

	guard(mutex)(&p->ss_lock);
	p->ss_init = true;
	exynos9810_ss_update(p);

	return 0;
}

static int exynos9810_ss_phy_exit(struct phy *phy)
{
	struct exynos9810_usbdrd_phy *p = phy_get_drvdata(phy);

	scoped_guard(mutex, &p->ss_lock) {
		p->ss_init = false;
		exynos9810_ss_update(p);
	}

	regmap_update_bits(p->pmu, p->pmu_offset_dp,
			   PMU_USBDP_PHY_CONTROL_MASK, 0);
	clk_disable_unprepare(p->clk_bus);

	return 0;
}

static const struct phy_ops exynos9810_ss_phy_ops = {
	.init		= exynos9810_ss_phy_init,
	.exit		= exynos9810_ss_phy_exit,
	.owner		= THIS_MODULE,
};

static int exynos9810_ss_orientation_set(struct typec_switch_dev *sw,
					 enum typec_orientation orientation)
{
	struct exynos9810_usbdrd_phy *p = typec_switch_get_drvdata(sw);

	guard(mutex)(&p->ss_lock);
	if (p->orientation != orientation) {
		p->orientation = orientation;
		exynos9810_ss_update(p);
	}

	return 0;
}

static void exynos9810_ss_switch_unregister(void *data)
{
	typec_switch_unregister(data);
}

/* The SuperSpeed half is optional: without it the port stays at high speed */
static int exynos9810_ss_probe(struct platform_device *pdev,
			       struct exynos9810_usbdrd_phy *p)
{
	struct device *dev = &pdev->dev;
	struct typec_switch_desc desc = { };
	struct typec_switch_dev *sw;
	int ret;

	if (!platform_get_resource_byname(pdev, IORESOURCE_MEM, "pma"))
		return 0;

	p->pma = devm_platform_ioremap_resource_byname(pdev, "pma");
	if (IS_ERR(p->pma))
		return PTR_ERR(p->pma);
	p->pcs = devm_platform_ioremap_resource_byname(pdev, "pcs");
	if (IS_ERR(p->pcs))
		return PTR_ERR(p->pcs);

	ret = of_property_read_u32_index(dev->of_node, "samsung,pmu-syscon", 2,
					 &p->pmu_offset_dp);
	if (ret)
		return dev_err_probe(dev, ret, "USB/DP PMU offset\n");

	p->port_gpio = devm_gpiod_get(dev, "orientation", GPIOD_IN);
	if (IS_ERR(p->port_gpio))
		return dev_err_probe(dev, PTR_ERR(p->port_gpio),
				     "orientation GPIO\n");

	p->ss_phy = devm_phy_create(dev, NULL, &exynos9810_ss_phy_ops);
	if (IS_ERR(p->ss_phy))
		return dev_err_probe(dev, PTR_ERR(p->ss_phy), "create SS phy\n");
	phy_set_drvdata(p->ss_phy, p);

	desc.drvdata = p;
	desc.fwnode = dev_fwnode(dev);
	desc.set = exynos9810_ss_orientation_set;
	sw = typec_switch_register(dev, &desc);
	if (IS_ERR(sw))
		return dev_err_probe(dev, PTR_ERR(sw), "orientation switch\n");

	return devm_add_action_or_reset(dev, exynos9810_ss_switch_unregister, sw);
}

static struct phy *exynos9810_usbdrd_xlate(struct device *dev,
					   const struct of_phandle_args *args)
{
	struct exynos9810_usbdrd_phy *p = dev_get_drvdata(dev);

	switch (args->args[0]) {
	case 0:
		return p->phy;
	case 1:
		return p->ss_phy ?: ERR_PTR(-ENODEV);
	default:
		return ERR_PTR(-EINVAL);
	}
}

/* The vendor tune table is "{dev, host}" pairs per parameter name */
static const struct {
	const char *prop;
	size_t off;
	u8 def[2];
} exynos9810_usb_tune_props[] = {
	{ "samsung,tx-vref",	offsetof(struct exynos9810_usb_tune, tx_vref),	{ 0xd, 0x7 } },
	{ "samsung,tx-pre-emp",	offsetof(struct exynos9810_usb_tune, tx_pre_emp), { 0x3, 0x3 } },
	{ "samsung,tx-res",	offsetof(struct exynos9810_usb_tune, tx_res),	{ 0x3, 0x1 } },
	{ "samsung,tx-rise",	offsetof(struct exynos9810_usb_tune, tx_rise),	{ 0x1, 0x1 } },
	{ "samsung,rx-sqrx",	offsetof(struct exynos9810_usb_tune, rx_sqrx),	{ 0x4, 0x6 } },
	{ "samsung,compdis",	offsetof(struct exynos9810_usb_tune, compdis),	{ 0x3, 0x7 } },
};

static void exynos9810_usbdrd_parse_tune(struct exynos9810_usbdrd_phy *p)
{
	struct device_node *np = p->dev->of_node;
	int i, mode;

	for (i = 0; i < ARRAY_SIZE(exynos9810_usb_tune_props); i++) {
		u32 val[2] = {
			exynos9810_usb_tune_props[i].def[0],
			exynos9810_usb_tune_props[i].def[1],
		};

		/* optional "<device host>" override */
		of_property_read_u32_array(np, exynos9810_usb_tune_props[i].prop,
					   val, 2);
		for (mode = 0; mode < 2; mode++)
			*((u8 *)&p->tune[mode] + exynos9810_usb_tune_props[i].off) =
				val[mode];
	}
}

static int exynos9810_usbdrd_phy_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct exynos9810_usbdrd_phy *p;
	struct phy_provider *provider;
	int ret;

	p = devm_kzalloc(dev, sizeof(*p), GFP_KERNEL);
	if (!p)
		return -ENOMEM;
	p->dev = dev;
	platform_set_drvdata(pdev, p);
	ret = devm_mutex_init(dev, &p->ss_lock);
	if (ret)
		return ret;

	p->regs = devm_platform_ioremap_resource(pdev, 0);
	if (IS_ERR(p->regs))
		return PTR_ERR(p->regs);

	p->pmu = syscon_regmap_lookup_by_phandle(dev->of_node,
						 "samsung,pmu-syscon");
	if (IS_ERR(p->pmu))
		return dev_err_probe(dev, PTR_ERR(p->pmu), "PMU regmap\n");

	ret = of_property_read_u32_index(dev->of_node, "samsung,pmu-syscon", 1,
					 &p->pmu_offset);
	if (ret)
		return dev_err_probe(dev, ret, "PMU offset\n");

	p->clk_ref = devm_clk_get_enabled(dev, "ref");
	if (IS_ERR(p->clk_ref))
		return dev_err_probe(dev, PTR_ERR(p->clk_ref), "ref clock\n");
	p->clk_bus = devm_clk_get(dev, "bus");
	if (IS_ERR(p->clk_bus))
		return dev_err_probe(dev, PTR_ERR(p->clk_bus), "bus clock\n");

	p->common_block_disable = of_property_read_bool(dev->of_node,
						"samsung,common-block-disable");
	p->not_used_vbus_pad = of_property_read_bool(dev->of_node,
						"samsung,vbus-not-used");
	p->use_io_for_ovc = of_property_read_bool(dev->of_node,
						"samsung,use-io-for-ovc");
	exynos9810_usbdrd_parse_tune(p);

	p->phy = devm_phy_create(dev, NULL, &exynos9810_usbdrd_phy_ops);
	if (IS_ERR(p->phy))
		return dev_err_probe(dev, PTR_ERR(p->phy), "create phy\n");
	phy_set_drvdata(p->phy, p);

	ret = exynos9810_ss_probe(pdev, p);
	if (ret)
		return ret;

	provider = devm_of_phy_provider_register(dev, exynos9810_usbdrd_xlate);

	return PTR_ERR_OR_ZERO(provider);
}

static const struct of_device_id exynos9810_usbdrd_phy_of_match[] = {
	{ .compatible = "samsung,exynos9810-usbdrd-phy" },
	{},
};
MODULE_DEVICE_TABLE(of, exynos9810_usbdrd_phy_of_match);

static struct platform_driver exynos9810_usbdrd_phy_driver = {
	.probe	= exynos9810_usbdrd_phy_probe,
	.driver	= {
		.name		= "exynos9810-usbdrd-phy",
		.of_match_table	= exynos9810_usbdrd_phy_of_match,
	},
};
module_platform_driver(exynos9810_usbdrd_phy_driver);

MODULE_DESCRIPTION("Samsung Exynos 9810 USB DRD PHY driver");
MODULE_LICENSE("GPL");
