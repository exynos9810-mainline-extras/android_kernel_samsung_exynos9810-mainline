// SPDX-License-Identifier: GPL-2.0
/*
 * Exynos 9810 thermal sensors read through the ACPM (APM firmware) TMU channel.
 *
 * The APM firmware samples the four TMU sensors itself (BIG, LITTLE, G3D, ISP)
 * and also enforces its own hardware trip points. The AP only asks it for the
 * current temperature of a zone, so there is no register programming here.
 * That makes this driver the Linux-side throttling path: it exposes each
 * sensor to the thermal framework, which applies the trips and cooling maps
 * from the device tree (cpufreq cooling) and powers off at the critical trip.
 *
 * Protocol (ported from the vendor 4.9 driver, exynos_acpm_tmu.c): four-word
 * messages on the TMU channel. Word 0 carries the context/sequence, word 1
 * the request type (byte 0) and zone id (byte 2). In the reply byte 1 of
 * word 1 is a signed status, byte 3 is the temperature in degrees Celsius and
 * byte 0 of word 2 is the firmware's thermal state.
 *
 * UNVERIFIED on hardware: layout and semantics come from reading the vendor
 * driver only.
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/slab.h>
#include <linux/soc/samsung/exynos9810-acpm.h>
#include <linux/thermal.h>

#define TMU_IPC_INIT		0x01
#define TMU_IPC_READ_TEMP	0x02

#define TMU_REQ_TYPE		GENMASK(7, 0)
#define TMU_REQ_TZID		GENMASK(23, 16)
#define TMU_RESP_RET		GENMASK(15, 8)
#define TMU_RESP_TEMP		GENMASK(31, 24)
#define TMU_RESP_STAT		GENMASK(7, 0)

#define TMU_NUM_ZONES		4

/* The firmware reports a u8; anything outside this is a bad reply */
#define TMU_TEMP_MIN_C		1
#define TMU_TEMP_MAX_C		200

struct acpm_tmu {
	struct device *dev;
	struct exynos9810_acpm *acpm;
	unsigned int channel;
	struct mutex lock;
};

struct acpm_tmu_zone {
	struct acpm_tmu *tmu;
	unsigned int id;
};

static int acpm_tmu_xfer(struct acpm_tmu *tmu, u8 type, u8 tzid, u32 *resp1, u32 *resp2)
{
	u32 cmd[4] = {};
	int ret;

	cmd[1] = FIELD_PREP(TMU_REQ_TYPE, type) | FIELD_PREP(TMU_REQ_TZID, tzid);

	mutex_lock(&tmu->lock);
	ret = exynos9810_acpm_xfer(tmu->acpm, tmu->channel, cmd);
	mutex_unlock(&tmu->lock);
	if (ret)
		return ret;

	if (resp1)
		*resp1 = cmd[1];
	if (resp2)
		*resp2 = cmd[2];
	return 0;
}

static int acpm_tmu_get_temp(struct thermal_zone_device *tz, int *temp)
{
	struct acpm_tmu_zone *zone = thermal_zone_device_priv(tz);
	u32 r1, r2;
	int ret, celsius;

	ret = acpm_tmu_xfer(zone->tmu, TMU_IPC_READ_TEMP, zone->id, &r1, &r2);
	if (ret)
		return ret;

	if ((s8)FIELD_GET(TMU_RESP_RET, r1) < 0)
		return -EIO;

	celsius = FIELD_GET(TMU_RESP_TEMP, r1);
	if (celsius < TMU_TEMP_MIN_C || celsius > TMU_TEMP_MAX_C)
		return -EIO;

	*temp = celsius * 1000;
	return 0;
}

static const struct thermal_zone_device_ops acpm_tmu_ops = {
	.get_temp = acpm_tmu_get_temp,
};

static int acpm_tmu_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct acpm_tmu *tmu;
	struct acpm_tmu_zone *zone;
	struct thermal_zone_device *tz;
	u32 r1;
	int i, ret, registered = 0;

	tmu = devm_kzalloc(dev, sizeof(*tmu), GFP_KERNEL);
	if (!tmu)
		return -ENOMEM;
	tmu->dev = dev;
	mutex_init(&tmu->lock);

	tmu->acpm = exynos9810_acpm_get(dev->of_node, &tmu->channel);
	if (IS_ERR(tmu->acpm))
		return dev_err_probe(dev, PTR_ERR(tmu->acpm), "no ACPM interface\n");

	/* Let the firmware know the AP side is up; the reply lists capabilities */
	ret = acpm_tmu_xfer(tmu, TMU_IPC_INIT, 0, &r1, NULL);
	if (ret)
		dev_warn(dev, "TMU init request failed: %d\n", ret);

	for (i = 0; i < TMU_NUM_ZONES; i++) {
		zone = devm_kzalloc(dev, sizeof(*zone), GFP_KERNEL);
		if (!zone)
			return -ENOMEM;
		zone->tmu = tmu;
		zone->id = i;

		/* Zones that the DT does not describe return -ENODEV; that is fine */
		tz = devm_thermal_of_zone_register(dev, i, zone, &acpm_tmu_ops);
		if (IS_ERR(tz)) {
			if (PTR_ERR(tz) != -ENODEV)
				dev_warn(dev, "zone %d: %pe\n", i, tz);
			continue;
		}
		registered++;
	}

	if (!registered)
		return dev_err_probe(dev, -ENODEV, "no thermal zones registered\n");

	dev_info(dev, "%d thermal zones via ACPM channel %u\n", registered, tmu->channel);
	return 0;
}

static const struct of_device_id acpm_tmu_of_match[] = {
	{ .compatible = "samsung,exynos9810-acpm-tmu" },
	{ }
};
MODULE_DEVICE_TABLE(of, acpm_tmu_of_match);

static struct platform_driver acpm_tmu_driver = {
	.probe = acpm_tmu_probe,
	.driver = {
		.name = "exynos9810-acpm-tmu",
		.of_match_table = acpm_tmu_of_match,
		.suppress_bind_attrs = true,
	},
};
builtin_platform_driver(acpm_tmu_driver);

MODULE_DESCRIPTION("Exynos 9810 ACPM thermal sensor driver");
MODULE_LICENSE("GPL");
