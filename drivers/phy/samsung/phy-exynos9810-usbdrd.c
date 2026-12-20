// SPDX-License-Identifier: GPL-2.0-only
/*
 * Samsung Exynos 9810 USB DRD PHY (high speed part)
 *
 * Ported from the Samsung downstream 4.9 vendor driver
 * (drivers/phy/phy-exynos-usbdrd.c and the "usb3p1" PHY CAL).
 *
 * Only the UTMI (USB 2.0) side is supported here. The SuperSpeed side of the
 * combo (USB/DP) PHY is not ported yet, so the controller has to be limited
 * to high speed.
 *
 * Copyright (c) 2017 Samsung Electronics Co., Ltd.
 */

#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/mfd/syscon.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/phy/phy.h>
#include <linux/platform_device.h>
#include <linux/regmap.h>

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
#define CLKRST_PHY_SW_RST		BIT(3)
#define CLKRST_PHY_RST_SEL		BIT(2)
#define CLKRST_PORT_RST			BIT(1)
#define CLKRST_LINK_SW_RST		BIT(0)

#define USBCON_COMBO_PMA_CTRL		0x48
#define PMA_LOW_PWRN			BIT(4)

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

/* Equivalent of phy_exynos_usb_v3p1_enable() for the HS-only path */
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

	/* SuperSpeed side is not used: force the pipe3 signals for the link */
	v = rd(p, USBCON_LINK_CTRL);
	v |= LINKCTRL_PIPE3_FORCE_EN | LINKCTRL_PIPE3_FORCE_RX_ELEC_IDLE;
	v &= ~LINKCTRL_PIPE3_FORCE_PHY_STATUS;
	wr(p, v, USBCON_LINK_CTRL);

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

	provider = devm_of_phy_provider_register(dev, of_phy_simple_xlate);
	dev_info(dev, "usbdrd phy registered: %d\n", PTR_ERR_OR_ZERO(provider));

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

MODULE_DESCRIPTION("Samsung Exynos 9810 USB DRD PHY driver (HS only)");
MODULE_LICENSE("GPL");
