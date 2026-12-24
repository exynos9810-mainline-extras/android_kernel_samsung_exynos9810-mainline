// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * linux/drivers/media/platform/samsung/s5p-mfc/s5p_mfc_pm.c
 *
 * Copyright (c) 2010 Samsung Electronics Co., Ltd.
 *		http://www.samsung.com/
 */

#include <linux/clk.h>
#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>
#include <linux/soc/samsung/exynos9810-bts.h>
#include "s5p_mfc_common.h"
#include "s5p_mfc_debug.h"
#include "s5p_mfc_pm.h"

int s5p_mfc_init_pm(struct s5p_mfc_dev *dev)
{
	struct s5p_mfc_pm *pm = &dev->pm;
	int i;

	pm->num_clocks = dev->variant->num_clocks;
	pm->clk_names = dev->variant->clk_names;
	pm->device = &dev->plat_dev->dev;
	pm->clock_gate = NULL;

	/* clock control */
	for (i = 0; i < pm->num_clocks; i++) {
		pm->clocks[i] = devm_clk_get(pm->device, pm->clk_names[i]);
		if (IS_ERR(pm->clocks[i])) {
			/* additional clocks are optional */
			if (i && PTR_ERR(pm->clocks[i]) == -ENOENT) {
				pm->clocks[i] = NULL;
				continue;
			}
			mfc_err("Failed to get clock: %s\n",
				pm->clk_names[i]);
			return PTR_ERR(pm->clocks[i]);
		}
	}

	if (dev->variant->use_clock_gating)
		pm->clock_gate = pm->clocks[0];

	pm->mif = devm_clk_get_optional(pm->device, "mif");
	if (IS_ERR(pm->mif))
		return PTR_ERR(pm->mif);

	pm_runtime_enable(pm->device);
	return 0;
}

void s5p_mfc_final_pm(struct s5p_mfc_dev *dev)
{
	pm_runtime_disable(dev->pm.device);
}

int s5p_mfc_clock_on(struct s5p_mfc_dev *dev)
{
	return clk_enable(dev->pm.clock_gate);
}

void s5p_mfc_clock_off(struct s5p_mfc_dev *dev)
{
	clk_disable(dev->pm.clock_gate);
}

/*
 * The memory clock does not follow the load of the codec, which goes through
 * every picture several times over, and what else is writing to memory suffers
 * too: a camera feeding the encoder overflows. Ask for the frequency the vendor
 * driver asks for, by the number of macroblocks coded a second.
 */
static const struct {
	u32 mb_rate;
	unsigned long mif_hz;
} s5p_mfc_qos_table[] = {
	{ 1694860, 1794000000 },
	{ 1086358, 1352000000 },
	{  518600,  845000000 },
	{  253209,  546000000 },
};

void s5p_mfc_update_qos(struct s5p_mfc_dev *dev)
{
	unsigned long mif_hz = 0;
	u32 mb_rate = 0;
	bool encoding = false;
	int i, ret;

	if (!dev->pm.mif)
		return;

	for (i = 0; i < MFC_NUM_CONTEXTS; i++) {
		struct s5p_mfc_ctx *ctx = dev->ctx[i];
		u32 fps = 0;

		if (!ctx || !ctx->streaming_queues)
			continue;
		if (ctx->type == MFCINST_ENCODER &&
		    ctx->enc_params.rc_framerate_denom)
			fps = ctx->enc_params.rc_framerate_num /
			      ctx->enc_params.rc_framerate_denom;
		/* A decoder is not told the frame rate of its stream */
		if (!fps)
			fps = 60;
		if (ctx->type == MFCINST_ENCODER)
			encoding = true;
		mb_rate += DIV_ROUND_UP(ctx->img_width, 16) *
			   DIV_ROUND_UP(ctx->img_height, 16) * fps;
	}

	for (i = 0; i < ARRAY_SIZE(s5p_mfc_qos_table); i++) {
		if (mb_rate >= s5p_mfc_qos_table[i].mb_rate) {
			mif_hz = s5p_mfc_qos_table[i].mif_hz;
			break;
		}
	}

	if (encoding && mb_rate >= 1694860)
		exynos9810_bts_set_mfc(EXYNOS9810_BTS_MFC_UHD_ENC60);
	else if (mb_rate >= 2347751)
		exynos9810_bts_set_mfc(EXYNOS9810_BTS_MFC_UHD);
	else
		exynos9810_bts_set_mfc(EXYNOS9810_BTS_MFC_NORMAL);

	ret = clk_set_min_rate(dev->pm.mif, mif_hz);
	if (ret)
		dev_warn_ratelimited(&dev->plat_dev->dev,
				     "memory clock request failed: %d\n", ret);
}

void s5p_mfc_set_streaming(struct s5p_mfc_ctx *ctx, unsigned int type, bool on)
{
	u8 queue = BIT(V4L2_TYPE_IS_OUTPUT(type));

	if (on)
		ctx->streaming_queues |= queue;
	else
		ctx->streaming_queues &= ~queue;
	s5p_mfc_update_qos(ctx->dev);
}

int s5p_mfc_power_on(struct s5p_mfc_dev *dev)
{
	int i, ret = 0;

	ret = pm_runtime_resume_and_get(dev->pm.device);
	if (ret < 0)
		return ret;

	/* clock control */
	for (i = 0; i < dev->pm.num_clocks; i++) {
		ret = clk_prepare_enable(dev->pm.clocks[i]);
		if (ret < 0) {
			mfc_err("clock prepare failed for clock: %s\n",
				dev->pm.clk_names[i]);
			goto err;
		}
	}

	/* prepare for software clock gating */
	clk_disable(dev->pm.clock_gate);

	return 0;
err:
	while (--i >= 0)
		clk_disable_unprepare(dev->pm.clocks[i]);
	pm_runtime_put(dev->pm.device);
	return ret;
}

int s5p_mfc_power_off(struct s5p_mfc_dev *dev)
{
	int i;

	/* finish software clock gating */
	clk_enable(dev->pm.clock_gate);

	for (i = 0; i < dev->pm.num_clocks; i++)
		clk_disable_unprepare(dev->pm.clocks[i]);

	return pm_runtime_put_sync(dev->pm.device);
}

