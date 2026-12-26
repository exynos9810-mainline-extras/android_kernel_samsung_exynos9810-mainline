// SPDX-License-Identifier: GPL-2.0
/*
 * Maxim MAX77705 USB-C controller (UIC) - USB data path and cable detection
 *
 * The MAX77705 sits between the USB receptacle and the SoC. Its UIC firmware
 * handles CC/PD itself and exposes the result through a small register file at
 * I2C address 0x25. Before the SoC's D+/D- pair is connected to the cable the
 * "COMMAND_CONTROL1" opcode has to be sent to route the switch to the AP.
 *
 * The port is dual role. As a sink it is a USB device; with something on the
 * other end that wants power it becomes a source and USB host, and the UIC
 * itself turns the 5 V boost of the chip's charger on.
 *
 * Register/opcode layout derived from the Samsung 4.9 driver
 * (drivers/muic/max77705-muic.c, drivers/ccic/max77705_usbc.c).
 */
#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/mfd/core.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/power_supply.h>
#include <linux/regmap.h>
#include <linux/usb/role.h>
#include <linux/usb/typec.h>

#define USBC_I2C_ADDR			0x25

#define REG_UIC_HW_REV			0x00
#define REG_UIC_FW_REV			0x01
#define REG_UIC_INT			0x02
#define REG_CC_INT			0x03
#define REG_PD_INT			0x04
#define REG_VDM_INT			0x05
#define REG_USBC_STATUS1		0x06
#define REG_USBC_STATUS2		0x07
#define REG_BC_STATUS			0x08
#define REG_CC_STATUS0			0x0a
#define REG_CC_STATUS1			0x0b
#define REG_UIC_INT_M			0x0e
#define REG_CC_INT_M			0x0f
#define REG_PD_INT_M			0x10
#define REG_VDM_INT_M			0x11

#define REG_AP_DATAOUT0			0x21	/* opcode, then up to 31 data bytes */
#define REG_AP_DATAOUT_END		0x41	/* write 0 to submit a short command */
#define REG_AP_DATAIN0			0x51	/* response */

#define OP_COMMAND_CONTROL1_WRITE	0x06
#define OP_AUTO_VBUS_WRITE		0x54
#define AUTO_VBUS_ON			0x02	/* the UIC drives VBUS as a source */
/* switch value: NoBCComp[7] RCPS[6] D+[5:3] D-[2:0]; 1 = USB, 3 = UART, 7 = open */
#define COM_OPEN			0x3f
#define COM_USB				0x09
#define COM_UART			0x9b

#define UIC_INT_APCMDRES		BIT(7)
#define CC_INT_CCSTAT			BIT(0)
#define BC_STATUS_VBUSDET		BIT(7)
#define BC_STATUS_CHGTYP_MASK		GENMASK(1, 0)
#define BC_STATUS_PRCHGTYP_MASK		GENMASK(5, 3)
#define CC_STATUS0_CCSTAT_MASK		GENMASK(2, 0)
#define CC_STATUS0_CCISTAT_MASK		GENMASK(5, 4)
#define CC_STATUS0_CCPINSTAT_MASK	GENMASK(7, 6)

/* ChgTyp: what the BC1.2 detection found */
#define CHGTYP_SDP			1
#define CHGTYP_CDP			2
#define CHGTYP_DCP			3

/* CCStat: what is attached, named after our own role */
#define CCSTAT_SINK			1
#define CCSTAT_SOURCE			2

/* CCPinStat: the CC pin in use */
#define CCPINSTAT_CC2			2

/* CCIStat: the current the source advertises */
#define CCISTAT_1_5A			2
#define CCISTAT_3_0A			3

struct max77705_usbc {
	struct device *dev;
	struct regmap *map;
	struct mutex lock;
	bool path_usb;
	struct typec_port *port;
	struct typec_partner *partner;
	struct usb_role_switch *role_sw;
	bool host;

	/* what the port offers, for the charger */
	struct power_supply *psy;
	enum power_supply_usb_type usb_type;
	int current_max;
};

static const struct regmap_config max77705_usbc_regmap = {
	.reg_bits = 8,
	.val_bits = 8,
	.max_register = 0x71,
	.cache_type = REGCACHE_NONE,
};

static int max77705_usbc_opcode(struct max77705_usbc *u, u8 opcode, const u8 *data, unsigned int len)
{
	u8 buf[1 + 31] = { opcode };
	int ret;

	if (len > 31)
		return -EINVAL;
	memcpy(buf + 1, data, len);

	ret = regmap_bulk_write(u->map, REG_AP_DATAOUT0, buf, len + 1);
	if (ret)
		return ret;
	if (len < 31)
		ret = regmap_write(u->map, REG_AP_DATAOUT_END, 0);
	return ret;
}

static int max77705_usbc_set_path(struct max77705_usbc *u, u8 path)
{
	int ret = max77705_usbc_opcode(u, OP_COMMAND_CONTROL1_WRITE, &path, 1);

	if (ret)
		dev_err(u->dev, "path switch to %u failed: %d\n", path, ret);
	else
		dev_info(u->dev, "USB path switch %#x -> %s\n", path,
			 path == COM_USB ? "AP USB" : path == COM_UART ? "AP UART" : "open");
	return ret;
}

static void max77705_usbc_update_port(struct max77705_usbc *u, unsigned int cc0, bool vbus)
{
	unsigned int ccstat = FIELD_GET(CC_STATUS0_CCSTAT_MASK, cc0);
	struct typec_partner_desc desc = { };
	bool attached;

	/* VBUS covers cables whose CC resistor the controller does not report */
	attached = ccstat == CCSTAT_SINK || ccstat == CCSTAT_SOURCE || vbus;

	switch (FIELD_GET(CC_STATUS0_CCISTAT_MASK, cc0)) {
	case CCISTAT_1_5A:
		typec_set_pwr_opmode(u->port, TYPEC_PWR_MODE_1_5A);
		break;
	case CCISTAT_3_0A:
		typec_set_pwr_opmode(u->port, TYPEC_PWR_MODE_3_0A);
		break;
	default:
		typec_set_pwr_opmode(u->port, TYPEC_PWR_MODE_USB);
		break;
	}

	if (attached && !u->partner) {
		u->partner = typec_register_partner(u->port, &desc);
		if (IS_ERR(u->partner)) {
			dev_err(u->dev, "cannot register partner: %pe\n", u->partner);
			u->partner = NULL;
		}
	} else if (!attached && u->partner) {
		typec_unregister_partner(u->partner);
		u->partner = NULL;
	}
}

/* Follow the CC pins: host and source while something there wants power */
static void max77705_usbc_set_role(struct max77705_usbc *u, bool host)
{
	int ret;

	if (host == u->host)
		return;

	ret = usb_role_switch_set_role(u->role_sw,
				       host ? USB_ROLE_HOST : USB_ROLE_DEVICE);
	if (ret) {
		dev_err(u->dev, "cannot switch to %s role: %d\n",
			host ? "host" : "device", ret);
		return;
	}
	u->host = host;
	typec_set_pwr_role(u->port, host ? TYPEC_SOURCE : TYPEC_SINK);
	typec_set_data_role(u->port, host ? TYPEC_HOST : TYPEC_DEVICE);
	dev_info(u->dev, "USB %s\n", host ? "host" : "device");
}

/* Input currents of the vendor's charging table, in microamperes */
static void max77705_usbc_update_supply(struct max77705_usbc *u,
					unsigned int bc, unsigned int cc0,
					bool host)
{
	enum power_supply_usb_type type = POWER_SUPPLY_USB_TYPE_UNKNOWN;
	int cur = 0;

	if (!host && (bc & BC_STATUS_VBUSDET)) {
		switch (FIELD_GET(BC_STATUS_CHGTYP_MASK, bc)) {
		case CHGTYP_DCP:
			type = POWER_SUPPLY_USB_TYPE_DCP;
			cur = 1800000;
			break;
		case CHGTYP_CDP:
			type = POWER_SUPPLY_USB_TYPE_CDP;
			cur = 1500000;
			break;
		case CHGTYP_SDP:
			type = POWER_SUPPLY_USB_TYPE_SDP;
			cur = 475000;
			break;
		default:
			cur = 475000;
			break;
		}

		/* a Type-C source may allow more than its data lines tell */
		switch (FIELD_GET(CC_STATUS0_CCISTAT_MASK, cc0)) {
		case CCISTAT_1_5A:
			cur = max(cur, 1500000);
			break;
		case CCISTAT_3_0A:
			cur = max(cur, 1800000);
			break;
		}
	}

	if (type == u->usb_type && cur == u->current_max)
		return;

	WRITE_ONCE(u->usb_type, type);
	WRITE_ONCE(u->current_max, cur);
	dev_info(u->dev, "input current %d mA\n", cur / 1000);
	power_supply_changed(u->psy);
}

static int max77705_usbc_psy_get(struct power_supply *psy,
				 enum power_supply_property psp,
				 union power_supply_propval *val)
{
	struct max77705_usbc *u = power_supply_get_drvdata(psy);

	switch (psp) {
	case POWER_SUPPLY_PROP_ONLINE:
		val->intval = READ_ONCE(u->current_max) > 0;
		return 0;
	case POWER_SUPPLY_PROP_USB_TYPE:
		val->intval = READ_ONCE(u->usb_type);
		return 0;
	case POWER_SUPPLY_PROP_CURRENT_MAX:
		val->intval = READ_ONCE(u->current_max);
		return 0;
	case POWER_SUPPLY_PROP_VOLTAGE_MAX:
		val->intval = 5000000;
		return 0;
	default:
		return -EINVAL;
	}
}

static const enum power_supply_property max77705_usbc_psy_props[] = {
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_USB_TYPE,
	POWER_SUPPLY_PROP_CURRENT_MAX,
	POWER_SUPPLY_PROP_VOLTAGE_MAX,
};

static const struct power_supply_desc max77705_usbc_psy_desc = {
	.name = "max77705-usbc",
	.type = POWER_SUPPLY_TYPE_USB,
	.usb_types = BIT(POWER_SUPPLY_USB_TYPE_UNKNOWN) |
		     BIT(POWER_SUPPLY_USB_TYPE_SDP) |
		     BIT(POWER_SUPPLY_USB_TYPE_CDP) |
		     BIT(POWER_SUPPLY_USB_TYPE_DCP),
	.properties = max77705_usbc_psy_props,
	.num_properties = ARRAY_SIZE(max77705_usbc_psy_props),
	.get_property = max77705_usbc_psy_get,
};

static char *max77705_usbc_supplied_to[] = { "max77705-charger" };

static void max77705_usbc_report(struct max77705_usbc *u, const char *why, unsigned int uic_int)
{
	unsigned int st1 = 0, st2 = 0, bc = 0, cc0 = 0, cc1 = 0;
	enum typec_orientation orientation;
	bool host, connected;

	regmap_read(u->map, REG_USBC_STATUS1, &st1);
	regmap_read(u->map, REG_USBC_STATUS2, &st2);
	regmap_read(u->map, REG_BC_STATUS, &bc);
	regmap_read(u->map, REG_CC_STATUS0, &cc0);
	regmap_read(u->map, REG_CC_STATUS1, &cc1);

	dev_info(u->dev, "%s: uic_int %#x status1 %#x status2 %#x bc %#x cc0 %#x cc1 %#x\n",
		 why, uic_int, st1, st2, bc, cc0, cc1);

	host = FIELD_GET(CC_STATUS0_CCSTAT_MASK, cc0) == CCSTAT_SOURCE;
	connected = host || (bc & BC_STATUS_VBUSDET);

	if (connected && !u->path_usb) {
		/* something is there: hand D+/D- to the SoC's USB controller */
		if (!max77705_usbc_set_path(u, COM_USB))
			u->path_usb = true;
	} else if (!connected) {
		u->path_usb = false;
	}

	/* the PHY has to be on the right lanes before the controller starts */
	if (!connected)
		orientation = TYPEC_ORIENTATION_NONE;
	else if (FIELD_GET(CC_STATUS0_CCPINSTAT_MASK, cc0) == CCPINSTAT_CC2)
		orientation = TYPEC_ORIENTATION_REVERSE;
	else
		orientation = TYPEC_ORIENTATION_NORMAL;
	typec_set_orientation(u->port, orientation);

	max77705_usbc_set_role(u, host);
	max77705_usbc_update_supply(u, bc, cc0, host);
	max77705_usbc_update_port(u, cc0, bc & BC_STATUS_VBUSDET);
}

static irqreturn_t max77705_usbc_irq(int irq, void *data)
{
	struct max77705_usbc *u = data;
	unsigned int uic_int = 0, dummy;

	mutex_lock(&u->lock);
	regmap_read(u->map, REG_UIC_INT, &uic_int);	/* read clears */
	/* the other interrupt registers must be read as well, or the line stays asserted */
	regmap_read(u->map, REG_CC_INT, &dummy);
	regmap_read(u->map, REG_PD_INT, &dummy);
	regmap_read(u->map, REG_VDM_INT, &dummy);
	max77705_usbc_report(u, "irq", uic_int);
	mutex_unlock(&u->lock);

	return IRQ_HANDLED;
}

static void max77705_usbc_unregister_port(void *data)
{
	struct max77705_usbc *u = data;

	if (u->partner)
		typec_unregister_partner(u->partner);
	typec_unregister_port(u->port);
}

static void max77705_usbc_put_role_switch(void *data)
{
	struct max77705_usbc *u = data;

	usb_role_switch_put(u->role_sw);
}

static int max77705_usbc_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	struct i2c_client *parent = to_i2c_client(dev->parent);
	struct i2c_client *usbc;
	struct typec_capability cap = {
		.type = TYPEC_PORT_DRP,
		.data = TYPEC_PORT_DRD,
		.prefer_role = TYPEC_NO_PREFERRED_ROLE,
		.revision = USB_TYPEC_REV_1_2,
		.fwnode = dev_fwnode(&pdev->dev),
	};
	struct power_supply_config psy_cfg = {
		.supplied_to = max77705_usbc_supplied_to,
		.num_supplicants = ARRAY_SIZE(max77705_usbc_supplied_to),
	};
	struct max77705_usbc *u;
	unsigned int hw, fw;
	int irq, ret;

	u = devm_kzalloc(dev, sizeof(*u), GFP_KERNEL);
	if (!u)
		return -ENOMEM;
	u->dev = dev;
	mutex_init(&u->lock);

	usbc = devm_i2c_new_dummy_device(dev, parent->adapter, USBC_I2C_ADDR);
	if (IS_ERR(usbc))
		return dev_err_probe(dev, PTR_ERR(usbc), "cannot create USBC client\n");

	u->map = devm_regmap_init_i2c(usbc, &max77705_usbc_regmap);
	if (IS_ERR(u->map))
		return PTR_ERR(u->map);

	ret = regmap_read(u->map, REG_UIC_HW_REV, &hw);
	if (ret)
		return dev_err_probe(dev, ret, "UIC not answering at %#x\n", USBC_I2C_ADDR);
	regmap_read(u->map, REG_UIC_FW_REV, &fw);
	dev_info(dev, "UIC hw rev %#x fw rev %#x\n", hw, fw);

	u->role_sw = fwnode_usb_role_switch_get(dev_fwnode(dev));
	if (IS_ERR(u->role_sw))
		return dev_err_probe(dev, PTR_ERR(u->role_sw),
				     "cannot get the USB role switch\n");
	ret = devm_add_action_or_reset(dev, max77705_usbc_put_role_switch, u);
	if (ret)
		return ret;

	u->port = typec_register_port(dev, &cap);
	if (IS_ERR(u->port))
		return dev_err_probe(dev, PTR_ERR(u->port), "cannot register Type-C port\n");
	ret = devm_add_action_or_reset(dev, max77705_usbc_unregister_port, u);
	if (ret)
		return ret;

	psy_cfg.drv_data = u;
	u->psy = devm_power_supply_register(dev, &max77705_usbc_psy_desc, &psy_cfg);
	if (IS_ERR(u->psy))
		return dev_err_probe(dev, PTR_ERR(u->psy), "cannot register power supply\n");

	/* Attach and detach from the CC side; PD and VDM details stay masked for now */
	regmap_write(u->map, REG_CC_INT_M, 0xff & ~CC_INT_CCSTAT);
	regmap_write(u->map, REG_PD_INT_M, 0xff);
	regmap_write(u->map, REG_VDM_INT_M, 0xff);
	regmap_write(u->map, REG_UIC_INT_M, 0x04);

	ret = max77705_usbc_opcode(u, OP_AUTO_VBUS_WRITE,
				   &(const u8){ AUTO_VBUS_ON }, 1);
	if (ret)
		dev_warn(dev, "cannot set up VBUS for host mode: %d\n", ret);

	irq = platform_get_irq(pdev, 0);
	if (irq < 0)
		return irq;

	ret = devm_request_threaded_irq(dev, irq, NULL, max77705_usbc_irq, IRQF_ONESHOT,
					dev_name(dev), u);
	if (ret)
		return dev_err_probe(dev, ret, "cannot request IRQ %d\n", irq);

	/* The cable may already be plugged in (we are most likely booted over USB). */
	mutex_lock(&u->lock);
	max77705_usbc_report(u, "probe", 0);
	mutex_unlock(&u->lock);

	return 0;
}

static const struct of_device_id max77705_usbc_of_match[] = {
	{ .compatible = "maxim,max77705-usbc" },
	{ }
};

static struct platform_driver max77705_usbc_driver = {
	.driver = {
		.name = "max77705-usbc",
		.of_match_table = max77705_usbc_of_match,
	},
	.probe = max77705_usbc_probe,
};
builtin_platform_driver(max77705_usbc_driver);

MODULE_DESCRIPTION("Maxim MAX77705 USB-C controller (data path, cable detection)");
MODULE_LICENSE("GPL");
