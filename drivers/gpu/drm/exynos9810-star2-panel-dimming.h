/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * S6E3HA8 STAR2_A3_S0 panel dimming data
 *
 * Header file for S6E3HA8 Dimming Driver
 *
 * Copyright (c) 2016 Samsung Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __EXYNOS9810_STAR2_PANEL_DIMMING_H__
#define __EXYNOS9810_STAR2_PANEL_DIMMING_H__

#include "exynos9810-panel-dimming.h"

/*
 * PANEL INFORMATION
 * LDI : S6E3HA8
 * PANEL : STAR2_A3_S0
 */
/* gray scale offset values */
static s32 star2_a3_s0_rtbl2nit[11] = { 0, 0, 24, 23, 22, 20, 18, 13, 7, 4, 0 };
static s32 star2_a3_s0_rtbl3nit[11] = { 0, 0, 22, 21, 18, 16, 14, 10, 5, 3, 0 };
static s32 star2_a3_s0_rtbl4nit[11] = { 0, 0, 20, 19, 16, 13, 11, 9, 5, 3, 0 };
static s32 star2_a3_s0_rtbl5nit[11] = { 0, 0, 18, 17, 14, 11, 10, 8, 4, 3, 0 };
static s32 star2_a3_s0_rtbl6nit[11] = { 0, 0, 17, 16, 13, 10, 8, 6, 4, 2, 0 };
static s32 star2_a3_s0_rtbl7nit[11] = { 0, 0, 17, 16, 13, 10, 8, 6, 3, 2, 0 };
static s32 star2_a3_s0_rtbl8nit[11] = { 0, 0, 16, 15, 11, 9, 7, 6, 3, 2, 0 };
static s32 star2_a3_s0_rtbl9nit[11] = { 0, 0, 16, 15, 10, 8, 6, 5, 2, 2, 0 };
static s32 star2_a3_s0_rtbl10nit[11] = { 0, 0, 16, 15, 10, 8, 6, 5, 3, 3, 0 };
static s32 star2_a3_s0_rtbl11nit[11] = { 0, 0, 16, 15, 10, 9, 7, 5, 3, 2, 0 };
static s32 star2_a3_s0_rtbl12nit[11] = { 0, 0, 17, 16, 11, 9, 7, 5, 3, 2, 0 };
static s32 star2_a3_s0_rtbl13nit[11] = { 0, 0, 16, 15, 11, 9, 7, 6, 3, 2, 0 };
static s32 star2_a3_s0_rtbl14nit[11] = { 0, 0, 17, 16, 12, 10, 8, 7, 4, 2, 0 };
static s32 star2_a3_s0_rtbl15nit[11] = { 0, 0, 17, 16, 12, 10, 8, 7, 4, 2, 0 };
static s32 star2_a3_s0_rtbl16nit[11] = { 0, 0, 17, 16, 12, 10, 8, 7, 3, 2, 0 };
static s32 star2_a3_s0_rtbl17nit[11] = { 0, 0, 15, 14, 10, 7, 6, 5, 3, 2, 0 };
static s32 star2_a3_s0_rtbl18nit[11] = { 0, 0, 15, 14, 10, 7, 6, 5, 3, 2, 0 };
static s32 star2_a3_s0_rtbl19nit[11] = { 0, 0, 14, 13, 9, 6, 5, 5, 3, 2, 0 };
static s32 star2_a3_s0_rtbl20nit[11] = { 0, 0, 13, 12, 9, 7, 6, 5, 3, 1, 0 };
static s32 star2_a3_s0_rtbl21nit[11] = { 0, 0, 13, 12, 9, 7, 7, 4, 3, 2, 0 };
static s32 star2_a3_s0_rtbl23nit[11] = { 0, 0, 13, 12, 8, 6, 6, 4, 3, 1, 0 };
static s32 star2_a3_s0_rtbl24nit[11] = { 0, 0, 12, 11, 7, 6, 6, 3, 3, 1, 0 };
static s32 star2_a3_s0_rtbl26nit[11] = { 0, 0, 12, 11, 7, 5, 5, 3, 2, 1, 0 };
static s32 star2_a3_s0_rtbl27nit[11] = { 0, 0, 12, 10, 7, 5, 4, 3, 2, 1, 0 };
static s32 star2_a3_s0_rtbl29nit[11] = { 0, 0, 11, 10, 7, 5, 5, 4, 3, 1, 0 };
static s32 star2_a3_s0_rtbl31nit[11] = { 0, 0, 9, 8, 6, 4, 4, 3, 3, 1, 0 };
static s32 star2_a3_s0_rtbl33nit[11] = { 0, 0, 9, 8, 6, 4, 3, 2, 2, 1, 0 };
static s32 star2_a3_s0_rtbl35nit[11] = { 0, 0, 9, 8, 5, 3, 3, 2, 1, 1, 0 };
static s32 star2_a3_s0_rtbl37nit[11] = { 0, 0, 8, 7, 5, 3, 3, 2, 1, 1, 0 };
static s32 star2_a3_s0_rtbl39nit[11] = { 0, 0, 8, 7, 5, 3, 3, 2, 1, 1, 0 };
static s32 star2_a3_s0_rtbl42nit[11] = { 0, 0, 7, 6, 5, 2, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl45nit[11] = { 0, 0, 6, 5, 4, 2, 3, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl48nit[11] = { 0, 0, 6, 5, 4, 2, 3, 2, 1, 1, 0 };
static s32 star2_a3_s0_rtbl51nit[11] = { 0, 0, 5, 4, 4, 2, 2, 1, 1, 1, 0 };
static s32 star2_a3_s0_rtbl54nit[11] = { 0, 0, 5, 4, 4, 2, 2, 1, 1, 1, 0 };
static s32 star2_a3_s0_rtbl57nit[11] = { 0, 0, 5, 4, 3, 1, 1, 1, 1, 2, 0 };
static s32 star2_a3_s0_rtbl61nit[11] = { 0, 0, 5, 3, 2, 1, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl65nit[11] = { 0, 0, 4, 3, 2, 1, 2, 2, 1, 2, 0 };
static s32 star2_a3_s0_rtbl69nit[11] = { 0, 0, 4, 3, 2, 1, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl73nit[11] = { 0, 0, 4, 3, 2, 1, 2, 3, 3, 2, 0 };
static s32 star2_a3_s0_rtbl78nit[11] = { 0, 0, 4, 3, 2, 1, 2, 2, 3, 2, 0 };
static s32 star2_a3_s0_rtbl83nit[11] = { 0, 0, 4, 3, 2, 2, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl88nit[11] = { 0, 0, 4, 3, 2, 2, 3, 3, 3, 3, 0 };
static s32 star2_a3_s0_rtbl94nit[11] = { 0, 0, 4, 3, 2, 1, 2, 3, 3, 2, 0 };
static s32 star2_a3_s0_rtbl100nit[11] = { 0, 0, 4, 3, 1, 2, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl106nit[11] = { 0, 0, 4, 3, 2, 2, 3, 3, 2, 2, 0 };
static s32 star2_a3_s0_rtbl113nit[11] = { 0, 0, 4, 3, 2, 2, 3, 3, 2, 2, 0 };
static s32 star2_a3_s0_rtbl120nit[11] = { 0, 0, 3, 1, 1, 2, 2, 3, 2, 2, 0 };
static s32 star2_a3_s0_rtbl128nit[11] = { 0, 0, 2, 1, 1, 1, 2, 2, 2, 2, 0 };
static s32 star2_a3_s0_rtbl136nit[11] = { 0, 0, 3, 2, 1, 1, 2, 2, 3, 2, 0 };
static s32 star2_a3_s0_rtbl145nit[11] = { 0, 0, 2, 2, 1, 1, 2, 2, 3, 4, 0 };
static s32 star2_a3_s0_rtbl154nit[11] = { 0, 0, 2, 1, 1, 1, 0, 3, 3, 1, 0 };
static s32 star2_a3_s0_rtbl164nit[11] = { 0, 0, 2, 1, 1, 1, 0, 3, 3, 2, 0 };
static s32 star2_a3_s0_rtbl174nit[11] = { 0, 0, 2, 1, 1, 1, 0, 3, 3, 2, 0 };
static s32 star2_a3_s0_rtbl185nit[11] = { 0, 0, 2, 1, 1, 1, 1, 3, 4, 3, 0 };
static s32 star2_a3_s0_rtbl197nit[11] = { 0, 0, 1, 0, 0, 0, 0, 2, 3, 2, 0 };
static s32 star2_a3_s0_rtbl210nit[11] = { 0, 0, 1, 0, 0, 0, 0, 1, 3, 1, 0 };
static s32 star2_a3_s0_rtbl223nit[11] = { 0, 0, 1, 0, 0, 0, 0, 1, 3, 1, 0 };
static s32 star2_a3_s0_rtbl237nit[11] = { 0, 0, 1, 0, -1, 0, 0, 1, 3, 1, 0 };
static s32 star2_a3_s0_rtbl253nit[11] = { 0, 0, 0, 0, 0, 0, 0, 1, 3, 1, 0 };
static s32 star2_a3_s0_rtbl269nit[11] = { 0, 0, 0, -1, -2, -1, -1, 0, 1, 0, 0 };
static s32 star2_a3_s0_rtbl286nit[11] = { 0, 0, 0, -1, -2, -1, -1, 0, 2, 1, 0 };
static s32 star2_a3_s0_rtbl301nit[11] = { 0, 0, 0, -1, -2, -1, -1, 0, 2, 1, 0 };
static s32 star2_a3_s0_rtbl317nit[11] = { 0, 0, 0, -1, -2, -1, -1, -1, 2, 0, 0 };
static s32 star2_a3_s0_rtbl333nit[11] = { 0, 0, 0, -1, -2, -1, -1, -1, 2, 0, 0 };
static s32 star2_a3_s0_rtbl340nit[11] = { 0, 0, 0, -1, -2, -1, -1, -1, 2, 0, 0 };
static s32 star2_a3_s0_rtbl347nit[11] = { 0, 0, 0, -2, -3, -1, -1, -1, 2, 0, 0 };
static s32 star2_a3_s0_rtbl354nit[11] = { 0, 0, 0, -2, -3, -1, -1, -1, 0, 1, 0 };
static s32 star2_a3_s0_rtbl362nit[11] = { 0, 0, 0, -2, -3, -1, -1, -1, 0, 1, 0 };
static s32 star2_a3_s0_rtbl369nit[11] = { 0, 0, 0, -2, -3, -2, -2, -1, 0, 0, 0 };
static s32 star2_a3_s0_rtbl376nit[11] = { 0, 0, 0, -2, -3, -1, -1, -1, 0, -1, 0 };
static s32 star2_a3_s0_rtbl384nit[11] = { 0, 0, 0, -1, -1, -1, -1, -1, -1, -1, 0 };
static s32 star2_a3_s0_rtbl392nit[11] = { 0, 0, 0, -1, -1, -1, -1, -2, -1, -1, 0 };
static s32 star2_a3_s0_rtbl400nit[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* rgb color offset values */
static s32 star2_a3_s0_ctbl2nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -3, -11, -1, -5, -9, -1, -9, -7, 0, -5, 0, -2, -5, -6, 1, -4, -1, 0, -2, -1, 0, -2, -2, 1, -1 };
static s32 star2_a3_s0_ctbl3nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -4, -13, -1, -5, -9, 1, -8, -10, -1, -7, -10, 0, -7, -6, 0, -4, -1, 0, -1, 0, 0, -1, -1, 1, -1 };
static s32 star2_a3_s0_ctbl4nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -5, -9, 0, -10, -9, 1, -11, -8, 1, -9, -7, 0, -6, -5, 2, -3, 0, -1, -2, 0, 0, 0, -1, 1, -1 };
static s32 star2_a3_s0_ctbl5nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -6, -8, -2, -12, -9, 1, -9, -9, -1, -9, -8, 0, -7, -5, 1, -3, 0, 0, 0, 0, 0, 0, -1, 1, -1 };
static s32 star2_a3_s0_ctbl6nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -4, -7, -2, -11, -10, 0, -12, -6, 0, -7, -7, -2, -7, -4, 1, -3, -1, 0, -1, 0, 0, 0, 0, 1, 0 };
static s32 star2_a3_s0_ctbl7nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -5, -7, 2, -11, -11, -1, -12, -6, 0, -8, -7, -2, -7, -5, 0, -4, 0, 0, 0, -1, 0, -2, 1, 0, 1 };
static s32 star2_a3_s0_ctbl8nit[33] = { 0, 0, 0, 0, 0, 0, -7, -1, -4, -7, -1, -13, -7, -1, -11, -6, 0, -6, -5, 0, -6, -4, 0, -4, -1, 0, 0, 1, 0, 0, 0, 1, 0 };
static s32 star2_a3_s0_ctbl9nit[33] = { 0, 0, 0, 0, 0, 0, -6, -1, -4, -5, -3, -15, -7, -2, -12, -3, 2, -5, -6, 0, -7, -3, 0, -3, 0, 1, 0, 1, 0, 0, 0, 1, 0 };
static s32 star2_a3_s0_ctbl10nit[33] = { 0, 0, 0, 0, 0, 0, -6, -1, -4, -3, 0, -14, -6, -2, -12, -3, 1, -6, -6, -1, -7, -3, 0, -3, 0, 0, 1, 0, 0, -1, 1, 1, 1 };
static s32 star2_a3_s0_ctbl11nit[33] = { 0, 0, 0, 0, 0, 0, -4, 0, -5, -4, -1, -15, -2, 3, -9, -5, -2, -8, -5, -1, -7, -4, 0, -3, 0, 0, 0, 0, 0, 0, 2, 1, 1 };
static s32 star2_a3_s0_ctbl12nit[33] = { 0, 0, 0, 0, 0, 0, -4, -1, -7, -3, -3, -15, -3, -1, -12, -5, -2, -8, -4, -1, -7, -4, 0, -3, 0, 0, 0, 0, 0, 0, 2, 1, 1 };
static s32 star2_a3_s0_ctbl13nit[33] = { 0, 0, 0, 0, 0, 0, -5, -1, -5, 2, 4, -12, -3, 0, -12, -2, -1, -6, -5, -1, -7, -3, 0, -3, 0, 0, 0, 0, 0, 0, 2, 1, 1 };
static s32 star2_a3_s0_ctbl14nit[33] = { 0, 0, 0, 0, 0, 0, 0, -1, -1, 0, 1, -13, -2, 1, -10, -4, -1, -9, -4, -1, -7, -3, 0, -3, -1, 0, 0, 0, 0, 0, 2, 1, 1 };
static s32 star2_a3_s0_ctbl15nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -1, -3, -4, -17, 0, 1, -10, -4, -2, -9, -4, 0, -7, -4, 0, -3, 0, 0, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl16nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -1, 2, 0, -14, -2, -1, -12, -4, -1, -8, -4, -2, -8, -3, 0, -3, -1, 0, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl17nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -1, 6, 2, -14, -2, -1, -11, -2, -1, -8, -3, 0, -6, -2, 1, -1, -1, 0, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl18nit[33] = { 0, 0, 0, 0, 0, 0, -3, -2, -3, 4, 2, -13, -3, -2, -13, -1, 0, -7, -4, -1, -7, -2, 0, -2, -1, 0, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl19nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 7, 3, -12, -1, 1, -11, -3, -1, -7, -1, 1, -4, -3, 0, -3, -1, -1, -1, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl20nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 5, 1, -14, -2, -2, -12, -3, 0, -6, 0, 2, -4, -2, 1, -2, 0, -1, 0, 0, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl21nit[33] = { 0, 0, 0, 0, 0, 0, -2, 0, -5, 3, 2, -13, -1, 0, -10, -3, 0, -5, -4, -1, -6, -2, 0, -2, 0, 0, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl23nit[33] = { 0, 0, 0, 0, 0, 0, -2, 0, -5, 2, -2, -17, 0, 0, -11, -1, -1, -4, -2, -1, -5, -1, 1, -1, -1, -1, -1, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl24nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, 4, -2, -16, -2, 0, -10, -2, -1, -5, -2, -1, -4, -2, 1, -1, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl26nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, 4, -3, -16, -1, 2, -8, -3, -1, -6, -1, 1, -3, -3, 0, -2, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl27nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, 4, -3, -16, -2, 0, -8, -5, -1, -6, 0, 1, -2, -3, 0, -2, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl29nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 5, 1, -16, 0, -1, -8, -3, -1, -6, -2, -1, -4, -2, 1, 0, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl31nit[33] = { 0, 0, 0, 0, 0, 0, -1, -2, -5, 3, 0, -14, 0, 0, -6, -1, 0, -3, 1, 0, -3, -2, 1, 0, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl33nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 5, 4, -14, 0, 0, -7, -1, 0, -3, -1, 0, -2, -2, 1, -1, 0, -1, 0, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl35nit[33] = { 0, 0, 0, 0, 0, 0, -1, -2, -5, 2, -1, -18, 2, 0, -6, 0, 0, -2, 0, 1, -1, -3, 0, -1, 0, 0, 1, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl37nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -6, 6, 3, -16, 1, 1, -5, -1, 1, -2, 0, -1, -2, -3, 0, -1, 0, 0, 1, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl39nit[33] = { 0, 0, 0, 0, 0, 0, -1, 0, -5, 5, -1, -16, 2, 1, -3, -1, 0, -3, 1, -1, -1, -4, 0, -1, 1, 0, 1, 0, 0, 0, 3, 1, 2 };
static s32 star2_a3_s0_ctbl42nit[33] = { 0, 0, 0, 0, 0, 0, -2, 0, -5, 8, 2, -15, 0, -1, -6, -1, 0, -4, 1, 2, 0, -2, -1, -2, 0, 0, 0, 1, 0, 1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl45nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 7, 2, -15, 4, 3, -1, -1, 0, -3, -1, -1, -1, 0, 1, 0, -1, -1, -2, -1, 0, 1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl48nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 5, 1, -14, 2, 2, -5, 0, 0, -2, 0, -1, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl51nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, 4, 3, -14, 1, -1, -4, -4, -3, -5, 0, -1, 0, 0, 1, 0, 1, 0, 1, -2, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl54nit[33] = { 0, 0, 0, 0, 0, 0, -2, -3, -5, 1, 1, -15, -2, -1, -6, 2, -1, 0, -1, -2, -1, 0, 0, -1, 1, 0, 1, -2, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl57nit[33] = { 0, 0, 0, 0, 0, 0, -1, -3, -8, -1, 0, -20, -1, -4, -7, 0, -2, -3, -1, -2, 0, 1, 2, 1, 2, 0, 1, -1, -1, -1, 2, 1, 2 };
static s32 star2_a3_s0_ctbl61nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -9, -1, 0, -18, 4, 1, -2, 1, 0, -1, 0, -1, 0, 1, 0, 1, -1, 0, 0, -1, -1, -1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl65nit[33] = { 0, 0, 0, 0, 0, 0, -3, -2, -5, 0, -1, -18, 4, -2, -2, -1, 0, -2, 0, -1, 0, -1, 0, -2, -1, -1, 0, 1, 1, 1, 2, 0, 2 };
static s32 star2_a3_s0_ctbl69nit[33] = { 0, 0, 0, 0, 0, 0, -3, -3, -6, -2, -1, -19, 3, -1, -2, 0, -2, -2, 2, 1, 1, -1, 0, -1, 0, 0, 1, -1, 1, 0, 3, 0, 3 };
static s32 star2_a3_s0_ctbl73nit[33] = { 0, 0, 0, 0, 0, 0, -4, -3, -5, -1, -3, -20, 6, 3, 1, -1, -3, -3, 0, 1, 0, 0, 0, 0, -1, -1, -1, 0, 0, 0, 2, 1, 2 };
static s32 star2_a3_s0_ctbl78nit[33] = { 0, 0, 0, 0, 0, 0, -4, -2, -8, 0, 1, -17, -1, -4, -4, 1, 0, 1, 0, -1, -2, 0, 0, 1, -1, 0, 0, 0, 0, 0, 3, 0, 2 };
static s32 star2_a3_s0_ctbl83nit[33] = { 0, 0, 0, 0, 0, 0, 2, 2, -7, -1, -2, -17, 3, 0, -2, 0, -1, 0, 0, -1, 0, 0, 0, -1, 0, 0, 0, -1, 0, 0, 3, 0, 3 };
static s32 star2_a3_s0_ctbl88nit[33] = { 0, 0, 0, 0, 0, 0, 2, 0, -6, 1, -2, -17, 4, 3, 0, -1, -4, -2, -1, -1, -1, -1, -1, -2, 1, 1, 0, -1, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl94nit[33] = { 0, 0, 0, 0, 0, 0, 1, 0, -6, 3, 0, -15, -1, -3, -5, 0, -1, -1, 1, 1, 0, 0, 1, 0, 0, 0, 0, -1, 0, 0, 3, 0, 3 };
static s32 star2_a3_s0_ctbl100nit[33] = { 0, 0, 0, 0, 0, 0, 0, -1, -8, 3, 0, -14, 2, 0, -1, 1, 0, -1, -1, 0, -2, -1, -1, -1, 1, 1, 1, -2, 0, -1, 3, 0, 3 };
static s32 star2_a3_s0_ctbl106nit[33] = { 0, 0, 0, 0, 0, 0, 0, 1, -8, -7, -1, -10, 0, 0, 0, 2, 3, 4, 0, -1, -1, -1, 0, -1, 0, -1, -1, 0, 1, 1, 3, 0, 2 };
static s32 star2_a3_s0_ctbl113nit[33] = { 0, 0, 0, 0, 0, 0, -1, 1, -8, -3, 1, -8, -2, -3, -1, -2, 0, -1, 1, 1, 0, -1, 0, -1, 0, 0, 1, 0, 0, 0, 4, 1, 3 };
static s32 star2_a3_s0_ctbl120nit[33] = { 0, 0, 0, 0, 0, 0, -1, 0, -8, 0, 0, -6, 1, 2, 3, 0, 0, 0, 0, -1, -2, 0, 1, 0, 0, 0, 0, -1, 0, -1, 4, 1, 4 };
static s32 star2_a3_s0_ctbl128nit[33] = { 0, 0, 0, 0, 0, 0, -3, 0, -4, 3, -1, -5, 0, 0, 4, 0, 0, -2, 1, 2, 1, 0, 0, -1, -1, 0, 0, -1, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl136nit[33] = { 0, 0, 0, 0, 0, 0, 3, 0, -4, -7, 0, -8, -3, -2, -3, -1, -1, -1, 1, 1, 0, 1, 1, 0, -1, 0, 0, -1, 0, 0, 4, 0, 3 };
static s32 star2_a3_s0_ctbl145nit[33] = { 0, 0, 0, 0, 0, 0, 0, -1, -10, -3, -2, -3, -2, -3, -2, -1, 1, -1, 1, 1, 1, 0, 0, -1, 0, 0, 0, -2, 0, -1, 5, 1, 4 };
static s32 star2_a3_s0_ctbl154nit[33] = { 0, 0, 0, 0, 0, 0, -6, 0, -8, -3, 1, -2, 0, 1, 1, 0, 0, -1, 2, 2, 1, -1, -1, -1, 0, 0, 0, 0, 0, -1, 3, 0, 3 };
static s32 star2_a3_s0_ctbl164nit[33] = { 0, 0, 0, 0, 0, 0, -8, 0, -10, 0, 0, -2, -1, -1, -2, -3, -2, -1, 1, 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 3, 1, 3 };
static s32 star2_a3_s0_ctbl174nit[33] = { 0, 0, 0, 0, 0, 0, -8, -3, -10, 0, 1, 0, -2, -2, -2, -1, 0, -1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 4, 2, 5 };
static s32 star2_a3_s0_ctbl185nit[33] = { 0, 0, 0, 0, 0, 0, -1, 3, -7, -3, 0, -4, -2, -3, -2, 0, 1, 1, -1, -1, -2, 0, 1, 0, 0, 0, 1, -1, -1, -1, 3, 1, 4 };
static s32 star2_a3_s0_ctbl197nit[33] = { 0, 0, 0, 0, 0, 0, -1, 0, -4, -4, 0, -2, -1, -1, 0, 1, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, -1, 0, -1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl210nit[33] = { 0, 0, 0, 0, 0, 0, 5, 0, -3, -4, -2, -5, -1, -2, 0, 1, 0, 0, 0, 0, -1, 1, 0, 1, 0, 0, 0, -1, 0, -1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl223nit[33] = { 0, 0, 0, 0, 0, 0, -3, 0, -8, -4, -1, -4, 4, 1, 3, 0, -1, -1, 1, 0, 0, -1, -1, -1, 1, 0, 1, -1, 0, -1, 3, 1, 3 };
static s32 star2_a3_s0_ctbl237nit[33] = { 0, 0, 0, 0, 0, 0, 4, 0, 0, -4, -3, -7, 4, 0, 3, 0, -1, 0, 1, 0, -1, 0, 0, 1, 0, 0, 0, -1, 0, 0, 2, 0, 2 };
static s32 star2_a3_s0_ctbl253nit[33] = { 0, 0, 0, 0, 0, 0, 2, 0, -2, 1, 2, -1, -2, -3, -2, 2, 1, 1, 0, 0, -1, 0, 0, 1, 1, 0, 0, -1, 0, -1, 2, 0, 2 };
static s32 star2_a3_s0_ctbl269nit[33] = { 0, 0, 0, 0, 0, 0, 0, -1, -3, 2, 0, 0, 1, 0, 1, -1, -2, -1, 1, 1, 0, 0, 0, 1, 1, 0, 0, -1, 0, 0, 2, 1, 2 };
static s32 star2_a3_s0_ctbl286nit[33] = { 0, 0, 0, 0, 0, 0, -1, -2, -3, 1, -1, -1, 3, 0, 3, 1, 0, 0, -1, -1, -2, 0, 1, 1, 0, 0, 0, 0, -1, 0, 2, 1, 2 };
static s32 star2_a3_s0_ctbl301nit[33] = { 0, 0, 0, 0, 0, 0, 0, -3, -3, 5, 0, 3, -1, -3, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2 };
static s32 star2_a3_s0_ctbl317nit[33] = { 0, 0, 0, 0, 0, 0, -2, -3, -4, 2, 0, 1, 2, 0, 1, -2, -3, -1, 1, 1, 0, 2, 1, 2, -1, 0, -1, -1, 0, 0, 2, 1, 2 };
static s32 star2_a3_s0_ctbl333nit[33] = { 0, 0, 0, 0, 0, 0, 2, -1, -8, 5, -2, 1, 3, 0, 3, 0, 0, 2, 0, 0, -1, 0, 0, 0, 0, 0, 0, -1, 0, 0, 2, 1, 2 };
static s32 star2_a3_s0_ctbl340nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, 4, 0, 2, 1, 0, 1, 2, 0, 3, -1, -1, -1, 0, 0, 0, -1, -1, 0, 1, 1, 1, 0, 0, 0 };
static s32 star2_a3_s0_ctbl347nit[33] = { 0, 0, 0, 0, 0, 0, 3, 0, 2, 0, -1, 0, 1, 0, 1, 0, 0, 1, 1, 1, 0, -1, -1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl354nit[33] = { 0, 0, 0, 0, 0, 0, 2, -1, 1, 4, 0, 3, 0, 0, 2, 0, 0, 0, 1, 1, 1, -1, -1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl362nit[33] = { 0, 0, 0, 0, 0, 0, 2, -1, 1, 4, -2, 1, 2, 0, 2, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl369nit[33] = { 0, 0, 0, 0, 0, 0, -5, 0, -6, 8, 0, 6, 2, 0, 2, -2, -3, -2, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0 };
static s32 star2_a3_s0_ctbl376nit[33] = { 0, 0, 0, 0, 0, 0, -7, 0, -6, 3, 0, 3, 2, 0, 2, 1, 0, 1, -1, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl384nit[33] = { 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl392nit[33] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, -1, 0, 0, 0, 0, 0, 0, 0, 0 };
static s32 star2_a3_s0_ctbl400nit[33] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

static struct dimming_lut star2_a3_s0_dimming_lut[] = {
	DIM_LUT_V0_INIT(2, 102, GAMMA_2_15, star2_a3_s0_rtbl2nit, star2_a3_s0_ctbl2nit),
	DIM_LUT_V0_INIT(3, 102, GAMMA_2_15, star2_a3_s0_rtbl3nit, star2_a3_s0_ctbl3nit),
	DIM_LUT_V0_INIT(4, 102, GAMMA_2_15, star2_a3_s0_rtbl4nit, star2_a3_s0_ctbl4nit),
	DIM_LUT_V0_INIT(5, 102, GAMMA_2_15, star2_a3_s0_rtbl5nit, star2_a3_s0_ctbl5nit),
	DIM_LUT_V0_INIT(6, 102, GAMMA_2_15, star2_a3_s0_rtbl6nit, star2_a3_s0_ctbl6nit),
	DIM_LUT_V0_INIT(7, 102, GAMMA_2_15, star2_a3_s0_rtbl7nit, star2_a3_s0_ctbl7nit),
	DIM_LUT_V0_INIT(8, 102, GAMMA_2_15, star2_a3_s0_rtbl8nit, star2_a3_s0_ctbl8nit),
	DIM_LUT_V0_INIT(9, 102, GAMMA_2_15, star2_a3_s0_rtbl9nit, star2_a3_s0_ctbl9nit),
	DIM_LUT_V0_INIT(10, 102, GAMMA_2_15, star2_a3_s0_rtbl10nit, star2_a3_s0_ctbl10nit),
	DIM_LUT_V0_INIT(11, 102, GAMMA_2_15, star2_a3_s0_rtbl11nit, star2_a3_s0_ctbl11nit),
	DIM_LUT_V0_INIT(12, 102, GAMMA_2_15, star2_a3_s0_rtbl12nit, star2_a3_s0_ctbl12nit),
	DIM_LUT_V0_INIT(13, 102, GAMMA_2_15, star2_a3_s0_rtbl13nit, star2_a3_s0_ctbl13nit),
	DIM_LUT_V0_INIT(14, 102, GAMMA_2_15, star2_a3_s0_rtbl14nit, star2_a3_s0_ctbl14nit),
	DIM_LUT_V0_INIT(15, 102, GAMMA_2_15, star2_a3_s0_rtbl15nit, star2_a3_s0_ctbl15nit),
	DIM_LUT_V0_INIT(16, 102, GAMMA_2_15, star2_a3_s0_rtbl16nit, star2_a3_s0_ctbl16nit),
	DIM_LUT_V0_INIT(17, 102, GAMMA_2_15, star2_a3_s0_rtbl17nit, star2_a3_s0_ctbl17nit),
	DIM_LUT_V0_INIT(18, 102, GAMMA_2_15, star2_a3_s0_rtbl18nit, star2_a3_s0_ctbl18nit),
	DIM_LUT_V0_INIT(19, 102, GAMMA_2_15, star2_a3_s0_rtbl19nit, star2_a3_s0_ctbl19nit),
	DIM_LUT_V0_INIT(20, 102, GAMMA_2_15, star2_a3_s0_rtbl20nit, star2_a3_s0_ctbl20nit),
	DIM_LUT_V0_INIT(21, 102, GAMMA_2_15, star2_a3_s0_rtbl21nit, star2_a3_s0_ctbl21nit),
	DIM_LUT_V0_INIT(23, 102, GAMMA_2_15, star2_a3_s0_rtbl23nit, star2_a3_s0_ctbl23nit),
	DIM_LUT_V0_INIT(24, 102, GAMMA_2_15, star2_a3_s0_rtbl24nit, star2_a3_s0_ctbl24nit),
	DIM_LUT_V0_INIT(26, 102, GAMMA_2_15, star2_a3_s0_rtbl26nit, star2_a3_s0_ctbl26nit),
	DIM_LUT_V0_INIT(27, 102, GAMMA_2_15, star2_a3_s0_rtbl27nit, star2_a3_s0_ctbl27nit),
	DIM_LUT_V0_INIT(29, 102, GAMMA_2_15, star2_a3_s0_rtbl29nit, star2_a3_s0_ctbl29nit),
	DIM_LUT_V0_INIT(31, 102, GAMMA_2_15, star2_a3_s0_rtbl31nit, star2_a3_s0_ctbl31nit),
	DIM_LUT_V0_INIT(33, 102, GAMMA_2_15, star2_a3_s0_rtbl33nit, star2_a3_s0_ctbl33nit),
	DIM_LUT_V0_INIT(35, 102, GAMMA_2_15, star2_a3_s0_rtbl35nit, star2_a3_s0_ctbl35nit),
	DIM_LUT_V0_INIT(37, 102, GAMMA_2_15, star2_a3_s0_rtbl37nit, star2_a3_s0_ctbl37nit),
	DIM_LUT_V0_INIT(39, 102, GAMMA_2_15, star2_a3_s0_rtbl39nit, star2_a3_s0_ctbl39nit),
	DIM_LUT_V0_INIT(42, 102, GAMMA_2_15, star2_a3_s0_rtbl42nit, star2_a3_s0_ctbl42nit),
	DIM_LUT_V0_INIT(45, 102, GAMMA_2_15, star2_a3_s0_rtbl45nit, star2_a3_s0_ctbl45nit),
	DIM_LUT_V0_INIT(48, 102, GAMMA_2_15, star2_a3_s0_rtbl48nit, star2_a3_s0_ctbl48nit),
	DIM_LUT_V0_INIT(51, 102, GAMMA_2_15, star2_a3_s0_rtbl51nit, star2_a3_s0_ctbl51nit),
	DIM_LUT_V0_INIT(54, 102, GAMMA_2_15, star2_a3_s0_rtbl54nit, star2_a3_s0_ctbl54nit),
	DIM_LUT_V0_INIT(57, 104, GAMMA_2_15, star2_a3_s0_rtbl57nit, star2_a3_s0_ctbl57nit),
	DIM_LUT_V0_INIT(61, 109, GAMMA_2_15, star2_a3_s0_rtbl61nit, star2_a3_s0_ctbl61nit),
	DIM_LUT_V0_INIT(65, 116, GAMMA_2_15, star2_a3_s0_rtbl65nit, star2_a3_s0_ctbl65nit),
	DIM_LUT_V0_INIT(69, 119, GAMMA_2_15, star2_a3_s0_rtbl69nit, star2_a3_s0_ctbl69nit),
	DIM_LUT_V0_INIT(73, 128, GAMMA_2_15, star2_a3_s0_rtbl73nit, star2_a3_s0_ctbl73nit),
	DIM_LUT_V0_INIT(78, 136, GAMMA_2_15, star2_a3_s0_rtbl78nit, star2_a3_s0_ctbl78nit),
	DIM_LUT_V0_INIT(83, 147, GAMMA_2_15, star2_a3_s0_rtbl83nit, star2_a3_s0_ctbl83nit),
	DIM_LUT_V0_INIT(88, 151, GAMMA_2_15, star2_a3_s0_rtbl88nit, star2_a3_s0_ctbl88nit),
	DIM_LUT_V0_INIT(94, 162, GAMMA_2_15, star2_a3_s0_rtbl94nit, star2_a3_s0_ctbl94nit),
	DIM_LUT_V0_INIT(100, 173, GAMMA_2_15, star2_a3_s0_rtbl100nit, star2_a3_s0_ctbl100nit),
	DIM_LUT_V0_INIT(106, 186, GAMMA_2_15, star2_a3_s0_rtbl106nit, star2_a3_s0_ctbl106nit),
	DIM_LUT_V0_INIT(113, 193, GAMMA_2_15, star2_a3_s0_rtbl113nit, star2_a3_s0_ctbl113nit),
	DIM_LUT_V0_INIT(120, 205, GAMMA_2_15, star2_a3_s0_rtbl120nit, star2_a3_s0_ctbl120nit),
	DIM_LUT_V0_INIT(128, 222, GAMMA_2_15, star2_a3_s0_rtbl128nit, star2_a3_s0_ctbl128nit),
	DIM_LUT_V0_INIT(136, 232, GAMMA_2_15, star2_a3_s0_rtbl136nit, star2_a3_s0_ctbl136nit),
	DIM_LUT_V0_INIT(145, 237, GAMMA_2_15, star2_a3_s0_rtbl145nit, star2_a3_s0_ctbl145nit),
	DIM_LUT_V0_INIT(154, 256, GAMMA_2_15, star2_a3_s0_rtbl154nit, star2_a3_s0_ctbl154nit),
	DIM_LUT_V0_INIT(164, 264, GAMMA_2_15, star2_a3_s0_rtbl164nit, star2_a3_s0_ctbl164nit),
	DIM_LUT_V0_INIT(174, 275, GAMMA_2_15, star2_a3_s0_rtbl174nit, star2_a3_s0_ctbl174nit),
	DIM_LUT_V0_INIT(185, 275, GAMMA_2_15, star2_a3_s0_rtbl185nit, star2_a3_s0_ctbl185nit),
	DIM_LUT_V0_INIT(197, 275, GAMMA_2_15, star2_a3_s0_rtbl197nit, star2_a3_s0_ctbl197nit),
	DIM_LUT_V0_INIT(210, 275, GAMMA_2_15, star2_a3_s0_rtbl210nit, star2_a3_s0_ctbl210nit),
	DIM_LUT_V0_INIT(223, 275, GAMMA_2_15, star2_a3_s0_rtbl223nit, star2_a3_s0_ctbl223nit),
	DIM_LUT_V0_INIT(237, 283, GAMMA_2_15, star2_a3_s0_rtbl237nit, star2_a3_s0_ctbl237nit),
	DIM_LUT_V0_INIT(253, 301, GAMMA_2_15, star2_a3_s0_rtbl253nit, star2_a3_s0_ctbl253nit),
	DIM_LUT_V0_INIT(269, 310, GAMMA_2_15, star2_a3_s0_rtbl269nit, star2_a3_s0_ctbl269nit),
	DIM_LUT_V0_INIT(286, 322, GAMMA_2_15, star2_a3_s0_rtbl286nit, star2_a3_s0_ctbl286nit),
	DIM_LUT_V0_INIT(301, 337, GAMMA_2_15, star2_a3_s0_rtbl301nit, star2_a3_s0_ctbl301nit),
	DIM_LUT_V0_INIT(317, 357, GAMMA_2_15, star2_a3_s0_rtbl317nit, star2_a3_s0_ctbl317nit),
	DIM_LUT_V0_INIT(333, 366, GAMMA_2_15, star2_a3_s0_rtbl333nit, star2_a3_s0_ctbl333nit),
	DIM_LUT_V0_INIT(340, 376, GAMMA_2_15, star2_a3_s0_rtbl340nit, star2_a3_s0_ctbl340nit),
	DIM_LUT_V0_INIT(347, 380, GAMMA_2_15, star2_a3_s0_rtbl347nit, star2_a3_s0_ctbl347nit),
	DIM_LUT_V0_INIT(354, 380, GAMMA_2_15, star2_a3_s0_rtbl354nit, star2_a3_s0_ctbl354nit),
	DIM_LUT_V0_INIT(362, 380, GAMMA_2_15, star2_a3_s0_rtbl362nit, star2_a3_s0_ctbl362nit),
	DIM_LUT_V0_INIT(369, 380, GAMMA_2_15, star2_a3_s0_rtbl369nit, star2_a3_s0_ctbl369nit),
	DIM_LUT_V0_INIT(376, 380, GAMMA_2_15, star2_a3_s0_rtbl376nit, star2_a3_s0_ctbl376nit),
	DIM_LUT_V0_INIT(384, 385, GAMMA_2_15, star2_a3_s0_rtbl384nit, star2_a3_s0_ctbl384nit),
	DIM_LUT_V0_INIT(392, 390, GAMMA_2_15, star2_a3_s0_rtbl392nit, star2_a3_s0_ctbl392nit),
	DIM_LUT_V0_INIT(400, 400, GAMMA_2_20, star2_a3_s0_rtbl400nit, star2_a3_s0_ctbl400nit),
};

#endif /* __EXYNOS9810_STAR2_PANEL_DIMMING_H__ */
