// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos9810 bus traffic shaper: which bus masters get to memory first, and how
 * many requests each may have in flight. Without it they all compete equally,
 * and the ones that cannot wait, the camera and the display, lose frames as soon
 * as the video codec or the GPU is busy. The values are the vendor driver's
 * (drivers/bts in the 4.9 kernel).
 */

#include <linux/bitfield.h>
#include <linux/io.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/soc/samsung/exynos9810-bts.h>

/* a master's port on the bus, "TREX" */
#define TREX_CON			0x000
#define TREX_CON_TIMEOUT_EN		BIT(20)
#define TREX_CON_EN			BIT(0)
#define TREX_TIMEOUT			0x010
#define TREX_RCON			0x020
#define TREX_WCON			0x040
#define TREX_CON_BLOCK_EN		BIT(0)
#define TREX_CON_QOS_OVERRIDE		BIT(8)
#define TREX_CON_QOS			GENMASK(15, 12)
#define TREX_RBLOCK_UPPER		0x024
#define TREX_WBLOCK_UPPER		0x044
#define TREX_RBLOCK_UPPER_FULL		0x02c
#define TREX_WBLOCK_UPPER_FULL		0x04c
#define TREX_RBLOCK_UPPER_BUSY		0x030
#define TREX_WBLOCK_UPPER_BUSY		0x050
#define TREX_RBLOCK_UPPER_MAX		0x034
#define TREX_WBLOCK_UPPER_MAX		0x054
#define BTS_MAX_MO			0xffff

/* queues of the slave nodes towards memory */
#define SN_QMAX_THRESHOLD_R		0x050
#define SN_QMAX_THRESHOLD_W		0x054
#define SN_QMAX_R			0x18
#define SN_QMAX_W			0x6
#define SN_BUSC_M0			0x1b2000
#define SN_BUSC_STRIDE			0x10000
#define SN_BUSC_COUNT			4

/* memory controllers */
#define SMC_SCHEDCTL_BUNDLE_CTRL4	0x258
#define SMC_QBUSY_LOW			GENMASK(21, 16)
#define SMC_QBUSY_HIGH			GENMASK(29, 24)
#define SMC_QBUSY			4
#define SMC_COUNT			4

/* system cache interconnect: the GPU's ports */
#define SCI_CRPCONTROL01		0x1b0
#define SCI_CRPCONTROL02		0x1d8
#define SCI_CRP_IDQ			GENMASK(22, 20)
#define SCI_GPU_IDQ			3

enum bts_scenario {
	BTS_DEFAULT,
	/* in rising order of precedence, as the vendor driver has them */
	BTS_MFC_UHD,
	BTS_CAMERA,
	BTS_MFC_UHD_ENC60,
	BTS_SCENARIOS,
};

struct bts_qos {
	u8 priority;
	u16 rmo, wmo;		/* 0: no limit */
	u16 busy_rmo, busy_wmo;
	u16 max_rmo, max_wmo;
	bool timeout_en;
	u8 timeout_r, timeout_w;
};

struct bts_master {
	const char *name;
	u32 offset;
	bool modem;	/* the port is on its own, not among the others */
	struct bts_qos qos[BTS_SCENARIOS];	/* priority 0: not in it */
};

static const struct bts_master bts_masters[] = {
	{ "cp", 0, true, {
		[BTS_DEFAULT] = { .priority = 0xC, .timeout_r = 0x10, .timeout_w = 0x10, .timeout_en = true },
	} },
	{ "dpu0", 0x00000, false, {
		[BTS_DEFAULT] = { .priority = 0x8, .rmo = 0x40 },
		[BTS_CAMERA] = { .priority = 0x8, .rmo = 0x20 },
	} },
	{ "dpu1", 0x10000, false, {
		[BTS_DEFAULT] = { .priority = 0x8, .rmo = 0x40 },
		[BTS_CAMERA] = { .priority = 0x8, .rmo = 0x20 },
	} },
	{ "dpu2", 0x20000, false, {
		[BTS_DEFAULT] = { .priority = 0x8, .rmo = 0x40, .wmo = 0x20 },
		[BTS_CAMERA] = { .priority = 0x8, .rmo = 0x20, .wmo = 0x20 },
	} },
	{ "isppre", 0x30000, false, {
		[BTS_DEFAULT] = { .priority = 0xA, .rmo = 0x20, .wmo = 0x80, .timeout_r = 0x8, .timeout_w = 0x8, .timeout_en = true },
	} },
	{ "isplp0", 0x40000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0x6, .busy_wmo = 0x6, .max_rmo = 0x6, .max_wmo = 0x6 },
	} },
	{ "isplp1", 0x50000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0x6, .busy_wmo = 0x6, .max_rmo = 0x6, .max_wmo = 0x6 },
	} },
	{ "isphq", 0x60000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0xA, .wmo = 0xA, .busy_rmo = 0x4, .busy_wmo = 0x4, .max_rmo = 0x4, .max_wmo = 0x4 },
	} },
	{ "dcrd", 0x70000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "dcf", 0x80000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "iva", 0x90000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0xA, .busy_wmo = 0x6, .max_rmo = 0xA, .max_wmo = 0x6 },
	} },
	{ "dspm0", 0xa0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0x1, .busy_wmo = 0x1, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "dspm1", 0xb0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0x1, .busy_wmo = 0x1, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "dspm2", 0xc0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x10, .wmo = 0x10, .busy_rmo = 0x1, .busy_wmo = 0x1, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "mfc0", 0xd0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x9, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_MFC_UHD] = { .priority = 0x4, .rmo = 0x14, .wmo = 0x14, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_CAMERA] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x9, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_MFC_UHD_ENC60] = { .priority = 0x4, .rmo = 0x12, .wmo = 0x12, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
	} },
	{ "mfc1", 0xe0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x9, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_MFC_UHD] = { .priority = 0x4, .rmo = 0x14, .wmo = 0x14, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_CAMERA] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x9, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
		[BTS_MFC_UHD_ENC60] = { .priority = 0x4, .rmo = 0x12, .wmo = 0x12, .busy_rmo = 0x3, .busy_wmo = 0x3, .max_rmo = 0x3, .max_wmo = 0x3 },
	} },
	{ "g2d0", 0xf0000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x11, .wmo = 0x12, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
		[BTS_CAMERA] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x8, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "g2d1", 0x100000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x11, .wmo = 0x12, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
		[BTS_CAMERA] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x8, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "g2d2", 0x110000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x11, .wmo = 0x12, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
		[BTS_CAMERA] = { .priority = 0x4, .rmo = 0x8, .wmo = 0x8, .busy_rmo = 0x4, .busy_wmo = 0x5, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "fsys0", 0x130000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "fsys1", 0x140000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "bus1_d0", 0x150000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "sirex", 0x160000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "sbic", 0x170000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "pdma", 0x180000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "spdma", 0x190000, false, {
		[BTS_DEFAULT] = { .priority = 0x4, .rmo = 0x4, .wmo = 0x4, .max_rmo = 0x1, .max_wmo = 0x1 },
	} },
	{ "aud", 0x120000, false, {
		[BTS_DEFAULT] = { .priority = 0xA },
	} },
};

/* virtual channels (the display and the camera get one of their own) and limits */
static const struct {
	u16 reg;
	u32 val;
} bts_irps_init[] = {
	{ 0x000, 0x0b070000 },	/* SCI_CTRL */
	{ 0x050, 0x55016aaa },	/* VC_NUM0 */
	{ 0x054, 0xaaac1401 },	/* VC_NUM1 */
	{ 0x058, 0x40155016 },	/* VC_NUM2 */
	{ 0x05c, 0x000300c1 },	/* VC_NUM3 */
	{ 0x100, 0x10101010 },	/* TH_IMM_R_0 */
	{ 0x104, 0x00101010 },	/* TH_IMM_R_1 */
	{ 0x108, 0x00001000 },	/* TH_IMM_R_2 */
	{ 0x10c, 0x00000000 },	/* TH_IMM_R_3 */
	{ 0x110, 0x10101000 },	/* TH_IMM_R_4 */
	{ 0x114, 0x10101010 },	/* TH_IMM_R_5 */
	{ 0x118, 0x10101010 },	/* TH_IMM_R_6 */
	{ 0x11c, 0x10101010 },	/* TH_IMM_R_7 */
	{ 0x120, 0x10000010 },	/* TH_IMM_R_8 */
	{ 0x124, 0x00000000 },	/* TH_IMM_R_9 */
	{ 0x128, 0x10000000 },	/* TH_IMM_R_10 */
	{ 0x12c, 0x10101010 },	/* TH_IMM_R_11 */
	{ 0x130, 0x10101010 },	/* TH_IMM_R_12 */
	{ 0x134, 0x10101010 },	/* TH_IMM_R_13 */
	{ 0x138, 0x00000010 },	/* TH_IMM_R_14 */
	{ 0x180, 0x10101010 },	/* TH_IMM_W_0 */
	{ 0x184, 0x00101010 },	/* TH_IMM_W_1 */
	{ 0x188, 0x00001000 },	/* TH_IMM_W_2 */
	{ 0x18c, 0x00000000 },	/* TH_IMM_W_3 */
	{ 0x190, 0x10101000 },	/* TH_IMM_W_4 */
	{ 0x194, 0x10101010 },	/* TH_IMM_W_5 */
	{ 0x198, 0x10101010 },	/* TH_IMM_W_6 */
	{ 0x19c, 0x10101010 },	/* TH_IMM_W_7 */
	{ 0x1a0, 0x10000010 },	/* TH_IMM_W_8 */
	{ 0x1a4, 0x00000000 },	/* TH_IMM_W_9 */
	{ 0x1a8, 0x10000000 },	/* TH_IMM_W_10 */
	{ 0x1ac, 0x10101010 },	/* TH_IMM_W_11 */
	{ 0x1b0, 0x10101010 },	/* TH_IMM_W_12 */
	{ 0x1b4, 0x10101010 },	/* TH_IMM_W_13 */
	{ 0x1b8, 0x00000010 },	/* TH_IMM_W_14 */
	{ 0x200, 0x08080808 },	/* TH_HIGH_R_0 */
	{ 0x204, 0x00080808 },	/* TH_HIGH_R_1 */
	{ 0x208, 0x00000800 },	/* TH_HIGH_R_2 */
	{ 0x20c, 0x00000000 },	/* TH_HIGH_R_3 */
	{ 0x210, 0x08080800 },	/* TH_HIGH_R_4 */
	{ 0x214, 0x08080808 },	/* TH_HIGH_R_5 */
	{ 0x218, 0x08080808 },	/* TH_HIGH_R_6 */
	{ 0x21c, 0x08080808 },	/* TH_HIGH_R_7 */
	{ 0x220, 0x08000008 },	/* TH_HIGH_R_8 */
	{ 0x224, 0x00000000 },	/* TH_HIGH_R_9 */
	{ 0x228, 0x08000000 },	/* TH_HIGH_R_10 */
	{ 0x22c, 0x08080808 },	/* TH_HIGH_R_11 */
	{ 0x230, 0x08080808 },	/* TH_HIGH_R_12 */
	{ 0x234, 0x08080808 },	/* TH_HIGH_R_13 */
	{ 0x238, 0x00000008 },	/* TH_HIGH_R_14 */
	{ 0x280, 0x08080808 },	/* TH_HIGH_W_0 */
	{ 0x284, 0x00080808 },	/* TH_HIGH_W_1 */
	{ 0x288, 0x00000800 },	/* TH_HIGH_W_2 */
	{ 0x28c, 0x00000000 },	/* TH_HIGH_W_3 */
	{ 0x290, 0x08080800 },	/* TH_HIGH_W_4 */
	{ 0x294, 0x08080808 },	/* TH_HIGH_W_5 */
	{ 0x298, 0x08080808 },	/* TH_HIGH_W_6 */
	{ 0x29c, 0x08080808 },	/* TH_HIGH_W_7 */
	{ 0x2a0, 0x08000008 },	/* TH_HIGH_W_8 */
	{ 0x2a4, 0x00000000 },	/* TH_HIGH_W_9 */
	{ 0x2a8, 0x08000000 },	/* TH_HIGH_W_10 */
	{ 0x2ac, 0x08080808 },	/* TH_HIGH_W_11 */
	{ 0x2b0, 0x08080808 },	/* TH_HIGH_W_12 */
	{ 0x2b4, 0x08080808 },	/* TH_HIGH_W_13 */
	{ 0x2b8, 0x00000008 },	/* TH_HIGH_W_14 */
};

struct exynos9810_bts {
	void __iomem *trex;
	void __iomem *cp;
	void __iomem *sci;
	void __iomem *irps[2];
	void __iomem *smc[SMC_COUNT];
	struct mutex lock;
	bool camera;
	enum exynos9810_bts_mfc mfc;
};

static struct exynos9810_bts *exynos9810_bts;

static u32 bts_mo(u16 mo)
{
	return mo ? mo : BTS_MAX_MO;
}

static void bts_set_master(void __iomem *base, const struct bts_qos *qos)
{
	bool block = qos->max_rmo || qos->max_wmo || qos->busy_rmo || qos->busy_wmo;
	u32 con;

	writel(bts_mo(qos->rmo), base + TREX_RBLOCK_UPPER);
	writel(bts_mo(qos->wmo), base + TREX_WBLOCK_UPPER);
	writel(bts_mo(qos->max_rmo), base + TREX_RBLOCK_UPPER_MAX);
	writel(bts_mo(qos->max_wmo), base + TREX_WBLOCK_UPPER_MAX);
	writel(BTS_MAX_MO, base + TREX_RBLOCK_UPPER_FULL);
	writel(BTS_MAX_MO, base + TREX_WBLOCK_UPPER_FULL);
	writel(bts_mo(qos->busy_rmo), base + TREX_RBLOCK_UPPER_BUSY);
	writel(bts_mo(qos->busy_wmo), base + TREX_WBLOCK_UPPER_BUSY);

	if (qos->timeout_en)
		writel(qos->timeout_r | qos->timeout_w << 16, base + TREX_TIMEOUT);
	else
		writel(0xff | 0xff << 16, base + TREX_TIMEOUT);

	con = TREX_CON_QOS_OVERRIDE | FIELD_PREP(TREX_CON_QOS, qos->priority) |
	      (block ? TREX_CON_BLOCK_EN : 0);
	writel(con, base + TREX_RCON);
	writel(con, base + TREX_WCON);
	writel(TREX_CON_EN | (qos->timeout_en ? TREX_CON_TIMEOUT_EN : 0),
	       base + TREX_CON);
}

static void bts_apply_masters(struct exynos9810_bts *bts)
{
	bool on[BTS_SCENARIOS] = {
		[BTS_DEFAULT] = true,
		[BTS_MFC_UHD] = bts->mfc == EXYNOS9810_BTS_MFC_UHD,
		[BTS_CAMERA] = bts->camera,
		[BTS_MFC_UHD_ENC60] = bts->mfc == EXYNOS9810_BTS_MFC_UHD_ENC60,
	};
	int i, s;

	for (i = 0; i < ARRAY_SIZE(bts_masters); i++) {
		const struct bts_master *m = &bts_masters[i];

		for (s = BTS_SCENARIOS - 1; s > BTS_DEFAULT; s--)
			if (on[s] && m->qos[s].priority)
				break;
		bts_set_master((m->modem ? bts->cp : bts->trex) + m->offset,
			       &m->qos[s]);
	}
}

static void bts_init_hw(struct exynos9810_bts *bts)
{
	int i, j;
	u32 val;

	for (i = 0; i < SMC_COUNT; i++) {
		val = readl(bts->smc[i] + SMC_SCHEDCTL_BUNDLE_CTRL4);
		val &= ~(SMC_QBUSY_LOW | SMC_QBUSY_HIGH);
		val |= FIELD_PREP(SMC_QBUSY_LOW, SMC_QBUSY) |
		       FIELD_PREP(SMC_QBUSY_HIGH, SMC_QBUSY);
		writel(val, bts->smc[i] + SMC_SCHEDCTL_BUNDLE_CTRL4);
	}

	for (i = 0; i < ARRAY_SIZE(bts->irps); i++)
		for (j = 0; j < ARRAY_SIZE(bts_irps_init); j++)
			writel(bts_irps_init[j].val,
			       bts->irps[i] + bts_irps_init[j].reg);

	for (i = 0; i < SN_BUSC_COUNT; i++) {
		void __iomem *sn = bts->trex + SN_BUSC_M0 + i * SN_BUSC_STRIDE;

		writel(SN_QMAX_R, sn + SN_QMAX_THRESHOLD_R);
		writel(SN_QMAX_W, sn + SN_QMAX_THRESHOLD_W);
	}

	for (i = 0; i < 2; i++) {
		u32 reg = i ? SCI_CRPCONTROL02 : SCI_CRPCONTROL01;

		val = readl(bts->sci + reg) & ~SCI_CRP_IDQ;
		writel(val | FIELD_PREP(SCI_CRP_IDQ, SCI_GPU_IDQ), bts->sci + reg);
	}

	bts_apply_masters(bts);
}

/* The camera is powered: the display and G2D get to have fewer requests out */
void exynos9810_bts_set_camera(bool on)
{
	struct exynos9810_bts *bts = exynos9810_bts;

	if (!bts)
		return;

	guard(mutex)(&bts->lock);
	if (bts->camera != on) {
		bts->camera = on;
		bts_apply_masters(bts);
	}
}
EXPORT_SYMBOL_GPL(exynos9810_bts_set_camera);

/* The video codec is busy with more than it gets done with its usual limits */
void exynos9810_bts_set_mfc(enum exynos9810_bts_mfc mfc)
{
	struct exynos9810_bts *bts = exynos9810_bts;

	if (!bts)
		return;

	guard(mutex)(&bts->lock);
	if (bts->mfc != mfc) {
		bts->mfc = mfc;
		bts_apply_masters(bts);
	}
}
EXPORT_SYMBOL_GPL(exynos9810_bts_set_mfc);

static void __iomem *bts_ioremap(struct platform_device *pdev, const char *name)
{
	struct resource *res;

	/* not requested: these registers sit among other blocks' */
	res = platform_get_resource_byname(pdev, IORESOURCE_MEM, name);
	if (!res)
		return NULL;
	return devm_ioremap(&pdev->dev, res->start, resource_size(res));
}

static int exynos9810_bts_probe(struct platform_device *pdev)
{
	static const char * const irps[] = { "irps0", "irps1" };
	static const char * const smc[] = { "smc0", "smc1", "smc2", "smc3" };
	struct exynos9810_bts *bts;
	int i;

	bts = devm_kzalloc(&pdev->dev, sizeof(*bts), GFP_KERNEL);
	if (!bts)
		return -ENOMEM;

	bts->trex = bts_ioremap(pdev, "trex");
	bts->sci = bts_ioremap(pdev, "sci");
	bts->cp = bts_ioremap(pdev, "cp");
	if (!bts->trex || !bts->sci || !bts->cp)
		return -ENOMEM;
	for (i = 0; i < ARRAY_SIZE(irps); i++) {
		bts->irps[i] = bts_ioremap(pdev, irps[i]);
		if (!bts->irps[i])
			return -ENOMEM;
	}
	for (i = 0; i < SMC_COUNT; i++) {
		bts->smc[i] = bts_ioremap(pdev, smc[i]);
		if (!bts->smc[i])
			return -ENOMEM;
	}

	mutex_init(&bts->lock);
	bts_init_hw(bts);
	platform_set_drvdata(pdev, bts);
	exynos9810_bts = bts;
	dev_info(&pdev->dev, "priorities set for %zu bus masters\n",
		 ARRAY_SIZE(bts_masters));

	return 0;
}

/* The registers may not have kept their values over a sleep */
static int exynos9810_bts_resume(struct device *dev)
{
	struct exynos9810_bts *bts = dev_get_drvdata(dev);

	guard(mutex)(&bts->lock);
	bts_init_hw(bts);

	return 0;
}

static DEFINE_NOIRQ_DEV_PM_OPS(exynos9810_bts_pm_ops, NULL, exynos9810_bts_resume);

static const struct of_device_id exynos9810_bts_of_match[] = {
	{ .compatible = "samsung,exynos9810-bts" },
	{ }
};
MODULE_DEVICE_TABLE(of, exynos9810_bts_of_match);

static struct platform_driver exynos9810_bts_driver = {
	.probe = exynos9810_bts_probe,
	.driver = {
		.name = "exynos9810-bts",
		.of_match_table = exynos9810_bts_of_match,
		.pm = pm_sleep_ptr(&exynos9810_bts_pm_ops),
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(exynos9810_bts_driver);
