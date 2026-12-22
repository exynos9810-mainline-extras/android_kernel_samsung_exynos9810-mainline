// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 local power domains
 *
 * Each domain has a CONFIGURATION register in the PMU (bits [3:0] request power, 0xf = on)
 * and a STATUS register 4 bytes above it that reports the state. On top of that some
 * domains need a few clock-controller writes before power-on and a TrustZone (DTZPC)
 * restore through the secure monitor afterwards. The sequences are those of the Samsung
 * CAL ("pmucal_local", exynos9810 flexpmu_cal_local_exynos9810.h) and 4.9 exynos-pd.c.
 */
#include <linux/arm-smccc.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/io.h>
#include <linux/iopoll.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/platform_device.h>
#include <linux/pm_domain.h>

#define PD_CONFIG		0x0
#define PD_STATUS		0x4
#define PD_MASK			0xf

/* SiP call: tell the secure world a domain went up so it restores the DTZPC registers */
#define SMC_CMD_PREPARE_PD_ONOFF	0x82000410
#define PD_GET_IN_PD_DOWN		0
#define PD_WAKEUP_PD_DOWN		1

/* CMU_G3D registers touched by the G3D sequence */
#define G3D_CMU_MUX_EMBEDDED_USER	0x0100		/* bit 4: select the divided PLL */
#define G3D_CMU_PLL_CON0		0x0140		/* bit 4: select the PLL output */
#define G3D_CMU_PLL_CON2		0x0148

struct exynos9810_pd;

struct exynos9810_pd_data {
	void (*pre_on)(struct exynos9810_pd *pd);
	void (*post_off)(struct exynos9810_pd *pd);
};

/* A block of registers that loses its content when the domain powers down */
struct exynos9810_pd_save {
	void __iomem *base;
	u32 *offsets;
	u32 *values;
	int num;
	bool valid;
};

struct exynos9810_pd {
	struct generic_pm_domain genpd;
	void __iomem *regs;		/* PMU CONFIGURATION/STATUS pair */
	void __iomem *cmu;		/* clock controller of the block, optional */
	struct exynos9810_pd_save cmu_save;	/* the clock controller, only the registers listed in the DT */
	struct exynos9810_pd_save sysreg_save;	/* the system register block, ditto */
	struct clk_bulk_data *clks;	/* clocks the domain's bus bridges need while it changes state */
	int num_clks;
	u32 smc_addr;			/* DTZPC register the secure world restores, 0: none */
	bool keep_on;			/* never power down again once a device has used the domain */
	bool used;
	const struct exynos9810_pd_data *data;
};

#define to_pd(g)	container_of(g, struct exynos9810_pd, genpd)

static void pd_rmw(void __iomem *reg, u32 mask, u32 val)
{
	writel((readl(reg) & ~mask) | (val & mask), reg);
}

static void g3d_pre_on(struct exynos9810_pd *pd)
{
	u32 con0;

	writel(0x30000003, pd->cmu + G3D_CMU_PLL_CON2);
	/* the GPU PLL must run and be locked before the GPU domain is released */
	pd_rmw(pd->cmu + G3D_CMU_PLL_CON0, BIT(31), BIT(31));
	if (readl_poll_timeout(pd->cmu + G3D_CMU_PLL_CON0, con0, con0 & BIT(29), 10, 5000))
		pr_warn("%s: PLL_G3D did not lock (CON0 %#x)\n", pd->genpd.name, con0);
	pd_rmw(pd->cmu + G3D_CMU_PLL_CON0, BIT(4), BIT(4));
	pd_rmw(pd->cmu + G3D_CMU_MUX_EMBEDDED_USER, BIT(4), BIT(4));
	pr_info("%s: PLL_G3D CON0 %#x CON2 %#x, mux user %#x\n", pd->genpd.name,
		readl(pd->cmu + G3D_CMU_PLL_CON0), readl(pd->cmu + G3D_CMU_PLL_CON2),
		readl(pd->cmu + G3D_CMU_MUX_EMBEDDED_USER));
}

static void g3d_post_off(struct exynos9810_pd *pd)
{
	pd_rmw(pd->cmu + G3D_CMU_MUX_EMBEDDED_USER, BIT(4), 0);
	pd_rmw(pd->cmu + G3D_CMU_PLL_CON0, BIT(4), 0);
	writel(0x10000001, pd->cmu + G3D_CMU_PLL_CON2);
}

static const struct exynos9810_pd_data g3d_data = {
	.pre_on = g3d_pre_on,
	.post_off = g3d_post_off,
};

static void pd_save_regs(struct exynos9810_pd_save *sv)
{
	int i;

	for (i = 0; i < sv->num; i++)
		sv->values[i] = readl(sv->base + sv->offsets[i]);
	sv->valid = sv->num;
}

static void pd_restore_regs(struct exynos9810_pd_save *sv)
{
	int i;

	if (!sv->valid)
		return;
	for (i = 0; i < sv->num; i++)
		writel(sv->values[i], sv->base + sv->offsets[i]);
}

static int pd_wait(struct exynos9810_pd *pd, u32 want)
{
	u32 val;

	return readl_poll_timeout(pd->regs + PD_STATUS, val, (val & PD_MASK) == want, 10, 10000);
}

/*
 * The domain's TZPC registers come back secure-only; until the secure world
 * restores them the non-secure accesses of this kernel raise an SError.
 */
static void pd_tz_restore(struct exynos9810_pd *pd)
{
	struct arm_smccc_res res;

	if (!pd->smc_addr)
		return;
	arm_smccc_smc(SMC_CMD_PREPARE_PD_ONOFF, PD_WAKEUP_PD_DOWN, pd->smc_addr, 0, 0, 0, 0, 0,
		      &res);
	if (res.a0)
		pr_warn("%s: secure world refused the DTZPC restore (%#lx)\n", pd->genpd.name,
			res.a0);
}

static int exynos9810_pd_power_on(struct generic_pm_domain *genpd)
{
	struct exynos9810_pd *pd = to_pd(genpd);
	int ret;

	/* the bus bridges of the domain only complete their handshake while clocked */
	ret = clk_bulk_prepare_enable(pd->num_clks, pd->clks);
	if (ret)
		return ret;

	if (pd->data && pd->data->pre_on)
		pd->data->pre_on(pd);

	pd_rmw(pd->regs + PD_CONFIG, PD_MASK, PD_MASK);
	ret = pd_wait(pd, PD_MASK);
	clk_bulk_disable_unprepare(pd->num_clks, pd->clks);
	if (ret) {
		pr_err("%s: power-on timed out (status %#x)\n", genpd->name,
		       readl(pd->regs + PD_STATUS));
		return ret;
	}

	pd_tz_restore(pd);

	pd_restore_regs(&pd->cmu_save);
	pd_restore_regs(&pd->sysreg_save);
	pd->used = true;

	return 0;
}

static int exynos9810_pd_power_off(struct generic_pm_domain *genpd)
{
	struct exynos9810_pd *pd = to_pd(genpd);
	int ret;

	/*
	 * The ISP domains power down cleanly only while nothing has used them
	 * (that is how the unused domains are shut at boot). After a camera
	 * session the request stalls in the PMU and leaves the domain half way
	 * down, which wedges the next access, so keep it on from then on.
	 */
	if (pd->keep_on && pd->used)
		return -EBUSY;

	ret = clk_bulk_prepare_enable(pd->num_clks, pd->clks);
	if (ret)
		return ret;

	pd_save_regs(&pd->cmu_save);
	pd_save_regs(&pd->sysreg_save);

	/* the secure world keeps the DTZPC state of the domain across the power cycle */
	if (pd->smc_addr) {
		struct arm_smccc_res res;

		arm_smccc_smc(SMC_CMD_PREPARE_PD_ONOFF, PD_GET_IN_PD_DOWN, pd->smc_addr, 0, 0, 0, 0, 0,
			      &res);
		if (res.a0)
			pr_warn("%s: secure world refused the DTZPC save (%#lx)\n", genpd->name,
				res.a0);
	}

	pd_rmw(pd->regs + PD_CONFIG, PD_MASK, 0);
	ret = pd_wait(pd, 0);
	clk_bulk_disable_unprepare(pd->num_clks, pd->clks);
	if (ret) {
		pr_err("%s: power-off timed out (status %#x)\n", genpd->name,
		       readl(pd->regs + PD_STATUS));
		return ret;
	}

	if (pd->data && pd->data->post_off)
		pd->data->post_off(pd);
	return 0;
}

/* Map window @idx and read the list of registers of @prop that have to survive a power cycle */
static int pd_init_save(struct device *dev, struct platform_device *pdev, int idx,
			const char *prop, struct exynos9810_pd_save *sv)
{
	struct resource *res;
	int num;

	num = of_property_count_u32_elems(dev->of_node, prop);
	if (num <= 0)
		return 0;

	res = platform_get_resource(pdev, IORESOURCE_MEM, idx);
	if (!res)
		return dev_err_probe(dev, -EINVAL, "%s needs register window %d\n", prop, idx);
	sv->base = devm_ioremap(dev, res->start, resource_size(res));
	sv->offsets = devm_kcalloc(dev, num, sizeof(u32), GFP_KERNEL);
	sv->values = devm_kcalloc(dev, num, sizeof(u32), GFP_KERNEL);
	if (!sv->base || !sv->offsets || !sv->values)
		return -ENOMEM;
	sv->num = num;
	return of_property_read_u32_array(dev->of_node, prop, sv->offsets, num);
}

static int exynos9810_pd_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct exynos9810_pd *pd;
	struct resource *res;
	bool is_on;
	int ret;
	const char *label;

	pd = devm_kzalloc(dev, sizeof(*pd), GFP_KERNEL);
	if (!pd)
		return -ENOMEM;

	/*
	 * The platform bus attaches a node's power-domains parent as the domain
	 * of its device, which would keep the parent on for good. The parent
	 * is linked as a subdomain below instead.
	 */
	dev_pm_domain_detach(dev, false);

	/* both windows are shared with the PMU/clock drivers: map without claiming */
	res = platform_get_resource(pdev, IORESOURCE_MEM, 0);
	if (!res)
		return -EINVAL;
	pd->regs = devm_ioremap(dev, res->start, resource_size(res));
	if (!pd->regs)
		return -ENOMEM;

	res = platform_get_resource(pdev, IORESOURCE_MEM, 1);
	if (res) {
		pd->cmu = devm_ioremap(dev, res->start, resource_size(res));
		if (!pd->cmu)
			return -ENOMEM;
	}

	ret = pd_init_save(dev, pdev, 1, "samsung,cmu-save-regs", &pd->cmu_save);
	if (ret)
		return ret;
	ret = pd_init_save(dev, pdev, 2, "samsung,sysreg-save-regs", &pd->sysreg_save);
	if (ret)
		return ret;

	pd->num_clks = devm_clk_bulk_get_all(dev, &pd->clks);
	if (pd->num_clks < 0)
		return dev_err_probe(dev, pd->num_clks, "clocks\n");

	pd->data = of_device_get_match_data(dev);
	of_property_read_u32(dev->of_node, "samsung,tz-smc", &pd->smc_addr);
	pd->keep_on = of_property_read_bool(dev->of_node, "samsung,keep-on-after-use");
	if (pd->data && (pd->data->pre_on || pd->data->post_off) && !pd->cmu)
		return dev_err_probe(dev, -EINVAL, "this domain needs its clock controller\n");

	if (of_property_read_string(dev->of_node, "label", &label))
		pd->genpd.name = devm_kasprintf(dev, GFP_KERNEL, "%pOFn", dev->of_node);
	else
		pd->genpd.name = devm_kstrdup(dev, label, GFP_KERNEL);
	if (!pd->genpd.name)
		return -ENOMEM;
	pd->genpd.power_on = exynos9810_pd_power_on;
	pd->genpd.power_off = exynos9810_pd_power_off;

	/*
	 * TODO: powering the G3D domain down stalls (PMU status stays 0x2f000e) - the
	 * handshake with the GPU block is not understood yet. Until it is, a domain
	 * marked samsung,always-on is never switched off.
	 */
	if (of_property_read_bool(dev->of_node, "samsung,always-on"))
		pd->genpd.flags |= GENPD_FLAG_ALWAYS_ON;

	is_on = (readl(pd->regs + PD_STATUS) & PD_MASK) == PD_MASK;
	/*
	 * The bootloader leaves some domains powered but with their registers
	 * still secure-only, which a domain that is never cycled stays.
	 */
	if (is_on && of_property_read_bool(dev->of_node, "samsung,tz-restore-at-boot"))
		pd_tz_restore(pd);

	ret = pm_genpd_init(&pd->genpd, NULL, !is_on);
	if (ret)
		return ret;

	ret = of_genpd_add_provider_simple(dev->of_node, &pd->genpd);
	if (ret) {
		pm_genpd_remove(&pd->genpd);
		return ret;
	}

	/* the parent domain of a chain (ISPPRE -> ISPHQ -> ISPLP) comes from power-domains */
	if (of_property_present(dev->of_node, "power-domains")) {
		struct of_phandle_args parent;

		ret = of_parse_phandle_with_args(dev->of_node, "power-domains",
						 "#power-domain-cells", 0, &parent);
		if (!ret) {
			struct of_phandle_args self = { .np = dev->of_node };

			ret = of_genpd_add_subdomain(&parent, &self);
			of_node_put(parent.np);
		}
		if (ret) {
			of_genpd_del_provider(dev->of_node);
			pm_genpd_remove(&pd->genpd);
			return dev_err_probe(dev, ret, "parent domain\n");
		}
	}
	dev_info(dev, "%s is %s\n", pd->genpd.name, is_on ? "on" : "off");
	return 0;
}

static const struct of_device_id exynos9810_pd_of_match[] = {
	{ .compatible = "samsung,exynos9810-pd" },
	{ .compatible = "samsung,exynos9810-pd-g3d", .data = &g3d_data },
	{ }
};
MODULE_DEVICE_TABLE(of, exynos9810_pd_of_match);

static struct platform_driver exynos9810_pd_driver = {
	.driver = {
		.name = "exynos9810-pd",
		.of_match_table = exynos9810_pd_of_match,
		.suppress_bind_attrs = true,
	},
	.probe = exynos9810_pd_probe,
};
builtin_platform_driver(exynos9810_pd_driver);

/*
 * The 4.9 kernel powers the ISP domains down once boot is done and every
 * wake-up then restores the DTZPC registers through the secure world; the
 * secure camera monitor call relies on that. The generic domain code keeps
 * a domain that was on at boot until all of its consumers have bound a
 * driver, which never happens for the camera blocks without one, so release
 * them here.
 */
static int __init exynos9810_pd_release(void)
{
	struct device_node *np;

	for_each_compatible_node(np, NULL, "samsung,exynos9810-pd")
		of_genpd_sync_state(np);
	return 0;
}
late_initcall_sync(exynos9810_pd_release);

MODULE_DESCRIPTION("Exynos 9810 local power domains");
MODULE_LICENSE("GPL");
