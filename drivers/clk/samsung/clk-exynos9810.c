// SPDX-License-Identifier: GPL-2.0-only
/*
 * Common Clock Framework support for Exynos9810 SoC.
 *
 * Generated from the 4.9 kernel CAL tables by gen_clk_exynos9810.py.
 * Do not edit by hand; fix the generator and regenerate.
 *
 * Bring-up policy: the bootloader has configured the clock tree. These
 * drivers only describe it. Gates are CLK_IGNORE_UNUSED and gate registers
 * are never switched to manual mode, so nothing the bootloader left running
 * is stopped.
 */

#include <linux/clk-provider.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include <dt-bindings/clock/samsung,exynos9810.h>

#include "clk.h"
#include "clk-exynos-arm64.h"

/* ---- CMU_APM (0x14000000) ---------------------------------------- */
#define CLKS_NR_APM	(48 + 1)

PNAME(mux_clk_apm_bus_p) = { "mux_clkcmu_apm_bus_user", "mux_dll_user" };
PNAME(mux_clkcmu_apm_bus_user_p) = { "oscclk_rco_apm", "clkcmu_apm_bus" };
PNAME(mux_dll_user_p) = { "oscclk_rco_apm", "clk_dll_dco" };

static const struct samsung_mux_clock apm_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_APM_BUS, "mux_clk_apm_bus", mux_clk_apm_bus_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_APM_BUS_USER, "mux_clkcmu_apm_bus_user", mux_clkcmu_apm_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_DLL_USER, "mux_dll_user", mux_dll_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock apm_div_clks[] __initconst = {
	DIV(CLK_CLKCMU_APM_DLL_CMGP, "clkcmu_apm_dll_cmgp", "gate_clkcmu_apm_dll_cmgp", 0x1800, 0, 3),
	DIV(CLK_CLKCMU_APM_DLL_VTS, "clkcmu_apm_dll_vts", "gate_clkcmu_apm_dll_vts", 0x1804, 0, 3),
	DIV(CLK_DIV_CLK_APM_BUS, "div_clk_apm_bus", "mux_clk_apm_bus", 0x1808, 0, 3),
};

static const struct samsung_fixed_rate_clock apm_fixed_clks[] __initconst = {
	FRATE(CLK_OSCCLK_RCO_APM, "oscclk_rco_apm", NULL, 0, 26000000),
	FRATE(CLK_CLK_DLL_DCO, "clk_dll_dco", NULL, 0, 400000000),
};

static const struct samsung_gate_clock apm_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_APM_UID_LHS_AXI_D_APM_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhs_axi_d_apm_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHM_AXI_P_APM_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhm_axi_p_apm_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_RSTNSYNC_CLK_APM_BUS_IPCLKPORT_CLK, "gout_blk_apm_uid_rstnsync_clk_apm_bus_ipclkport_clk", "div_clk_apm_bus",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_WDT_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_wdt_apm_ipclkport_pclk", "div_clk_apm_bus",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SYSREG_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_sysreg_apm_ipclkport_pclk", "div_clk_apm_bus",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM2AP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm2ap_ipclkport_pclk", "div_clk_apm_bus",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM2CP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm2cp_ipclkport_pclk", "div_clk_apm_bus",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM2GNSS_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm2gnss_ipclkport_pclk", "div_clk_apm_bus",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLKCMU_APM_DLL_CHUB, "clkcmu_apm_dll_chub", "mux_dll_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_APM_DLL_VTS, "gate_clkcmu_apm_dll_vts", "mux_dll_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_PMU_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_pmu_alive_ipclkport_pclk", "div_clk_apm_bus",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_ACLK, "gout_blk_apm_uid_intmem_ipclkport_aclk", "div_clk_apm_bus",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_INTMEM_IPCLKPORT_PCLK, "gout_blk_apm_uid_intmem_ipclkport_pclk", "div_clk_apm_bus",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHM_AXI_P_APM_CHUB_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhm_axi_p_apm_chub_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHM_AXI_P_APM_GNSS_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhm_axi_p_apm_gnss_ipclkport_i_clk", "div_clk_apm_bus",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHM_AXI_P_APM_CP_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhm_axi_p_apm_cp_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHS_AXI_G_SCAN2DRAM_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhs_axi_g_scan2dram_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_APM2CHUB_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_apm2chub_ipclkport_pclk", "div_clk_apm_bus",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_CHUB2CP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_chub2cp_ipclkport_pclk", "div_clk_apm_bus",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_GNSS2CHUB_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_gnss2chub_ipclkport_pclk", "div_clk_apm_bus",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_GNSS2CP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_gnss2cp_ipclkport_pclk", "div_clk_apm_bus",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_PMU_INTR_GEN_IPCLKPORT_PCLK, "gout_blk_apm_uid_pmu_intr_gen_ipclkport_pclk", "div_clk_apm_bus",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_PEM_IPCLKPORT_I_CLK, "gout_blk_apm_uid_pem_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SPEEDY_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_speedy_apm_ipclkport_pclk", "div_clk_apm_bus",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_XIU_DP_APM_IPCLKPORT_ACLK, "gout_blk_apm_uid_xiu_dp_apm_ipclkport_aclk", "div_clk_apm_bus",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_APM_UID_APM_CMU_APM_IPCLKPORT_PCLK, "clk_blk_apm_uid_apm_cmu_apm_ipclkport_pclk", "div_clk_apm_bus",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHS_AXI_P_APM2CMGP_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhs_axi_p_apm2cmgp_ipclkport_i_clk", "div_clk_apm_bus",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_APM_DLL_CMGP, "gate_clkcmu_apm_dll_cmgp", "mux_dll_user",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_PGEN_APM_IPCLKPORT_CLK, "gout_blk_apm_uid_pgen_apm_ipclkport_clk", "div_clk_apm_bus",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_LHS_AXI_LP_CHUB_IPCLKPORT_I_CLK, "gout_blk_apm_uid_lhs_axi_lp_chub_ipclkport_i_clk", "div_clk_apm_bus",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_GREBEINTEGRATION_IPCLKPORT_HCLK, "gout_blk_apm_uid_grebeintegration_ipclkport_hclk", "div_clk_apm_bus",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_GPIO_ALIVE_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_gpio_alive_ipclkport_pclk", "div_clk_apm_bus",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_RTC_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_rtc_ipclkport_pclk", "div_clk_apm_bus",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_APBIF_TOP_RTC_IPCLKPORT_PCLK, "gout_blk_apm_uid_apbif_top_rtc_ipclkport_pclk", "div_clk_apm_bus",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP2CP_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap2cp_ipclkport_pclk", "div_clk_apm_bus",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP2CP_S_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap2cp_s_ipclkport_pclk", "div_clk_apm_bus",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP2GNSS_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap2gnss_ipclkport_pclk", "div_clk_apm_bus",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP2CHUB_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap2chub_ipclkport_pclk", "div_clk_apm_bus",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_MAILBOX_AP2VTS_IPCLKPORT_PCLK, "gout_blk_apm_uid_mailbox_ap2vts_ipclkport_pclk", "div_clk_apm_bus",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_APM_UID_SPEEDY_SUB_APM_IPCLKPORT_PCLK, "gout_blk_apm_uid_speedy_sub_apm_ipclkport_pclk", "div_clk_apm_bus",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info apm_cmu_info __initconst = {
	.mux_clks	= apm_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(apm_mux_clks),
	.div_clks	= apm_div_clks,
	.nr_div_clks	= ARRAY_SIZE(apm_div_clks),
	.gate_clks	= apm_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(apm_gate_clks),
	.fixed_clks	= apm_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(apm_fixed_clks),
	.nr_clk_ids	= CLKS_NR_APM,
};

/* ---- CMU_AUD --------------------------------------------------------- */

#define CLKS_NR_AUD	(CLK_DOUT_AUD_CPU_PCLKDBG + 1)

#define PLL_LOCKTIME_PLL_AUD				0x0000
#define PLL_CON0_MUX_CLKCMU_AUD_CPU_USER		0x0100
#define PLL_CON0_PLL_AUD				0x0120
#define PLL_CON3_PLL_AUD				0x018c
#define CLK_CON_MUX_MUX_CLK_AUD_CPU			0x1000
#define CLK_CON_MUX_MUX_CLK_AUD_UAIF0			0x1004
#define CLK_CON_MUX_MUX_CLK_AUD_UAIF1			0x1008
#define CLK_CON_MUX_MUX_CLK_AUD_UAIF2			0x100c
#define CLK_CON_MUX_MUX_CLK_AUD_UAIF3			0x1010
#define CLK_CON_MUX_MUX_HCHGEN_CLK_AUD_CPU		0x1014
#define CLK_CON_DIV_DIV_CLK_AUD_AUDIF			0x1800
#define CLK_CON_DIV_DIV_CLK_AUD_BUS			0x1804
#define CLK_CON_DIV_DIV_CLK_AUD_BUSP			0x1808
#define CLK_CON_DIV_DIV_CLK_AUD_CPU_ACLK		0x180c
#define CLK_CON_DIV_DIV_CLK_AUD_CPU_ATCLK		0x1810
#define CLK_CON_DIV_DIV_CLK_AUD_CPU_PCLKDBG		0x1814
#define CLK_CON_DIV_DIV_CLK_AUD_DMIC			0x1818
#define CLK_CON_DIV_DIV_CLK_AUD_DSIF			0x181c
#define CLK_CON_DIV_DIV_CLK_AUD_PLL			0x1820
#define CLK_CON_DIV_DIV_CLK_AUD_UAIF0			0x1824
#define CLK_CON_DIV_DIV_CLK_AUD_UAIF1			0x1828
#define CLK_CON_DIV_DIV_CLK_AUD_UAIF2			0x182c
#define CLK_CON_DIV_DIV_CLK_AUD_UAIF3			0x1830
#define CLK_CON_GAT_AUD_CODEC_MCLK			0x2004
#define CLK_CON_GAT_AUD_DMIC				0x2008
#define CLK_CON_GAT_AUD_DSIF				0x2018
#define CLK_CON_GAT_AUD_UAIF0				0x201c
#define CLK_CON_GAT_AUD_UAIF1				0x2020
#define CLK_CON_GAT_AUD_UAIF2				0x2024
#define CLK_CON_GAT_AUD_UAIF3				0x2028
#define CLK_CON_GAT_AUD_SYSMMU_PCLK			0x203c
#define CLK_CON_GAT_AUD_DSIF_RST			0x208c
#define CLK_CON_GAT_AUD_UAIF0_RST			0x2090
#define CLK_CON_GAT_AUD_UAIF1_RST			0x2094
#define CLK_CON_GAT_AUD_UAIF2_RST			0x2098
#define CLK_CON_GAT_AUD_UAIF3_RST			0x209c
#define DMYQCH_CON_ABOX_CPU				0x3000
#define DMYQCH_CON_DMIC					0x3008
#define QCH_CON_ABOX_ACLK				0x3024
#define QCH_CON_ABOX_BCLK0				0x3028
#define QCH_CON_ABOX_BCLK1				0x302c
#define QCH_CON_ABOX_BCLK2				0x3030
#define QCH_CON_ABOX_BCLK3				0x3034
#define QCH_CON_ABOX_BCLK_DSIF				0x3038
#define QCH_CON_SYSMMU_AUD				0x3060

static const unsigned long aud_clk_regs[] __initconst = {
	PLL_LOCKTIME_PLL_AUD,
	PLL_CON0_PLL_AUD,
	PLL_CON3_PLL_AUD,
	PLL_CON0_MUX_CLKCMU_AUD_CPU_USER,
	CLK_CON_MUX_MUX_CLK_AUD_CPU,
	CLK_CON_MUX_MUX_HCHGEN_CLK_AUD_CPU,
	CLK_CON_DIV_DIV_CLK_AUD_CPU_ACLK,
	CLK_CON_DIV_DIV_CLK_AUD_CPU_ATCLK,
	CLK_CON_DIV_DIV_CLK_AUD_CPU_PCLKDBG,
	CLK_CON_DIV_DIV_CLK_AUD_PLL,
	CLK_CON_MUX_MUX_CLK_AUD_UAIF0,
	CLK_CON_MUX_MUX_CLK_AUD_UAIF1,
	CLK_CON_MUX_MUX_CLK_AUD_UAIF2,
	CLK_CON_MUX_MUX_CLK_AUD_UAIF3,
	CLK_CON_DIV_DIV_CLK_AUD_AUDIF,
	CLK_CON_DIV_DIV_CLK_AUD_BUS,
	CLK_CON_DIV_DIV_CLK_AUD_BUSP,
	CLK_CON_DIV_DIV_CLK_AUD_DMIC,
	CLK_CON_DIV_DIV_CLK_AUD_DSIF,
	CLK_CON_DIV_DIV_CLK_AUD_UAIF0,
	CLK_CON_DIV_DIV_CLK_AUD_UAIF1,
	CLK_CON_DIV_DIV_CLK_AUD_UAIF2,
	CLK_CON_DIV_DIV_CLK_AUD_UAIF3,
	CLK_CON_GAT_AUD_CODEC_MCLK,
	CLK_CON_GAT_AUD_DMIC,
	CLK_CON_GAT_AUD_DSIF,
	CLK_CON_GAT_AUD_UAIF0,
	CLK_CON_GAT_AUD_UAIF1,
	CLK_CON_GAT_AUD_UAIF2,
	CLK_CON_GAT_AUD_UAIF3,
	CLK_CON_GAT_AUD_SYSMMU_PCLK,
	CLK_CON_GAT_AUD_DSIF_RST,
	CLK_CON_GAT_AUD_UAIF0_RST,
	CLK_CON_GAT_AUD_UAIF1_RST,
	CLK_CON_GAT_AUD_UAIF2_RST,
	CLK_CON_GAT_AUD_UAIF3_RST,
	DMYQCH_CON_ABOX_CPU,
	DMYQCH_CON_DMIC,
	QCH_CON_ABOX_ACLK,
	QCH_CON_ABOX_BCLK0,
	QCH_CON_ABOX_BCLK1,
	QCH_CON_ABOX_BCLK2,
	QCH_CON_ABOX_BCLK3,
	QCH_CON_ABOX_BCLK_DSIF,
	QCH_CON_SYSMMU_AUD,
};

/* the two rates of the CAL: 24.576 MHz * 48 and 22.5792 MHz * 48; K is signed */
static const struct samsung_pll_rate_table aud_pll_rates[] __initconst = {
	{ .rate = 1179648040, .pdiv = 1, .mdiv = 45, .sdiv = 0, .kdiv = 24319 },
	{ .rate = 1083801605, .pdiv = 1, .mdiv = 42, .sdiv = 0, .kdiv = -20665 },
	{ /* sentinel */ }
};

static const struct samsung_pll_clock aud_pll_clks[] __initconst = {
	PLL_1031X_CON3(CLK_FOUT_AUD_PLL, "fout_aud_pll", "oscclk",
		       PLL_LOCKTIME_PLL_AUD, PLL_CON0_PLL_AUD,
		       PLL_CON3_PLL_AUD, aud_pll_rates),
};

static const struct samsung_fixed_rate_clock aud_fixed_clks[] __initconst = {
	FRATE(0, "ioclk_aud_uaif0", NULL, 0, 10 * MHZ),
	FRATE(0, "ioclk_aud_uaif1", NULL, 0, 10 * MHZ),
	FRATE(0, "ioclk_aud_uaif2", NULL, 0, 10 * MHZ),
	FRATE(0, "ioclk_aud_uaif3", NULL, 0, 100 * MHZ),
};

/* bit 4 of CON0 selects between the oscillator and the output of PLL_AUD */
PNAME(mout_aud_pll_p) = { "oscclk", "fout_aud_pll" };
PNAME(mout_aud_cpu_user_p) = { "oscclk", "clkcmu_aud_cpu" };
PNAME(mout_aud_cpu_p) = { "dout_aud_cpu_pll", "mout_aud_cpu_user" };
PNAME(mout_aud_cpu_hch_p) = { "mout_aud_cpu", "oscclk" };

PNAME(mout_aud_uaif0_p) = {
	"dout_aud_uaif0", "ioclk_aud_uaif0"
};

PNAME(mout_aud_uaif1_p) = {
	"dout_aud_uaif1", "ioclk_aud_uaif1"
};

PNAME(mout_aud_uaif2_p) = {
	"dout_aud_uaif2", "ioclk_aud_uaif2"
};

PNAME(mout_aud_uaif3_p) = {
	"dout_aud_uaif3", "ioclk_aud_uaif3"
};

static const struct samsung_mux_clock aud_mux_clks[] __initconst = {
	MUX(CLK_MOUT_AUD_PLL, "mout_aud_pll", mout_aud_pll_p,
	    PLL_CON0_PLL_AUD, 4, 1),
	MUX(CLK_MOUT_AUD_CPU_USER, "mout_aud_cpu_user", mout_aud_cpu_user_p,
	    PLL_CON0_MUX_CLKCMU_AUD_CPU_USER, 4, 1),
	MUX(CLK_MOUT_AUD_CPU, "mout_aud_cpu", mout_aud_cpu_p,
	    CLK_CON_MUX_MUX_CLK_AUD_CPU, 0, 1),
	MUX(CLK_MOUT_AUD_CPU_HCH, "mout_aud_cpu_hch", mout_aud_cpu_hch_p,
	    CLK_CON_MUX_MUX_HCHGEN_CLK_AUD_CPU, 0, 5),
	MUX(CLK_MOUT_AUD_UAIF0, "mout_aud_uaif0", mout_aud_uaif0_p,
	    CLK_CON_MUX_MUX_CLK_AUD_UAIF0, 0, 1),
	MUX(CLK_MOUT_AUD_UAIF1, "mout_aud_uaif1", mout_aud_uaif1_p,
	    CLK_CON_MUX_MUX_CLK_AUD_UAIF1, 0, 1),
	MUX(CLK_MOUT_AUD_UAIF2, "mout_aud_uaif2", mout_aud_uaif2_p,
	    CLK_CON_MUX_MUX_CLK_AUD_UAIF2, 0, 1),
	MUX(CLK_MOUT_AUD_UAIF3, "mout_aud_uaif3", mout_aud_uaif3_p,
	    CLK_CON_MUX_MUX_CLK_AUD_UAIF3, 0, 1),
};

static const struct samsung_div_clock aud_div_clks[] __initconst = {
	/* the clocks of the Cortex-A7 which runs the ABOX firmware */
	DIV(CLK_DOUT_AUD_CPU_PLL, "dout_aud_cpu_pll", "mout_aud_pll",
	    CLK_CON_DIV_DIV_CLK_AUD_PLL, 0, 4),
	DIV(CLK_DOUT_AUD_CPU_ACLK, "dout_aud_cpu_aclk", "mout_aud_cpu_hch",
	    CLK_CON_DIV_DIV_CLK_AUD_CPU_ACLK, 0, 3),
	DIV(CLK_DOUT_AUD_CPU_ATCLK, "dout_aud_cpu_atclk", "mout_aud_cpu_hch",
	    CLK_CON_DIV_DIV_CLK_AUD_CPU_ATCLK, 0, 3),
	DIV(CLK_DOUT_AUD_CPU_PCLKDBG, "dout_aud_cpu_pclkdbg",
	    "mout_aud_cpu_hch", CLK_CON_DIV_DIV_CLK_AUD_CPU_PCLKDBG, 0, 3),
	DIV_F(CLK_DOUT_AUD_AUDIF, "dout_aud_audif", "mout_aud_pll",
	      CLK_CON_DIV_DIV_CLK_AUD_AUDIF, 0, 9, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV(CLK_DOUT_AUD_BUS, "dout_aud_bus", "mout_aud_pll",
	    CLK_CON_DIV_DIV_CLK_AUD_BUS, 0, 3),
	DIV(CLK_DOUT_AUD_BUSP, "dout_aud_busp", "dout_aud_bus",
	    CLK_CON_DIV_DIV_CLK_AUD_BUSP, 0, 2),
	DIV_F(CLK_DOUT_AUD_DMIC, "dout_aud_dmic", "dout_aud_dsif",
	      CLK_CON_DIV_DIV_CLK_AUD_DMIC, 0, 2, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV_F(CLK_DOUT_AUD_DSIF, "dout_aud_dsif", "dout_aud_audif",
	      CLK_CON_DIV_DIV_CLK_AUD_DSIF, 0, 5, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV_F(CLK_DOUT_AUD_UAIF0, "dout_aud_uaif0", "dout_aud_audif",
	      CLK_CON_DIV_DIV_CLK_AUD_UAIF0, 0, 9, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV_F(CLK_DOUT_AUD_UAIF1, "dout_aud_uaif1", "dout_aud_audif",
	      CLK_CON_DIV_DIV_CLK_AUD_UAIF1, 0, 9, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV_F(CLK_DOUT_AUD_UAIF2, "dout_aud_uaif2", "dout_aud_audif",
	      CLK_CON_DIV_DIV_CLK_AUD_UAIF2, 0, 9, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
	DIV_F(CLK_DOUT_AUD_UAIF3, "dout_aud_uaif3", "dout_aud_audif",
	      CLK_CON_DIV_DIV_CLK_AUD_UAIF3, 0, 9, 0,
	      CLK_DIVIDER_ROUND_CLOSEST),
};

static const struct samsung_gate_clock aud_gate_clks[] __initconst = {
	/*
	 * The downstream HWACG clocks leave the BCLK Q-channel in automatic
	 * mode.  Their CCF enable callbacks are intentionally no-ops: the ABOX
	 * interface asserts the hardware request when its SPK/MIC path starts.
	 * Keep that mode enabled independently of the software-controlled
	 * serial and reset gates below.
	 */
	GATE(0, "gout_aud_uaif0_qch", NULL, QCH_CON_ABOX_BCLK0, 0,
	     CLK_IS_CRITICAL, 0),
	GATE(0, "gout_aud_uaif1_qch", NULL, QCH_CON_ABOX_BCLK1, 0,
	     CLK_IS_CRITICAL, 0),
	GATE(0, "gout_aud_uaif2_qch", NULL, QCH_CON_ABOX_BCLK2, 0,
	     CLK_IS_CRITICAL, 0),
	GATE(0, "gout_aud_uaif3_qch", NULL, QCH_CON_ABOX_BCLK3, 0,
	     CLK_IS_CRITICAL, 0),
	GATE(0, "gout_aud_dsif_qch", NULL, QCH_CON_ABOX_BCLK_DSIF, 0,
	     CLK_IS_CRITICAL, 0),
	/*
	 * Keep the serial and reset clocks passing while a stream owns them.
	 *
	 * These CMU gates boot in automatic mode (MANUAL, bit 20, is clear).
	 * In that mode CG_VAL at bit 21 is ignored.  Downstream CAL instead
	 * clears ENABLE_AUTOMATIC_CLKGATING at bit 28 to force a clock through,
	 * and sets it again when the clock can return to hardware control.
	 */
	GATE(CLK_GOUT_AUD_UAIF0, "gout_aud_uaif0", "mout_aud_uaif0",
	     CLK_CON_GAT_AUD_UAIF0, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF1, "gout_aud_uaif1", "mout_aud_uaif1",
	     CLK_CON_GAT_AUD_UAIF1, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF2, "gout_aud_uaif2", "mout_aud_uaif2",
	     CLK_CON_GAT_AUD_UAIF2, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF3, "gout_aud_uaif3", "mout_aud_uaif3",
	     CLK_CON_GAT_AUD_UAIF3, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_DSIF, "gout_aud_dsif", "dout_aud_dsif",
	     CLK_CON_GAT_AUD_DSIF, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF0_RST, "gout_aud_uaif0_rst", "mout_aud_uaif0",
	     CLK_CON_GAT_AUD_UAIF0_RST, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF1_RST, "gout_aud_uaif1_rst", "mout_aud_uaif1",
	     CLK_CON_GAT_AUD_UAIF1_RST, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF2_RST, "gout_aud_uaif2_rst", "mout_aud_uaif2",
	     CLK_CON_GAT_AUD_UAIF2_RST, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_UAIF3_RST, "gout_aud_uaif3_rst", "mout_aud_uaif3",
	     CLK_CON_GAT_AUD_UAIF3_RST, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_DSIF_RST, "gout_aud_dsif_rst", "dout_aud_dsif",
	     CLK_CON_GAT_AUD_DSIF_RST, 28, 0, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_AUD_ABOX_ACLK, "gout_aud_abox_aclk",
	     "dout_aud_bus", QCH_CON_ABOX_ACLK, 1,
	     CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_AUD_SYSMMU_ACLK, "gout_aud_sysmmu_aclk",
	     "dout_aud_bus", QCH_CON_SYSMMU_AUD, 1,
	     CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_AUD_SYSMMU_PCLK, "gout_aud_sysmmu_pclk",
	     "dout_aud_busp", CLK_CON_GAT_AUD_SYSMMU_PCLK, 21,
	     CLK_IS_CRITICAL, 0),
	GATE(CLK_GOUT_AUD_CODEC_MCLK, "gout_aud_codec_mclk",
	     "dout_aud_audif", CLK_CON_GAT_AUD_CODEC_MCLK, 21, 0, 0),
	GATE(CLK_GOUT_AUD_DMIC, "gout_aud_dmic", "dout_aud_dmic",
	     DMYQCH_CON_DMIC, 1, 0, 0),
	GATE(CLK_GOUT_AUD_CPU, "gout_aud_cpu", "dout_aud_bus",
	     DMYQCH_CON_ABOX_CPU, 1, CLK_IS_CRITICAL, 0),
};

static const struct samsung_cmu_info aud_cmu_info __initconst = {
	.pll_clks		= aud_pll_clks,
	.nr_pll_clks		= ARRAY_SIZE(aud_pll_clks),
	.fixed_clks		= aud_fixed_clks,
	.nr_fixed_clks		= ARRAY_SIZE(aud_fixed_clks),
	.mux_clks		= aud_mux_clks,
	.nr_mux_clks		= ARRAY_SIZE(aud_mux_clks),
	.div_clks		= aud_div_clks,
	.nr_div_clks		= ARRAY_SIZE(aud_div_clks),
	.gate_clks		= aud_gate_clks,
	.nr_gate_clks		= ARRAY_SIZE(aud_gate_clks),
	.nr_clk_ids		= CLKS_NR_AUD,
	.clk_regs		= aud_clk_regs,
	.nr_clk_regs		= ARRAY_SIZE(aud_clk_regs),
	.clk_name		= "oscclk",
};

/* ---- CMU_BUS1 (0x1a400000) ---------------------------------------- */
#define CLKS_NR_BUS1	(19 + 1)

PNAME(mux_clkcmu_bus1_bus_user_p) = { "oscclk", "clkcmu_bus1_bus" };

static const struct samsung_mux_clock bus1_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_BUS1_BUS_USER, "mux_clkcmu_bus1_bus_user", mux_clkcmu_bus1_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_gate_clock bus1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_BUS1_UID_LHM_AXI_D_GNSS_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhm_axi_d_gnss_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHM_AXI_D_APM_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhm_axi_d_apm_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_RSTNSYNC_CLK_BUS1_BUS_IPCLKPORT_CLK, "gout_blk_bus1_uid_rstnsync_clk_bus1_bus_ipclkport_clk", "mux_clkcmu_bus1_bus_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_AXI2APB_BUS1_IPCLKPORT_ACLK, "gout_blk_bus1_uid_axi2apb_bus1_ipclkport_aclk", "mux_clkcmu_bus1_bus_user",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_AXI2APB_BUS1_TREX_IPCLKPORT_ACLK, "gout_blk_bus1_uid_axi2apb_bus1_trex_ipclkport_aclk", "mux_clkcmu_bus1_bus_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHM_AXI_D_CHUB_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhm_axi_d_chub_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHM_AXI_G_CSSYS_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhm_axi_g_cssys_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHS_AXI_D_BUS1_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhs_axi_d_bus1_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHS_AXI_P_CHUB_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhs_axi_p_chub_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHS_AXI_P_CSSYS_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhs_axi_p_cssys_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_LHS_AXI_P_GNSS_IPCLKPORT_I_CLK, "gout_blk_bus1_uid_lhs_axi_p_gnss_ipclkport_i_clk", "mux_clkcmu_bus1_bus_user",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_SYSREG_BUS1_IPCLKPORT_PCLK, "gout_blk_bus1_uid_sysreg_bus1_ipclkport_pclk", "mux_clkcmu_bus1_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_TREX_P_BUS1_IPCLKPORT_PCLK, "gout_blk_bus1_uid_trex_p_bus1_ipclkport_pclk", "mux_clkcmu_bus1_bus_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_BUS1_UID_BUS1_CMU_BUS1_IPCLKPORT_PCLK, "clk_blk_bus1_uid_bus1_cmu_bus1_ipclkport_pclk", "mux_clkcmu_bus1_bus_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_BAAW_P_GNSS_IPCLKPORT_I_PCLK, "gout_blk_bus1_uid_baaw_p_gnss_ipclkport_i_pclk", "mux_clkcmu_bus1_bus_user",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_BAAW_P_CHUB_IPCLKPORT_I_PCLK, "gout_blk_bus1_uid_baaw_p_chub_ipclkport_i_pclk", "mux_clkcmu_bus1_bus_user",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_TREX_P_BUS1_IPCLKPORT_PCLK_BUS1, "gout_blk_bus1_uid_trex_p_bus1_ipclkport_pclk_bus1", "mux_clkcmu_bus1_bus_user",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_BUS1_UID_XIU_D_BUS1_IPCLKPORT_ACLK, "gout_blk_bus1_uid_xiu_d_bus1_ipclkport_aclk", "mux_clkcmu_bus1_bus_user",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info bus1_cmu_info __initconst = {
	.mux_clks	= bus1_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(bus1_mux_clks),
	.gate_clks	= bus1_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(bus1_gate_clks),
	.nr_clk_ids	= CLKS_NR_BUS1,
};

/* ---- CMU_BUSC (0x1a200000) ---------------------------------------- */
#define CLKS_NR_BUSC	(3 + 1)

PNAME(mux_clkcmu_busc_bus_user_p) = { "oscclk", "clkcmu_busc_bus" };

static const struct samsung_mux_clock busc_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_BUSC_BUS_USER, "mux_clkcmu_busc_bus_user", mux_clkcmu_busc_bus_user_p, 0x0140, 4, 1),
};

static const struct samsung_div_clock busc_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_BUSC_BUSP, "div_clk_busc_busp", "mux_clkcmu_busc_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock busc_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_BUSC_UID_HPM_BUSC_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_busc_uid_hpm_busc_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info busc_cmu_info __initconst = {
	.mux_clks	= busc_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(busc_mux_clks),
	.div_clks	= busc_div_clks,
	.nr_div_clks	= ARRAY_SIZE(busc_div_clks),
	.gate_clks	= busc_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(busc_gate_clks),
	.nr_clk_ids	= CLKS_NR_BUSC,
};

/* ---- CMU_CHUB (0x13a00000) ---------------------------------------- */
#define CLKS_NR_CHUB	(23 + 1)

PNAME(mux_clk_chub_bus_p) = { "mux_clkcmu_chub_bus_user", "mux_clkcmu_chub_dll_bus_user" };
PNAME(mux_clk_chub_i2c_p) = { "oscclk_rco_chub", "mux_clk_chub_bus" };
PNAME(mux_clk_chub_usi00_p) = { "oscclk_rco_chub", "mux_clk_chub_bus" };
PNAME(mux_clk_chub_usi01_p) = { "oscclk_rco_chub", "mux_clk_chub_bus" };
PNAME(clk_chub_timer_fclk_p) = { "oscclk_rco_chub", "rtcclk_chub" };
PNAME(mux_clkcmu_chub_bus_user_p) = { "oscclk_rco_chub", "clkcmu_chub_bus" };
PNAME(mux_clkcmu_chub_dll_bus_user_p) = { "oscclk_rco_chub", "clkcmu_apm_dll_chub" };

static const struct samsung_mux_clock chub_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_CHUB_BUS, "mux_clk_chub_bus", mux_clk_chub_bus_p, 0x1004, 0, 1),
	MUX(CLK_MUX_CLK_CHUB_I2C, "mux_clk_chub_i2c", mux_clk_chub_i2c_p, 0x1008, 0, 1),
	MUX(CLK_MUX_CLK_CHUB_USI00, "mux_clk_chub_usi00", mux_clk_chub_usi00_p, 0x100c, 0, 1),
	MUX(CLK_MUX_CLK_CHUB_USI01, "mux_clk_chub_usi01", mux_clk_chub_usi01_p, 0x1010, 0, 1),
	MUX(CLK_CLK_CHUB_TIMER_FCLK, "clk_chub_timer_fclk", clk_chub_timer_fclk_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_CHUB_BUS_USER, "mux_clkcmu_chub_bus_user", mux_clkcmu_chub_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_CHUB_DLL_BUS_USER, "mux_clkcmu_chub_dll_bus_user", mux_clkcmu_chub_dll_bus_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock chub_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_CHUB_USI01, "div_clk_chub_usi01", "gate_clk_chub_usi01", 0x180c, 0, 4),
	DIV(CLK_DIV_CLK_CHUB_I2C, "div_clk_chub_i2c", "gate_clk_chub_i2c", 0x1804, 0, 4),
	DIV(CLK_DIV_CLK_CHUB_USI00, "div_clk_chub_usi00", "gate_clk_chub_usi00", 0x1808, 0, 4),
	DIV(CLK_DIV_CLK_CHUB_BUS, "div_clk_chub_bus", "mux_clk_chub_bus", 0x1800, 0, 4),
};

static const struct samsung_fixed_rate_clock chub_fixed_clks[] __initconst = {
	FRATE(CLK_OSCCLK_RCO_CHUB, "oscclk_rco_chub", NULL, 0, 26000000),
	FRATE(CLK_RTCCLK_CHUB, "rtcclk_chub", NULL, 0, 100000000),
};

static const struct samsung_gate_clock chub_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_CHUB_UID_RSTNSYNC_CLK_CHUB_I2C_IPCLKPORT_CLK, "gout_blk_chub_uid_rstnsync_clk_chub_i2c_ipclkport_clk", "div_clk_chub_i2c",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_RSTNSYNC_CLK_CHUB_USI00_IPCLKPORT_CLK, "gout_blk_chub_uid_rstnsync_clk_chub_usi00_ipclkport_clk", "div_clk_chub_usi00",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_RSTNSYNC_CLK_CHUB_USI01_IPCLKPORT_CLK, "gout_blk_chub_uid_rstnsync_clk_chub_usi01_ipclkport_clk", "div_clk_chub_usi01",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_CHUB_I2C, "gate_clk_chub_i2c", "mux_clk_chub_i2c",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_CHUB_USI00, "gate_clk_chub_usi00", "mux_clk_chub_usi00",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_CHUB_USI01, "gate_clk_chub_usi01", "mux_clk_chub_usi01",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_I2C_CHUB00_IPCLKPORT_IPCLK, "gout_blk_chub_uid_i2c_chub00_ipclkport_ipclk", "div_clk_chub_i2c",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_I2C_CHUB01_IPCLKPORT_IPCLK, "gout_blk_chub_uid_i2c_chub01_ipclkport_ipclk", "div_clk_chub_i2c",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_USI_CHUB00_IPCLKPORT_IPCLK, "gout_blk_chub_uid_usi_chub00_ipclkport_ipclk", "div_clk_chub_usi00",
	     0x20a8, 21, CLK_IGNORE_UNUSED | CLK_SET_RATE_PARENT, 0),
	GATE(CLK_GOUT_BLK_CHUB_UID_USI_CHUB01_IPCLKPORT_IPCLK, "gout_blk_chub_uid_usi_chub01_ipclkport_ipclk", "div_clk_chub_usi01",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info chub_cmu_info __initconst = {
	.mux_clks	= chub_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(chub_mux_clks),
	.div_clks	= chub_div_clks,
	.nr_div_clks	= ARRAY_SIZE(chub_div_clks),
	.gate_clks	= chub_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(chub_gate_clks),
	.fixed_clks	= chub_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(chub_fixed_clks),
	.nr_clk_ids	= CLKS_NR_CHUB,
};

/* ---- CMU_CMGP (0x14200000) ---------------------------------------- */
#define CLKS_NR_CMGP	(61 + 1)

PNAME(mux_clk_i2c_cmgp_p) = { "oscclk_rco_cmgp", "mux_clk_cmgp_bus" };
PNAME(mux_clk_usi_cmgp00_p) = { "oscclk_rco_cmgp", "mux_clk_cmgp_bus" };
PNAME(mux_clk_usi_cmgp01_p) = { "oscclk_rco_cmgp", "mux_clk_cmgp_bus" };
PNAME(mux_clk_usi_cmgp02_p) = { "oscclk_rco_cmgp", "mux_clk_cmgp_bus" };
PNAME(mux_clk_usi_cmgp03_p) = { "oscclk_rco_cmgp", "mux_clk_cmgp_bus" };
PNAME(mux_clk_cmgp_bus_p) = { "mux_clkcmu_cmgp_bus_user", "mux_clkcmu_cmgp_dll_user" };
PNAME(clk_cmgp_adc_p) = { "oscclk_cmgp", "div_clk_cmgp_adc" };
PNAME(mux_clkcmu_cmgp_bus_user_p) = { "oscclk_rco_cmgp", "clkcmu_cmgp_bus" };
PNAME(mux_clkcmu_cmgp_dll_user_p) = { "oscclk_rco_cmgp", "clkcmu_apm_dll_cmgp" };

static const struct samsung_mux_clock cmgp_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_I2C_CMGP, "mux_clk_i2c_cmgp", mux_clk_i2c_cmgp_p, 0x1008, 0, 1),
	MUX(CLK_MUX_CLK_USI_CMGP00, "mux_clk_usi_cmgp00", mux_clk_usi_cmgp00_p, 0x100c, 0, 1),
	MUX(CLK_MUX_CLK_USI_CMGP01, "mux_clk_usi_cmgp01", mux_clk_usi_cmgp01_p, 0x1010, 0, 1),
	MUX(CLK_MUX_CLK_USI_CMGP02, "mux_clk_usi_cmgp02", mux_clk_usi_cmgp02_p, 0x1014, 0, 1),
	MUX(CLK_MUX_CLK_USI_CMGP03, "mux_clk_usi_cmgp03", mux_clk_usi_cmgp03_p, 0x1018, 0, 1),
	MUX(CLK_MUX_CLK_CMGP_BUS, "mux_clk_cmgp_bus", mux_clk_cmgp_bus_p, 0x1004, 0, 1),
	MUX(CLK_CLK_CMGP_ADC, "clk_cmgp_adc", clk_cmgp_adc_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_CMGP_BUS_USER, "mux_clkcmu_cmgp_bus_user", mux_clkcmu_cmgp_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_CMGP_DLL_USER, "mux_clkcmu_cmgp_dll_user", mux_clkcmu_cmgp_dll_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock cmgp_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_I2C_CMGP, "div_clk_i2c_cmgp", "gate_clk_i2c_cmgp", 0x1804, 0, 4),
	DIV(CLK_DIV_CLK_USI_CMGP01, "div_clk_usi_cmgp01", "gate_clk_usi_cmgp01", 0x180c, 0, 4),
	DIV(CLK_DIV_CLK_USI_CMGP00, "div_clk_usi_cmgp00", "gate_clk_usi_cmgp00", 0x1808, 0, 4),
	DIV(CLK_DIV_CLK_USI_CMGP02, "div_clk_usi_cmgp02", "gate_clk_usi_cmgp02", 0x1810, 0, 4),
	DIV(CLK_DIV_CLK_USI_CMGP03, "div_clk_usi_cmgp03", "gate_clk_usi_cmgp03", 0x1814, 0, 4),
	DIV(CLK_DIV_CLK_CMGP_ADC, "div_clk_cmgp_adc", "mux_clk_cmgp_bus", 0x1800, 0, 4),
};

static const struct samsung_fixed_rate_clock cmgp_fixed_clks[] __initconst = {
	FRATE(CLK_OSCCLK_RCO_CMGP, "oscclk_rco_cmgp", NULL, 0, 26000000),
	FRATE(CLK_OSCCLK_CMGP, "oscclk_cmgp", NULL, 0, 100000000),
};

static const struct samsung_gate_clock cmgp_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_CMGP_UID_CMGP_CMU_CMGP_IPCLKPORT_PCLK, "clk_blk_cmgp_uid_cmgp_cmu_cmgp_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_ADC_CMGP_IPCLKPORT_PCLK_S0, "gout_blk_cmgp_uid_adc_cmgp_ipclkport_pclk_s0", "mux_clk_cmgp_bus",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_ADC_CMGP_IPCLKPORT_PCLK_S1, "gout_blk_cmgp_uid_adc_cmgp_ipclkport_pclk_s1", "mux_clk_cmgp_bus",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_AXI2APB_CMGP0_IPCLKPORT_ACLK, "gout_blk_cmgp_uid_axi2apb_cmgp0_ipclkport_aclk", "mux_clk_cmgp_bus",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_AXI2APB_CMGP1_IPCLKPORT_ACLK, "gout_blk_cmgp_uid_axi2apb_cmgp1_ipclkport_aclk", "mux_clk_cmgp_bus",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_GPIO_CMGP_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_gpio_cmgp_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP00_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_i2c_cmgp00_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP01_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_i2c_cmgp01_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP02_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_i2c_cmgp02_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP03_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_i2c_cmgp03_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP00_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_usi_cmgp00_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP01_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_usi_cmgp01_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP02_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_usi_cmgp02_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP03_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_usi_cmgp03_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_I2C_CMGP00_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_i2c_cmgp00_ipclkport_clk", "div_clk_i2c_cmgp",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_BUS_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_bus_ipclkport_clk", "mux_clk_cmgp_bus",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_USI_CMGP00_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_usi_cmgp00_ipclkport_clk", "div_clk_usi_cmgp00",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_USI_CMGP01_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_usi_cmgp01_ipclkport_clk", "div_clk_usi_cmgp01",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_USI_CMGP02_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_usi_cmgp02_ipclkport_clk", "div_clk_usi_cmgp02",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_USI_CMGP03_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_usi_cmgp03_ipclkport_clk", "div_clk_usi_cmgp03",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP2CP_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp2cp_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP2GNSS_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp2gnss_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP2CHUB_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp2chub_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_I2C_CMGP01_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_i2c_cmgp01_ipclkport_clk", "div_clk_i2c_cmgp",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_I2C_CMGP02_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_i2c_cmgp02_ipclkport_clk", "div_clk_i2c_cmgp",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_RSTNSYNC_CLK_CMGP_I2C_CMGP03_IPCLKPORT_CLK, "gout_blk_cmgp_uid_rstnsync_clk_cmgp_i2c_cmgp03_ipclkport_clk", "div_clk_i2c_cmgp",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_XIU_P_CMGP_IPCLKPORT_ACLK, "gout_blk_cmgp_uid_xiu_p_cmgp_ipclkport_aclk", "mux_clk_cmgp_bus",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP00_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_i2c_cmgp00_ipclkport_ipclk", "div_clk_i2c_cmgp",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP01_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_i2c_cmgp01_ipclkport_ipclk", "div_clk_i2c_cmgp",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP02_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_i2c_cmgp02_ipclkport_ipclk", "div_clk_i2c_cmgp",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_I2C_CMGP03_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_i2c_cmgp03_ipclkport_ipclk", "div_clk_i2c_cmgp",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_LHM_AXI_P_APM2CMGP_IPCLKPORT_I_CLK, "gout_blk_cmgp_uid_lhm_axi_p_apm2cmgp_ipclkport_i_clk", "mux_clk_cmgp_bus",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP00_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_usi_cmgp00_ipclkport_ipclk", "div_clk_usi_cmgp00",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP02_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_usi_cmgp02_ipclkport_ipclk", "div_clk_usi_cmgp02",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP03_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_usi_cmgp03_ipclkport_ipclk", "div_clk_usi_cmgp03",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_USI_CMGP01_IPCLKPORT_IPCLK, "gout_blk_cmgp_uid_usi_cmgp01_ipclkport_ipclk", "div_clk_usi_cmgp01",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_I2C_CMGP, "gate_clk_i2c_cmgp", "mux_clk_i2c_cmgp",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_USI_CMGP00, "gate_clk_usi_cmgp00", "mux_clk_usi_cmgp00",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_USI_CMGP01, "gate_clk_usi_cmgp01", "mux_clk_usi_cmgp01",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_USI_CMGP02, "gate_clk_usi_cmgp02", "mux_clk_usi_cmgp02",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_USI_CMGP03, "gate_clk_usi_cmgp03", "mux_clk_usi_cmgp03",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP2PMU_AP_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp2pmu_ap_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CMGP_UID_SYSREG_CMGP2PMU_CHUB_IPCLKPORT_PCLK, "gout_blk_cmgp_uid_sysreg_cmgp2pmu_chub_ipclkport_pclk", "mux_clk_cmgp_bus",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info cmgp_cmu_info __initconst = {
	.mux_clks	= cmgp_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(cmgp_mux_clks),
	.div_clks	= cmgp_div_clks,
	.nr_div_clks	= ARRAY_SIZE(cmgp_div_clks),
	.gate_clks	= cmgp_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(cmgp_gate_clks),
	.fixed_clks	= cmgp_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(cmgp_fixed_clks),
	.nr_clk_ids	= CLKS_NR_CMGP,
};

/* ---- CMU_CMU (0x1a240000) ---------------------------------------- */
#define CLKS_NR_CMU	(171 + 1)

static const struct samsung_pll_clock top_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_SHARED1, "pll_shared1", "oscclk",
	    0x0008, 0x01a0, NULL),
	PLL(pll_1017x, CLK_PLL_SHARED4, "pll_shared4", "oscclk",
	    0x0014, 0x0320, NULL),
	PLL(pll_1017x, CLK_PLL_SHARED3, "pll_shared3", "oscclk",
	    0x0010, 0x02a0, NULL),
	PLL(pll_1017x, CLK_PLL_SHARED2, "pll_shared2", "oscclk",
	    0x000c, 0x0220, NULL),
	PLL(pll_1017x, CLK_PLL_SHARED0, "pll_shared0", "oscclk",
	    0x0004, 0x0120, NULL),
	PLL(pll_1031x, CLK_PLL_MMC, "pll_mmc", "oscclk",
	    0x0000, 0x0100, NULL),
};

PNAME(mux_clkcmu_bus1_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_mfc_bus_p) = { "div_pll_shared0_div2", "pll_shared4", "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "oscclk", "oscclk", "oscclk" };
PNAME(mux_clkcmu_fsys0_usb30drd_p) = { "oscclk", "div_pll_shared0_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_fsys0_ufs_embd_p) = { "oscclk", "div_pll_shared0_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_cmgp_bus_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_busc_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_g2d_g2d_p) = { "div_pll_shared0_div2", "div_pll_shared0_div3", "pll_shared4", "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "oscclk", "oscclk" };
PNAME(mux_clkcmu_fsys1_mmc_card_p) = { "oscclk", "pll_shared2", "pll_shared4", "div_pll_shared0_div4", "pll_mmc", "oscclk", "oscclk", "oscclk" };
PNAME(mux_clkcmu_dspm_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_cpucl0_switch_p) = { "div_pll_shared0_div2", "div_pll_shared1_div2", "pll_shared2", "pll_shared4" };
PNAME(mux_clkcmu_core_bus_p) = { "div_pll_shared0_div2", "div_pll_shared1_div2", "pll_shared2", "div_pll_shared1_div3", "pll_shared4", "div_pll_shared0_div4", "pll_shared3", "pll_mmc" };
PNAME(mux_clkcmu_mif_switch_p) = { "pll_shared0", "pll_shared1", "div_pll_shared0_div2", "div_pll_shared1_div2", "pll_shared2", "div_pll_shared0_div4", "div_pll_shared2_div2", "oscclk" };
PNAME(mux_clkcmu_isppre_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_isplp_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_isphq_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_aud_cpu_p) = { "div_pll_shared0_div2", "div_pll_shared1_div2", "pll_shared2", "pll_shared4" };
PNAME(mux_clkcmu_g2d_mscl_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_hpm_p) = { "oscclk", "pll_shared2", "div_pll_shared0_div4", "div_pll_shared1_div4" };
PNAME(mux_clkcmu_cpucl0_dbg_bus_p) = { "pll_shared2", "div_pll_shared0_div3", "pll_shared4", "div_pll_shared0_div4" };
PNAME(mux_clkcmu_fsys0_bus_p) = { "div_pll_shared1_div2", "pll_shared2", "pll_shared4", "div_pll_shared0_div4" };
PNAME(mux_clkcmu_cis_clk0_p) = { "oscclk", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_cis_clk1_p) = { "oscclk", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_cis_clk2_p) = { "oscclk", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_cis_clk3_p) = { "oscclk", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_iva_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_fsys1_ufs_card_p) = { "oscclk", "div_pll_shared0_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_cmu_cmuref_p) = { "oscclk", "div_clk_cmu_cmuref" };
PNAME(mux_clkcmu_peric0_bus_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_peric1_bus_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_peris_bus_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_dcrd_bus_p) = { "pll_shared4", "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_fsys0_dpgtc_p) = { "oscclk", "div_pll_shared0_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_fsys1_pcie_p) = { "oscclk", "pll_shared2" };
PNAME(mux_clkcmu_chub_bus_p) = { "div_pll_shared0_div3", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_dcf_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_apm_bus_p) = { "div_pll_shared0_div3", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_fsys1_bus_p) = { "div_pll_shared1_div2", "pll_shared2", "pll_shared4", "div_pll_shared0_div4" };
PNAME(mux_clk_cmu_cmuref_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_cpucl1_switch_p) = { "div_pll_shared0_div2", "div_pll_shared1_div2", "pll_shared2", "pll_shared4" };
PNAME(mux_clkcmu_vts_bus_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_isplp_vra_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_mfc_wfd_p) = { "pll_shared4", "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_mif_busp_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4" };
PNAME(mux_clkcmu_peric0_ip_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_peric1_ip_p) = { "div_pll_shared0_div4", "div_pll_shared2_div2" };
PNAME(mux_clkcmu_dcpost_bus_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_fsys0_usbdp_debug_p) = { "oscclk", "pll_shared2" };
PNAME(mux_clkcmu_isplp_gdc_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(mux_clkcmu_dsps_aud_p) = { "div_pll_shared0_div4", "div_pll_shared1_div4", "div_pll_shared2_div2", "div_pll_shared4_div2" };
PNAME(clkcmu_dpu_bus_p) = { "div_clkcmu_dpu", "div_clkcmu_dpu_bus" };
PNAME(mux_clkcmu_dpu_bus_p) = { "pll_shared3", "pll_shared4", "div_pll_shared1_div3", "div_pll_shared2_div2" };

static const struct samsung_mux_clock top_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_BUS1_BUS, "mux_clkcmu_bus1_bus", mux_clkcmu_bus1_bus_p, 0x100c, 0, 2),
	MUX(CLK_MUX_CLKCMU_MFC_BUS, "mux_clkcmu_mfc_bus", mux_clkcmu_mfc_bus_p, 0x109c, 0, 3),
	MUX(CLK_MUX_CLKCMU_FSYS0_USB30DRD, "mux_clkcmu_fsys0_usb30drd", mux_clkcmu_fsys0_usb30drd_p, 0x1060, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS0_UFS_EMBD, "mux_clkcmu_fsys0_ufs_embd", mux_clkcmu_fsys0_ufs_embd_p, 0x105c, 0, 2),
	MUX(CLK_MUX_CLKCMU_CMGP_BUS, "mux_clkcmu_cmgp_bus", mux_clkcmu_cmgp_bus_p, 0x1028, 0, 1),
	MUX(CLK_MUX_CLKCMU_BUSC_BUS, "mux_clkcmu_busc_bus", mux_clkcmu_busc_bus_p, 0x1010, 0, 2),
	MUX(CLK_MUX_CLKCMU_G2D_G2D, "mux_clkcmu_g2d_g2d", mux_clkcmu_g2d_g2d_p, 0x1078, 0, 3),
	MUX(CLK_MUX_CLKCMU_FSYS1_MMC_CARD, "mux_clkcmu_fsys1_mmc_card", mux_clkcmu_fsys1_mmc_card_p, 0x106c, 0, 3),
	MUX(CLK_MUX_CLKCMU_DSPM_BUS, "mux_clkcmu_dspm_bus", mux_clkcmu_dspm_bus_p, 0x104c, 0, 2),
	MUX(CLK_MUX_CLKCMU_CPUCL0_SWITCH, "mux_clkcmu_cpucl0_switch", mux_clkcmu_cpucl0_switch_p, 0x1034, 0, 2),
	MUX(CLK_MUX_CLKCMU_CORE_BUS, "mux_clkcmu_core_bus", mux_clkcmu_core_bus_p, 0x102c, 0, 3),
	MUX(CLK_MUX_CLKCMU_MIF_SWITCH, "mux_clkcmu_mif_switch", mux_clkcmu_mif_switch_p, 0x10a8, 0, 3),
	MUX(CLK_MUX_CLKCMU_ISPPRE_BUS, "mux_clkcmu_isppre_bus", mux_clkcmu_isppre_bus_p, 0x1094, 0, 2),
	MUX(CLK_MUX_CLKCMU_ISPLP_BUS, "mux_clkcmu_isplp_bus", mux_clkcmu_isplp_bus_p, 0x1088, 0, 2),
	MUX(CLK_MUX_CLKCMU_ISPHQ_BUS, "mux_clkcmu_isphq_bus", mux_clkcmu_isphq_bus_p, 0x1084, 0, 2),
	MUX(CLK_MUX_CLKCMU_AUD_CPU, "mux_clkcmu_aud_cpu", mux_clkcmu_aud_cpu_p, 0x1008, 0, 2),
	MUX(CLK_MUX_CLKCMU_G2D_MSCL, "mux_clkcmu_g2d_mscl", mux_clkcmu_g2d_mscl_p, 0x107c, 0, 2),
	MUX(CLK_MUX_CLKCMU_HPM, "mux_clkcmu_hpm", mux_clkcmu_hpm_p, 0x1080, 0, 2),
	MUX(CLK_MUX_CLKCMU_CPUCL0_DBG_BUS, "mux_clkcmu_cpucl0_dbg_bus", mux_clkcmu_cpucl0_dbg_bus_p, 0x1030, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS0_BUS, "mux_clkcmu_fsys0_bus", mux_clkcmu_fsys0_bus_p, 0x1054, 0, 2),
	MUX(CLK_MUX_CLKCMU_CIS_CLK0, "mux_clkcmu_cis_clk0", mux_clkcmu_cis_clk0_p, 0x1018, 0, 1),
	MUX(CLK_MUX_CLKCMU_CIS_CLK1, "mux_clkcmu_cis_clk1", mux_clkcmu_cis_clk1_p, 0x101c, 0, 1),
	MUX(CLK_MUX_CLKCMU_CIS_CLK2, "mux_clkcmu_cis_clk2", mux_clkcmu_cis_clk2_p, 0x1020, 0, 1),
	MUX(CLK_MUX_CLKCMU_CIS_CLK3, "mux_clkcmu_cis_clk3", mux_clkcmu_cis_clk3_p, 0x1024, 0, 1),
	MUX(CLK_MUX_CLKCMU_IVA_BUS, "mux_clkcmu_iva_bus", mux_clkcmu_iva_bus_p, 0x1098, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS1_UFS_CARD, "mux_clkcmu_fsys1_ufs_card", mux_clkcmu_fsys1_ufs_card_p, 0x1074, 0, 2),
	MUX(CLK_MUX_CMU_CMUREF, "mux_cmu_cmuref", mux_cmu_cmuref_p, 0x10c8, 0, 1),
	MUX(CLK_MUX_CLKCMU_PERIC0_BUS, "mux_clkcmu_peric0_bus", mux_clkcmu_peric0_bus_p, 0x10ac, 0, 1),
	MUX(CLK_MUX_CLKCMU_PERIC1_BUS, "mux_clkcmu_peric1_bus", mux_clkcmu_peric1_bus_p, 0x10b4, 0, 1),
	MUX(CLK_MUX_CLKCMU_PERIS_BUS, "mux_clkcmu_peris_bus", mux_clkcmu_peris_bus_p, 0x10bc, 0, 1),
	MUX(CLK_MUX_CLKCMU_DCRD_BUS, "mux_clkcmu_dcrd_bus", mux_clkcmu_dcrd_bus_p, 0x1044, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS0_DPGTC, "mux_clkcmu_fsys0_dpgtc", mux_clkcmu_fsys0_dpgtc_p, 0x1058, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS1_PCIE, "mux_clkcmu_fsys1_pcie", mux_clkcmu_fsys1_pcie_p, 0x1070, 0, 1),
	MUX(CLK_MUX_CLKCMU_CHUB_BUS, "mux_clkcmu_chub_bus", mux_clkcmu_chub_bus_p, 0x1014, 0, 1),
	MUX(CLK_MUX_CLKCMU_DCF_BUS, "mux_clkcmu_dcf_bus", mux_clkcmu_dcf_bus_p, 0x103c, 0, 2),
	MUX(CLK_MUX_CLKCMU_APM_BUS, "mux_clkcmu_apm_bus", mux_clkcmu_apm_bus_p, 0x1004, 0, 1),
	MUX(CLK_MUX_CLKCMU_FSYS1_BUS, "mux_clkcmu_fsys1_bus", mux_clkcmu_fsys1_bus_p, 0x1068, 0, 2),
	MUX(CLK_MUX_CLK_CMU_CMUREF, "mux_clk_cmu_cmuref", mux_clk_cmu_cmuref_p, 0x10c4, 0, 1),
	MUX(CLK_MUX_CLKCMU_CPUCL1_SWITCH, "mux_clkcmu_cpucl1_switch", mux_clkcmu_cpucl1_switch_p, 0x1038, 0, 2),
	MUX(CLK_MUX_CLKCMU_VTS_BUS, "mux_clkcmu_vts_bus", mux_clkcmu_vts_bus_p, 0x10c0, 0, 1),
	MUX(CLK_MUX_CLKCMU_ISPLP_VRA, "mux_clkcmu_isplp_vra", mux_clkcmu_isplp_vra_p, 0x1090, 0, 2),
	MUX(CLK_MUX_CLKCMU_MFC_WFD, "mux_clkcmu_mfc_wfd", mux_clkcmu_mfc_wfd_p, 0x10a0, 0, 2),
	MUX(CLK_MUX_CLKCMU_MIF_BUSP, "mux_clkcmu_mif_busp", mux_clkcmu_mif_busp_p, 0x10a4, 0, 1),
	MUX(CLK_MUX_CLKCMU_PERIC0_IP, "mux_clkcmu_peric0_ip", mux_clkcmu_peric0_ip_p, 0x10b0, 0, 1),
	MUX(CLK_MUX_CLKCMU_PERIC1_IP, "mux_clkcmu_peric1_ip", mux_clkcmu_peric1_ip_p, 0x10b8, 0, 1),
	MUX(CLK_MUX_CLKCMU_DCPOST_BUS, "mux_clkcmu_dcpost_bus", mux_clkcmu_dcpost_bus_p, 0x1040, 0, 2),
	MUX(CLK_MUX_CLKCMU_FSYS0_USBDP_DEBUG, "mux_clkcmu_fsys0_usbdp_debug", mux_clkcmu_fsys0_usbdp_debug_p, 0x1064, 0, 1),
	MUX(CLK_MUX_CLKCMU_ISPLP_GDC, "mux_clkcmu_isplp_gdc", mux_clkcmu_isplp_gdc_p, 0x108c, 0, 2),
	MUX(CLK_MUX_CLKCMU_DSPS_AUD, "mux_clkcmu_dsps_aud", mux_clkcmu_dsps_aud_p, 0x1050, 0, 2),
	MUX(CLK_CLKCMU_DPU_BUS, "clkcmu_dpu_bus", clkcmu_dpu_bus_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_DPU_BUS, "mux_clkcmu_dpu_bus", mux_clkcmu_dpu_bus_p, 0x1048, 0, 2),
};

static const struct samsung_div_clock top_div_clks[] __initconst = {
	DIV(CLK_CLKCMU_APM_BUS, "clkcmu_apm_bus", "gate_clkcmu_apm_bus", 0x1800, 0, 2),
	DIV(CLK_DIV_PLL_SHARED0_DIV2, "div_pll_shared0_div2", "pll_shared0", 0x18d4, 0, 1),
	DIV(CLK_CLKCMU_G3D_SWITCH, "clkcmu_g3d_switch", "gate_clkcmu_g3d_switch", 0x1878, 0, 3),
	DIV(CLK_CLKCMU_PERIC0_BUS, "clkcmu_peric0_bus", "gate_clkcmu_peric0_bus", 0x18b0, 0, 4),
	DIV(CLK_CLKCMU_PERIS_BUS, "clkcmu_peris_bus", "gate_clkcmu_peris_bus", 0x18c0, 0, 4),
	DIV(CLK_CLKCMU_FSYS0_BUS, "clkcmu_fsys0_bus", "gate_clkcmu_fsys0_bus", 0x184c, 0, 4),
	DIV(CLK_DIV_CLKCMU_DPU_BUS, "div_clkcmu_dpu_bus", "gate_clkcmu_dpu_bus", 0x18cc, 0, 4),
	DIV(CLK_DIV_PLL_SHARED1_DIV2, "div_pll_shared1_div2", "pll_shared1", 0x18e0, 0, 1),
	DIV(CLK_CLKCMU_BUS1_BUS, "clkcmu_bus1_bus", "gate_clkcmu_bus1_bus", 0x1808, 0, 4),
	DIV(CLK_DIV_PLL_SHARED2_DIV2, "div_pll_shared2_div2", "pll_shared2", 0x18ec, 0, 1),
	DIV(CLK_DIV_PLL_SHARED3_DIV2, "div_pll_shared3_div2", "pll_shared3", 0x18f0, 0, 1),
	DIV(CLK_DIV_PLL_SHARED4_DIV2, "div_pll_shared4_div2", "pll_shared4", 0x18f4, 0, 1),
	DIV(CLK_DIV_PLL_SHARED0_DIV4, "div_pll_shared0_div4", "div_pll_shared0_div2", 0x18dc, 0, 1),
	DIV(CLK_CLKCMU_MFC_BUS, "clkcmu_mfc_bus", "gate_clkcmu_mfc_bus", 0x1898, 0, 4),
	DIV(CLK_CLKCMU_G2D_G2D, "clkcmu_g2d_g2d", "gate_clkcmu_g2d_g2d", 0x1870, 0, 4),
	DIV(CLK_CLKCMU_FSYS0_USB30DRD, "clkcmu_fsys0_usb30drd", "gate_clkcmu_fsys0_usb30drd", 0x1858, 0, 4),
	DIV(CLK_CLKCMU_FSYS0_UFS_EMBD, "clkcmu_fsys0_ufs_embd", "gate_clkcmu_fsys0_ufs_embd", 0x1854, 0, 3),
	DIV(CLK_CLKCMU_FSYS1_MMC_CARD, "clkcmu_fsys1_mmc_card", "gate_clkcmu_fsys1_mmc_card", 0x1864, 0, 9),
	DIV(CLK_CLKCMU_FSYS1_BUS, "clkcmu_fsys1_bus", "gate_clkcmu_fsys1_bus", 0x1860, 0, 4),
	DIV(CLK_CLKCMU_CMGP_BUS, "clkcmu_cmgp_bus", "gate_clkcmu_cmgp_bus", 0x1824, 0, 3),
	DIV(CLK_CLKCMU_DSPM_BUS, "clkcmu_dspm_bus", "gate_clkcmu_dspm_bus", 0x1844, 0, 4),
	DIV(CLK_CLKCMU_PERIC1_BUS, "clkcmu_peric1_bus", "gate_clkcmu_peric1_bus", 0x18b8, 0, 4),
	DIV(CLK_CLKCMU_BUSC_BUS, "clkcmu_busc_bus", "gate_clkcmu_busc_bus", 0x180c, 0, 4),
	DIV(CLK_CLKCMU_CPUCL1_SWITCH, "clkcmu_cpucl1_switch", "gate_clkcmu_cpucl1_switch", 0x1834, 0, 3),
	DIV(CLK_CLKCMU_CPUCL0_SWITCH, "clkcmu_cpucl0_switch", "gate_clkcmu_cpucl0_switch", 0x1830, 0, 3),
	DIV(CLK_CLKCMU_CORE_BUS, "clkcmu_core_bus", "gate_clkcmu_core_bus", 0x1828, 0, 4),
	DIV(CLK_CLKCMU_ISPPRE_BUS, "clkcmu_isppre_bus", "gate_clkcmu_isppre_bus", 0x1890, 0, 4),
	DIV(CLK_CLKCMU_ISPLP_BUS, "clkcmu_isplp_bus", "gate_clkcmu_isplp_bus", 0x1884, 0, 4),
	DIV(CLK_CLKCMU_ISPHQ_BUS, "clkcmu_isphq_bus", "gate_clkcmu_isphq_bus", 0x1880, 0, 4),
	DIV(CLK_CLKCMU_AUD_CPU, "clkcmu_aud_cpu", "gate_clkcmu_aud_cpu", 0x1804, 0, 3),
	DIV(CLK_CLKCMU_G2D_MSCL, "clkcmu_g2d_mscl", "gate_clkcmu_g2d_mscl", 0x1874, 0, 4),
	DIV(CLK_CLKCMU_HPM, "clkcmu_hpm", "gate_clkcmu_hpm", 0x187c, 0, 2),
	DIV(CLK_CLKCMU_CPUCL0_DBG_BUS, "clkcmu_cpucl0_dbg_bus", "gate_clkcmu_cpucl0_dbg_bus", 0x182c, 0, 4),
	DIV(CLK_CLKCMU_CIS_CLK0, "clkcmu_cis_clk0", "gate_clkcmu_cis_clk0", 0x1814, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK1, "clkcmu_cis_clk1", "gate_clkcmu_cis_clk1", 0x1818, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK2, "clkcmu_cis_clk2", "gate_clkcmu_cis_clk2", 0x181c, 0, 5),
	DIV(CLK_CLKCMU_CIS_CLK3, "clkcmu_cis_clk3", "gate_clkcmu_cis_clk3", 0x1820, 0, 5),
	DIV(CLK_CLKCMU_IVA_BUS, "clkcmu_iva_bus", "gate_clkcmu_iva_bus", 0x1894, 0, 4),
	DIV(CLK_CLKCMU_FSYS1_UFS_CARD, "clkcmu_fsys1_ufs_card", "gate_clkcmu_fsys1_ufs_card", 0x186c, 0, 4),
	DIV(CLK_DIV_PLL_SHARED1_DIV4, "div_pll_shared1_div4", "div_pll_shared1_div2", 0x18e8, 0, 1),
	DIV(CLK_CLKCMU_FSYS0_DPGTC, "clkcmu_fsys0_dpgtc", "gate_clkcmu_fsys0_dpgtc", 0x1850, 0, 3),
	DIV(CLK_CLKCMU_MODEM_SHARED0, "clkcmu_modem_shared0", "gate_clkcmu_modem_shared0", 0x18a4, 0, 3),
	DIV(CLK_CLKCMU_MODEM_SHARED1, "clkcmu_modem_shared1", "gate_clkcmu_modem_shared1", 0x18a8, 0, 3),
	DIV(CLK_CLKCMU_DCRD_BUS, "clkcmu_dcrd_bus", "gate_clkcmu_dcrd_bus", 0x1840, 0, 4),
	DIV(CLK_DIV_CLK_CMU_CMUREF, "div_clk_cmu_cmuref", "mux_clk_cmu_cmuref", 0x18d0, 0, 2),
	DIV(CLK_CLKCMU_CHUB_BUS, "clkcmu_chub_bus", "gate_clkcmu_chub_bus", 0x1810, 0, 3),
	DIV(CLK_CLKCMU_DCF_BUS, "clkcmu_dcf_bus", "gate_clkcmu_dcf_bus", 0x1838, 0, 4),
	DIV(CLK_CLKCMU_VTS_BUS, "clkcmu_vts_bus", "gate_clkcmu_vts_bus", 0x18c4, 0, 3),
	DIV(CLK_CLKCMU_ISPLP_VRA, "clkcmu_isplp_vra", "gate_clkcmu_isplp_vra", 0x188c, 0, 4),
	DIV(CLK_CLKCMU_MFC_WFD, "clkcmu_mfc_wfd", "gate_clkcmu_mfc_wfd", 0x189c, 0, 4),
	DIV(CLK_CLKCMU_MIF_BUSP, "clkcmu_mif_busp", "gate_clkcmu_mif_busp", 0x18a0, 0, 4),
	DIV(CLK_CLKCMU_PERIC0_IP, "clkcmu_peric0_ip", "gate_clkcmu_peric0_ip", 0x18b4, 0, 4),
	DIV(CLK_CLKCMU_PERIC1_IP, "clkcmu_peric1_ip", "gate_clkcmu_peric1_ip", 0x18bc, 0, 4),
	DIV(CLK_CLKCMU_DCPOST_BUS, "clkcmu_dcpost_bus", "gate_clkcmu_dcpost_bus", 0x183c, 0, 4),
	DIV(CLK_CLKCMU_ISPLP_GDC, "clkcmu_isplp_gdc", "gate_clkcmu_isplp_gdc", 0x1888, 0, 4),
	DIV(CLK_CLKCMU_DSPS_AUD, "clkcmu_dsps_aud", "gate_clkcmu_dsps_aud", 0x1848, 0, 4),
	DIV(CLK_DIV_PLL_SHARED1_DIV3, "div_pll_shared1_div3", "pll_shared1", 0x18e4, 0, 2),
	DIV(CLK_DIV_PLL_SHARED0_DIV3, "div_pll_shared0_div3", "pll_shared0", 0x18d8, 0, 2),
	DIV(CLK_DIV_CLKCMU_DPU, "div_clkcmu_dpu", "gate_clkcmu_dpu", 0x18c8, 0, 3),
};

static const struct samsung_fixed_factor_clock top_fixed_factor_clks[] __initconst = {
	FFACTOR(CLK_CLKCMU_FSYS1_PCIE, "clkcmu_fsys1_pcie", "gate_clkcmu_fsys1_pcie", 1, 8, 0),
	FFACTOR(CLK_CLKCMU_OTP, "clkcmu_otp", "oscclk", 1, 8, 0),
	FFACTOR(CLK_CLKCMU_FSYS0_USBDP_DEBUG, "clkcmu_fsys0_usbdp_debug", "gate_clkcmu_fsys0_usbdp_debug", 1, 8, 0),
};

static const struct samsung_gate_clock top_gate_clks[] __initconst = {
	GATE(CLK_GATE_CLKCMU_APM_BUS, "gate_clkcmu_apm_bus", "mux_clkcmu_apm_bus",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS0_BUS, "gate_clkcmu_fsys0_bus", "mux_clkcmu_fsys0_bus",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLKCMU_MIF_SWITCH, "clkcmu_mif_switch", "mux_clkcmu_mif_switch",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_MFC_BUS, "gate_clkcmu_mfc_bus", "mux_clkcmu_mfc_bus",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_G2D_G2D, "gate_clkcmu_g2d_g2d", "mux_clkcmu_g2d_g2d",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS0_USB30DRD, "gate_clkcmu_fsys0_usb30drd", "mux_clkcmu_fsys0_usb30drd",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS0_UFS_EMBD, "gate_clkcmu_fsys0_ufs_embd", "mux_clkcmu_fsys0_ufs_embd",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS1_BUS, "gate_clkcmu_fsys1_bus", "mux_clkcmu_fsys1_bus",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS1_MMC_CARD, "gate_clkcmu_fsys1_mmc_card", "mux_clkcmu_fsys1_mmc_card",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DPU_BUS, "gate_clkcmu_dpu_bus", "mux_clkcmu_dpu_bus",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_G3D_SWITCH, "gate_clkcmu_g3d_switch", "pll_shared2",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_PERIS_BUS, "gate_clkcmu_peris_bus", "mux_clkcmu_peris_bus",
	     0x20c8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CMGP_BUS, "gate_clkcmu_cmgp_bus", "mux_clkcmu_cmgp_bus",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DSPM_BUS, "gate_clkcmu_dspm_bus", "mux_clkcmu_dspm_bus",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_PERIC0_BUS, "gate_clkcmu_peric0_bus", "mux_clkcmu_peric0_bus",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_PERIC1_BUS, "gate_clkcmu_peric1_bus", "mux_clkcmu_peric1_bus",
	     0x20c0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_BUSC_BUS, "gate_clkcmu_busc_bus", "mux_clkcmu_busc_bus",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_BUS1_BUS, "gate_clkcmu_bus1_bus", "mux_clkcmu_bus1_bus",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CPUCL1_SWITCH, "gate_clkcmu_cpucl1_switch", "mux_clkcmu_cpucl1_switch",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CPUCL0_SWITCH, "gate_clkcmu_cpucl0_switch", "mux_clkcmu_cpucl0_switch",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CORE_BUS, "gate_clkcmu_core_bus", "mux_clkcmu_core_bus",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_ISPPRE_BUS, "gate_clkcmu_isppre_bus", "mux_clkcmu_isppre_bus",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_ISPLP_BUS, "gate_clkcmu_isplp_bus", "mux_clkcmu_isplp_bus",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_ISPHQ_BUS, "gate_clkcmu_isphq_bus", "mux_clkcmu_isphq_bus",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_AUD_CPU, "gate_clkcmu_aud_cpu", "mux_clkcmu_aud_cpu",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_G2D_MSCL, "gate_clkcmu_g2d_mscl", "mux_clkcmu_g2d_mscl",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_HPM, "gate_clkcmu_hpm", "mux_clkcmu_hpm",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS1_PCIE, "gate_clkcmu_fsys1_pcie", "mux_clkcmu_fsys1_pcie",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CPUCL0_DBG_BUS, "gate_clkcmu_cpucl0_dbg_bus", "mux_clkcmu_cpucl0_dbg_bus",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CIS_CLK0, "gate_clkcmu_cis_clk0", "mux_clkcmu_cis_clk0",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CIS_CLK1, "gate_clkcmu_cis_clk1", "mux_clkcmu_cis_clk1",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CIS_CLK3, "gate_clkcmu_cis_clk3", "mux_clkcmu_cis_clk3",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CIS_CLK2, "gate_clkcmu_cis_clk2", "mux_clkcmu_cis_clk2",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_IVA_BUS, "gate_clkcmu_iva_bus", "mux_clkcmu_iva_bus",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS1_UFS_CARD, "gate_clkcmu_fsys1_ufs_card", "mux_clkcmu_fsys1_ufs_card",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS0_DPGTC, "gate_clkcmu_fsys0_dpgtc", "mux_clkcmu_fsys0_dpgtc",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_MODEM_SHARED0, "gate_clkcmu_modem_shared0", "div_pll_shared0_div2",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_MODEM_SHARED1, "gate_clkcmu_modem_shared1", "pll_shared2",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DCRD_BUS, "gate_clkcmu_dcrd_bus", "mux_clkcmu_dcrd_bus",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_CHUB_BUS, "gate_clkcmu_chub_bus", "mux_clkcmu_chub_bus",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DCF_BUS, "gate_clkcmu_dcf_bus", "mux_clkcmu_dcf_bus",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_VTS_BUS, "gate_clkcmu_vts_bus", "mux_clkcmu_vts_bus",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_ISPLP_VRA, "gate_clkcmu_isplp_vra", "mux_clkcmu_isplp_vra",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_MFC_WFD, "gate_clkcmu_mfc_wfd", "mux_clkcmu_mfc_wfd",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_MIF_BUSP, "gate_clkcmu_mif_busp", "mux_clkcmu_mif_busp",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_PERIC0_IP, "gate_clkcmu_peric0_ip", "mux_clkcmu_peric0_ip",
	     0x20bc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_PERIC1_IP, "gate_clkcmu_peric1_ip", "mux_clkcmu_peric1_ip",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DCPOST_BUS, "gate_clkcmu_dcpost_bus", "mux_clkcmu_dcpost_bus",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_FSYS0_USBDP_DEBUG, "gate_clkcmu_fsys0_usbdp_debug", "mux_clkcmu_fsys0_usbdp_debug",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_ISPLP_GDC, "gate_clkcmu_isplp_gdc", "mux_clkcmu_isplp_gdc",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DSPS_AUD, "gate_clkcmu_dsps_aud", "mux_clkcmu_dsps_aud",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLKCMU_DPU, "gate_clkcmu_dpu", "div_pll_shared0_div2",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info top_cmu_info __initconst = {
	.pll_clks	= top_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(top_pll_clks),
	.mux_clks	= top_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(top_mux_clks),
	.div_clks	= top_div_clks,
	.nr_div_clks	= ARRAY_SIZE(top_div_clks),
	.gate_clks	= top_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(top_gate_clks),
	.fixed_factor_clks	= top_fixed_factor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(top_fixed_factor_clks),
	.nr_clk_ids	= CLKS_NR_CMU,
};

/* ---- CMU_CORE (0x1a020000) ---------------------------------------- */
#define CLKS_NR_CORE	(35 + 1)

PNAME(mux_clkcmu_core_bus_user_p) = { "oscclk", "clkcmu_core_bus" };

static const struct samsung_mux_clock core_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_CORE_BUS_USER, "mux_clkcmu_core_bus_user", mux_clkcmu_core_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock core_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_CORE_BUSP, "div_clk_core_busp", "mux_clkcmu_core_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock core_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_CORE_UID_CORE_CMU_CORE_IPCLKPORT_PCLK, "clk_blk_core_uid_core_cmu_core_ipclkport_pclk", "div_clk_core_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_SYSREG_CORE_IPCLKPORT_PCLK, "gout_blk_core_uid_sysreg_core_ipclkport_pclk", "div_clk_core_busp",
	     0x2120, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_AXI2APB_CORE_IPCLKPORT_ACLK, "gout_blk_core_uid_axi2apb_core_ipclkport_aclk", "div_clk_core_busp",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMUPPC_CCI_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmuppc_cci_ipclkport_pclk", "div_clk_core_busp",
	     0x20e4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK, "gout_blk_core_uid_trex_p0_core_ipclkport_pclk", "div_clk_core_busp",
	     0x2130, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_CCI_IPCLKPORT_PCLK, "gout_blk_core_uid_cci_ipclkport_pclk", "div_clk_core_busp",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_CPUCL0_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_cpucl0_ipclkport_pclk", "div_clk_core_busp",
	     0x20ec, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_CPUCL1_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_cpucl1_ipclkport_pclk", "div_clk_core_busp",
	     0x20f4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_RSTNSYNC_CLK_CORE_BUSP_IPCLKPORT_CLK, "gout_blk_core_uid_rstnsync_clk_core_busp_ipclkport_clk", "div_clk_core_busp",
	     0x211c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_ADM_APB_G_BDU_IPCLKPORT_PCLKM, "gout_blk_core_uid_adm_apb_g_bdu_ipclkport_pclkm", "div_clk_core_busp",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_BDU_IPCLKPORT_I_PCLK, "gout_blk_core_uid_bdu_ipclkport_i_pclk", "div_clk_core_busp",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK, "gout_blk_core_uid_trex_p1_core_ipclkport_pclk", "div_clk_core_busp",
	     0x2138, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_AXI2APB_CORE_TP_IPCLKPORT_ACLK, "gout_blk_core_uid_axi2apb_core_tp_ipclkport_aclk", "div_clk_core_busp",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_G3D0_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_g3d0_ipclkport_pclk", "div_clk_core_busp",
	     0x20fc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_G3D1_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_g3d1_ipclkport_pclk", "div_clk_core_busp",
	     0x2104, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_G3D2_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_g3d2_ipclkport_pclk", "div_clk_core_busp",
	     0x210c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPMU_G3D3_IPCLKPORT_PCLK, "gout_blk_core_uid_ppmu_g3d3_ipclkport_pclk", "div_clk_core_busp",
	     0x2114, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_LHS_AXI_P_G3D_IPCLKPORT_I_CLK, "gout_blk_core_uid_lhs_axi_p_g3d_ipclkport_i_clk", "div_clk_core_busp",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL0_IPCLKPORT_I_CLK, "gout_blk_core_uid_lhs_axi_p_cpucl0_ipclkport_i_clk", "div_clk_core_busp",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_LHS_AXI_P_CPUCL1_IPCLKPORT_I_CLK, "gout_blk_core_uid_lhs_axi_p_cpucl1_ipclkport_i_clk", "div_clk_core_busp",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_TREX_D_CORE_IPCLKPORT_PCLK, "gout_blk_core_uid_trex_d_core_ipclkport_pclk", "div_clk_core_busp",
	     0x2128, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CORE_UID_HPM_CORE_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_core_uid_hpm_core_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_BUSIF_HPMCORE_IPCLKPORT_PCLK, "gout_blk_core_uid_busif_hpmcore_ipclkport_pclk", "div_clk_core_busp",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_PPCFW_G3D_IPCLKPORT_PCLK, "gout_blk_core_uid_ppcfw_g3d_ipclkport_pclk", "div_clk_core_busp",
	     0x20d0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_LHS_AXI_P_CP_IPCLKPORT_I_CLK, "gout_blk_core_uid_lhs_axi_p_cp_ipclkport_i_clk", "div_clk_core_busp",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_APB_ASYNC_PPFW_G3D_IPCLKPORT_PCLKS, "gout_blk_core_uid_apb_async_ppfw_g3d_ipclkport_pclks", "div_clk_core_busp",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_APB_ASYNC_PPFW_IO_IPCLKPORT_PCLKS, "gout_blk_core_uid_apb_async_ppfw_io_ipclkport_pclks", "div_clk_core_busp",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_BAAW_CP_IPCLKPORT_I_PCLK, "gout_blk_core_uid_baaw_cp_ipclkport_i_pclk", "div_clk_core_busp",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_APB_ASYNC_PPFW_DP_IPCLKPORT_PCLKS, "gout_blk_core_uid_apb_async_ppfw_dp_ipclkport_pclks", "div_clk_core_busp",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_TREX_P0_CORE_IPCLKPORT_PCLK_CORE, "gout_blk_core_uid_trex_p0_core_ipclkport_pclk_core", "div_clk_core_busp",
	     0x2134, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_TREX_P1_CORE_IPCLKPORT_PCLK_CORE, "gout_blk_core_uid_trex_p1_core_ipclkport_pclk_core", "div_clk_core_busp",
	     0x213c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_BPS_P_G3D_IPCLKPORT_I_CLK, "gout_blk_core_uid_bps_p_g3d_ipclkport_i_clk", "div_clk_core_busp",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CORE_UID_LHS_AXI_P_APM_IPCLKPORT_I_CLK, "gout_blk_core_uid_lhs_axi_p_apm_ipclkport_i_clk", "div_clk_core_busp",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info core_cmu_info __initconst = {
	.mux_clks	= core_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(core_mux_clks),
	.div_clks	= core_div_clks,
	.nr_div_clks	= ARRAY_SIZE(core_div_clks),
	.gate_clks	= core_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(core_gate_clks),
	.nr_clk_ids	= CLKS_NR_CORE,
};

/* ---- CMU_CPUCL0 (0x1d000000) ---------------------------------------- */
#define CLKS_NR_CPUCL0	(74 + 1)

static const struct samsung_pll_clock cpucl0_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_CPUCL0, "pll_cpucl0", "oscclk",
	    0x0000, 0x0140, NULL),
};

PNAME(mux_clk_cpucl0_pll_p) = { "pll_cpucl0", "mux_clkcmu_cpucl0_switch_user" };
PNAME(mux_clk_cluster0_sclk_p) = { "gate_clk_cpucl0_cpu", "sclk_out" };
PNAME(mux_clk_cluster0_aclk_p) = { "div_clk_cluster0_aclk", "aclk_out" };
PNAME(mux_clk_cluster0_aclkp_p) = { "div_clk_cluster0_aclkp", "aclkp_out" };
PNAME(mux_clkcmu_cpucl0_switch_user_p) = { "oscclk", "clkcmu_cpucl0_switch" };
PNAME(mux_clkcmu_cpucl0_dbg_bus_user_p) = { "oscclk", "clkcmu_cpucl0_dbg_bus" };

static const struct samsung_mux_clock cpucl0_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_CPUCL0_PLL, "mux_clk_cpucl0_pll", mux_clk_cpucl0_pll_p, 0x100c, 0, 1),
	MUX(CLK_MUX_CLK_CLUSTER0_SCLK, "mux_clk_cluster0_sclk", mux_clk_cluster0_sclk_p, 0x1008, 0, 1),
	MUX(CLK_MUX_CLK_CLUSTER0_ACLK, "mux_clk_cluster0_aclk", mux_clk_cluster0_aclk_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLK_CLUSTER0_ACLKP, "mux_clk_cluster0_aclkp", mux_clk_cluster0_aclkp_p, 0x1004, 0, 1),
	MUX(CLK_MUX_CLKCMU_CPUCL0_SWITCH_USER, "mux_clkcmu_cpucl0_switch_user", mux_clkcmu_cpucl0_switch_user_p, 0x0120, 4, 1),
	MUX(CLK_MUX_CLKCMU_CPUCL0_DBG_BUS_USER, "mux_clkcmu_cpucl0_dbg_bus_user", mux_clkcmu_cpucl0_dbg_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock cpucl0_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_CPUCL0_CMUREF, "div_clk_cpucl0_cmuref", "div_clk_cpucl0_cpu", 0x1814, 0, 3),
	DIV(CLK_DIV_CLK_CLUSTER0_ACLK, "div_clk_cluster0_aclk", "gate_clk_cpucl0_cpu", 0x1800, 0, 4),
	DIV(CLK_DIV_CLK_CLUSTER0_ATCLK, "div_clk_cluster0_atclk", "gate_clk_cpucl0_cpu", 0x1808, 0, 4),
	DIV(CLK_DIV_CLK_CLUSTER0_PCLKDBG, "div_clk_cluster0_pclkdbg", "gate_clk_cpucl0_cpu", 0x180c, 0, 4),
	DIV(CLK_DIV_CLK_CPUCL0_CPU, "div_clk_cpucl0_cpu", "mux_clk_cpucl0_pll", 0x1818, 0, 12),
	DIV(CLK_DIV_CLK_CLUSTER0_PERIPHCLK, "div_clk_cluster0_periphclk", "gate_clk_cpucl0_cpu", 0x1810, 0, 4),
	DIV(CLK_DIV_CLK_CPUCL0_DBG_PCLKDBG, "div_clk_cpucl0_dbg_pclkdbg", "mux_clkcmu_cpucl0_dbg_bus_user", 0x181c, 0, 4),
	DIV(CLK_DIV_CLK_CPUCL0_PCLK, "div_clk_cpucl0_pclk", "div_clk_cpucl0_cpu", 0x1820, 0, 4),
	DIV(CLK_DIV_CLK_CLUSTER0_ACLKP, "div_clk_cluster0_aclkp", "gate_clk_cpucl0_cpu", 0x1804, 0, 4),
};

static const struct samsung_fixed_rate_clock cpucl0_fixed_clks[] __initconst = {
	FRATE(CLK_SCLK_OUT, "sclk_out", NULL, 0, 1150000000),
	FRATE(CLK_ACLK_OUT, "aclk_out", NULL, 0, 100000000),
	FRATE(CLK_ACLKP_OUT, "aclkp_out", NULL, 0, 100000000),
	FRATE(CLK_PAD_CLK_CPUCL0_DBG_ATCLK, "pad_clk_cpucl0_dbg_atclk", NULL, 0, 100000000),
};

static const struct samsung_gate_clock cpucl0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_CPUCL0_UID_AXI2APB_CPUCL0_IPCLKPORT_ACLK, "gout_blk_cpucl0_uid_axi2apb_cpucl0_ipclkport_aclk", "div_clk_cpucl0_pclk",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_SYSREG_CPUCL0_IPCLKPORT_PCLK, "gout_blk_cpucl0_uid_sysreg_cpucl0_ipclkport_pclk", "div_clk_cpucl0_pclk",
	     0x20e0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_HPM_CPUCL0_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_cpucl0_uid_hpm_cpucl0_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_BUSIF_HPMCPUCL0_IPCLKPORT_PCLK, "gout_blk_cpucl0_uid_busif_hpmcpucl0_ipclkport_pclk", "div_clk_cpucl0_pclk",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_CPUCL0_CPU, "gate_clk_cpucl0_cpu", "div_clk_cpucl0_cpu",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_PCLK_IPCLKPORT_CLK, "gout_blk_cpucl0_uid_rstnsync_clk_cpucl0_pclk_ipclkport_clk", "div_clk_cpucl0_pclk",
	     0x20d8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_PCLKDBG, "gout_blk_cpucl0_uid_cssys_ipclkport_pclkdbg", "div_clk_cpucl0_dbg_pclkdbg",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADS_APB_G_BDU_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_ads_apb_g_bdu_ipclkport_pclks", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_DUMPPC_CLUSTER0_IPCLKPORT_I_PCLK, "gout_blk_cpucl0_uid_dumppc_cluster0_ipclkport_i_pclk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_DUMPPC_CLUSTER1_IPCLKPORT_I_PCLK, "gout_blk_cpucl0_uid_dumppc_cluster1_ipclkport_i_pclk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T_AUD_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t_aud_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T_BDU_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t_bdu_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t0_cluster0_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T0_CLUSTER1_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t0_cluster1_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADS_APB_G_CLUSTER0_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_ads_apb_g_cluster0_ipclkport_pclks", "div_clk_cpucl0_dbg_pclkdbg",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADS_APB_G_CLUSTER1_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_ads_apb_g_cluster1_ipclkport_pclks", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t1_cluster0_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T1_CLUSTER1_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t1_cluster1_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t2_cluster0_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T2_CLUSTER1_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t2_cluster1_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t3_cluster0_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_ATB_T3_CLUSTER1_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_atb_t3_cluster1_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_ETR_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_axi_g_etr_ipclkport_i_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x20c0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_AXI_G_CSSYS_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_axi_g_cssys_ipclkport_i_clk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x20bc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_SECJTAG_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_secjtag_ipclkport_i_clk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x20dc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADS_AHB_G_SSS_IPCLKPORT_HCLKS, "gout_blk_cpucl0_uid_ads_ahb_g_sss_ipclkport_hclks", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_AXI_P_CPUCL0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_axi_p_cpucl0_ipclkport_i_clk", "div_clk_cpucl0_pclk",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_PCLKDBG_IPCLKPORT_CLK, "clk_blk_cpucl0_uid_rstnsync_clk_cpucl0_dbg_pclkdbg_ipclkport_clk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_RSTNSYNC_CLK_CPUCL0_DBG_ATCLK_IPCLKPORT_CLK, "clk_blk_cpucl0_uid_rstnsync_clk_cpucl0_dbg_atclk_ipclkport_clk", "pad_clk_cpucl0_dbg_atclk",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADS_APB_G_DSPM_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_ads_apb_g_dspm_ipclkport_pclks", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHM_AXI_P_CSSYS_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhm_axi_p_cssys_ipclkport_i_clk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_AXI2APB_P_CSSYS_IPCLKPORT_ACLK, "gout_blk_cpucl0_uid_axi2apb_p_cssys_ipclkport_aclk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_ACE_D_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_ace_d_cluster0_ipclkport_i_clk", "mux_clk_cluster0_aclk",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_ATB_T0_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_atb_t0_cluster0_ipclkport_i_clk", "div_clk_cluster0_atclk",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_ATB_T1_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_atb_t1_cluster0_ipclkport_i_clk", "div_clk_cluster0_atclk",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_ATB_T2_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_atb_t2_cluster0_ipclkport_i_clk", "div_clk_cluster0_atclk",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_ATB_T3_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_atb_t3_cluster0_ipclkport_i_clk", "div_clk_cluster0_atclk",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ADM_APB_G_CLUSTER0_IPCLKPORT_PCLKM, "gout_blk_cpucl0_uid_adm_apb_g_cluster0_ipclkport_pclkm", "div_clk_cluster0_pclkdbg",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_AXI_DS_64TO32_G_CSSYS_IPCLKPORT_ACLK, "gout_blk_cpucl0_uid_axi_ds_64to32_g_cssys_ipclkport_aclk", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ACLK_IPCLKPORT_CLK, "gout_blk_cpucl0_uid_rstnsync_clk_cluster0_aclk_ipclkport_clk", "mux_clk_cluster0_aclk",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ATCLK_IPCLKPORT_CLK, "gout_blk_cpucl0_uid_rstnsync_clk_cluster0_atclk_ipclkport_clk", "div_clk_cluster0_atclk",
	     0x20d0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_PCLKDBG_IPCLKPORT_CLK, "gout_blk_cpucl0_uid_rstnsync_clk_cluster0_pclkdbg_ipclkport_clk", "div_clk_cluster0_pclkdbg",
	     0x20d4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_CPUCL0_CMU_CPUCL0_IPCLKPORT_PCLK, "clk_blk_cpucl0_uid_cpucl0_cmu_cpucl0_ipclkport_pclk", "div_clk_cpucl0_pclk",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_LHS_AXI_P_CLUSTER0_IPCLKPORT_I_CLK, "gout_blk_cpucl0_uid_lhs_axi_p_cluster0_ipclkport_i_clk", "mux_clk_cluster0_aclkp",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_RSTNSYNC_CLK_CLUSTER0_ACLKP_IPCLKPORT_CLK, "gout_blk_cpucl0_uid_rstnsync_clk_cluster0_aclkp_ipclkport_clk", "mux_clk_cluster0_aclkp",
	     0x20c8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_CLUSTER0_IPCLKPORT_ATCLK, "clk_blk_cpucl0_uid_cluster0_ipclkport_atclk", "div_clk_cluster0_atclk",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_CLUSTER0_IPCLKPORT_PCLK, "clk_blk_cpucl0_uid_cluster0_ipclkport_pclk", "div_clk_cluster0_pclkdbg",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_CLUSTER0_IPCLKPORT_PERIPHCLK, "clk_blk_cpucl0_uid_cluster0_ipclkport_periphclk", "div_clk_cluster0_periphclk",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_CSSYS_IPCLKPORT_ATCLK, "gout_blk_cpucl0_uid_cssys_ipclkport_atclk", "pad_clk_cpucl0_dbg_atclk",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL0_UID_CLUSTER0_IPCLKPORT_SCLK, "clk_blk_cpucl0_uid_cluster0_ipclkport_sclk", "gate_clk_cpucl0_cpu",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ASB_APB_P_DUMPPC_CLUSTER0_IPCLKPORT_PCLKM, "gout_blk_cpucl0_uid_asb_apb_p_dumppc_cluster0_ipclkport_pclkm", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ASB_APB_P_DUMPPC_CLUSTER0_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_asb_apb_p_dumppc_cluster0_ipclkport_pclks", "div_clk_cpucl0_pclk",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ASB_APB_P_DUMPPC_CLUSTER1_IPCLKPORT_PCLKM, "gout_blk_cpucl0_uid_asb_apb_p_dumppc_cluster1_ipclkport_pclkm", "div_clk_cpucl0_dbg_pclkdbg",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL0_UID_ASB_APB_P_DUMPPC_CLUSTER1_IPCLKPORT_PCLKS, "gout_blk_cpucl0_uid_asb_apb_p_dumppc_cluster1_ipclkport_pclks", "div_clk_cpucl0_pclk",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info cpucl0_cmu_info __initconst = {
	.pll_clks	= cpucl0_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(cpucl0_pll_clks),
	.mux_clks	= cpucl0_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(cpucl0_mux_clks),
	.div_clks	= cpucl0_div_clks,
	.nr_div_clks	= ARRAY_SIZE(cpucl0_div_clks),
	.gate_clks	= cpucl0_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(cpucl0_gate_clks),
	.fixed_clks	= cpucl0_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(cpucl0_fixed_clks),
	.nr_clk_ids	= CLKS_NR_CPUCL0,
};

/* ---- CMU_CPUCL1 (0x1d100000) ---------------------------------------- */
#define CLKS_NR_CPUCL1	(20 + 1)

static const struct samsung_pll_clock cpucl1_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_CPUCL1, "pll_cpucl1", "oscclk",
	    0x0000, 0x0120, NULL),
};

PNAME(mux_clk_cpucl1_pll_p) = { "pll_cpucl1", "mux_clkcmu_cpucl1_switch_user" };
PNAME(mux_clkcmu_cpucl1_switch_user_p) = { "oscclk", "clkcmu_cpucl1_switch" };

static const struct samsung_mux_clock cpucl1_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_CPUCL1_PLL, "mux_clk_cpucl1_pll", mux_clk_cpucl1_pll_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_CPUCL1_SWITCH_USER, "mux_clkcmu_cpucl1_switch_user", mux_clkcmu_cpucl1_switch_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock cpucl1_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_CPUCL1_CMUREF, "div_clk_cpucl1_cmuref", "div_clk_cpucl1_cpu", 0x1808, 0, 3),
	DIV(CLK_DIV_CLK_CPUCL1_PCLK, "div_clk_cpucl1_pclk", "div_clk_cpucl1_cpu", 0x1810, 0, 4),
	DIV(CLK_DIV_CLK_CLUSTER1_ACLK, "div_clk_cluster1_aclk", "gate_clk_cpucl1_cpu", 0x1800, 0, 4),
	DIV(CLK_DIV_CLK_CLUSTER1_ATCLK, "div_clk_cluster1_atclk", "gate_clk_cpucl1_cpu", 0x1804, 0, 4),
	DIV(CLK_DIV_CLK_CPUCL1_CPU, "div_clk_cpucl1_cpu", "mux_clk_cpucl1_pll", 0x180c, 0, 12),
	DIV(CLK_DIV_CLK_CPUCL1_PCLKDBG, "div_clk_cpucl1_pclkdbg", "div_clk_cpucl1_cpu", 0x1818, 0, 4),
};

static const struct samsung_gate_clock cpucl1_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_CPUCL1_UID_CPUCL1_CMU_CPUCL1_IPCLKPORT_PCLK, "clk_blk_cpucl1_uid_cpucl1_cmu_cpucl1_ipclkport_pclk", "div_clk_cpucl1_pclk",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL1_UID_SYSREG_CPUCL1_IPCLKPORT_PCLK, "gout_blk_cpucl1_uid_sysreg_cpucl1_ipclkport_pclk", "div_clk_cpucl1_pclk",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL1_UID_BUSIF_HPMCPUCL1_IPCLKPORT_PCLK, "gout_blk_cpucl1_uid_busif_hpmcpucl1_ipclkport_pclk", "div_clk_cpucl1_pclk",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL1_UID_HPM_CPUCL1_0_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_cpucl1_uid_hpm_cpucl1_0_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_CPUCL1_CPU, "gate_clk_cpucl1_cpu", "div_clk_cpucl1_cpu",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL1_UID_RSTNSYNC_CLK_CPUCL1_PCLK_IPCLKPORT_CLK, "gout_blk_cpucl1_uid_rstnsync_clk_cpucl1_pclk_ipclkport_clk", "div_clk_cpucl1_pclk",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL1_UID_CLUSTER1_IPCLKPORT_PCLKDBG, "clk_blk_cpucl1_uid_cluster1_ipclkport_pclkdbg", "div_clk_cpucl1_pclkdbg",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL1_UID_AXI2APB_CPUCL1_IPCLKPORT_ACLK, "gout_blk_cpucl1_uid_axi2apb_cpucl1_ipclkport_aclk", "div_clk_cpucl1_pclk",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_CPUCL1_UID_LHM_AXI_P_CPUCL1_IPCLKPORT_I_CLK, "gout_blk_cpucl1_uid_lhm_axi_p_cpucl1_ipclkport_i_clk", "div_clk_cpucl1_pclk",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL1_UID_HPM_CPUCL1_1_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_cpucl1_uid_hpm_cpucl1_1_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_CPUCL1_UID_HPM_CPUCL1_2_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_cpucl1_uid_hpm_cpucl1_2_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info cpucl1_cmu_info __initconst = {
	.pll_clks	= cpucl1_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(cpucl1_pll_clks),
	.mux_clks	= cpucl1_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(cpucl1_mux_clks),
	.div_clks	= cpucl1_div_clks,
	.nr_div_clks	= ARRAY_SIZE(cpucl1_div_clks),
	.gate_clks	= cpucl1_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(cpucl1_gate_clks),
	.nr_clk_ids	= CLKS_NR_CPUCL1,
};

/* ---- CMU_DCF (0x16a00000) ---------------------------------------- */
#define CLKS_NR_DCF	(2 + 1)

PNAME(mux_clkcmu_dcf_bus_user_p) = { "oscclk", "clkcmu_dcf_bus" };

static const struct samsung_mux_clock dcf_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_DCF_BUS_USER, "mux_clkcmu_dcf_bus_user", mux_clkcmu_dcf_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dcf_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DCF_BUSP, "div_clk_dcf_busp", "mux_clkcmu_dcf_bus_user", 0x1800, 0, 3),
};

static const struct samsung_cmu_info dcf_cmu_info __initconst = {
	.mux_clks	= dcf_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dcf_mux_clks),
	.div_clks	= dcf_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dcf_div_clks),
	.nr_clk_ids	= CLKS_NR_DCF,
};

/* ---- CMU_DCPOST (0x16b00000) ---------------------------------------- */
#define CLKS_NR_DCPOST	(21 + 1)

PNAME(mux_clkcmu_dcpost_bus_user_p) = { "oscclk", "clkcmu_dcpost_bus" };

static const struct samsung_mux_clock dcpost_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_DCPOST_BUS_USER, "mux_clkcmu_dcpost_bus_user", mux_clkcmu_dcpost_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dcpost_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DCPOST_BUSP, "div_clk_dcpost_busp", "mux_clkcmu_dcpost_bus_user", 0x1800, 0, 4),
};

static const struct samsung_gate_clock dcpost_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHS_ATB_DCPOSTDCF_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhs_atb_dcpostdcf_ipclkport_i_clk", "mux_clkcmu_dcpost_bus_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHS_AXI_D_DCPOSTDCF_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhs_axi_d_dcpostdcf_ipclkport_i_clk", "mux_clkcmu_dcpost_bus_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHM_ATB_DCRDDCPOST_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhm_atb_dcrddcpost_ipclkport_i_clk", "mux_clkcmu_dcpost_bus_user",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_SYSREG_DCPOST_PCLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_sysreg_dcpost_pclk", "div_clk_dcpost_busp",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_AD_APB_DCPOST_M_CIP2_PCLKM, "gout_blk_dcpost_uid_is_dcpost_ipclkport_ad_apb_dcpost_m_cip2_pclkm", "mux_clkcmu_dcpost_bus_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_AD_APB_DCPOST_S_CIP2_PCLKS, "gout_blk_dcpost_uid_is_dcpost_ipclkport_ad_apb_dcpost_s_cip2_pclks", "div_clk_dcpost_busp",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_QE_DCPOST_ACLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_qe_dcpost_aclk", "mux_clkcmu_dcpost_bus_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_QE_DCPOST_PCLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_qe_dcpost_pclk", "div_clk_dcpost_busp",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHM_AXI_P_DCFDCPOST_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhm_axi_p_dcfdcpost_ipclkport_i_clk", "div_clk_dcpost_busp",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_RSTNSYNC_CLK_DCPOST_BUSD_IPCLKPORT_CLK, "gout_blk_dcpost_uid_rstnsync_clk_dcpost_busd_ipclkport_clk", "mux_clkcmu_dcpost_bus_user",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_RSTNSYNC_CLK_DCPOST_BUSP_IPCLKPORT_CLK, "gout_blk_dcpost_uid_rstnsync_clk_dcpost_busp_ipclkport_clk", "div_clk_dcpost_busp",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_DCPOST_UID_DCPOST_CMU_DCPOST_IPCLKPORT_PCLK, "clk_blk_dcpost_uid_dcpost_cmu_dcpost_ipclkport_pclk", "div_clk_dcpost_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_AD_APB_DCPOST_M_C2SYNC_1SLV_PCLKM, "gout_blk_dcpost_uid_is_dcpost_ipclkport_ad_apb_dcpost_m_c2sync_1slv_pclkm", "mux_clkcmu_dcpost_bus_user",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_AD_APB_DCPOST_S_C2SYNC_1SLV_PCLKS, "gout_blk_dcpost_uid_is_dcpost_ipclkport_ad_apb_dcpost_s_c2sync_1slv_pclks", "div_clk_dcpost_busp",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHM_ATB_DCFDCPOST_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhm_atb_dcfdcpost_ipclkport_i_clk", "mux_clkcmu_dcpost_bus_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_LHS_ATB_DCPOSTDCRD_IPCLKPORT_I_CLK, "gout_blk_dcpost_uid_lhs_atb_dcpostdcrd_ipclkport_i_clk", "mux_clkcmu_dcpost_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_CIP2_ACLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_cip2_aclk", "mux_clkcmu_dcpost_bus_user",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_C2SYNC_1SLV_ACLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_c2sync_1slv_aclk", "mux_clkcmu_dcpost_bus_user",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DCPOST_UID_IS_DCPOST_IPCLKPORT_AXI2APB_DCPOST_ACLK, "gout_blk_dcpost_uid_is_dcpost_ipclkport_axi2apb_dcpost_aclk", "div_clk_dcpost_busp",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info dcpost_cmu_info __initconst = {
	.mux_clks	= dcpost_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dcpost_mux_clks),
	.div_clks	= dcpost_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dcpost_div_clks),
	.gate_clks	= dcpost_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(dcpost_gate_clks),
	.nr_clk_ids	= CLKS_NR_DCPOST,
};

/* ---- CMU_DCRD (0x16800000) ---------------------------------------- */
#define CLKS_NR_DCRD	(3 + 1)

PNAME(mux_clkcmu_dcrd_bus_user_p) = { "oscclk", "clkcmu_dcrd_bus" };

static const struct samsung_mux_clock dcrd_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_DCRD_BUS_USER, "mux_clkcmu_dcrd_bus_user", mux_clkcmu_dcrd_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dcrd_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DCRD_BUSP, "div_clk_dcrd_busp", "mux_clkcmu_dcrd_bus_user", 0x1804, 0, 3),
	DIV(CLK_DIV_CLK_DCRD_BUSD_HALF, "div_clk_dcrd_busd_half", "mux_clkcmu_dcrd_bus_user", 0x1800, 0, 3),
};

static const struct samsung_cmu_info dcrd_cmu_info __initconst = {
	.mux_clks	= dcrd_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dcrd_mux_clks),
	.div_clks	= dcrd_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dcrd_div_clks),
	.nr_clk_ids	= CLKS_NR_DCRD,
};

/* ---- CMU_DPU (0x16000000) ---------------------------------------- */
#define CLKS_NR_DPU	(CLK_GOUT_DPU_SYSMMU_DPUD1_QCH + 1)
#define QCH_CON_SYSMMU_DPUD1	0x3050

PNAME(mux_clkcmu_dpu_bus_user_p) = { "oscclk", "clkcmu_dpu_bus" };

static const struct samsung_mux_clock dpu_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_DPU_BUS_USER, "mux_clkcmu_dpu_bus_user", mux_clkcmu_dpu_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dpu_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DPU_BUSP, "div_clk_dpu_busp", "mux_clkcmu_dpu_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock dpu_gate_clks[] __initconst = {
	/* Select software requests before asserting the DPUD1 Q-channel. */
	GATE(0, "gout_dpu_sysmmu_dpud1_qch_ignore", "mux_clkcmu_dpu_bus_user",
	     QCH_CON_SYSMMU_DPUD1, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_dpu_sysmmu_dpud1_qch_mode", "gout_dpu_sysmmu_dpud1_qch_ignore",
	     QCH_CON_SYSMMU_DPUD1, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_DPU_SYSMMU_DPUD1_QCH, "gout_dpu_sysmmu_dpud1_qch",
	     "gout_dpu_sysmmu_dpud1_qch_mode", QCH_CON_SYSMMU_DPUD1, 1, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_DPU_UID_DPU_CMU_DPU_IPCLKPORT_PCLK, "clk_blk_dpu_uid_dpu_cmu_dpu_ipclkport_pclk", "div_clk_dpu_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_BTM_DPUD0_IPCLKPORT_I_PCLK, "gout_blk_dpu_uid_btm_dpud0_ipclkport_i_pclk", "div_clk_dpu_busp",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_BTM_DPUD1_IPCLKPORT_I_PCLK, "gout_blk_dpu_uid_btm_dpud1_ipclkport_i_pclk", "div_clk_dpu_busp",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_SYSREG_DPU_IPCLKPORT_PCLK, "gout_blk_dpu_uid_sysreg_dpu_ipclkport_pclk", "div_clk_dpu_busp",
	     0x20e4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AXI2APB_DPUP1_IPCLKPORT_ACLK, "gout_blk_dpu_uid_axi2apb_dpup1_ipclkport_aclk", "div_clk_dpu_busp",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AXI2APB_DPUP0_IPCLKPORT_ACLK, "gout_blk_dpu_uid_axi2apb_dpup0_ipclkport_aclk", "div_clk_dpu_busp",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_LHM_AXI_P_DPU_IPCLKPORT_I_CLK, "gout_blk_dpu_uid_lhm_axi_p_dpu_ipclkport_i_clk", "div_clk_dpu_busp",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_XIU_P_DPU_IPCLKPORT_ACLK, "gout_blk_dpu_uid_xiu_p_dpu_ipclkport_aclk", "div_clk_dpu_busp",
	     0x20ec, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DECON0_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_decon0_ipclkport_pclks", "div_clk_dpu_busp",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DECON1_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_decon1_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_MIPI_DSIM1_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_mipi_dsim1_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DPP_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_dpp_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_BTM_DPUD2_IPCLKPORT_I_PCLK, "gout_blk_dpu_uid_btm_dpud2_ipclkport_i_pclk", "div_clk_dpu_busp",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_dpu_dma_ipclkport_pclks", "div_clk_dpu_busp",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DPU_WB_MUX_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_dpu_wb_mux_ipclkport_pclks", "div_clk_dpu_busp",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD0_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud0_ipclkport_pclk", "div_clk_dpu_busp",
	     0x20bc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD1_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud1_ipclkport_pclk", "div_clk_dpu_busp",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_PPMU_DPUD2_IPCLKPORT_PCLK, "gout_blk_dpu_uid_ppmu_dpud2_ipclkport_pclk", "div_clk_dpu_busp",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_RSTNSYNC_CLK_DPU_BUSP_IPCLKPORT_CLK, "gout_blk_dpu_uid_rstnsync_clk_dpu_busp_ipclkport_clk", "div_clk_dpu_busp",
	     0x20d4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_MIPI_DSIM0_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_mipi_dsim0_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DECON2_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_decon2_ipclkport_pclks", "div_clk_dpu_busp",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD0_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud0_ipclkport_pclks", "div_clk_dpu_busp",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD0_S_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud0_s_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD1_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud1_ipclkport_pclks", "div_clk_dpu_busp",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD1_S_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud1_s_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD2_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud2_ipclkport_pclks", "div_clk_dpu_busp",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_SYSMMU_DPUD2_S_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_sysmmu_dpud2_s_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_WRAPPER_FOR_S5I6211_HSI_DCPHY_COMBO_TOP_IPCLKPORT_PCLK, "gout_blk_dpu_uid_wrapper_for_s5i6211_hsi_dcphy_combo_top_ipclkport_pclk", "div_clk_dpu_busp",
	     0x20e8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DPU_UID_AD_APB_DPU_DMA_PGEN_IPCLKPORT_PCLKS, "gout_blk_dpu_uid_ad_apb_dpu_dma_pgen_ipclkport_pclks", "div_clk_dpu_busp",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info dpu_cmu_info __initconst = {
	.mux_clks	= dpu_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dpu_mux_clks),
	.div_clks	= dpu_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dpu_div_clks),
	.gate_clks	= dpu_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(dpu_gate_clks),
	.nr_clk_ids	= CLKS_NR_DPU,
};

/* ---- CMU_DSPM (0x16c00000) ---------------------------------------- */
#define CLKS_NR_DSPM	(42 + 1)

PNAME(mux_clkcmu_dspm_bus_user_p) = { "oscclk", "clkcmu_dspm_bus" };

static const struct samsung_mux_clock dspm_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_DSPM_BUS_USER, "mux_clkcmu_dspm_bus_user", mux_clkcmu_dspm_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dspm_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DSPM_BUSP, "div_clk_dspm_busp", "mux_clkcmu_dspm_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock dspm_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_DSPM_UID_DSPM_CMU_DSPM_IPCLKPORT_PCLK, "clk_blk_dspm_uid_dspm_cmu_dspm_ipclkport_pclk", "div_clk_dspm_busp",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_SYSREG_DSPM_IPCLKPORT_PCLK, "gout_blk_dspm_uid_sysreg_dspm_ipclkport_pclk", "div_clk_dspm_busp",
	     0x20dc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AXI2APB_DSPM_IPCLKPORT_ACLK, "gout_blk_dspm_uid_axi2apb_dspm_ipclkport_aclk", "div_clk_dspm_busp",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_PPMU_DSPM0_IPCLKPORT_ACLK, "gout_blk_dspm_uid_ppmu_dspm0_ipclkport_aclk", "mux_clkcmu_dspm_bus_user",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_PPMU_DSPM0_IPCLKPORT_PCLK, "gout_blk_dspm_uid_ppmu_dspm0_ipclkport_pclk", "div_clk_dspm_busp",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_SYSMMU_DSPM0_IPCLKPORT_CLK, "gout_blk_dspm_uid_sysmmu_dspm0_ipclkport_clk", "mux_clkcmu_dspm_bus_user",
	     0x20d0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_BTM_DSPM0_IPCLKPORT_I_ACLK, "gout_blk_dspm_uid_btm_dspm0_ipclkport_i_aclk", "mux_clkcmu_dspm_bus_user",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHM_AXI_P_DSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhm_axi_p_dspm_ipclkport_i_clk", "div_clk_dspm_busp",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_BTM_DSPM0_IPCLKPORT_I_PCLK, "gout_blk_dspm_uid_btm_dspm0_ipclkport_i_pclk", "div_clk_dspm_busp",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHS_ACEL_D0_DSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhs_acel_d0_dspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_RSTNSYNC_CLK_DSPM_BUSD_IPCLKPORT_CLK, "gout_blk_dspm_uid_rstnsync_clk_dspm_busd_ipclkport_clk", "mux_clkcmu_dspm_bus_user",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_RSTNSYNC_CLK_DSPM_BUSP_IPCLKPORT_CLK, "gout_blk_dspm_uid_rstnsync_clk_dspm_busp_ipclkport_clk", "div_clk_dspm_busp",
	     0x20c8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHM_AXI_P_IVADSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhm_axi_p_ivadspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHS_AXI_P_DSPMIVA_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhs_axi_p_dspmiva_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_WRAP2_CONV_DSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_wrap2_conv_dspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x20e0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM0_IPCLKPORT_PCLKM, "gout_blk_dspm_uid_ad_apb_dspm0_ipclkport_pclkm", "mux_clkcmu_dspm_bus_user",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM0_IPCLKPORT_PCLKS, "gout_blk_dspm_uid_ad_apb_dspm0_ipclkport_pclks", "div_clk_dspm_busp",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM1_IPCLKPORT_PCLKM, "gout_blk_dspm_uid_ad_apb_dspm1_ipclkport_pclkm", "mux_clkcmu_dspm_bus_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM1_IPCLKPORT_PCLKS, "gout_blk_dspm_uid_ad_apb_dspm1_ipclkport_pclks", "div_clk_dspm_busp",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM3_IPCLKPORT_PCLKS, "gout_blk_dspm_uid_ad_apb_dspm3_ipclkport_pclks", "div_clk_dspm_busp",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM3_IPCLKPORT_PCLKM, "gout_blk_dspm_uid_ad_apb_dspm3_ipclkport_pclkm", "mux_clkcmu_dspm_bus_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_AXI_DSPM0_IPCLKPORT_ACLKS, "gout_blk_dspm_uid_ad_axi_dspm0_ipclkport_aclks", "div_clk_dspm_busp",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_AXI_DSPM0_IPCLKPORT_ACLKM, "gout_blk_dspm_uid_ad_axi_dspm0_ipclkport_aclkm", "mux_clkcmu_dspm_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_BTM_DSPM1_IPCLKPORT_I_ACLK, "gout_blk_dspm_uid_btm_dspm1_ipclkport_i_aclk", "mux_clkcmu_dspm_bus_user",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_BTM_DSPM1_IPCLKPORT_I_PCLK, "gout_blk_dspm_uid_btm_dspm1_ipclkport_i_pclk", "div_clk_dspm_busp",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHS_ACEL_D1_DSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhs_acel_d1_dspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHS_AXI_P_DSPMDSPS_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhs_axi_p_dspmdsps_ipclkport_i_clk", "div_clk_dspm_busp",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_PPMU_DSPM1_IPCLKPORT_ACLK, "gout_blk_dspm_uid_ppmu_dspm1_ipclkport_aclk", "mux_clkcmu_dspm_bus_user",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_PPMU_DSPM1_IPCLKPORT_PCLK, "gout_blk_dspm_uid_ppmu_dspm1_ipclkport_pclk", "div_clk_dspm_busp",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_SYSMMU_DSPM1_IPCLKPORT_CLK, "gout_blk_dspm_uid_sysmmu_dspm1_ipclkport_clk", "mux_clkcmu_dspm_bus_user",
	     0x20d4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLKCMU_DSPS_BUS, "clkcmu_dsps_bus", "mux_clkcmu_dspm_bus_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_ADM_APB_DSPM_IPCLKPORT_PCLKM, "gout_blk_dspm_uid_adm_apb_dspm_ipclkport_pclkm", "mux_clkcmu_dspm_bus_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHM_AXI_D0_DSPSDSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhm_axi_d0_dspsdspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHM_AXI_D1_DSPSDSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhm_axi_d1_dspsdspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_XIU_P_DSPM_IPCLKPORT_ACLK, "gout_blk_dspm_uid_xiu_p_dspm_ipclkport_aclk", "div_clk_dspm_busp",
	     0x20e4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_PGEN_LITE_DSPM_IPCLKPORT_CLK, "gout_blk_dspm_uid_pgen_lite_dspm_ipclkport_clk", "div_clk_dspm_busp",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_LHS_ACEL_D2_DSPM_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_lhs_acel_d2_dspm_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM4_IPCLKPORT_PCLKM, "gout_blk_dspm_uid_ad_apb_dspm4_ipclkport_pclkm", "mux_clkcmu_dspm_bus_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_AD_APB_DSPM4_IPCLKPORT_PCLKS, "gout_blk_dspm_uid_ad_apb_dspm4_ipclkport_pclks", "div_clk_dspm_busp",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPM_UID_SCORE_MASTER_IPCLKPORT_I_CLK, "gout_blk_dspm_uid_score_master_ipclkport_i_clk", "mux_clkcmu_dspm_bus_user",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info dspm_cmu_info __initconst = {
	.mux_clks	= dspm_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dspm_mux_clks),
	.div_clks	= dspm_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dspm_div_clks),
	.gate_clks	= dspm_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(dspm_gate_clks),
	.nr_clk_ids	= CLKS_NR_DSPM,
};

/* ---- CMU_DSPS (0x16f00000) ---------------------------------------- */
#define CLKS_NR_DSPS	(9 + 1)

PNAME(mux_clk_dsps_bus_p) = { "mux_clkcmu_dsps_bus_user", "mux_clkcmu_dsps_aud_user" };
PNAME(mux_clkcmu_dsps_bus_user_p) = { "oscclk", "clkcmu_dsps_bus" };
PNAME(mux_clkcmu_dsps_aud_user_p) = { "oscclk", "clkcmu_dsps_aud" };

static const struct samsung_mux_clock dsps_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_DSPS_BUS, "mux_clk_dsps_bus", mux_clk_dsps_bus_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_DSPS_BUS_USER, "mux_clkcmu_dsps_bus_user", mux_clkcmu_dsps_bus_user_p, 0x0120, 4, 1),
	MUX(CLK_MUX_CLKCMU_DSPS_AUD_USER, "mux_clkcmu_dsps_aud_user", mux_clkcmu_dsps_aud_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock dsps_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_DSPS_BUSP, "div_clk_dsps_busp", "mux_clk_dsps_bus", 0x1800, 0, 3),
};

static const struct samsung_gate_clock dsps_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_DSPS_UID_DSPS_CMU_DSPS_IPCLKPORT_PCLK, "clk_blk_dsps_uid_dsps_cmu_dsps_ipclkport_pclk", "div_clk_dsps_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPS_UID_AXI2APB_DSPS_IPCLKPORT_ACLK, "gout_blk_dsps_uid_axi2apb_dsps_ipclkport_aclk", "div_clk_dsps_busp",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPS_UID_LHM_AXI_P_DSPMDSPS_IPCLKPORT_I_CLK, "gout_blk_dsps_uid_lhm_axi_p_dspmdsps_ipclkport_i_clk", "div_clk_dsps_busp",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPS_UID_SYSREG_DSPS_IPCLKPORT_PCLK, "gout_blk_dsps_uid_sysreg_dsps_ipclkport_pclk", "div_clk_dsps_busp",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_DSPS_UID_RSTNSYNC_CLK_DSPS_BUSP_IPCLKPORT_CLK, "gout_blk_dsps_uid_rstnsync_clk_dsps_busp_ipclkport_clk", "div_clk_dsps_busp",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info dsps_cmu_info __initconst = {
	.mux_clks	= dsps_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(dsps_mux_clks),
	.div_clks	= dsps_div_clks,
	.nr_div_clks	= ARRAY_SIZE(dsps_div_clks),
	.gate_clks	= dsps_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(dsps_gate_clks),
	.nr_clk_ids	= CLKS_NR_DSPS,
};

/* ---- CMU_FSYS0 (0x11000000) ---------------------------------------- */
#define CLKS_NR_FSYS0	(9 + 1)

PNAME(mux_clkcmu_fsys0_ufs_embd_user_p) = { "oscclk", "clkcmu_fsys0_ufs_embd" };
PNAME(mux_clkcmu_fsys0_bus_user_p) = { "oscclk", "clkcmu_fsys0_bus" };
PNAME(mux_clkcmu_fsys0_usb30drd_user_p) = { "oscclk", "clkcmu_fsys0_usb30drd" };
PNAME(mux_clkcmu_fsys0_dpgtc_user_p) = { "oscclk", "clkcmu_fsys0_dpgtc" };
PNAME(mux_clkcmu_fsys0_usbdp_debug_user_p) = { "oscclk", "clkcmu_fsys0_usbdp_debug" };

static const struct samsung_mux_clock fsys0_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_FSYS0_UFS_EMBD_USER, "mux_clkcmu_fsys0_ufs_embd_user", mux_clkcmu_fsys0_ufs_embd_user_p, 0x0180, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS0_BUS_USER, "mux_clkcmu_fsys0_bus_user", mux_clkcmu_fsys0_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS0_USB30DRD_USER, "mux_clkcmu_fsys0_usb30drd_user", mux_clkcmu_fsys0_usb30drd_user_p, 0x01e0, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS0_DPGTC_USER, "mux_clkcmu_fsys0_dpgtc_user", mux_clkcmu_fsys0_dpgtc_user_p, 0x0120, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS0_USBDP_DEBUG_USER, "mux_clkcmu_fsys0_usbdp_debug_user", mux_clkcmu_fsys0_usbdp_debug_user_p, 0x0240, 4, 1),
};

static const struct samsung_gate_clock fsys0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_FSYS0_UID_UFS_EMBD_IPCLKPORT_I_CLK_UNIPRO, "gout_blk_fsys0_uid_ufs_embd_ipclkport_i_clk_unipro", "mux_clkcmu_fsys0_ufs_embd_user",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS0_UID_USB30DRD_IPCLKPORT_I_USB30DRD_REF_CLK, "gout_blk_fsys0_uid_usb30drd_ipclkport_i_usb30drd_ref_clk", "mux_clkcmu_fsys0_usb30drd_user",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_FSYS0_UID_USB30DRD_IPCLKPORT_I_USBDPPHY_REF_SOC_PLL, "clk_blk_fsys0_uid_usb30drd_ipclkport_i_usbdpphy_ref_soc_pll", "mux_clkcmu_fsys0_usbdp_debug_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS0_UID_DP_LINK_IPCLKPORT_I_DP_GTC_CLK, "gout_blk_fsys0_uid_dp_link_ipclkport_i_dp_gtc_clk", "mux_clkcmu_fsys0_dpgtc_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info fsys0_cmu_info __initconst = {
	.mux_clks	= fsys0_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(fsys0_mux_clks),
	.gate_clks	= fsys0_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(fsys0_gate_clks),
	.nr_clk_ids	= CLKS_NR_FSYS0,
};

/* ---- CMU_FSYS1 (0x11400000) ---------------------------------------- */
#define CLKS_NR_FSYS1	(52 + 1)

PNAME(mux_clkcmu_fsys1_bus_user_p) = { "oscclk", "clkcmu_fsys1_bus" };
PNAME(mux_clkcmu_fsys1_mmc_card_user_p) = { "oscclk", "clkcmu_fsys1_mmc_card" };
PNAME(mux_clkcmu_fsys1_pcie_user_p) = { "oscclk", "clkcmu_fsys1_pcie" };
PNAME(mux_clkcmu_fsys1_ufs_card_user_p) = { "oscclk", "clkcmu_fsys1_ufs_card" };

static const struct samsung_mux_clock fsys1_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_FSYS1_BUS_USER, "mux_clkcmu_fsys1_bus_user", mux_clkcmu_fsys1_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS1_MMC_CARD_USER, "mux_clkcmu_fsys1_mmc_card_user", mux_clkcmu_fsys1_mmc_card_user_p, 0x0120, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS1_PCIE_USER, "mux_clkcmu_fsys1_pcie_user", mux_clkcmu_fsys1_pcie_user_p, 0x0180, 4, 1),
	MUX(CLK_MUX_CLKCMU_FSYS1_UFS_CARD_USER, "mux_clkcmu_fsys1_ufs_card_user", mux_clkcmu_fsys1_ufs_card_user_p, 0x01e0, 4, 1),
};

static const struct samsung_gate_clock fsys1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_FSYS1_UID_FSYS1_CMU_FSYS1_IPCLKPORT_PCLK, "gout_blk_fsys1_uid_fsys1_cmu_fsys1_ipclkport_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_MMC_CARD_IPCLKPORT_SDCLKIN, "gout_blk_fsys1_uid_mmc_card_ipclkport_sdclkin", "mux_clkcmu_fsys1_mmc_card_user",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_IEEE1500_WRAPPER_FOR_PCIEG2_PHY_X1_INST_0_I_SCL_APB_PCLK, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_ieee1500_wrapper_for_pcieg2_phy_x1_inst_0_i_scl_apb_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_SSS_IPCLKPORT_I_PCLK, "gout_blk_fsys1_uid_sss_ipclkport_i_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_RTIC_IPCLKPORT_I_PCLK, "gout_blk_fsys1_uid_rtic_ipclkport_i_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_SYSREG_FSYS1_IPCLKPORT_PCLK, "gout_blk_fsys1_uid_sysreg_fsys1_ipclkport_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_GPIO_FSYS1_IPCLKPORT_PCLK, "gout_blk_fsys1_uid_gpio_fsys1_ipclkport_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_LHS_ACEL_D_FSYS1_IPCLKPORT_I_CLK, "gout_blk_fsys1_uid_lhs_acel_d_fsys1_ipclkport_i_clk", "mux_clkcmu_fsys1_bus_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_LHM_AXI_P_FSYS1_IPCLKPORT_I_CLK, "gout_blk_fsys1_uid_lhm_axi_p_fsys1_ipclkport_i_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_D_FSYS1_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_d_fsys1_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_P_FSYS1_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_p_fsys1_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20c0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PPMU_FSYS1_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_ppmu_fsys1_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PPMU_FSYS1_IPCLKPORT_PCLK, "gout_blk_fsys1_uid_ppmu_fsys1_ipclkport_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_AXI2AHB_FSYS1_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_axi2ahb_fsys1_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_AXI2APB_FSYS1P0_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_axi2apb_fsys1p0_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_AHBBR_FSYS1_IPCLKPORT_HCLK, "gout_blk_fsys1_uid_ahbbr_fsys1_ipclkport_hclk", "mux_clkcmu_fsys1_bus_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_AXI2APB_FSYS1P1_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_axi2apb_fsys1p1_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_BTM_FSYS1_IPCLKPORT_I_ACLK, "gout_blk_fsys1_uid_btm_fsys1_ipclkport_i_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_BTM_FSYS1_IPCLKPORT_I_PCLK, "gout_blk_fsys1_uid_btm_fsys1_ipclkport_i_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_PHY_REFCLK_IN, "clk_blk_fsys1_uid_pcie_gen2_ipclkport_phy_refclk_in", "mux_clkcmu_fsys1_pcie_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_SLV_ACLK, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_slv_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_DBI_ACLK, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_dbi_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_pcie_sub_ctrl_inst_0_i_driver_apb_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_PIPE2_DIGITAL_X1_WRAP_INST_0_I_APB_PCLK_SCL, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_pipe2_digital_x1_wrap_inst_0_i_apb_pclk_scl", "mux_clkcmu_fsys1_bus_user",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_RSTNSYNC_CLK_FSYS1_BUS_IPCLKPORT_CLK, "gout_blk_fsys1_uid_rstnsync_clk_fsys1_bus_ipclkport_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_UFS_CARD_IPCLKPORT_I_CLK_UNIPRO, "gout_blk_fsys1_uid_ufs_card_ipclkport_i_clk_unipro", "mux_clkcmu_fsys1_ufs_card_user",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_ADM_AHB_SSS_IPCLKPORT_HCLKM, "gout_blk_fsys1_uid_adm_ahb_sss_ipclkport_hclkm", "mux_clkcmu_fsys1_bus_user",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_SYSMMU_FSYS1_IPCLKPORT_CLK, "gout_blk_fsys1_uid_sysmmu_fsys1_ipclkport_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PGEN_LITE_FSYS1_IPCLKPORT_CLK, "gout_blk_fsys1_uid_pgen_lite_fsys1_ipclkport_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_DBI_ACLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_dbi_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_IEEE1500_WRAPPER_FOR_QCHANNEL_WRAPPER_FOR_PCIEG3_PHY_X1_TOP_INST_0_I_APB_PCLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_ieee1500_wrapper_for_qchannel_wrapper_for_pcieg3_phy_x1_top_inst_0_i_apb_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_LT_PCIE3_PCIE_SUB_CTRL_INST_0_I_DRIVER_APB_CLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_lt_pcie3_pcie_sub_ctrl_inst_0_i_driver_apb_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_PHY_REFCLK_IN, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_phy_refclk_in", "mux_clkcmu_fsys1_pcie_user",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_PIPE42_PCIE_PCS_X1_WRAP_INST_0_I_APB_PCLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_pipe42_pcie_pcs_x1_wrap_inst_0_i_apb_pclk", "mux_clkcmu_fsys1_bus_user",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_SLV_ACLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_slv_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_PCIE_GEN2_DBI_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_pcie_gen2_dbi_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_PCIE_GEN3_SLV_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_pcie_gen3_slv_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20bc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_PCIE_GEN2_SLV_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_pcie_gen2_slv_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_XIU_PCIE_GEN3_DBI_IPCLKPORT_ACLK, "gout_blk_fsys1_uid_xiu_pcie_gen3_dbi_ipclkport_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN2_IPCLKPORT_MSTR_ACLK, "gout_blk_fsys1_uid_pcie_gen2_ipclkport_mstr_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_MMC_CARD_IPCLKPORT_I_ACLK, "gout_blk_fsys1_uid_mmc_card_ipclkport_i_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_GEN3_IPCLKPORT_MSTR_ACLK, "gout_blk_fsys1_uid_pcie_gen3_ipclkport_mstr_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_RTIC_IPCLKPORT_I_ACLK, "gout_blk_fsys1_uid_rtic_ipclkport_i_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_SSS_IPCLKPORT_I_ACLK, "gout_blk_fsys1_uid_sss_ipclkport_i_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_UFS_CARD_IPCLKPORT_I_ACLK, "gout_blk_fsys1_uid_ufs_card_ipclkport_i_aclk", "mux_clkcmu_fsys1_bus_user",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_UFS_CARD_IPCLKPORT_I_FMP_CLK, "gout_blk_fsys1_uid_ufs_card_ipclkport_i_fmp_clk", "mux_clkcmu_fsys1_bus_user",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_IA_GEN2_IPCLKPORT_I_CLK, "gout_blk_fsys1_uid_pcie_ia_gen2_ipclkport_i_clk", "mux_clkcmu_fsys1_bus_user",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_FSYS1_UID_PCIE_IA_GEN3_IPCLKPORT_I_CLK, "gout_blk_fsys1_uid_pcie_ia_gen3_ipclkport_i_clk", "mux_clkcmu_fsys1_bus_user",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info fsys1_cmu_info __initconst = {
	.mux_clks	= fsys1_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(fsys1_mux_clks),
	.gate_clks	= fsys1_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(fsys1_gate_clks),
	.nr_clk_ids	= CLKS_NR_FSYS1,
};

/* ---- CMU_G2D (0x17600000) ---------------------------------------- */
#define CLKS_NR_G2D	(3 + 1)

PNAME(mux_clkcmu_g2d_g2d_user_p) = { "oscclk", "clkcmu_g2d_g2d" };
PNAME(mux_clkcmu_g2d_mscl_user_p) = { "oscclk", "clkcmu_g2d_mscl" };

static const struct samsung_mux_clock g2d_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_G2D_G2D_USER, "mux_clkcmu_g2d_g2d_user", mux_clkcmu_g2d_g2d_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_G2D_MSCL_USER, "mux_clkcmu_g2d_mscl_user", mux_clkcmu_g2d_mscl_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock g2d_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_G2D_BUSP, "div_clk_g2d_busp", "mux_clkcmu_g2d_mscl_user", 0x1804, 0, 3),
};

static const struct samsung_cmu_info g2d_cmu_info __initconst = {
	.mux_clks	= g2d_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(g2d_mux_clks),
	.div_clks	= g2d_div_clks,
	.nr_div_clks	= ARRAY_SIZE(g2d_div_clks),
	.nr_clk_ids	= CLKS_NR_G2D,
};

/* ---- CMU_G3D (0x17400000) ---------------------------------------- */
#define CLKS_NR_G3D	(20 + 1)

static const struct samsung_pll_clock g3d_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_G3D, "pll_g3d", "oscclk",
	    0x0000, 0x0140, NULL),
};

PNAME(mux_clk_g3d_busd_p) = { "pll_g3d", "mux_clkcmu_g3d_switch_user" };
PNAME(mux_clkcmu_g3d_switch_user_p) = { "oscclk", "clkcmu_g3d_switch" };
PNAME(mux_clkcmu_embedded_g3d_user_p) = { "oscclk_embedded_g3d", "div_clk_g3d_busd" };

static const struct samsung_mux_clock g3d_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_G3D_BUSD, "mux_clk_g3d_busd", mux_clk_g3d_busd_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLKCMU_G3D_SWITCH_USER, "mux_clkcmu_g3d_switch_user", mux_clkcmu_g3d_switch_user_p, 0x0120, 4, 1),
	MUX(CLK_MUX_CLKCMU_EMBEDDED_G3D_USER, "mux_clkcmu_embedded_g3d_user", mux_clkcmu_embedded_g3d_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock g3d_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_G3D_BUSP, "div_clk_g3d_busp", "mux_clk_g3d_busd", 0x1804, 0, 3),
	DIV(CLK_DIV_CLK_G3D_BUSD, "div_clk_g3d_busd", "mux_clk_g3d_busd", 0x1800, 0, 12),
};

static const struct samsung_fixed_rate_clock g3d_fixed_clks[] __initconst = {
	FRATE(CLK_OSCCLK_EMBEDDED_G3D, "oscclk_embedded_g3d", NULL, 0, 100000000),
};

static const struct samsung_gate_clock g3d_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_G3D_UID_XIU_P_G3D_IPCLKPORT_ACLK, "gout_blk_g3d_uid_xiu_p_g3d_ipclkport_aclk", "div_clk_g3d_busp",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_LHM_AXI_P_G3D_IPCLKPORT_I_CLK, "gout_blk_g3d_uid_lhm_axi_p_g3d_ipclkport_i_clk", "div_clk_g3d_busp",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_BUSIF_HPMG3D_IPCLKPORT_PCLK, "gout_blk_g3d_uid_busif_hpmg3d_ipclkport_pclk", "div_clk_g3d_busp",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_G3D_UID_HPM_G3D0_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_g3d_uid_hpm_g3d0_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_SYSREG_G3D_IPCLKPORT_PCLK, "gout_blk_g3d_uid_sysreg_g3d_ipclkport_pclk", "div_clk_g3d_busp",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_RSTNSYNC_CLK_G3D_BUSP_IPCLKPORT_CLK, "gout_blk_g3d_uid_rstnsync_clk_g3d_busp_ipclkport_clk", "div_clk_g3d_busp",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_G3D_UID_G3D_CMU_G3D_IPCLKPORT_PCLK, "clk_blk_g3d_uid_g3d_cmu_g3d_ipclkport_pclk", "div_clk_g3d_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_LHS_AXI_G3DSFR_IPCLKPORT_I_CLK, "gout_blk_g3d_uid_lhs_axi_g3dsfr_ipclkport_i_clk", "div_clk_g3d_busp",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_PGEN_LITE_G3D_IPCLKPORT_CLK, "gout_blk_g3d_uid_pgen_lite_g3d_ipclkport_clk", "div_clk_g3d_busp",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_G3D_UID_GPU_IPCLKPORT_CLK, "clk_blk_g3d_uid_gpu_ipclkport_clk", "mux_clkcmu_embedded_g3d_user",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_AXI2APB_G3D_IPCLKPORT_ACLK, "gout_blk_g3d_uid_axi2apb_g3d_ipclkport_aclk", "div_clk_g3d_busp",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_LHM_AXI_G3DSFR_IPCLKPORT_I_CLK, "gout_blk_g3d_uid_lhm_axi_g3dsfr_ipclkport_i_clk", "mux_clkcmu_embedded_g3d_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_G3D_UID_GRAY2BIN_G3D_IPCLKPORT_CLK, "gout_blk_g3d_uid_gray2bin_g3d_ipclkport_clk", "mux_clkcmu_embedded_g3d_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info g3d_cmu_info __initconst = {
	.pll_clks	= g3d_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(g3d_pll_clks),
	.mux_clks	= g3d_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(g3d_mux_clks),
	.div_clks	= g3d_div_clks,
	.nr_div_clks	= ARRAY_SIZE(g3d_div_clks),
	.gate_clks	= g3d_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(g3d_gate_clks),
	.fixed_clks	= g3d_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(g3d_fixed_clks),
	.nr_clk_ids	= CLKS_NR_G3D,
};

/* ---- CMU_ISPHQ (0x16600000) ---------------------------------------- */
#define CLKS_NR_ISPHQ	(CLK_GOUT_ISPHQ_SYSMMU_QCH + 1)
#define QCH_CON_ISPHQ_ISPHQ	0x3020
#define QCH_CON_ISPHQ_ISPHQ_C2COM	0x3024
#define QCH_CON_ISPHQ_SYSMMU	0x3030

PNAME(mux_clkcmu_isphq_bus_user_p) = { "oscclk", "clkcmu_isphq_bus" };

static const struct samsung_mux_clock isphq_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_ISPHQ_BUS_USER, "mux_clkcmu_isphq_bus_user", mux_clkcmu_isphq_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock isphq_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_ISPHQ_BUSP, "div_clk_isphq_busp", "mux_clkcmu_isphq_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock isphq_gate_clks[] __initconst = {
	GATE(0, "gout_isphq_isphq_qch_ignore", "mux_clkcmu_isphq_bus_user",
	     QCH_CON_ISPHQ_ISPHQ, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isphq_isphq_qch_mode", "gout_isphq_isphq_qch_ignore",
	     QCH_CON_ISPHQ_ISPHQ, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPHQ_ISPHQ_QCH, "gout_isphq_isphq_qch", "gout_isphq_isphq_qch_mode",
	     QCH_CON_ISPHQ_ISPHQ, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isphq_isphq_c2com_qch_ignore", "mux_clkcmu_isphq_bus_user",
	     QCH_CON_ISPHQ_ISPHQ_C2COM, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isphq_isphq_c2com_qch_mode", "gout_isphq_isphq_c2com_qch_ignore",
	     QCH_CON_ISPHQ_ISPHQ_C2COM, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPHQ_ISPHQ_C2COM_QCH, "gout_isphq_isphq_c2com_qch", "gout_isphq_isphq_c2com_qch_mode",
	     QCH_CON_ISPHQ_ISPHQ_C2COM, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isphq_sysmmu_qch_ignore", "mux_clkcmu_isphq_bus_user",
	     QCH_CON_ISPHQ_SYSMMU, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isphq_sysmmu_qch_mode", "gout_isphq_sysmmu_qch_ignore",
	     QCH_CON_ISPHQ_SYSMMU, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPHQ_SYSMMU_QCH, "gout_isphq_sysmmu_qch", "gout_isphq_sysmmu_qch_mode",
	     QCH_CON_ISPHQ_SYSMMU, 1, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info isphq_cmu_info __initconst = {
	.mux_clks	= isphq_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(isphq_mux_clks),
	.div_clks	= isphq_div_clks,
	.nr_div_clks	= ARRAY_SIZE(isphq_div_clks),
	.gate_clks	= isphq_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(isphq_gate_clks),
	.nr_clk_ids	= CLKS_NR_ISPHQ,
};

/* ---- CMU_ISPLP (0x16400000) ---------------------------------------- */
#define CLKS_NR_ISPLP	(CLK_GOUT_ISPLP_SYSMMU1_QCH + 1)
#define QCH_CON_ISPLP_MC_SCALER	0x3038
#define QCH_CON_ISPLP_ISPLP	0x3030
#define QCH_CON_ISPLP_VRA	0x3064
#define QCH_CON_ISPLP_GDC	0x302c
#define QCH_CON_ISPLP_ISPLP_C2	0x3034
#define QCH_CON_ISPLP_SYSMMU0	0x305c
#define QCH_CON_ISPLP_SYSMMU1	0x3060

PNAME(mux_clkcmu_isplp_bus_user_p) = { "oscclk", "clkcmu_isplp_bus" };
PNAME(mux_clkcmu_isplp_vra_user_p) = { "oscclk", "clkcmu_isplp_vra" };
PNAME(mux_clkcmu_isplp_gdc_user_p) = { "oscclk", "clkcmu_isplp_gdc" };

static const struct samsung_mux_clock isplp_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_ISPLP_BUS_USER, "mux_clkcmu_isplp_bus_user", mux_clkcmu_isplp_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_ISPLP_VRA_USER, "mux_clkcmu_isplp_vra_user", mux_clkcmu_isplp_vra_user_p, 0x0140, 4, 1),
	MUX(CLK_MUX_CLKCMU_ISPLP_GDC_USER, "mux_clkcmu_isplp_gdc_user", mux_clkcmu_isplp_gdc_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock isplp_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_ISPLP_BUSP, "div_clk_isplp_busp", "mux_clkcmu_isplp_bus_user", 0x1800, 0, 3),
};

static const struct samsung_gate_clock isplp_gate_clks[] __initconst = {
	GATE(0, "gout_isplp_mc_scaler_qch_ignore", "mux_clkcmu_isplp_bus_user",
	     QCH_CON_ISPLP_MC_SCALER, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_mc_scaler_qch_mode", "gout_isplp_mc_scaler_qch_ignore",
	     QCH_CON_ISPLP_MC_SCALER, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_MC_SCALER_QCH, "gout_isplp_mc_scaler_qch", "gout_isplp_mc_scaler_qch_mode",
	     QCH_CON_ISPLP_MC_SCALER, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_isplp_qch_ignore", "mux_clkcmu_isplp_bus_user",
	     QCH_CON_ISPLP_ISPLP, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_isplp_qch_mode", "gout_isplp_isplp_qch_ignore",
	     QCH_CON_ISPLP_ISPLP, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_ISPLP_QCH, "gout_isplp_isplp_qch", "gout_isplp_isplp_qch_mode",
	     QCH_CON_ISPLP_ISPLP, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_vra_qch_ignore", "mux_clkcmu_isplp_vra_user",
	     QCH_CON_ISPLP_VRA, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_vra_qch_mode", "gout_isplp_vra_qch_ignore",
	     QCH_CON_ISPLP_VRA, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_VRA_QCH, "gout_isplp_vra_qch", "gout_isplp_vra_qch_mode",
	     QCH_CON_ISPLP_VRA, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_gdc_qch_ignore", "mux_clkcmu_isplp_gdc_user",
	     QCH_CON_ISPLP_GDC, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_gdc_qch_mode", "gout_isplp_gdc_qch_ignore",
	     QCH_CON_ISPLP_GDC, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_GDC_QCH, "gout_isplp_gdc_qch", "gout_isplp_gdc_qch_mode",
	     QCH_CON_ISPLP_GDC, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_isplp_c2_qch_ignore", "mux_clkcmu_isplp_bus_user",
	     QCH_CON_ISPLP_ISPLP_C2, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_isplp_c2_qch_mode", "gout_isplp_isplp_c2_qch_ignore",
	     QCH_CON_ISPLP_ISPLP_C2, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_ISPLP_C2_QCH, "gout_isplp_isplp_c2_qch", "gout_isplp_isplp_c2_qch_mode",
	     QCH_CON_ISPLP_ISPLP_C2, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_sysmmu0_qch_ignore", "mux_clkcmu_isplp_bus_user",
	     QCH_CON_ISPLP_SYSMMU0, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_sysmmu0_qch_mode", "gout_isplp_sysmmu0_qch_ignore",
	     QCH_CON_ISPLP_SYSMMU0, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_SYSMMU0_QCH, "gout_isplp_sysmmu0_qch", "gout_isplp_sysmmu0_qch_mode",
	     QCH_CON_ISPLP_SYSMMU0, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_sysmmu1_qch_ignore", "mux_clkcmu_isplp_bus_user",
	     QCH_CON_ISPLP_SYSMMU1, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isplp_sysmmu1_qch_mode", "gout_isplp_sysmmu1_qch_ignore",
	     QCH_CON_ISPLP_SYSMMU1, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPLP_SYSMMU1_QCH, "gout_isplp_sysmmu1_qch", "gout_isplp_sysmmu1_qch_mode",
	     QCH_CON_ISPLP_SYSMMU1, 1, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info isplp_cmu_info __initconst = {
	.mux_clks	= isplp_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(isplp_mux_clks),
	.div_clks	= isplp_div_clks,
	.nr_div_clks	= ARRAY_SIZE(isplp_div_clks),
	.gate_clks	= isplp_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(isplp_gate_clks),
	.nr_clk_ids	= CLKS_NR_ISPLP,
};

/* ---- CMU_ISPPRE (0x16200000) ---------------------------------------- */
#define CLKS_NR_ISPPRE	(CLK_GOUT_ISPPRE_PDP_CORE1_QCH + 1)
#define QCH_CON_ISPPRE_CSIS0	0x3020
#define QCH_CON_ISPPRE_CSIS1	0x3024
#define QCH_CON_ISPPRE_CSIS2	0x3028
#define QCH_CON_ISPPRE_CSIS3	0x302c
#define QCH_CON_ISPPRE_PDP_DMA	0x3038
#define QCH_CON_ISPPRE_SYSMMU	0x305c
#define QCH_CON_ISPPRE_3AA	0x3018
#define QCH_CON_ISPPRE_3AAM	0x301c
#define QCH_CON_ISPPRE_PDP_CORE0	0x3030
#define QCH_CON_ISPPRE_PDP_CORE1	0x3034

PNAME(mux_clkcmu_isppre_bus_user_p) = { "oscclk", "clkcmu_isppre_bus" };

static const struct samsung_mux_clock isppre_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_ISPPRE_BUS_USER, "mux_clkcmu_isppre_bus_user", mux_clkcmu_isppre_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock isppre_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_ISPPRE_BUSP, "div_clk_isppre_busp", "mux_clkcmu_isppre_bus_user", 0x1804, 0, 3),
};

static const struct samsung_gate_clock isppre_gate_clks[] __initconst = {
	GATE(0, "gout_isppre_csis0_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_CSIS0, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis0_qch_mode", "gout_isppre_csis0_qch_ignore",
	     QCH_CON_ISPPRE_CSIS0, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_CSIS0_QCH, "gout_isppre_csis0_qch", "gout_isppre_csis0_qch_mode",
	     QCH_CON_ISPPRE_CSIS0, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis1_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_CSIS1, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis1_qch_mode", "gout_isppre_csis1_qch_ignore",
	     QCH_CON_ISPPRE_CSIS1, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_CSIS1_QCH, "gout_isppre_csis1_qch", "gout_isppre_csis1_qch_mode",
	     QCH_CON_ISPPRE_CSIS1, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis2_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_CSIS2, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis2_qch_mode", "gout_isppre_csis2_qch_ignore",
	     QCH_CON_ISPPRE_CSIS2, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_CSIS2_QCH, "gout_isppre_csis2_qch", "gout_isppre_csis2_qch_mode",
	     QCH_CON_ISPPRE_CSIS2, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis3_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_CSIS3, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_csis3_qch_mode", "gout_isppre_csis3_qch_ignore",
	     QCH_CON_ISPPRE_CSIS3, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_CSIS3_QCH, "gout_isppre_csis3_qch", "gout_isppre_csis3_qch_mode",
	     QCH_CON_ISPPRE_CSIS3, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_dma_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_PDP_DMA, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_dma_qch_mode", "gout_isppre_pdp_dma_qch_ignore",
	     QCH_CON_ISPPRE_PDP_DMA, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_PDP_DMA_QCH, "gout_isppre_pdp_dma_qch", "gout_isppre_pdp_dma_qch_mode",
	     QCH_CON_ISPPRE_PDP_DMA, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_sysmmu_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_SYSMMU, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_sysmmu_qch_mode", "gout_isppre_sysmmu_qch_ignore",
	     QCH_CON_ISPPRE_SYSMMU, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_SYSMMU_QCH, "gout_isppre_sysmmu_qch", "gout_isppre_sysmmu_qch_mode",
	     QCH_CON_ISPPRE_SYSMMU, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_3aa_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_3AA, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_3aa_qch_mode", "gout_isppre_3aa_qch_ignore",
	     QCH_CON_ISPPRE_3AA, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_3AA_QCH, "gout_isppre_3aa_qch", "gout_isppre_3aa_qch_mode",
	     QCH_CON_ISPPRE_3AA, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_3aam_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_3AAM, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_3aam_qch_mode", "gout_isppre_3aam_qch_ignore",
	     QCH_CON_ISPPRE_3AAM, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_3AAM_QCH, "gout_isppre_3aam_qch", "gout_isppre_3aam_qch_mode",
	     QCH_CON_ISPPRE_3AAM, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_core0_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_PDP_CORE0, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_core0_qch_mode", "gout_isppre_pdp_core0_qch_ignore",
	     QCH_CON_ISPPRE_PDP_CORE0, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_PDP_CORE0_QCH, "gout_isppre_pdp_core0_qch", "gout_isppre_pdp_core0_qch_mode",
	     QCH_CON_ISPPRE_PDP_CORE0, 1, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_core1_qch_ignore", "mux_clkcmu_isppre_bus_user",
	     QCH_CON_ISPPRE_PDP_CORE1, 2, CLK_IGNORE_UNUSED, 0),
	GATE(0, "gout_isppre_pdp_core1_qch_mode", "gout_isppre_pdp_core1_qch_ignore",
	     QCH_CON_ISPPRE_PDP_CORE1, 0, CLK_IGNORE_UNUSED, CLK_GATE_SET_TO_DISABLE),
	GATE(CLK_GOUT_ISPPRE_PDP_CORE1_QCH, "gout_isppre_pdp_core1_qch", "gout_isppre_pdp_core1_qch_mode",
	     QCH_CON_ISPPRE_PDP_CORE1, 1, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info isppre_cmu_info __initconst = {
	.mux_clks	= isppre_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(isppre_mux_clks),
	.div_clks	= isppre_div_clks,
	.nr_div_clks	= ARRAY_SIZE(isppre_div_clks),
	.gate_clks	= isppre_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(isppre_gate_clks),
	.nr_clk_ids	= CLKS_NR_ISPPRE,
};

/* ---- CMU_IVA (0x17000000) ---------------------------------------- */
#define CLKS_NR_IVA	(20 + 1)

PNAME(mux_clkcmu_iva_bus_user_p) = { "oscclk", "clkcmu_iva_bus" };

static const struct samsung_mux_clock iva_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_IVA_BUS_USER, "mux_clkcmu_iva_bus_user", mux_clkcmu_iva_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock iva_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_IVA_BUSP, "div_clk_iva_busp", "mux_clkcmu_iva_bus_user", 0x1800, 0, 3),
	DIV(CLK_DIV_CLK_IVA_DEBUG, "div_clk_iva_debug", "mux_clkcmu_iva_bus_user", 0x1804, 0, 4),
};

static const struct samsung_gate_clock iva_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_IVA_UID_IVA_CMU_IVA_IPCLKPORT_PCLK, "clk_blk_iva_uid_iva_cmu_iva_ipclkport_pclk", "div_clk_iva_busp",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_LHM_AXI_P_IVA_IPCLKPORT_I_CLK, "gout_blk_iva_uid_lhm_axi_p_iva_ipclkport_i_clk", "div_clk_iva_busp",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_BTM_IVA_IPCLKPORT_I_PCLK, "gout_blk_iva_uid_btm_iva_ipclkport_i_pclk", "div_clk_iva_busp",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_PPMU_IVA_IPCLKPORT_PCLK, "gout_blk_iva_uid_ppmu_iva_ipclkport_pclk", "div_clk_iva_busp",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_XIU_P_IVA_IPCLKPORT_ACLK, "gout_blk_iva_uid_xiu_p_iva_ipclkport_aclk", "div_clk_iva_busp",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_AD_APB_IVA0_IPCLKPORT_PCLKS, "gout_blk_iva_uid_ad_apb_iva0_ipclkport_pclks", "div_clk_iva_busp",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_AXI2APB_2M_IVA_IPCLKPORT_ACLK, "gout_blk_iva_uid_axi2apb_2m_iva_ipclkport_aclk", "div_clk_iva_busp",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_AXI2APB_IVA_IPCLKPORT_ACLK, "gout_blk_iva_uid_axi2apb_iva_ipclkport_aclk", "div_clk_iva_busp",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_SYSREG_IVA_IPCLKPORT_PCLK, "gout_blk_iva_uid_sysreg_iva_ipclkport_pclk", "div_clk_iva_busp",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_RSTNSYNC_CLK_IVA_BUSP_IPCLKPORT_CLK, "gout_blk_iva_uid_rstnsync_clk_iva_busp_ipclkport_clk", "div_clk_iva_busp",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_ADM_DAP_IVA_IPCLKPORT_DAPCLKM, "gout_blk_iva_uid_adm_dap_iva_ipclkport_dapclkm", "div_clk_iva_debug",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_RSTNSYNC_CLK_IVA_DEBUG_IPCLKPORT_CLK, "gout_blk_iva_uid_rstnsync_clk_iva_debug_ipclkport_clk", "div_clk_iva_debug",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_AD_APB_IVA1_IPCLKPORT_PCLKS, "gout_blk_iva_uid_ad_apb_iva1_ipclkport_pclks", "div_clk_iva_busp",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_AD_APB_IVA2_IPCLKPORT_PCLKS, "gout_blk_iva_uid_ad_apb_iva2_ipclkport_pclks", "div_clk_iva_busp",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_PGEN_LITE_IVA_IPCLKPORT_CLK, "gout_blk_iva_uid_pgen_lite_iva_ipclkport_clk", "div_clk_iva_busp",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_TREX_RB_IVA_IPCLKPORT_PCLK, "gout_blk_iva_uid_trex_rb_iva_ipclkport_pclk", "div_clk_iva_busp",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_IVA_UID_IVA_IPCLKPORT_DAP_CLK, "gout_blk_iva_uid_iva_ipclkport_dap_clk", "div_clk_iva_debug",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info iva_cmu_info __initconst = {
	.mux_clks	= iva_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(iva_mux_clks),
	.div_clks	= iva_div_clks,
	.nr_div_clks	= ARRAY_SIZE(iva_div_clks),
	.gate_clks	= iva_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(iva_gate_clks),
	.nr_clk_ids	= CLKS_NR_IVA,
};

/* ---- CMU_MFC (0x17800000) ---------------------------------------- */
#define CLKS_NR_MFC	(3 + 1)

PNAME(mux_clkcmu_mfc_bus_user_p) = { "oscclk", "clkcmu_mfc_bus" };
PNAME(mux_clkcmu_mfc_wfd_user_p) = { "oscclk", "clkcmu_mfc_wfd" };

static const struct samsung_mux_clock mfc_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_MFC_BUS_USER, "mux_clkcmu_mfc_bus_user", mux_clkcmu_mfc_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_MFC_WFD_USER, "mux_clkcmu_mfc_wfd_user", mux_clkcmu_mfc_wfd_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock mfc_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_MFC_BUSP, "div_clk_mfc_busp", "mux_clkcmu_mfc_bus_user", 0x1804, 0, 3),
};

static const struct samsung_cmu_info mfc_cmu_info __initconst = {
	.mux_clks	= mfc_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(mfc_mux_clks),
	.div_clks	= mfc_div_clks,
	.nr_div_clks	= ARRAY_SIZE(mfc_div_clks),
	.nr_clk_ids	= CLKS_NR_MFC,
};

/* ---- CMU_MIF (0x1b800000) ---------------------------------------- */
#define CLKS_NR_MIF	(7 + 1)

static const struct samsung_pll_clock mif_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_MIF, "pll_mif", "oscclk",
	    0x0000, 0x0120, NULL),
};

PNAME(clkmux_mif_ddrphy2x_p) = { "pll_mif", "clkcmu_mif_switch" };
PNAME(mux_mif_cmuref_p) = { "oscclk", "mux_clkcmu_mif_busp_user" };
PNAME(mux_clkcmu_mif_busp_user_p) = { "oscclk", "clkcmu_mif_busp" };

static const struct samsung_mux_clock mif_mux_clks[] __initconst = {
	MUX(CLK_CLKMUX_MIF_DDRPHY2X, "clkmux_mif_ddrphy2x", clkmux_mif_ddrphy2x_p, 0x1000, 0, 1),
	MUX(CLK_MUX_MIF_CMUREF, "mux_mif_cmuref", mux_mif_cmuref_p, 0x1004, 0, 1),
	MUX(CLK_MUX_CLKCMU_MIF_BUSP_USER, "mux_clkcmu_mif_busp_user", mux_clkcmu_mif_busp_user_p, 0x0100, 4, 1),
};

static const struct samsung_div_clock mif_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_MIF_PRE, "div_clk_mif_pre", "clkcmu_mif_switch", 0x1810, 0, 3),
};

static const struct samsung_fixed_factor_clock mif_fixed_factor_clks[] __initconst = {
	FFACTOR(CLK_CLK_MIF_BUSD, "clk_mif_busd", "clkmux_mif_ddrphy2x", 1, 4, 0),
};

static const struct samsung_gate_clock mif_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_MIF_UID_HPM_MIF_IPCLKPORT_HPM_TARGETCLK_C, "clk_blk_mif_uid_hpm_mif_ipclkport_hpm_targetclk_c", "clkcmu_hpm",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info mif_cmu_info __initconst = {
	.pll_clks	= mif_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(mif_pll_clks),
	.mux_clks	= mif_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(mif_mux_clks),
	.div_clks	= mif_div_clks,
	.nr_div_clks	= ARRAY_SIZE(mif_div_clks),
	.gate_clks	= mif_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(mif_gate_clks),
	.fixed_factor_clks	= mif_fixed_factor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(mif_fixed_factor_clks),
	.nr_clk_ids	= CLKS_NR_MIF,
};

/* ---- CMU_PERIC0 (0x10400000) ---------------------------------------- */
#define CLKS_NR_PERIC0	(90 + 1)

PNAME(mux_clkcmu_peric0_bus_user_p) = { "oscclk", "clkcmu_peric0_bus" };
PNAME(mux_clkcmu_peric0_ip_user_p) = { "oscclk", "clkcmu_peric0_ip" };

static const struct samsung_mux_clock peric0_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_PERIC0_BUS_USER, "mux_clkcmu_peric0_bus_user", mux_clkcmu_peric0_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_PERIC0_IP_USER, "mux_clkcmu_peric0_ip_user", mux_clkcmu_peric0_ip_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock peric0_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_PERIC0_USI00_USI, "div_clk_peric0_usi00_usi", "gate_clk_peric0_usi00_usi", 0x1804, 0, 7),
	DIV(CLK_DIV_CLK_PERIC0_USI01_USI, "div_clk_peric0_usi01_usi", "gate_clk_peric0_usi01_usi", 0x1808, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI02_USI, "div_clk_peric0_usi02_usi", "gate_clk_peric0_usi02_usi", 0x180c, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI03_USI, "div_clk_peric0_usi03_usi", "gate_clk_peric0_usi03_usi", 0x1810, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI04_USI, "div_clk_peric0_usi04_usi", "gate_clk_peric0_usi04_usi", 0x1814, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI05_USI, "div_clk_peric0_usi05_usi", "gate_clk_peric0_usi05_usi", 0x1818, 0, 7),
	DIV(CLK_DIV_CLK_PERIC0_USI_I2C, "div_clk_peric0_usi_i2c", "gate_clk_peric0_usi_i2c", 0x1828, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_UART_DBG, "div_clk_peric0_uart_dbg", "gate_clk_peric0_uart_dbg", 0x1800, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI12_USI, "div_clk_peric0_usi12_usi", "gate_clk_peric0_usi12_usi", 0x181c, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI13_USI, "div_clk_peric0_usi13_usi", "gate_clk_peric0_usi13_usi", 0x1820, 0, 4),
	DIV(CLK_DIV_CLK_PERIC0_USI14_USI, "div_clk_peric0_usi14_usi", "gate_clk_peric0_usi14_usi", 0x1824, 0, 4),
};

static const struct samsung_gate_clock peric0_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_PERIC0_UID_GPIO_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_gpio_peric0_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	/* The PWM timers count the 26 MHz oscillator, not the bus clock. */
	GATE(CLK_GOUT_BLK_PERIC0_UID_PWM_IPCLKPORT_I_PCLK_S0, "gout_blk_peric0_uid_pwm_ipclkport_i_pclk_s0", "oscclk",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_SYSREG_PERIC0_IPCLKPORT_PCLK, "gout_blk_peric0_uid_sysreg_peric0_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI00_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi00_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI01_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi01_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20c0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI02_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi02_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20d0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI03_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi03_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20e0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_AXI2APB_PERIC0P0_IPCLKPORT_ACLK, "gout_blk_peric0_uid_axi2apb_peric0p0_ipclkport_aclk", "mux_clkcmu_peric0_bus_user",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC0_UID_PERIC0_CMU_PERIC0_IPCLKPORT_PCLK, "clk_blk_peric0_uid_peric0_cmu_peric0_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_BUSP_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_busp_ipclkport_clk", "mux_clkcmu_peric0_bus_user",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI04_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi04_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20f0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_AXI2APB_PERIC0P1_IPCLKPORT_ACLK, "gout_blk_peric0_uid_axi2apb_peric0p1_ipclkport_aclk", "mux_clkcmu_peric0_bus_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI05_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi05_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2100, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI00_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi00_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI01_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi01_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI02_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi02_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20c8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI03_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi03_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20d8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI04_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi04_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20e8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI05_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi05_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20f8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI00_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi00_usi_ipclkport_clk", "div_clk_peric0_usi00_usi",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI00_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi00_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI01_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi01_usi_ipclkport_clk", "div_clk_peric0_usi01_usi",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI02_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi02_usi_ipclkport_clk", "div_clk_peric0_usi02_usi",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI03_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi03_usi_ipclkport_clk", "div_clk_peric0_usi03_usi",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI04_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi04_usi_ipclkport_clk", "div_clk_peric0_usi04_usi",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI05_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi05_usi_ipclkport_clk", "div_clk_peric0_usi05_usi",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_UART_DBG_IPCLKPORT_PCLK, "gout_blk_peric0_uid_uart_dbg_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_UART_DBG_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_uart_dbg_ipclkport_clk", "div_clk_peric0_uart_dbg",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_XIU_P_PERIC0_IPCLKPORT_ACLK, "gout_blk_peric0_uid_xiu_p_peric0_ipclkport_aclk", "mux_clkcmu_peric0_bus_user",
	     0x2134, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI01_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi01_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI02_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi02_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI03_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi03_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI04_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi04_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI05_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi05_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_UART_DBG_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_uart_dbg_ipclkport_ipclk", "div_clk_peric0_uart_dbg",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI00_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi00_usi_ipclkport_ipclk", "div_clk_peric0_usi00_usi",
	     0x20ac, 21, CLK_IGNORE_UNUSED | CLK_SET_RATE_PARENT, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI01_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi01_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI01_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi01_usi_ipclkport_ipclk", "div_clk_peric0_usi01_usi",
	     0x20bc, 21, CLK_IGNORE_UNUSED | CLK_SET_RATE_PARENT, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI02_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi02_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI02_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi02_usi_ipclkport_ipclk", "div_clk_peric0_usi02_usi",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI03_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi03_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20d4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI03_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi03_usi_ipclkport_ipclk", "div_clk_peric0_usi03_usi",
	     0x20dc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI04_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi04_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20e4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI04_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi04_usi_ipclkport_ipclk", "div_clk_peric0_usi04_usi",
	     0x20ec, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI05_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi05_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20f4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI05_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi05_usi_ipclkport_ipclk", "div_clk_peric0_usi05_usi",
	     0x20fc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_LHM_AXI_P_PERIC0_IPCLKPORT_I_CLK, "gout_blk_peric0_uid_lhm_axi_p_peric0_ipclkport_i_clk", "mux_clkcmu_peric0_bus_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI00_USI, "gate_clk_peric0_usi00_usi", "mux_clkcmu_peric0_ip_user",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI01_USI, "gate_clk_peric0_usi01_usi", "mux_clkcmu_peric0_ip_user",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI02_USI, "gate_clk_peric0_usi02_usi", "mux_clkcmu_peric0_ip_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI03_USI, "gate_clk_peric0_usi03_usi", "mux_clkcmu_peric0_ip_user",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI04_USI, "gate_clk_peric0_usi04_usi", "mux_clkcmu_peric0_ip_user",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI05_USI, "gate_clk_peric0_usi05_usi", "mux_clkcmu_peric0_ip_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI_I2C, "gate_clk_peric0_usi_i2c", "mux_clkcmu_peric0_ip_user",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_UART_DBG, "gate_clk_peric0_uart_dbg", "mux_clkcmu_peric0_ip_user",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI00_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi00_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI12_USI, "gate_clk_peric0_usi12_usi", "mux_clkcmu_peric0_ip_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI13_USI, "gate_clk_peric0_usi13_usi", "mux_clkcmu_peric0_ip_user",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC0_USI14_USI, "gate_clk_peric0_usi14_usi", "mux_clkcmu_peric0_ip_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI12_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi12_usi_ipclkport_clk", "div_clk_peric0_usi12_usi",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI13_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi13_usi_ipclkport_clk", "div_clk_peric0_usi13_usi",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_USI_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi14_usi_ipclkport_clk", "div_clk_peric0_usi14_usi",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI12_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi12_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2110, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI12_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi12_usi_ipclkport_ipclk", "div_clk_peric0_usi12_usi",
	     0x210c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI12_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi12_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2108, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI12_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi12_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x2104, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI12_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi12_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI13_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi13_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_RSTNSYNC_CLK_PERIC0_USI14_I2C_IPCLKPORT_CLK, "gout_blk_peric0_uid_rstnsync_clk_peric0_usi14_i2c_ipclkport_clk", "div_clk_peric0_usi_i2c",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI13_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi13_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2118, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI13_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi13_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x2114, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI13_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi13_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2120, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI13_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi13_usi_ipclkport_ipclk", "div_clk_peric0_usi13_usi",
	     0x211c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi14_usi_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2130, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI14_USI_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi14_usi_ipclkport_ipclk", "div_clk_peric0_usi14_usi",
	     0x212c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI14_I2C_IPCLKPORT_PCLK, "gout_blk_peric0_uid_usi14_i2c_ipclkport_pclk", "mux_clkcmu_peric0_bus_user",
	     0x2128, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC0_UID_USI14_I2C_IPCLKPORT_IPCLK, "gout_blk_peric0_uid_usi14_i2c_ipclkport_ipclk", "div_clk_peric0_usi_i2c",
	     0x2124, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info peric0_cmu_info __initconst = {
	.mux_clks	= peric0_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(peric0_mux_clks),
	.div_clks	= peric0_div_clks,
	.nr_div_clks	= ARRAY_SIZE(peric0_div_clks),
	.gate_clks	= peric0_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(peric0_gate_clks),
	.nr_clk_ids	= CLKS_NR_PERIC0,
};

/* ---- CMU_PERIC1 (0x10800000) ---------------------------------------- */
#define CLKS_NR_PERIC1	(90 + 1)

PNAME(mux_clkcmu_peric1_bus_user_p) = { "oscclk", "clkcmu_peric1_bus" };
PNAME(mux_clkcmu_peric1_ip_user_p) = { "oscclk", "clkcmu_peric1_ip" };

static const struct samsung_mux_clock peric1_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLKCMU_PERIC1_BUS_USER, "mux_clkcmu_peric1_bus_user", mux_clkcmu_peric1_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_PERIC1_IP_USER, "mux_clkcmu_peric1_ip_user", mux_clkcmu_peric1_ip_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock peric1_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_PERIC1_UART_BT, "div_clk_peric1_uart_bt", "gate_clk_peric1_uart_bt", 0x1814, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI_I2C, "div_clk_peric1_usi_i2c", "gate_clk_peric1_usi_i2c", 0x1830, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI06_USI, "div_clk_peric1_usi06_usi", "gate_clk_peric1_usi06_usi", 0x1818, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI07_USI, "div_clk_peric1_usi07_usi", "gate_clk_peric1_usi07_usi", 0x181c, 0, 7),
	DIV(CLK_DIV_CLK_PERIC1_USI08_USI, "div_clk_peric1_usi08_usi", "gate_clk_peric1_usi08_usi", 0x1820, 0, 7),
	DIV(CLK_DIV_CLK_PERIC1_I2C_CAM0, "div_clk_peric1_i2c_cam0", "gate_clk_peric1_i2c_cam0", 0x1800, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_I2C_CAM1, "div_clk_peric1_i2c_cam1", "gate_clk_peric1_i2c_cam1", 0x1804, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_I2C_CAM2, "div_clk_peric1_i2c_cam2", "gate_clk_peric1_i2c_cam2", 0x1808, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_I2C_CAM3, "div_clk_peric1_i2c_cam3", "gate_clk_peric1_i2c_cam3", 0x180c, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_SPI_CAM0, "div_clk_peric1_spi_cam0", "gate_clk_peric1_spi_cam0", 0x1810, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI09_USI, "div_clk_peric1_usi09_usi", "gate_clk_peric1_usi09_usi", 0x1824, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI10_USI, "div_clk_peric1_usi10_usi", "gate_clk_peric1_usi10_usi", 0x1828, 0, 4),
	DIV(CLK_DIV_CLK_PERIC1_USI11_USI, "div_clk_peric1_usi11_usi", "gate_clk_peric1_usi11_usi", 0x182c, 0, 4),
};

static const struct samsung_gate_clock peric1_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_PERIC1_UID_AXI2APB_PERIC1P1_IPCLKPORT_ACLK, "gout_blk_peric1_uid_axi2apb_peric1p1_ipclkport_aclk", "mux_clkcmu_peric1_bus_user",
	     0x2058, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_GPIO_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_gpio_peric1_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x205c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_SYSREG_PERIC1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_sysreg_peric1_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20c0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_UART_BT_IPCLKPORT_PCLK, "gout_blk_peric1_uid_uart_bt_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20c8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM1_IPCLKPORT_PCLK, "gout_blk_peric1_uid_i2c_cam1_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x206c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM2_IPCLKPORT_PCLK, "gout_blk_peric1_uid_i2c_cam2_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2074, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM3_IPCLKPORT_PCLK, "gout_blk_peric1_uid_i2c_cam3_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI06_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi06_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20d8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI07_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi07_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20e8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI08_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi08_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20f8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM0_IPCLKPORT_PCLK, "gout_blk_peric1_uid_i2c_cam0_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2064, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_XIU_P_PERIC1_IPCLKPORT_ACLK, "gout_blk_peric1_uid_xiu_p_peric1_ipclkport_aclk", "mux_clkcmu_peric1_bus_user",
	     0x212c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_AXI2APB_PERIC1P0_IPCLKPORT_ACLK, "gout_blk_peric1_uid_axi2apb_peric1p0_ipclkport_aclk", "mux_clkcmu_peric1_bus_user",
	     0x2054, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_PERIC1_CMU_PERIC1_IPCLKPORT_PCLK, "clk_blk_peric1_uid_peric1_cmu_peric1_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_SPI_CAM0_IPCLKPORT_PCLK, "gout_blk_peric1_uid_spi_cam0_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20bc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI09_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi09_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2108, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI06_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi06_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20d0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_BUSP_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_busp_ipclkport_clk", "mux_clkcmu_peric1_bus_user",
	     0x2084, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi10_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2118, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI07_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi07_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20e0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI08_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi08_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x20f0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI09_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi09_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2100, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI10_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi10_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2110, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI06_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi06_usi_ipclkport_clk", "div_clk_peric1_usi06_usi",
	     0x208c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI07_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi07_usi_ipclkport_clk", "div_clk_peric1_usi07_usi",
	     0x2094, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI08_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi08_usi_ipclkport_clk", "div_clk_peric1_usi08_usi",
	     0x209c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI09_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi09_usi_ipclkport_clk", "div_clk_peric1_usi09_usi",
	     0x20a4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi10_usi_ipclkport_clk", "div_clk_peric1_usi10_usi",
	     0x20ac, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI06_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi06_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x2088, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_UART_BT_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_uart_bt_ipclkport_clk", "div_clk_peric1_uart_bt",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_SPI_CAM0_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_spi_cam0_ipclkport_clk", "div_clk_peric1_spi_cam0",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I2C_CAM0_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_i2c_cam0_ipclkport_clk", "div_clk_peric1_i2c_cam0",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I2C_CAM1_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_i2c_cam1_ipclkport_clk", "div_clk_peric1_i2c_cam1",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I2C_CAM2_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_i2c_cam2_ipclkport_clk", "div_clk_peric1_i2c_cam2",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_I2C_CAM3_IPCLKPORT_CLK, "clk_blk_peric1_uid_rstnsync_clk_peric1_i2c_cam3_ipclkport_clk", "div_clk_peric1_i2c_cam3",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI07_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi07_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x2090, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI08_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi08_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x2098, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI09_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi09_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x20a0, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI10_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi10_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x20a8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM0_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_i2c_cam0_ipclkport_ipclk", "div_clk_peric1_i2c_cam0",
	     0x2060, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM1_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_i2c_cam1_ipclkport_ipclk", "div_clk_peric1_i2c_cam1",
	     0x2068, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM2_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_i2c_cam2_ipclkport_ipclk", "div_clk_peric1_i2c_cam2",
	     0x2070, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_I2C_CAM3_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_i2c_cam3_ipclkport_ipclk", "div_clk_peric1_i2c_cam3",
	     0x2078, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_LHM_AXI_P_PERIC1_IPCLKPORT_I_CLK, "gout_blk_peric1_uid_lhm_axi_p_peric1_ipclkport_i_clk", "mux_clkcmu_peric1_bus_user",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_SPI_CAM0_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_spi_cam0_ipclkport_ipclk", "div_clk_peric1_spi_cam0",
	     0x20b8, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_UART_BT_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_uart_bt_ipclkport_ipclk", "div_clk_peric1_uart_bt",
	     0x20c4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI06_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi06_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x20cc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI06_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi06_usi_ipclkport_ipclk", "div_clk_peric1_usi06_usi",
	     0x20d4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI07_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi07_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x20dc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI07_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi07_usi_ipclkport_ipclk", "div_clk_peric1_usi07_usi",
	     0x20e4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI08_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi08_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x20ec, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI08_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi08_usi_ipclkport_ipclk", "div_clk_peric1_usi08_usi",
	     0x20f4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI09_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi09_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x20fc, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI09_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi09_usi_ipclkport_ipclk", "div_clk_peric1_usi09_usi",
	     0x2104, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI10_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi10_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x210c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI10_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi10_usi_ipclkport_ipclk", "div_clk_peric1_usi10_usi",
	     0x2114, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_UART_BT, "gate_clk_peric1_uart_bt", "mux_clkcmu_peric1_ip_user",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI_I2C, "gate_clk_peric1_usi_i2c", "mux_clkcmu_peric1_ip_user",
	     0x2050, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI06_USI, "gate_clk_peric1_usi06_usi", "mux_clkcmu_peric1_ip_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI07_USI, "gate_clk_peric1_usi07_usi", "mux_clkcmu_peric1_ip_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI08_USI, "gate_clk_peric1_usi08_usi", "mux_clkcmu_peric1_ip_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_I2C_CAM0, "gate_clk_peric1_i2c_cam0", "mux_clkcmu_peric1_ip_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_I2C_CAM1, "gate_clk_peric1_i2c_cam1", "mux_clkcmu_peric1_ip_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_I2C_CAM2, "gate_clk_peric1_i2c_cam2", "mux_clkcmu_peric1_ip_user",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_I2C_CAM3, "gate_clk_peric1_i2c_cam3", "mux_clkcmu_peric1_ip_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_SPI_CAM0, "gate_clk_peric1_spi_cam0", "mux_clkcmu_peric1_ip_user",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI09_USI, "gate_clk_peric1_usi09_usi", "mux_clkcmu_peric1_ip_user",
	     0x2044, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI10_USI, "gate_clk_peric1_usi10_usi", "mux_clkcmu_peric1_ip_user",
	     0x2048, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GATE_CLK_PERIC1_USI11_USI, "gate_clk_peric1_usi11_usi", "mux_clkcmu_peric1_ip_user",
	     0x204c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi11_usi_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2128, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI11_USI_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi11_usi_ipclkport_ipclk", "div_clk_peric1_usi11_usi",
	     0x2124, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI11_I2C_IPCLKPORT_PCLK, "gout_blk_peric1_uid_usi11_i2c_ipclkport_pclk", "mux_clkcmu_peric1_bus_user",
	     0x2120, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_USI11_I2C_IPCLKPORT_IPCLK, "gout_blk_peric1_uid_usi11_i2c_ipclkport_ipclk", "div_clk_peric1_usi_i2c",
	     0x211c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_USI_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi11_usi_ipclkport_clk", "div_clk_peric1_usi11_usi",
	     0x20b4, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIC1_UID_RSTNSYNC_CLK_PERIC1_USI11_I2C_IPCLKPORT_CLK, "gout_blk_peric1_uid_rstnsync_clk_peric1_usi11_i2c_ipclkport_clk", "div_clk_peric1_usi_i2c",
	     0x20b0, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info peric1_cmu_info __initconst = {
	.mux_clks	= peric1_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(peric1_mux_clks),
	.div_clks	= peric1_div_clks,
	.nr_div_clks	= ARRAY_SIZE(peric1_div_clks),
	.gate_clks	= peric1_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(peric1_gate_clks),
	.nr_clk_ids	= CLKS_NR_PERIC1,
};

/* ---- CMU_PERIS (0x10020000) ---------------------------------------- */
#define CLKS_NR_PERIS	(18 + 1)

PNAME(mux_clk_peris_gic_p) = { "mux_clkcmu_peris_bus_user", "oscclk" };
PNAME(mux_clkcmu_peris_bus_user_p) = { "oscclk", "clkcmu_peris_bus" };

static const struct samsung_mux_clock peris_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_PERIS_GIC, "mux_clk_peris_gic", mux_clk_peris_gic_p, 0x1000, 0, 5),
	MUX(CLK_MUX_CLKCMU_PERIS_BUS_USER, "mux_clkcmu_peris_bus_user", mux_clkcmu_peris_bus_user_p, 0x0100, 4, 1),
};

static const struct samsung_gate_clock peris_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_PERIS_UID_AXI2APB_PERISP_IPCLKPORT_ACLK, "gout_blk_peris_uid_axi2apb_perisp_ipclkport_aclk", "mux_clkcmu_peris_bus_user",
	     0x2010, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_XIU_P_PERIS_IPCLKPORT_ACLK, "gout_blk_peris_uid_xiu_p_peris_ipclkport_aclk", "mux_clkcmu_peris_bus_user",
	     0x2040, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_BUSIF_TMU_IPCLKPORT_PCLK, "gout_blk_peris_uid_busif_tmu_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2014, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_SYSREG_PERIS_IPCLKPORT_PCLK, "gout_blk_peris_uid_sysreg_peris_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2034, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_WDT_CLUSTER1_IPCLKPORT_PCLK, "gout_blk_peris_uid_wdt_cluster1_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x203c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_WDT_CLUSTER0_IPCLKPORT_PCLK, "gout_blk_peris_uid_wdt_cluster0_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_PERIS_UID_PERIS_CMU_PERIS_IPCLKPORT_PCLK, "clk_blk_peris_uid_peris_cmu_peris_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_BUSP_IPCLKPORT_CLK, "gout_blk_peris_uid_rstnsync_clk_peris_busp_ipclkport_clk", "mux_clkcmu_peris_bus_user",
	     0x202c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_RSTNSYNC_CLK_PERIS_GIC_IPCLKPORT_CLK, "gout_blk_peris_uid_rstnsync_clk_peris_gic_ipclkport_clk", "mux_clk_peris_gic",
	     0x2030, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_AD_AXI_P_PERIS_IPCLKPORT_ACLKS, "gout_blk_peris_uid_ad_axi_p_peris_ipclkport_aclks", "mux_clkcmu_peris_bus_user",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_AD_AXI_P_PERIS_IPCLKPORT_ACLKM, "gout_blk_peris_uid_ad_axi_p_peris_ipclkport_aclkm", "mux_clk_peris_gic",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_OTP_CON_BIRA_IPCLKPORT_PCLK, "gout_blk_peris_uid_otp_con_bira_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2024, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_GIC_IPCLKPORT_CLK, "gout_blk_peris_uid_gic_ipclkport_clk", "mux_clk_peris_gic",
	     0x2018, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_LHM_AXI_P_PERIS_IPCLKPORT_I_CLK, "gout_blk_peris_uid_lhm_axi_p_peris_ipclkport_i_clk", "mux_clkcmu_peris_bus_user",
	     0x201c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_MCT_IPCLKPORT_PCLK, "gout_blk_peris_uid_mct_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2020, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_PERIS_UID_OTP_CON_TOP_IPCLKPORT_PCLK, "gout_blk_peris_uid_otp_con_top_ipclkport_pclk", "mux_clkcmu_peris_bus_user",
	     0x2028, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info peris_cmu_info __initconst = {
	.mux_clks	= peris_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(peris_mux_clks),
	.gate_clks	= peris_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(peris_gate_clks),
	.nr_clk_ids	= CLKS_NR_PERIS,
};

static void __init exynos9810_cmu_peris_init(struct device_node *np)
{
	exynos_arm64_register_cmu(NULL, np, &peris_cmu_info);
}

/* Register CMU_PERIS early, as it's needed for MCT timer */
CLK_OF_DECLARE(exynos9810_cmu_peris, "samsung,exynos9810-cmu-peris",
	       exynos9810_cmu_peris_init);

/* ---- CMU_S2D (0x14400000) ---------------------------------------- */
#define CLKS_NR_S2D	(6 + 1)

static const struct samsung_pll_clock s2d_pll_clks[] __initconst = {
	PLL(pll_1017x, CLK_PLL_MIF_S2D, "pll_mif_s2d", "oscclk",
	    0x0000, 0x0100, NULL),
};

PNAME(clkcmu_mif_ddrphy2x_s2d_p) = { "pll_mif_s2d", "oscclk" };
PNAME(mux_clk_s2d_core_p) = { "oscclk", "clk_mif_busd_s2d" };

static const struct samsung_mux_clock s2d_mux_clks[] __initconst = {
	MUX(CLK_CLKCMU_MIF_DDRPHY2X_S2D, "clkcmu_mif_ddrphy2x_s2d", clkcmu_mif_ddrphy2x_s2d_p, 0x1000, 0, 1),
	MUX(CLK_MUX_CLK_S2D_CORE, "mux_clk_s2d_core", mux_clk_s2d_core_p, 0x1004, 0, 1),
};

static const struct samsung_fixed_factor_clock s2d_fixed_factor_clks[] __initconst = {
	FFACTOR(CLK_CLK_MIF_BUSD_S2D, "clk_mif_busd_s2d", "clkcmu_mif_ddrphy2x_s2d", 1, 4, 0),
};

static const struct samsung_gate_clock s2d_gate_clks[] __initconst = {
	GATE(CLK_CLK_BLK_S2D_UID_S2D_CMU_S2D_IPCLKPORT_PCLK, "clk_blk_s2d_uid_s2d_cmu_s2d_ipclkport_pclk", "mux_clk_s2d_core",
	     0x2004, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_S2D_UID_RSTNSYNC_CLK_S2D_CORE_IPCLKPORT_CLK, "gout_blk_s2d_uid_rstnsync_clk_s2d_core_ipclkport_clk", "mux_clk_s2d_core",
	     0x200c, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info s2d_cmu_info __initconst = {
	.pll_clks	= s2d_pll_clks,
	.nr_pll_clks	= ARRAY_SIZE(s2d_pll_clks),
	.mux_clks	= s2d_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(s2d_mux_clks),
	.gate_clks	= s2d_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(s2d_gate_clks),
	.fixed_factor_clks	= s2d_fixed_factor_clks,
	.nr_fixed_factor_clks	= ARRAY_SIZE(s2d_fixed_factor_clks),
	.nr_clk_ids	= CLKS_NR_S2D,
};

/* ---- CMU_VTS (0x13800000) ---------------------------------------- */
#define CLKS_NR_VTS	(14 + 1)

PNAME(mux_clk_vts_bus_p) = { "clk_rco_vts", "mux_clkcmu_vts_bus_user", "mux_clkcmu_vts_dll_user", "mux_clkcmu_vts_dll_user" };
PNAME(mux_clkcmu_vts_bus_user_p) = { "oscclk_rco_vts", "clkcmu_vts_bus" };
PNAME(mux_clkcmu_vts_dll_user_p) = { "oscclk_rco_vts", "clkcmu_apm_dll_vts" };

static const struct samsung_mux_clock vts_mux_clks[] __initconst = {
	MUX(CLK_MUX_CLK_VTS_BUS, "mux_clk_vts_bus", mux_clk_vts_bus_p, 0x1000, 0, 2),
	MUX(CLK_MUX_CLKCMU_VTS_BUS_USER, "mux_clkcmu_vts_bus_user", mux_clkcmu_vts_bus_user_p, 0x0100, 4, 1),
	MUX(CLK_MUX_CLKCMU_VTS_DLL_USER, "mux_clkcmu_vts_dll_user", mux_clkcmu_vts_dll_user_p, 0x0120, 4, 1),
};

static const struct samsung_div_clock vts_div_clks[] __initconst = {
	DIV(CLK_DIV_CLK_VTS_DMIC_IF, "div_clk_vts_dmic_if", "clk_rco_vts", 0x180c, 0, 6),
	DIV(CLK_DIV_CLK_VTS_DMIC, "div_clk_vts_dmic", "div_clk_vts_dmic_if", 0x1804, 0, 1),
	DIV(CLK_DIV_CLK_VTS_DMIC_DIV2, "div_clk_vts_dmic_div2", "div_clk_vts_dmic_if", 0x1808, 0, 1),
	DIV(CLK_DIV_CLK_VTS_BUS, "div_clk_vts_bus", "mux_clk_vts_bus", 0x1800, 0, 3),
};

static const struct samsung_fixed_rate_clock vts_fixed_clks[] __initconst = {
	FRATE(CLK_CLK_RCO_VTS, "clk_rco_vts", NULL, 0, 49152000),
	FRATE(CLK_OSCCLK_RCO_VTS, "oscclk_rco_vts", NULL, 0, 26000000),
};

static const struct samsung_gate_clock vts_gate_clks[] __initconst = {
	GATE(CLK_GOUT_BLK_VTS_UID_RSTNSYNC_CLK_VTS_DMIC_IF_IPCLKPORT_CLK, "gout_blk_vts_uid_rstnsync_clk_vts_dmic_if_ipclkport_clk", "div_clk_vts_dmic_if",
	     0x207c, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_VTS_UID_DMIC_IF_IPCLKPORT_DMIC_IF_CLK, "gout_blk_vts_uid_dmic_if_ipclkport_dmic_if_clk", "div_clk_vts_dmic_if",
	     0x2038, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_VTS_UID_DMIC_IF_IPCLKPORT_DMIC_IF_DIV2_CLK, "clk_blk_vts_uid_dmic_if_ipclkport_dmic_if_div2_clk", "div_clk_vts_dmic_div2",
	     0x2000, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_GOUT_BLK_VTS_UID_RSTNSYNC_CLK_VTS_DMIC_IPCLKPORT_CLK, "gout_blk_vts_uid_rstnsync_clk_vts_dmic_ipclkport_clk", "div_clk_vts_dmic_if",
	     0x2080, 21, CLK_IGNORE_UNUSED, 0),
	GATE(CLK_CLK_BLK_VTS_UID_U_DMIC_CLK_MUX_IPCLKPORT_D0, "clk_blk_vts_uid_u_dmic_clk_mux_ipclkport_d0", "div_clk_vts_dmic",
	     0x2008, 21, CLK_IGNORE_UNUSED, 0),
};

static const struct samsung_cmu_info vts_cmu_info __initconst = {
	.mux_clks	= vts_mux_clks,
	.nr_mux_clks	= ARRAY_SIZE(vts_mux_clks),
	.div_clks	= vts_div_clks,
	.nr_div_clks	= ARRAY_SIZE(vts_div_clks),
	.gate_clks	= vts_gate_clks,
	.nr_gate_clks	= ARRAY_SIZE(vts_gate_clks),
	.fixed_clks	= vts_fixed_clks,
	.nr_fixed_clks	= ARRAY_SIZE(vts_fixed_clks),
	.nr_clk_ids	= CLKS_NR_VTS,
};

static int __init exynos9810_cmu_probe(struct platform_device *pdev)
{
	const struct samsung_cmu_info *info;
	struct device *dev = &pdev->dev;

	/*
	 * A controller inside a gated power domain uses runtime PM, so that
	 * the clock core powers the block before it touches the registers.
	 */
	if (of_property_present(dev->of_node, "power-domains"))
		return exynos_arm64_register_cmu_pm(pdev, true);

	info = of_device_get_match_data(dev);
	exynos_arm64_register_cmu(dev, dev->of_node, info);

	return 0;
}

static const struct of_device_id exynos9810_cmu_of_match[] = {
	{ .compatible = "samsung,exynos9810-cmu-apm", .data = &apm_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-aud", .data = &aud_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-bus1", .data = &bus1_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-busc", .data = &busc_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-chub", .data = &chub_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-cmgp", .data = &cmgp_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-top", .data = &top_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-core", .data = &core_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-cpucl0", .data = &cpucl0_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-cpucl1", .data = &cpucl1_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dcf", .data = &dcf_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dcpost", .data = &dcpost_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dcrd", .data = &dcrd_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dpu", .data = &dpu_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dspm", .data = &dspm_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-dsps", .data = &dsps_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-fsys0", .data = &fsys0_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-fsys1", .data = &fsys1_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-g2d", .data = &g2d_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-g3d", .data = &g3d_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-isphq", .data = &isphq_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-isplp", .data = &isplp_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-isppre", .data = &isppre_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-iva", .data = &iva_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-mfc", .data = &mfc_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-mif", .data = &mif_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-peric0", .data = &peric0_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-peric1", .data = &peric1_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-s2d", .data = &s2d_cmu_info },
	{ .compatible = "samsung,exynos9810-cmu-vts", .data = &vts_cmu_info },
	{ }
};

static const struct dev_pm_ops exynos9810_cmu_pm_ops = {
	RUNTIME_PM_OPS(exynos_arm64_cmu_suspend, exynos_arm64_cmu_resume, NULL)
	LATE_SYSTEM_SLEEP_PM_OPS(pm_runtime_force_suspend, pm_runtime_force_resume)
};

static struct platform_driver exynos9810_cmu_driver __refdata = {
	.driver = {
		.name = "exynos9810-cmu",
		.of_match_table = exynos9810_cmu_of_match,
		.suppress_bind_attrs = true,
		.pm = pm_ptr(&exynos9810_cmu_pm_ops),
	},
	.probe = exynos9810_cmu_probe,
};

static int __init exynos9810_cmu_init(void)
{
	return platform_driver_register(&exynos9810_cmu_driver);
}
core_initcall(exynos9810_cmu_init);
