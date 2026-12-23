/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Samsung S2MPB02 flash / IR LED driver: interface for the camera driver
 */
#ifndef __LINUX_LEDS_S2MPB02_H
#define __LINUX_LEDS_S2MPB02_H

#include <linux/errno.h>
#include <linux/types.h>

#if IS_ENABLED(CONFIG_LEDS_S2MPB02)
/* IR LED (iris scanner) pulse parameters, in the units of the 4.9 camera ABI */
int s2mpb02_ir_led_current(u32 current_value);
int s2mpb02_ir_led_pulse_width(u32 width);
int s2mpb02_ir_led_pulse_delay(u32 delay);
int s2mpb02_ir_led_max_time(u32 max_time);
/* switch the rear torch between the movie level and the configured level */
int s2mpb02_set_torch_current(bool torch_mode);
/* program the rear torch current, in steps of 20 mA */
int s2mpb02_set_torch_step(u32 step);
#else
static inline int s2mpb02_ir_led_current(u32 current_value) { return -ENODEV; }
static inline int s2mpb02_ir_led_pulse_width(u32 width) { return -ENODEV; }
static inline int s2mpb02_ir_led_pulse_delay(u32 delay) { return -ENODEV; }
static inline int s2mpb02_ir_led_max_time(u32 max_time) { return -ENODEV; }
static inline int s2mpb02_set_torch_current(bool torch_mode) { return -ENODEV; }
static inline int s2mpb02_set_torch_step(u32 step) { return -ENODEV; }
#endif

#endif /* __LINUX_LEDS_S2MPB02_H */
