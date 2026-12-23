/* SPDX-License-Identifier: GPL-2.0 */
/* Samsung's sensor HAL looks for its devices below /sys/class/sec and /sys/class/sensors */
#ifndef _SSP_SEC_H
#define _SSP_SEC_H

#include <linux/bcm477x_bbd.h>
#include <linux/device.h>

int sensors_create_symlink(struct input_dev *inputdev);
void sensors_remove_symlink(struct input_dev *inputdev);
int sensors_register(struct device *dev, void *drvdata,
		     struct device_attribute *attributes[], char *name);
void sensors_unregister(struct device *dev, struct device_attribute *attributes[]);
void destroy_sensor_class(void);

#endif
