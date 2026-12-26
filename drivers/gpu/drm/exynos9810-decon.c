// SPDX-License-Identifier: GPL-2.0-only
/*
 * Exynos 9810 DECON-F and DPP G0 atomic scanout.
 *
 * The initial port takes over the command-mode DSIM and panel configuration
 * left by the bootloader. DECON owns the TE trigger, and DPP fetches the
 * primary framebuffer directly. Register definitions follow the Exynos 9810
 * Samsung DECON/DPP CAL headers.
 */

#include <linux/bitfield.h>
#include <linux/clk.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/io.h>
#include <linux/iommu.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_reserved_mem.h>
#include <linux/platform_device.h>
#include <linux/pm_runtime.h>

#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_connector.h>
#include <drm/drm_crtc.h>
#include <drm/drm_drv.h>
#include <drm/drm_fb_dma_helper.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem_dma_helper.h>
#include <drm/drm_gem_framebuffer_helper.h>
#include <drm/drm_managed.h>
#include <drm/drm_modeset_helper.h>
#include <drm/drm_print.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_simple_kms_helper.h>
#include <drm/drm_vblank.h>

#include "exynos9810-dsim-panel.h"

#define DECON_GLOBAL_CONTROL		0x0000
#define  DECON_CMD_MODE			BIT(8)
#define  DECON_IDLE			BIT(5)
#define  DECON_ENABLED			GENMASK(1, 0)
#define DECON_INTERRUPT_ENABLE		0x0040
#define  DECON_FRAME_DONE		BIT(13)
#define  DECON_FRAME_START		BIT(12)
#define  DECON_IRQ_ENABLE		BIT(0)
#define DECON_INTERRUPT_PENDING		0x004c
#define DECON_SHADOW_UPDATE		0x0060
#define  DECON_UPDATE_GLOBAL		BIT(31)
#define  DECON_UPDATE_WINDOW5		BIT(5)
#define DECON_OUTFIFO_DATA_ORDER	0x0130
#define  DECON_PIXEL_ORDER		GENMASK(6, 4)
#define DECON_TRIGGER_CONTROL		0x0070
#define  DECON_HW_TRIGGER_MASK		BIT(4)
#define  DECON_HW_TRIGGER_ENABLE	BIT(0)
#define DECON_CRC_DATA			0x0280
#define  DECON_CRC_DSIM0		GENMASK(15, 0)
#define DECON_CRC_CONTROL		0x028c
#define  DECON_CRC_COLOR		GENMASK(17, 16)
#define  DECON_CRC_START		BIT(0)

#define IDMA_IRQ			0x0004
#define  IDMA_CONFIG_ERROR		BIT(21)
#define  IDMA_READ_ERROR		BIT(19)
#define  IDMA_DEADLOCK			BIT(17)
#define  IDMA_ERRORS			(IDMA_CONFIG_ERROR | IDMA_READ_ERROR | IDMA_DEADLOCK)
#define IDMA_INPUT_CONTROL		0x0008
#define  IDMA_PIXEL_FORMAT		GENMASK(15, 11)
#define IDMA_SOURCE_SIZE		0x0010
#define  IDMA_SOURCE_WIDTH		GENMASK(15, 0)
#define  IDMA_SOURCE_HEIGHT		GENMASK(29, 16)
#define IDMA_SOURCE_OFFSET		0x0014
#define IDMA_IMAGE_SIZE			0x0018
#define IDMA_BASE_ADDRESS		0x0040

#define DSIM_INTSRC			0x0050
#define  DSIM_FIFO_OVERFLOW		BIT(27)
#define  DSIM_INVALID_SFR		BIT(23)
#define  DSIM_ABNORMAL_CMD		BIT(22)
#define  DSIM_UNDERRUN			BIT(19)
#define  DSIM_ERRORS			(DSIM_FIFO_OVERFLOW | DSIM_INVALID_SFR | \
					 DSIM_ABNORMAL_CMD | DSIM_UNDERRUN)

#define PANEL_WIDTH			1440
#define PANEL_HEIGHT			2960

struct exynos9810_decon {
	struct drm_device drm;
	struct drm_crtc crtc;
	struct drm_connector connector;
	void __iomem *decon;
	void __iomem *idma;
	void __iomem *dsim;
	struct exynos9810_panel *panel;
	/* Serialize TE gating and the pending flip against the frame-done IRQ. */
	spinlock_t lock;
	struct drm_pending_vblank_event *event;
	bool active;
	bool frame_start_irq;
	/* frame checksums for the debugfs crc interface */
	u32 crc;
	u32 next_addr, scan_addr;
	unsigned int errors;
	struct clk *fabric_clk[3];
};

/*
 * The display path (DPU -> DISP bus -> INT -> MIF -> DRAM) has no devfreq
 * consumer yet, so hold the stock display boot rates while the CRTC is on.
 * Rates are those S-Boot/the vendor kernel use for a 1440x2960 command-mode panel.
 */
static const char * const fabric_names[3] = { "mif", "int", "disp" };
/*
 * MIF is only a minimum, shared with others, and released while the display is
 * off. Scanning out the panel takes about 1 GB/s, well within 676 MHz.
 */
static const unsigned long fabric_rates[3] = { 676000000, 667000000, 640000000 };

static const struct drm_display_mode panel_mode = {
	/* S6E3HA8 star2: HBP/HFP/HSA 2/2/2 and VBP/VFP/VSA 15/3/1. */
	DRM_MODE("1440x2960", DRM_MODE_TYPE_DRIVER, 258458,
		 PANEL_WIDTH, PANEL_WIDTH + 2, PANEL_WIDTH + 4, PANEL_WIDTH + 6, 0,
		 PANEL_HEIGHT, PANEL_HEIGHT + 3, PANEL_HEIGHT + 4, PANEL_HEIGHT + 19, 0, 0),
	.width_mm = 69,
	.height_mm = 142,
};

static const u32 formats[] = {
	DRM_FORMAT_ARGB8888, DRM_FORMAT_ABGR8888,
	DRM_FORMAT_XRGB8888, DRM_FORMAT_XBGR8888,
};

static const u64 modifiers[] = { DRM_FORMAT_MOD_LINEAR, DRM_FORMAT_MOD_INVALID };

static u32 idma_format(u32 fourcc)
{
	switch (fourcc) {
	case DRM_FORMAT_ABGR8888:
		return 1;
	case DRM_FORMAT_XRGB8888:
		return 4;
	case DRM_FORMAT_XBGR8888:
		return 5;
	default:
		return 0;
	}
}

static int decon_get_modes(struct drm_connector *connector)
{
	return drm_connector_helper_get_modes_fixed(connector, &panel_mode);
}

static const struct drm_connector_helper_funcs connector_helpers = {
	.get_modes = decon_get_modes,
};

static const struct drm_connector_funcs connector_funcs = {
	.fill_modes = drm_helper_probe_single_connector_modes,
	.reset = drm_atomic_helper_connector_reset,
	.atomic_duplicate_state = drm_atomic_helper_connector_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_connector_destroy_state,
};

static int decon_plane_check(struct drm_plane *plane, struct drm_atomic_commit *state)
{
	struct drm_plane_state *new = drm_atomic_get_new_plane_state(state, plane);
	struct drm_crtc_state *crtc;
	dma_addr_t addr;
	u32 pitch;
	int ret;

	if (!new->crtc)
		return 0;

	crtc = drm_atomic_get_new_crtc_state(state, new->crtc);
	ret = drm_atomic_helper_check_plane_state(new, crtc, DRM_PLANE_NO_SCALING,
						  DRM_PLANE_NO_SCALING, false, false);
	if (ret || !new->visible)
		return ret;

	pitch = new->fb->pitches[0];
	if (new->src_x || new->src_y || !IS_ALIGNED(pitch, 4) ||
	    pitch / 4 > FIELD_MAX(IDMA_SOURCE_WIDTH))
		return -EINVAL;

	addr = drm_fb_dma_get_gem_addr(new->fb, new, 0);
	if (!IS_ALIGNED(addr, 16) ||
	    (u64)addr + (PANEL_HEIGHT - 1) * (u64)pitch + PANEL_WIDTH * 4 - 1 > U32_MAX)
		return -EINVAL;

	return 0;
}

static void decon_plane_update(struct drm_plane *plane, struct drm_atomic_commit *state)
{
	/* The scanout address is programmed with the CRTC flush so TE gating covers it. */
}

static const struct drm_plane_helper_funcs plane_helpers = {
	.atomic_check = decon_plane_check,
	.atomic_update = decon_plane_update,
};

static const struct drm_plane_funcs plane_funcs = {
	.update_plane = drm_atomic_helper_update_plane,
	.disable_plane = drm_atomic_helper_disable_plane,
	.reset = drm_atomic_helper_plane_reset,
	.atomic_duplicate_state = drm_atomic_helper_plane_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_plane_destroy_state,
};

static void decon_trigger(struct exynos9810_decon *ctx, bool enable)
{
	u32 val = readl(ctx->decon + DECON_TRIGGER_CONTROL);

	if (enable)
		val = (val & ~DECON_HW_TRIGGER_MASK) | DECON_HW_TRIGGER_ENABLE;
	else
		val |= DECON_HW_TRIGGER_MASK;

	writel(val, ctx->decon + DECON_TRIGGER_CONTROL);
}

static void decon_send_event(struct drm_crtc *crtc, struct drm_pending_vblank_event *event)
{
	unsigned long flags;

	if (!event)
		return;

	spin_lock_irqsave(&crtc->dev->event_lock, flags);
	drm_crtc_send_vblank_event(crtc, event);
	spin_unlock_irqrestore(&crtc->dev->event_lock, flags);
}

/*
 * The hardware latches these whether or not their interrupt is enabled. A frame
 * with an error went to the panel damaged, and the panel shows it until the next.
 */
static void decon_check_errors(struct exynos9810_decon *ctx)
{
	u32 dsim = 0, idma;

	if (ctx->dsim)
		dsim = readl(ctx->dsim + DSIM_INTSRC) & DSIM_ERRORS;
	idma = readl(ctx->idma + IDMA_IRQ) & IDMA_ERRORS;
	if (likely(!dsim && !idma))
		return;

	if (dsim)
		writel(dsim, ctx->dsim + DSIM_INTSRC);
	if (idma)
		writel(idma, ctx->idma + IDMA_IRQ);
	ctx->errors++;
	drm_err_ratelimited(&ctx->drm, "damaged frame %u: dsim %#x%s, dma %#x\n",
			    ctx->errors, dsim, dsim & DSIM_UNDERRUN ? " (underrun)" : "", idma);
}

/*
 * Command-mode panel: the TE edge starts a frame and latches the shadow
 * registers, so FRAME_START is the moment a flip takes effect and the
 * previous buffer is no longer fetched.  Completing flips there (rather than
 * after the whole frame has been shifted out) halves the present latency,
 * which SurfaceFlinger otherwise reads as a missed frame and halves the
 * frame rate.  FRAME_DONE only re-arms the hardware trigger.
 */
static irqreturn_t decon_irq(int irq, void *data)
{
	struct exynos9810_decon *ctx = data;
	struct drm_pending_vblank_event *event = NULL;
	unsigned long flags;
	u32 pending, crc[2];
	bool active, start, have_crc = false;

	spin_lock_irqsave(&ctx->lock, flags);
	pending = readl(ctx->decon + DECON_INTERRUPT_PENDING);
	if (!(pending & (DECON_FRAME_DONE | DECON_FRAME_START))) {
		spin_unlock_irqrestore(&ctx->lock, flags);
		return IRQ_NONE;
	}

	writel(pending & (DECON_FRAME_DONE | DECON_FRAME_START),
	       ctx->decon + DECON_INTERRUPT_PENDING);
	active = ctx->active;
	start = (pending & DECON_FRAME_START) ||
		(!ctx->frame_start_irq && (pending & DECON_FRAME_DONE));
	if (active) {
		/* A pending shadow update means the hardware still uses the old buffer. */
		if (!(readl(ctx->decon + DECON_SHADOW_UPDATE) &
		      (DECON_UPDATE_GLOBAL | DECON_UPDATE_WINDOW5))) {
			event = ctx->event;
			ctx->event = NULL;
		}
		if (pending & DECON_FRAME_DONE) {
			decon_check_errors(ctx);
			if (ctx->crc) {
				crc[0] = FIELD_GET(DECON_CRC_DSIM0,
						   readl(ctx->decon + DECON_CRC_DATA));
				crc[1] = ctx->scan_addr;
				have_crc = true;
				/* it covers one frame after each start */
				writel(ctx->crc & ~DECON_CRC_START,
				       ctx->decon + DECON_CRC_CONTROL);
				writel(ctx->crc, ctx->decon + DECON_CRC_CONTROL);
			}
			decon_trigger(ctx, true);
		}
		if ((pending & DECON_FRAME_START) &&
		    !(readl(ctx->decon + DECON_SHADOW_UPDATE) & DECON_UPDATE_WINDOW5))
			ctx->scan_addr = ctx->next_addr;
	}
	spin_unlock_irqrestore(&ctx->lock, flags);

	if (have_crc)
		drm_crtc_add_crc_entry(&ctx->crtc, false, 0, crc);
	if (active && start)
		drm_crtc_handle_vblank(&ctx->crtc);
	if (event) {
		decon_send_event(&ctx->crtc, event);
		drm_crtc_vblank_put(&ctx->crtc);
	}
	return IRQ_HANDLED;
}

static enum drm_mode_status decon_mode_valid(struct drm_crtc *crtc,
					     const struct drm_display_mode *mode)
{
	return drm_mode_equal(mode, &panel_mode) ? MODE_OK : MODE_BAD;
}

static int decon_crtc_check(struct drm_crtc *crtc, struct drm_atomic_commit *state)
{
	struct drm_crtc_state *new = drm_atomic_get_new_crtc_state(state, crtc);
	int ret;

	if (!new->enable)
		return 0;

	ret = drm_atomic_helper_check_crtc_primary_plane(new);
	if (ret)
		return ret;

	return drm_atomic_add_affected_planes(state, crtc);
}

static void decon_vote_fabric(struct exynos9810_decon *ctx)
{
	int i, ret;

	for (i = 0; i < ARRAY_SIZE(fabric_names); i++) {
		if (!ctx->fabric_clk[i])
			continue;
		if (!i)
			ret = clk_set_min_rate(ctx->fabric_clk[i], fabric_rates[i]);
		else
			ret = clk_set_rate(ctx->fabric_clk[i], fabric_rates[i]);
		if (ret)
			drm_warn(ctx->crtc.dev, "%s clock vote of %lu Hz failed: %d\n",
				 fabric_names[i], fabric_rates[i], ret);
	}
}

static void decon_enable(struct drm_crtc *crtc, struct drm_atomic_commit *state)
{
	struct exynos9810_decon *ctx = container_of(crtc, struct exynos9810_decon, crtc);
	unsigned long flags;

	spin_lock_irqsave(&ctx->lock, flags);
	ctx->active = true;
	/* forget what the bootloader or the panel commands left */
	if (ctx->dsim)
		writel(DSIM_ERRORS, ctx->dsim + DSIM_INTSRC);
	writel(IDMA_ERRORS, ctx->idma + IDMA_IRQ);
	writel(DECON_FRAME_DONE | DECON_FRAME_START, ctx->decon + DECON_INTERRUPT_PENDING);
	writel(DECON_IRQ_ENABLE | DECON_FRAME_DONE |
	       (ctx->frame_start_irq ? DECON_FRAME_START : 0),
	       ctx->decon + DECON_INTERRUPT_ENABLE);
	spin_unlock_irqrestore(&ctx->lock, flags);
	decon_vote_fabric(ctx);
	drm_crtc_vblank_on(crtc);
	if (ctx->panel)
		exynos9810_panel_wake(ctx->panel);
}

static void decon_disable(struct drm_crtc *crtc, struct drm_atomic_commit *state)
{
	struct exynos9810_decon *ctx = container_of(crtc, struct exynos9810_decon, crtc);
	struct drm_pending_vblank_event *event;
	unsigned long flags;
	u32 val;

	spin_lock_irqsave(&ctx->lock, flags);
	ctx->active = false;
	decon_trigger(ctx, false);
	writel(0, ctx->decon + DECON_INTERRUPT_ENABLE);
	event = ctx->event;
	ctx->event = NULL;
	spin_unlock_irqrestore(&ctx->lock, flags);

	if (readl_poll_timeout(ctx->decon + DECON_GLOBAL_CONTROL, val, val & DECON_IDLE,
			       50, 50000))
		drm_err(crtc->dev, "DECON did not drain the last scanout\n");

	if (event) {
		decon_send_event(crtc, event);
		drm_crtc_vblank_put(crtc);
	}

	if (ctx->panel)
		exynos9810_panel_set_enabled(ctx->panel, false);
	drm_crtc_vblank_off(crtc);
	event = crtc->state->event;
	crtc->state->event = NULL;
	decon_send_event(crtc, event);

	/* nothing is scanned out any more */
	clk_set_min_rate(ctx->fabric_clk[0], 0);
}

static void decon_flush(struct drm_crtc *crtc, struct drm_atomic_commit *state)
{
	struct exynos9810_decon *ctx = container_of(crtc, struct exynos9810_decon, crtc);
	struct drm_plane_state *plane = crtc->primary->state;
	struct drm_framebuffer *fb = plane->fb;
	struct drm_pending_vblank_event *event = crtc->state->event;
	unsigned long flags;
	u32 val;

	if (!crtc->state->active || !fb)
		return;

	crtc->state->event = NULL;
	if (event && drm_crtc_vblank_get(crtc)) {
		decon_send_event(crtc, event);
		event = NULL;
	}

	spin_lock_irqsave(&ctx->lock, flags);
	decon_trigger(ctx, false);
	val = readl(ctx->decon + DECON_OUTFIFO_DATA_ORDER);
	writel(val & ~DECON_PIXEL_ORDER, ctx->decon + DECON_OUTFIFO_DATA_ORDER);

	val = readl(ctx->idma + IDMA_INPUT_CONTROL) & ~IDMA_PIXEL_FORMAT;
	val |= FIELD_PREP(IDMA_PIXEL_FORMAT, idma_format(fb->format->format));
	writel(val, ctx->idma + IDMA_INPUT_CONTROL);
	writel(FIELD_PREP(IDMA_SOURCE_WIDTH, fb->pitches[0] / 4) |
	       FIELD_PREP(IDMA_SOURCE_HEIGHT, PANEL_HEIGHT), ctx->idma + IDMA_SOURCE_SIZE);
	writel(0, ctx->idma + IDMA_SOURCE_OFFSET);
	writel(PANEL_HEIGHT << 16 | PANEL_WIDTH, ctx->idma + IDMA_IMAGE_SIZE);
	ctx->next_addr = lower_32_bits(drm_fb_dma_get_gem_addr(fb, plane, 0));
	writel(ctx->next_addr, ctx->idma + IDMA_BASE_ADDRESS);

	ctx->event = event;
	writel(DECON_UPDATE_GLOBAL | DECON_UPDATE_WINDOW5,
	       ctx->decon + DECON_SHADOW_UPDATE);
	decon_trigger(ctx, true);
	spin_unlock_irqrestore(&ctx->lock, flags);
}

static const struct drm_crtc_helper_funcs crtc_helpers = {
	.mode_valid = decon_mode_valid,
	.atomic_check = decon_crtc_check,
	.atomic_enable = decon_enable,
	.atomic_disable = decon_disable,
	.atomic_flush = decon_flush,
};

static int decon_enable_vblank(struct drm_crtc *crtc)
{
	/* Frame-done stays enabled while the CRTC is active to re-arm TE. */
	return 0;
}

/*
 * The checksum covers one colour of the picture DECON sends to DSIM0. Each entry
 * is that and the address of the buffer it was read from: two entries that differ
 * for a buffer nobody draws to mean the display path damaged a frame.
 */
static const char * const crc_sources[] = { "blue", "green", "red", "auto" };

static const char *const *decon_get_crc_sources(struct drm_crtc *crtc, size_t *count)
{
	*count = ARRAY_SIZE(crc_sources);
	return crc_sources;
}

static int decon_verify_crc_source(struct drm_crtc *crtc, const char *source, size_t *values_cnt)
{
	if (source && match_string(crc_sources, ARRAY_SIZE(crc_sources), source) < 0)
		return -EINVAL;

	*values_cnt = 2;
	return 0;
}

static int decon_set_crc_source(struct drm_crtc *crtc, const char *source)
{
	struct exynos9810_decon *ctx = container_of(crtc, struct exynos9810_decon, crtc);
	unsigned long flags;
	int color = 1;

	if (source) {
		color = match_string(crc_sources, ARRAY_SIZE(crc_sources), source);
		if (color < 0)
			return -EINVAL;
		if (color > 2)
			color = 1;
	}

	spin_lock_irqsave(&ctx->lock, flags);
	ctx->crc = source ? FIELD_PREP(DECON_CRC_COLOR, color) | DECON_CRC_START : 0;
	if (ctx->active)
		writel(ctx->crc, ctx->decon + DECON_CRC_CONTROL);
	spin_unlock_irqrestore(&ctx->lock, flags);
	return 0;
}

static const struct drm_crtc_funcs crtc_funcs = {
	.set_crc_source = decon_set_crc_source,
	.verify_crc_source = decon_verify_crc_source,
	.get_crc_sources = decon_get_crc_sources,
	.set_config = drm_atomic_helper_set_config,
	.page_flip = drm_atomic_helper_page_flip,
	.reset = drm_atomic_helper_crtc_reset,
	.atomic_duplicate_state = drm_atomic_helper_crtc_duplicate_state,
	.atomic_destroy_state = drm_atomic_helper_crtc_destroy_state,
	.enable_vblank = decon_enable_vblank,
};

static const struct drm_mode_config_funcs mode_config_funcs = {
	.fb_create = drm_gem_fb_create,
	.atomic_check = drm_atomic_helper_check,
	.atomic_commit = drm_atomic_helper_commit,
};

static void decon_commit_tail(struct drm_atomic_commit *state)
{
	struct drm_device *drm = state->dev;
	struct drm_crtc_state *new;
	struct drm_crtc *crtc;
	int i;

	drm_atomic_helper_commit_modeset_disables(drm, state);
	drm_atomic_helper_commit_modeset_enables(drm, state);
	drm_atomic_helper_commit_planes(drm, state, DRM_PLANE_COMMIT_ACTIVE_ONLY);
	drm_atomic_helper_fake_vblank(state);
	for_each_new_crtc_in_state(state, crtc, new, i) {
		struct exynos9810_decon *ctx = container_of(crtc, struct exynos9810_decon, crtc);

		if (!ctx->panel || !new->active || !drm_atomic_crtc_needs_modeset(new))
			continue;
		/* have the first frame on its way before the panel shows its memory */
		drm_atomic_helper_wait_for_flip_done(drm, state);
		exynos9810_panel_set_enabled(ctx->panel, true);
	}
	drm_atomic_helper_commit_hw_done(state);
	drm_atomic_helper_wait_for_flip_done(drm, state);
	drm_atomic_helper_cleanup_planes(drm, state);
}

static const struct drm_mode_config_helper_funcs mode_config_helpers = {
	.atomic_commit_tail = decon_commit_tail,
};

DEFINE_DRM_GEM_DMA_FOPS(decon_fops);

static const struct drm_driver decon_driver = {
	.driver_features = DRIVER_MODESET | DRIVER_ATOMIC | DRIVER_GEM,
	.fops = &decon_fops,
	DRM_GEM_DMA_DRIVER_OPS,
	.name = "exynos9810",
	.desc = "Exynos 9810 DECON",
	.major = 1,
};

static void decon_put_runtime_pm(void *data)
{
	pm_runtime_put_sync(data);
}

static int decon_configure_dma(struct device *dev)
{
	struct iommu_domain *domain;
	int ret;

	ret = dma_set_mask_and_coherent(dev, DMA_BIT_MASK(32));
	if (ret)
		return ret;

	/* Older boot DTBs assign a dedicated CMA pool. */
	if (!of_property_present(dev->of_node, "iommus"))
		return devm_of_reserved_mem_device_init(dev);

	domain = iommu_get_domain_for_dev(dev);
	if (!domain || !iommu_is_dma_domain(domain))
		return -ENODEV;

	/*
	 * Exynos SysMMU follows the master's runtime PM state. Keep it active
	 * across the bootloader handoff and throughout DRM device registration.
	 */
	ret = devm_pm_runtime_enable(dev);
	if (ret)
		return ret;
	ret = pm_runtime_resume_and_get(dev);
	if (ret)
		return ret;

	return devm_add_action_or_reset(dev, decon_put_runtime_pm, dev);
}

static int decon_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct exynos9810_decon *ctx;
	struct drm_encoder *encoder;
	struct drm_plane *primary;
	struct drm_device *drm;
	void __iomem *dsim;
	int ret, irq, i;
	u32 val;

	ctx = devm_drm_dev_alloc(dev, &decon_driver, struct exynos9810_decon, drm);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	drm = &ctx->drm;
	spin_lock_init(&ctx->lock);
	ctx->decon = devm_platform_ioremap_resource_byname(pdev, "decon");
	if (IS_ERR(ctx->decon))
		return PTR_ERR(ctx->decon);
	ctx->idma = devm_platform_ioremap_resource_byname(pdev, "idma");
	if (IS_ERR(ctx->idma))
		return PTR_ERR(ctx->idma);

	val = readl(ctx->decon + DECON_GLOBAL_CONTROL);
	if ((val & (DECON_ENABLED | DECON_CMD_MODE)) != (DECON_ENABLED | DECON_CMD_MODE))
		return dev_err_probe(dev, -ENODEV, "bootloader command-mode pipeline is inactive\n");

	ret = decon_configure_dma(dev);
	if (ret)
		return dev_err_probe(dev, ret, "failed to configure scanout DMA\n");

	dsim = devm_platform_ioremap_resource_byname(pdev, "dsim");
	if (!IS_ERR(dsim)) {
		ctx->dsim = dsim;
		ctx->panel = exynos9810_panel_create(dev, dsim);
	}
	if (IS_ERR(ctx->panel))
		return PTR_ERR(ctx->panel);

	ret = drmm_mode_config_init(drm);
	if (ret)
		return ret;
	drm->mode_config.funcs = &mode_config_funcs;
	drm->mode_config.helper_private = &mode_config_helpers;
	drm->mode_config.max_width = 8192;
	drm->mode_config.max_height = 8192;

	primary = drmm_universal_plane_alloc(drm, struct drm_plane, dev, 1, &plane_funcs,
					    formats, ARRAY_SIZE(formats), modifiers,
					    DRM_PLANE_TYPE_PRIMARY, NULL);
	if (IS_ERR(primary))
		return PTR_ERR(primary);
	drm_plane_helper_add(primary, &plane_helpers);
	ret = drmm_crtc_init_with_planes(drm, &ctx->crtc, primary, NULL, &crtc_funcs, NULL);
	if (ret)
		return ret;
	drm_crtc_helper_add(&ctx->crtc, &crtc_helpers);

	encoder = drmm_simple_encoder_alloc(drm, struct drm_encoder, dev, DRM_MODE_ENCODER_DSI);
	if (IS_ERR(encoder))
		return PTR_ERR(encoder);
	encoder->possible_crtcs = drm_crtc_mask(&ctx->crtc);

	ret = drmm_connector_init(drm, &ctx->connector, &connector_funcs, DRM_MODE_CONNECTOR_DSI,
				  NULL);
	if (ret)
		return ret;
	drm_connector_helper_add(&ctx->connector, &connector_helpers);
	ret = drm_connector_attach_encoder(&ctx->connector, encoder);
	if (ret)
		return ret;

	for (i = 0; i < ARRAY_SIZE(fabric_names); i++) {
		ctx->fabric_clk[i] = devm_clk_get_optional(dev, fabric_names[i]);
		if (IS_ERR(ctx->fabric_clk[i]))
			return dev_err_probe(dev, PTR_ERR(ctx->fabric_clk[i]),
					     "%s clock\n", fabric_names[i]);
	}

	ret = clk_set_min_rate(ctx->fabric_clk[0], fabric_rates[0]);
	if (ret)
		return dev_err_probe(dev, ret, "mif clock vote\n");

	ret = drm_vblank_init(drm, 1);
	if (ret)
		return ret;
	irq = platform_get_irq_byname(pdev, "frame-done");
	if (irq < 0)
		return irq;
	writel(0, ctx->decon + DECON_INTERRUPT_ENABLE);
	writel(DECON_FRAME_DONE, ctx->decon + DECON_INTERRUPT_PENDING);
	ret = devm_request_irq(dev, irq, decon_irq, 0, dev_name(dev), ctx);
	if (ret)
		return ret;

	/* FRAME_START has its own interrupt line (SPI 182). */
	irq = platform_get_irq_byname_optional(pdev, "frame-start");
	if (irq > 0) {
		ret = devm_request_irq(dev, irq, decon_irq, 0, dev_name(dev), ctx);
		if (ret)
			return ret;
		ctx->frame_start_irq = true;
	}

	drm_mode_config_reset(drm);
	platform_set_drvdata(pdev, ctx);
	return drm_dev_register(drm, 0);
}

static void decon_remove(struct platform_device *pdev)
{
	struct exynos9810_decon *ctx = platform_get_drvdata(pdev);

	drm_dev_unregister(&ctx->drm);
	drm_atomic_helper_shutdown(&ctx->drm);
}

/*
 * The scanout has to stop before the SysMMU underneath it is suspended, else
 * DECON hangs mid-frame and takes the DSIM command path with it.
 */
static int decon_suspend(struct device *dev)
{
	struct exynos9810_decon *ctx = dev_get_drvdata(dev);

	return drm_mode_config_helper_suspend(&ctx->drm);
}

static int decon_resume(struct device *dev)
{
	struct exynos9810_decon *ctx = dev_get_drvdata(dev);

	return drm_mode_config_helper_resume(&ctx->drm);
}

static DEFINE_SIMPLE_DEV_PM_OPS(decon_pm_ops, decon_suspend, decon_resume);

static const struct of_device_id decon_of_match[] = {
	{ .compatible = "samsung,exynos9810-decon" },
	{ }
};
MODULE_DEVICE_TABLE(of, decon_of_match);

static struct platform_driver decon_platform_driver = {
	.probe = decon_probe,
	.remove = decon_remove,
	.driver = {
		.name = "exynos9810-decon",
		.of_match_table = decon_of_match,
		.pm = pm_sleep_ptr(&decon_pm_ops),
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(decon_platform_driver);
