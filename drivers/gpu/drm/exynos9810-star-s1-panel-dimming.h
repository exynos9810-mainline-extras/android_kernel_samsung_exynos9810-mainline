/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * S6E3HA8 STAR_A3_S1 panel dimming data
 *
 * Header file for S6E3HA8 Dimming Driver
 *
 * Copyright (c) 2016 Samsung Electronics
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#ifndef __EXYNOS9810_STAR_S1_PANEL_DIMMING_H__
#define __EXYNOS9810_STAR_S1_PANEL_DIMMING_H__

#include "exynos9810-panel-dimming.h"

/*
 * PANEL INFORMATION
 * LDI : S6E3HA8
 * PANEL : STAR_A3_S1
 */
/* gray scale offset values */
static s32 star_a3_s1_rtbl2nit[11] = { 0, 0, 27, 20, 20, 20, 16, 12, 6, 4, 0 };
static s32 star_a3_s1_rtbl3nit[11] = { 0, 0, 21, 18, 19, 16, 13, 9, 5, 4, 0 };
static s32 star_a3_s1_rtbl4nit[11] = { 0, 0, 18, 16, 16, 13, 11, 8, 4, 3, 0 };
static s32 star_a3_s1_rtbl5nit[11] = { 0, 0, 14, 14, 14, 11, 9, 6, 3, 3, 0 };
static s32 star_a3_s1_rtbl6nit[11] = { 0, 0, 14, 13, 12, 10, 9, 6, 3, 3, 0 };
static s32 star_a3_s1_rtbl7nit[11] = { 0, 0, 13, 13, 11, 9, 7, 5, 2, 2, 0 };
static s32 star_a3_s1_rtbl8nit[11] = { 0, 0, 13, 13, 11, 9, 7, 5, 2, 3, 0 };
static s32 star_a3_s1_rtbl9nit[11] = { 0, 0, 13, 12, 10, 9, 7, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl10nit[11] = { 0, 0, 13, 12, 10, 9, 7, 4, 2, 3, 0 };
static s32 star_a3_s1_rtbl11nit[11] = { 0, 0, 14, 12, 10, 9, 8, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl12nit[11] = { 0, 0, 14, 12, 10, 9, 8, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl13nit[11] = { 0, 0, 15, 13, 11, 10, 8, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl14nit[11] = { 0, 0, 15, 13, 11, 10, 9, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl15nit[11] = { 0, 0, 15, 13, 12, 10, 9, 5, 3, 3, 0 };
static s32 star_a3_s1_rtbl16nit[11] = { 0, 0, 15, 13, 11, 10, 8, 5, 2, 3, 0 };
static s32 star_a3_s1_rtbl17nit[11] = { 0, 0, 15, 12, 11, 9, 8, 5, 2, 3, 0 };
static s32 star_a3_s1_rtbl18nit[11] = { 0, 0, 15, 12, 10, 9, 7, 5, 2, 2, 0 };
static s32 star_a3_s1_rtbl19nit[11] = { 0, 0, 14, 11, 9, 9, 7, 4, 2, 3, 0 };
static s32 star_a3_s1_rtbl20nit[11] = { 0, 0, 14, 11, 9, 8, 6, 4, 2, 2, 0 };
static s32 star_a3_s1_rtbl21nit[11] = { 0, 0, 13, 10, 9, 8, 6, 4, 2, 3, 0 };
static s32 star_a3_s1_rtbl23nit[11] = { 0, 0, 12, 9, 8, 7, 6, 3, 1, 2, 0 };
static s32 star_a3_s1_rtbl24nit[11] = { 0, 0, 12, 9, 8, 7, 6, 3, 1, 2, 0 };
static s32 star_a3_s1_rtbl26nit[11] = { 0, 0, 12, 8, 7, 6, 5, 2, 1, 2, 0 };
static s32 star_a3_s1_rtbl27nit[11] = { 0, 0, 10, 8, 7, 6, 5, 3, 1, 2, 0 };
static s32 star_a3_s1_rtbl29nit[11] = { 0, 0, 9, 7, 6, 6, 4, 2, 1, 2, 0 };
static s32 star_a3_s1_rtbl31nit[11] = { 0, 0, 8, 6, 6, 5, 4, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl33nit[11] = { 0, 0, 7, 6, 5, 5, 4, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl35nit[11] = { 0, 0, 7, 5, 5, 4, 4, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl37nit[11] = { 0, 0, 7, 5, 5, 4, 4, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl39nit[11] = { 0, 0, 6, 4, 4, 4, 3, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl42nit[11] = { 0, 0, 6, 4, 4, 3, 3, 0, 0, 2, 0 };
static s32 star_a3_s1_rtbl45nit[11] = { 0, 0, 5, 3, 3, 3, 3, 0, 0, 1, 0 };
static s32 star_a3_s1_rtbl48nit[11] = { 0, 0, 4, 3, 3, 2, 2, 0, 0, 1, 0 };
static s32 star_a3_s1_rtbl51nit[11] = { 0, 0, 4, 3, 3, 2, 2, 0, -1, 1, 0 };
static s32 star_a3_s1_rtbl54nit[11] = { 0, 0, 3, 2, 2, 2, 2, -1, 0, 1, 0 };
static s32 star_a3_s1_rtbl57nit[11] = { 0, 0, 3, 1, 2, 2, 2, 0, -1, 1, 0 };
static s32 star_a3_s1_rtbl61nit[11] = { 0, 0, 3, 1, 2, 2, 2, 0, -1, 1, 0 };
static s32 star_a3_s1_rtbl65nit[11] = { 0, 0, 3, 1, 2, 2, 2, 0, 0, 2, 0 };
static s32 star_a3_s1_rtbl69nit[11] = { 0, 0, 3, 1, 2, 2, 2, 0, 0, 1, 0 };
static s32 star_a3_s1_rtbl73nit[11] = { 0, 0, 2, 1, 2, 2, 2, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl78nit[11] = { 0, 0, 2, 1, 2, 2, 1, 1, 1, 2, 0 };
static s32 star_a3_s1_rtbl83nit[11] = { 0, 0, 2, 1, 2, 3, 1, 1, 0, 2, 0 };
static s32 star_a3_s1_rtbl88nit[11] = { 0, 0, 2, 1, 2, 2, 1, 1, 0, 1, 0 };
static s32 star_a3_s1_rtbl94nit[11] = { 0, 0, 3, 3, 3, 2, 1, 2, 1, 1, 0 };
static s32 star_a3_s1_rtbl100nit[11] = { 0, 0, 3, 3, 2, 3, 1, 1, 2, 2, 0 };
static s32 star_a3_s1_rtbl106nit[11] = { 0, 0, 3, 3, 2, 2, 2, 2, 3, 1, 0 };
static s32 star_a3_s1_rtbl113nit[11] = { 0, 0, 2, 2, 2, 2, 2, 2, 3, 1, 0 };
static s32 star_a3_s1_rtbl120nit[11] = { 0, 0, 2, 2, 2, 3, 3, 2, 3, 1, 0 };
static s32 star_a3_s1_rtbl128nit[11] = { 0, 0, 2, 2, 3, 2, 2, 2, 4, 0, 0 };
static s32 star_a3_s1_rtbl136nit[11] = { 0, 0, 2, 2, 2, 2, 2, 1, 4, 2, 0 };
static s32 star_a3_s1_rtbl145nit[11] = { 0, 0, 1, 2, 2, 2, 2, 2, 4, 2, 0 };
static s32 star_a3_s1_rtbl154nit[11] = { 0, 0, 1, 1, 2, 2, 2, 2, 4, 2, 0 };
static s32 star_a3_s1_rtbl164nit[11] = { 0, 0, 1, 1, 2, 2, 2, 2, 4, 2, 0 };
static s32 star_a3_s1_rtbl174nit[11] = { 0, 0, 1, 1, 1, 2, 2, 3, 5, 3, 0 };
static s32 star_a3_s1_rtbl185nit[11] = { 0, 0, 1, 1, 1, 2, 1, 2, 4, 1, 0 };
static s32 star_a3_s1_rtbl197nit[11] = { 0, 0, 0, 1, 1, 1, 1, 1, 4, 1, 0 };
static s32 star_a3_s1_rtbl210nit[11] = { 0, 0, 0, 1, 0, 1, 1, 0, 2, 1, 0 };
static s32 star_a3_s1_rtbl223nit[11] = { 0, 0, 0, 0, 0, 1, 0, 0, 2, 0, 0 };
static s32 star_a3_s1_rtbl237nit[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0 };
static s32 star_a3_s1_rtbl253nit[11] = { 0, 0, -1, -1, 0, 0, 0, 0, 1, 0, 0 };
static s32 star_a3_s1_rtbl269nit[11] = { 0, 0, -2, -2, -1, -1, 0, 0, 2, 0, 0 };
static s32 star_a3_s1_rtbl286nit[11] = { 0, 0, -2, -2, 0, 0, 0, 0, 2, 1, 0 };
static s32 star_a3_s1_rtbl301nit[11] = { 0, 0, -2, -1, -1, 0, 0, 0, 1, 1, 0 };
static s32 star_a3_s1_rtbl317nit[11] = { 0, 0, -2, -1, -1, -1, 0, -1, 1, 0, 0 };
static s32 star_a3_s1_rtbl333nit[11] = { 0, 0, -2, -1, -1, 0, -1, -1, 1, -1, 0 };
static s32 star_a3_s1_rtbl340nit[11] = { 0, 0, -2, -2, -1, -1, -1, -1, 1, -1, 0 };
static s32 star_a3_s1_rtbl347nit[11] = { 0, 0, -2, -2, -1, -1, -2, -1, 0, 0, 0 };
static s32 star_a3_s1_rtbl354nit[11] = { 0, 0, -2, -2, -1, -1, -2, -1, 0, 0, 0 };
static s32 star_a3_s1_rtbl362nit[11] = { 0, 0, -2, -2, -2, -2, -2, -2, 0, -2, 0 };
static s32 star_a3_s1_rtbl369nit[11] = { 0, 0, -2, -2, -2, -2, -2, -2, 0, -2, 0 };
static s32 star_a3_s1_rtbl376nit[11] = { 0, 0, 1, 0, -1, -1, -2, -2, -2, -2, 0 };
static s32 star_a3_s1_rtbl384nit[11] = { 0, 0, 1, 0, -1, -1, -2, -2, -1, -2, 0 };
static s32 star_a3_s1_rtbl392nit[11] = { 0, 0, 0, -1, -1, -1, -2, -2, -1, -1, 0 };
static s32 star_a3_s1_rtbl400nit[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

/* rgb color offset values */
static s32 star_a3_s1_ctbl2nit[33] = { 0, 0, 0, 0, 0, 0, -128, -1, 0, -128, 0, 10, -128, 0, 10, -95, -1, 6, -28, 1, 6, -11, 0, 4, -3, 0, 1, 0, 0, 1, -6, 0, 0 };
static s32 star_a3_s1_ctbl3nit[33] = { 0, 0, 0, 0, 0, 0, -128, -1, -4, -128, 0, 9, -93, 1, 3, -43, -1, 3, -23, -1, 7, -5, 1, 4, -3, 0, 0, -1, 0, 0, -3, 0, 1 };
static s32 star_a3_s1_ctbl4nit[33] = { 0, 0, 0, 0, 0, 0, -128, -1, -4, -128, 0, 9, -45, 0, 3, -29, 0, 4, -14, -1, 7, -6, 1, 2, -2, 0, 0, -1, 0, 1, -3, 0, 0 };
static s32 star_a3_s1_ctbl5nit[33] = { 0, 0, 0, 0, 0, 0, -96, -1, -4, -124, 0, 9, -52, -2, 2, -22, 0, 5, -12, 1, 7, -5, 0, 1, -1, 0, 0, -1, 0, 1, -3, 0, 0 };
static s32 star_a3_s1_ctbl6nit[33] = { 0, 0, 0, 0, 0, 0, -8, -1, -4, -113, 0, 9, -28, 1, 5, -16, 2, 6, -10, -1, 5, -5, 0, 0, -1, 0, 0, -1, 0, 1, -2, 0, 0 };
static s32 star_a3_s1_ctbl7nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, -76, 0, 9, -21, 0, 5, -11, 0, 5, -8, 1, 6, -4, -1, -1, -1, 0, 0, -1, 0, 0, -2, 0, 0 };
static s32 star_a3_s1_ctbl8nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, -31, 0, 9, -18, -2, 3, -10, 0, 5, -7, 1, 5, -4, -1, -1, -1, 0, 0, -1, 0, 0, -1, 0, 1 };
static s32 star_a3_s1_ctbl9nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -5, -14, 2, 9, -15, 0, 5, -9, -1, 4, -5, 1, 5, -4, 0, -2, -1, 0, 0, 0, 0, 1, -2, 0, 0 };
static s32 star_a3_s1_ctbl10nit[33] = { 0, 0, 0, 0, 0, 0, -1, -1, -4, -11, 0, 9, -11, 0, 5, -9, -2, 3, -5, 1, 2, -4, 0, -2, 0, 0, 1, -1, 0, 0, -1, 0, 1 };
static s32 star_a3_s1_ctbl11nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -4, -10, 0, 9, -6, 0, 5, -4, 2, 5, -5, 0, 2, -4, 0, -2, 0, 0, 0, -1, 0, 0, -1, 0, 1 };
static s32 star_a3_s1_ctbl12nit[33] = { 0, 0, 0, 0, 0, 0, -15, -2, -4, -15, 0, 9, -3, 0, 5, -2, 2, 5, -5, 0, 1, -3, 0, -2, -1, 0, 0, -1, 0, 0, 0, 0, 1 };
static s32 star_a3_s1_ctbl13nit[33] = { 0, 0, 0, 0, 0, 0, -15, 0, -6, -15, 0, 7, -1, 1, 5, -5, -1, 1, -4, 0, 1, -2, 1, -2, -1, 0, 0, 0, 0, 1, 0, 0, 1 };
static s32 star_a3_s1_ctbl14nit[33] = { 0, 0, 0, 0, 0, 0, -15, 1, -8, -13, -1, 6, -2, 1, 4, -1, 1, 3, -6, -1, -1, -2, 1, -2, -1, 0, 0, 0, 0, 1, 0, 0, 1 };
static s32 star_a3_s1_ctbl15nit[33] = { 0, 0, 0, 0, 0, 0, -15, -2, -9, -13, 3, 9, -2, -1, 1, -1, 2, 3, -6, -1, -1, -2, 1, -2, 0, 0, 0, -1, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl16nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -9, -13, 0, 8, -1, 0, 3, -3, 0, 1, -4, 0, 0, -2, 0, -2, 0, 0, 0, -1, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl17nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -8, -15, 3, 9, -4, -2, 1, -1, 2, 3, -5, 0, -1, -2, -1, -2, 0, 0, 0, -1, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl18nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -6, -15, 0, 7, -4, -1, 2, -3, -1, 2, -3, 1, 0, -3, -1, -3, 0, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl19nit[33] = { 0, 0, 0, 0, 0, 0, -15, 2, -5, -15, -2, 6, 4, 3, 6, -5, -1, 1, -3, 0, -1, -3, 0, -3, 1, 0, 1, -1, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl20nit[33] = { 0, 0, 0, 0, 0, 0, -15, -3, -5, -15, -2, 3, 2, 1, 4, -5, -1, 0, -2, 1, 1, -3, 0, -3, 0, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl21nit[33] = { 0, 0, 0, 0, 0, 0, -15, -3, -5, -15, 3, 9, 0, 0, 3, -6, -2, -1, -2, 1, 1, -3, 0, -3, 1, 0, 1, -1, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl23nit[33] = { 0, 0, 0, 0, 0, 0, -15, -3, -5, -20, 1, 7, 2, 0, 4, -2, 2, 2, -5, -2, -2, -2, 0, -1, 1, 1, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl24nit[33] = { 0, 0, 0, 0, 0, 0, -15, -3, -5, -20, -1, 6, 1, -1, 4, -2, 2, 2, -5, -1, -2, -3, -1, -2, 1, 1, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl26nit[33] = { 0, 0, 0, 0, 0, 0, -15, -2, -4, -25, -3, 7, 4, 0, 5, -2, 1, 1, -3, 0, -1, -2, -1, -2, 1, 1, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl27nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -3, -25, 0, 7, 2, -1, 4, -2, 1, 1, -3, 0, 0, -3, -1, -2, 1, 1, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl29nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -3, -25, -2, 6, 8, 3, 6, -6, -2, -1, 0, 1, 1, -2, 0, -2, 1, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl31nit[33] = { 0, 0, 0, 0, 0, 0, -15, 0, -4, -25, 2, 6, 7, 0, 5, -4, 0, 0, -3, -1, -2, 0, 1, 1, 0, 0, -1, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl33nit[33] = { 0, 0, 0, 0, 0, 0, -15, 2, -3, -25, -3, 6, 10, 2, 7, -3, -1, 0, -3, -1, -2, -1, 1, 0, 1, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl35nit[33] = { 0, 0, 0, 0, 0, 0, -15, -1, -4, -25, 0, 7, 7, -1, 4, 0, 3, 3, -4, -1, -2, -1, 0, -1, 1, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl37nit[33] = { 0, 0, 0, 0, 0, 0, -20, -1, -3, -25, -3, 6, 7, -1, 4, -1, 2, 2, -4, -1, -2, -1, 0, -1, 1, 0, 0, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl39nit[33] = { 0, 0, 0, 0, 0, 0, -20, -1, -4, -20, -1, 6, 15, 3, 8, -5, -1, -1, -2, 1, 1, -1, 0, -1, 1, 0, 0, -1, 0, -1, 2, 0, 3 };
static s32 star_a3_s1_ctbl42nit[33] = { 0, 0, 0, 0, 0, 0, -20, -1, -4, -19, -4, 8, 11, 0, 4, -2, 1, 1, -4, -1, -2, 1, 1, 0, 1, 0, 0, -1, 0, -1, 2, 0, 3 };
static s32 star_a3_s1_ctbl45nit[33] = { 0, 0, 0, 0, 0, 0, -20, -1, -4, -13, -2, 9, 16, 2, 7, -2, 1, 0, -4, -2, -2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3 };
static s32 star_a3_s1_ctbl48nit[33] = { 0, 0, 0, 0, 0, 0, -20, -5, -3, -11, -2, 11, 10, -2, 3, 2, 1, 1, -2, 1, 0, 0, 0, -1, 1, 0, 1, -1, 0, -1, 2, 0, 3 };
static s32 star_a3_s1_ctbl51nit[33] = { 0, 0, 0, 0, 0, 0, -20, -5, -3, -11, -2, 11, 10, -3, 3, 1, 1, 1, -1, 1, 0, -2, -1, -3, 2, 1, 2, -1, 0, -1, 2, 0, 3 };
static s32 star_a3_s1_ctbl54nit[33] = { 0, 0, 0, 0, 0, 0, -25, -5, -3, -7, -2, 10, 16, 2, 6, 1, 1, 1, -4, -2, -3, 1, 1, 0, 1, 0, 1, -1, 0, -1, 2, 0, 3 };
static s32 star_a3_s1_ctbl57nit[33] = { 0, 0, 0, 0, 0, 0, -25, -8, -3, 0, 1, 12, 17, 1, 6, 0, 1, 0, -2, -1, -1, -1, 0, -2, 2, 0, 1, 0, 0, 0, 1, 0, 2 };
static s32 star_a3_s1_ctbl61nit[33] = { 0, 0, 0, 0, 0, 0, -20, -5, 0, 0, 1, 10, 14, -1, 5, -3, 0, -1, -3, -1, -1, 0, 0, -1, 1, 0, 0, 1, 1, 1, 1, 0, 2 };
static s32 star_a3_s1_ctbl65nit[33] = { 0, 0, 0, 0, 0, 0, -18, -5, 0, 0, 1, 12, 14, -1, 4, -3, 0, -1, -1, 0, 0, 1, 1, 0, 1, 0, 0, 0, -1, 0, 2, 1, 2 };
static s32 star_a3_s1_ctbl69nit[33] = { 0, 0, 0, 0, 0, 0, -16, -5, 0, 0, 1, 12, 17, 3, 7, -3, -1, -2, -1, 1, 0, 0, 0, -1, 1, 0, 0, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl73nit[33] = { 0, 0, 0, 0, 0, 0, -14, 1, 3, 5, 3, 12, 10, -2, 2, 1, 2, 2, -2, 0, -1, 0, 0, -1, 0, 0, 0, 1, 1, 1, 1, 0, 2 };
static s32 star_a3_s1_ctbl78nit[33] = { 0, 0, 0, 0, 0, 0, -12, -5, 3, 3, 7, 10, 15, 1, 6, -3, -1, -2, 1, 2, 2, -1, -1, -2, 2, 0, 2, 0, 0, 0, 1, 1, 2 };
static s32 star_a3_s1_ctbl83nit[33] = { 0, 0, 0, 0, 0, 0, -10, -5, 3, 5, 5, 12, 9, 0, 3, -4, -2, -2, 0, 1, 1, 0, 0, -1, 1, 0, 0, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl88nit[33] = { 0, 0, 0, 0, 0, 0, -10, -5, 1, 5, 7, 11, 10, 0, 3, 0, 0, 0, -1, 1, 0, 0, -1, -1, 1, 1, 1, 0, 0, 0, 2, 0, 3 };
static s32 star_a3_s1_ctbl94nit[33] = { 0, 0, 0, 0, 0, 0, -1, 1, 0, -4, -5, 6, 6, -2, 1, -2, -1, -1, 0, 1, 0, 0, -1, -1, 1, 0, 1, 1, 0, 1, 1, 0, 2 };
static s32 star_a3_s1_ctbl100nit[33] = { 0, 0, 0, 0, 0, 0, 0, -2, 0, -5, -6, 5, 9, 1, 4, -3, -1, -1, -1, 0, 0, 1, -1, 0, 0, 1, 0, 0, 0, 0, 2, 0, 3 };
static s32 star_a3_s1_ctbl106nit[33] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, -4, -6, 5, 9, 1, 4, -1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3 };
static s32 star_a3_s1_ctbl113nit[33] = { 0, 0, 0, 0, 0, 0, 5, 7, 0, 2, -3, 7, 5, 0, 2, -2, -1, -1, 0, 1, 0, 1, 0, 0, -2, -1, -1, 0, 0, 0, 3, 1, 4 };
static s32 star_a3_s1_ctbl120nit[33] = { 0, 0, 0, 0, 0, 0, 14, 4, -2, 2, -3, 7, 7, 2, 3, 0, 0, 0, -3, -2, -2, 1, 1, 0, 0, 0, 0, 1, 0, 0, 2, 0, 3 };
static s32 star_a3_s1_ctbl128nit[33] = { 0, 0, 0, 0, 0, 0, 13, 0, 0, 5, 0, 9, 2, -2, 1, -1, 0, -1, 1, 1, 1, 0, 0, -1, -2, -1, -1, 1, 1, 0, 3, 0, 3 };
static s32 star_a3_s1_ctbl136nit[33] = { 0, 0, 0, 0, 0, 0, 12, 0, 0, 6, 0, 9, 4, 0, 2, -2, -1, -1, -1, 0, -1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl145nit[33] = { 0, 0, 0, 0, 0, 0, 11, -1, 0, 1, -3, 7, 5, 1, 2, -1, 0, 0, -1, 0, 0, 1, 1, 0, 0, 0, 0, -1, 0, -1, 3, 1, 4 };
static s32 star_a3_s1_ctbl154nit[33] = { 0, 0, 0, 0, 0, 0, 10, -2, -1, 9, 2, 11, 0, -2, 0, -1, -1, 0, 0, 0, 0, 1, 0, 0, -1, 0, -1, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl164nit[33] = { 0, 0, 0, 0, 0, 0, 9, -2, -1, 7, 1, 10, 0, -2, 0, 0, 2, 1, -1, -1, -1, 1, 1, 0, 0, 0, 0, -1, 0, -1, 2, 1, 3 };
static s32 star_a3_s1_ctbl174nit[33] = { 0, 0, 0, 0, 0, 0, 8, -3, -1, 6, 0, 9, 2, 1, 3, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl185nit[33] = { 0, 0, 0, 0, 0, 0, 5, -3, -2, 7, -2, 9, 2, 1, 2, -1, -1, 0, 0, 1, 0, 1, 0, 0, -2, -1, -1, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl197nit[33] = { 0, 0, 0, 0, 0, 0, 5, 10, 7, 5, -3, 8, -1, -3, -1, 1, 1, 1, -1, 0, -1, 1, 1, 0, -1, -1, 0, -1, 0, -1, 2, 1, 3 };
static s32 star_a3_s1_ctbl210nit[33] = { 0, 0, 0, 0, 0, 0, 0, 9, 6, -2, -8, 3, 6, 2, 3, 0, 1, 0, -2, -2, -2, 2, 0, 1, -1, 0, -1, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl223nit[33] = { 0, 0, 0, 0, 0, 0, -10, -5, 5, 5, 1, 3, 5, 1, 2, -1, -2, -1, 0, -1, 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl237nit[33] = { 0, 0, 0, 0, 0, 0, -5, -5, 5, 5, 2, 3, 2, -2, -1, 2, 1, 2, -1, -1, -1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 1, 3 };
static s32 star_a3_s1_ctbl253nit[33] = { 0, 0, 0, 0, 0, 0, -20, 3, 0, 4, 2, 3, 5, 1, 2, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, -1, 2, 1, 3 };
static s32 star_a3_s1_ctbl269nit[33] = { 0, 0, 0, 0, 0, 0, 0, 3, 12, 2, 0, 3, 6, 1, 2, 2, 2, 2, -1, -1, -1, 1, 0, 1, 0, 0, -1, 0, 0, 0, 2, 1, 2 };
static s32 star_a3_s1_ctbl286nit[33] = { 0, 0, 0, 0, 0, 0, 5, 3, 12, 0, 2, 3, 1, -2, 0, 2, 1, 1, -1, 0, -1, 1, 0, 1, 0, 0, -1, 0, 0, 1, 1, 1, 1 };
static s32 star_a3_s1_ctbl301nit[33] = { 0, 0, 0, 0, 0, 0, 24, 6, 12, 3, -4, 2, 4, 1, 2, 1, 0, 1, -1, -1, -1, 0, 0, 0, 1, 1, 0, -1, -1, 0, 2, 1, 2 };
static s32 star_a3_s1_ctbl317nit[33] = { 0, 0, 0, 0, 0, 0, 23, 5, 12, 2, -5, 1, 4, 1, 2, 2, 1, 2, -2, -1, -1, 1, 0, 1, -1, 0, -1, 1, 0, 1, 1, 1, 1 };
static s32 star_a3_s1_ctbl333nit[33] = { 0, 0, 0, 0, 0, 0, 23, 4, 12, 2, -5, 1, 5, 3, 4, -1, -2, -1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 0 };
static s32 star_a3_s1_ctbl340nit[33] = { 0, 0, 0, 0, 0, 0, 19, 4, 12, 6, -4, 3, 0, 0, 1, 1, 0, 1, -2, -1, -2, 1, 0, 1, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl347nit[33] = { 0, 0, 0, 0, 0, 0, 16, 3, 12, 5, -3, 3, -1, 0, 0, -1, -2, -1, 0, 1, 0, 1, 0, 1, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl354nit[33] = { 0, 0, 0, 0, 0, 0, 10, 3, 12, 6, -3, 3, -1, -1, 0, -1, -2, -1, 1, 1, 1, 0, 0, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl362nit[33] = { 0, 0, 0, 0, 0, 0, 6, 3, 12, -1, -5, -2, 3, 0, 1, 2, 1, 2, 0, 0, 0, 1, 1, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl369nit[33] = { 0, 0, 0, 0, 0, 0, 3, 4, 13, -1, -5, -3, 4, 0, 1, 2, 1, 2, 0, 0, 0, 1, 1, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl376nit[33] = { 0, 0, 0, 0, 0, 0, -1, 2, -1, -4, -1, -2, 0, 0, 0, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 1, 0, 0, 0 };
static s32 star_a3_s1_ctbl384nit[33] = { 0, 0, 0, 0, 0, 0, -1, -2, -3, -2, -1, -1, 0, 0, 0, -2, -2, -2, 1, 1, 1, 0, 0, 0, 0, 0, -1, 0, 0, 1, 0, 1, 0 };
static s32 star_a3_s1_ctbl392nit[33] = { 0, 0, 0, 0, 0, 0, 0, 4, 1, 3, 3, 2, -1, -1, -1, -1, -1, -1, 1, 1, 1, -1, -1, -1, 0, 1, 0, 0, -1, 0, 0, 1, 0 };
static s32 star_a3_s1_ctbl400nit[33] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

static struct dimming_lut star_a3_s1_dimming_lut[] = {
	DIM_LUT_V0_INIT(2, 105, GAMMA_2_15, star_a3_s1_rtbl2nit, star_a3_s1_ctbl2nit),
	DIM_LUT_V0_INIT(3, 105, GAMMA_2_15, star_a3_s1_rtbl3nit, star_a3_s1_ctbl3nit),
	DIM_LUT_V0_INIT(4, 105, GAMMA_2_15, star_a3_s1_rtbl4nit, star_a3_s1_ctbl4nit),
	DIM_LUT_V0_INIT(5, 105, GAMMA_2_15, star_a3_s1_rtbl5nit, star_a3_s1_ctbl5nit),
	DIM_LUT_V0_INIT(6, 105, GAMMA_2_15, star_a3_s1_rtbl6nit, star_a3_s1_ctbl6nit),
	DIM_LUT_V0_INIT(7, 105, GAMMA_2_15, star_a3_s1_rtbl7nit, star_a3_s1_ctbl7nit),
	DIM_LUT_V0_INIT(8, 105, GAMMA_2_15, star_a3_s1_rtbl8nit, star_a3_s1_ctbl8nit),
	DIM_LUT_V0_INIT(9, 105, GAMMA_2_15, star_a3_s1_rtbl9nit, star_a3_s1_ctbl9nit),
	DIM_LUT_V0_INIT(10, 105, GAMMA_2_15, star_a3_s1_rtbl10nit, star_a3_s1_ctbl10nit),
	DIM_LUT_V0_INIT(11, 105, GAMMA_2_15, star_a3_s1_rtbl11nit, star_a3_s1_ctbl11nit),
	DIM_LUT_V0_INIT(12, 105, GAMMA_2_15, star_a3_s1_rtbl12nit, star_a3_s1_ctbl12nit),
	DIM_LUT_V0_INIT(13, 105, GAMMA_2_15, star_a3_s1_rtbl13nit, star_a3_s1_ctbl13nit),
	DIM_LUT_V0_INIT(14, 105, GAMMA_2_15, star_a3_s1_rtbl14nit, star_a3_s1_ctbl14nit),
	DIM_LUT_V0_INIT(15, 105, GAMMA_2_15, star_a3_s1_rtbl15nit, star_a3_s1_ctbl15nit),
	DIM_LUT_V0_INIT(16, 105, GAMMA_2_15, star_a3_s1_rtbl16nit, star_a3_s1_ctbl16nit),
	DIM_LUT_V0_INIT(17, 105, GAMMA_2_15, star_a3_s1_rtbl17nit, star_a3_s1_ctbl17nit),
	DIM_LUT_V0_INIT(18, 105, GAMMA_2_15, star_a3_s1_rtbl18nit, star_a3_s1_ctbl18nit),
	DIM_LUT_V0_INIT(19, 105, GAMMA_2_15, star_a3_s1_rtbl19nit, star_a3_s1_ctbl19nit),
	DIM_LUT_V0_INIT(20, 105, GAMMA_2_15, star_a3_s1_rtbl20nit, star_a3_s1_ctbl20nit),
	DIM_LUT_V0_INIT(21, 105, GAMMA_2_15, star_a3_s1_rtbl21nit, star_a3_s1_ctbl21nit),
	DIM_LUT_V0_INIT(23, 105, GAMMA_2_15, star_a3_s1_rtbl23nit, star_a3_s1_ctbl23nit),
	DIM_LUT_V0_INIT(24, 105, GAMMA_2_15, star_a3_s1_rtbl24nit, star_a3_s1_ctbl24nit),
	DIM_LUT_V0_INIT(26, 105, GAMMA_2_15, star_a3_s1_rtbl26nit, star_a3_s1_ctbl26nit),
	DIM_LUT_V0_INIT(27, 105, GAMMA_2_15, star_a3_s1_rtbl27nit, star_a3_s1_ctbl27nit),
	DIM_LUT_V0_INIT(29, 105, GAMMA_2_15, star_a3_s1_rtbl29nit, star_a3_s1_ctbl29nit),
	DIM_LUT_V0_INIT(31, 105, GAMMA_2_15, star_a3_s1_rtbl31nit, star_a3_s1_ctbl31nit),
	DIM_LUT_V0_INIT(33, 105, GAMMA_2_15, star_a3_s1_rtbl33nit, star_a3_s1_ctbl33nit),
	DIM_LUT_V0_INIT(35, 105, GAMMA_2_15, star_a3_s1_rtbl35nit, star_a3_s1_ctbl35nit),
	DIM_LUT_V0_INIT(37, 105, GAMMA_2_15, star_a3_s1_rtbl37nit, star_a3_s1_ctbl37nit),
	DIM_LUT_V0_INIT(39, 105, GAMMA_2_15, star_a3_s1_rtbl39nit, star_a3_s1_ctbl39nit),
	DIM_LUT_V0_INIT(42, 105, GAMMA_2_15, star_a3_s1_rtbl42nit, star_a3_s1_ctbl42nit),
	DIM_LUT_V0_INIT(45, 105, GAMMA_2_15, star_a3_s1_rtbl45nit, star_a3_s1_ctbl45nit),
	DIM_LUT_V0_INIT(48, 105, GAMMA_2_15, star_a3_s1_rtbl48nit, star_a3_s1_ctbl48nit),
	DIM_LUT_V0_INIT(51, 105, GAMMA_2_15, star_a3_s1_rtbl51nit, star_a3_s1_ctbl51nit),
	DIM_LUT_V0_INIT(54, 105, GAMMA_2_15, star_a3_s1_rtbl54nit, star_a3_s1_ctbl54nit),
	DIM_LUT_V0_INIT(57, 107, GAMMA_2_15, star_a3_s1_rtbl57nit, star_a3_s1_ctbl57nit),
	DIM_LUT_V0_INIT(61, 114, GAMMA_2_15, star_a3_s1_rtbl61nit, star_a3_s1_ctbl61nit),
	DIM_LUT_V0_INIT(65, 119, GAMMA_2_15, star_a3_s1_rtbl65nit, star_a3_s1_ctbl65nit),
	DIM_LUT_V0_INIT(69, 126, GAMMA_2_15, star_a3_s1_rtbl69nit, star_a3_s1_ctbl69nit),
	DIM_LUT_V0_INIT(73, 132, GAMMA_2_15, star_a3_s1_rtbl73nit, star_a3_s1_ctbl73nit),
	DIM_LUT_V0_INIT(78, 141, GAMMA_2_15, star_a3_s1_rtbl78nit, star_a3_s1_ctbl78nit),
	DIM_LUT_V0_INIT(83, 149, GAMMA_2_15, star_a3_s1_rtbl83nit, star_a3_s1_ctbl83nit),
	DIM_LUT_V0_INIT(88, 160, GAMMA_2_15, star_a3_s1_rtbl88nit, star_a3_s1_ctbl88nit),
	DIM_LUT_V0_INIT(94, 168, GAMMA_2_15, star_a3_s1_rtbl94nit, star_a3_s1_ctbl94nit),
	DIM_LUT_V0_INIT(100, 177, GAMMA_2_15, star_a3_s1_rtbl100nit, star_a3_s1_ctbl100nit),
	DIM_LUT_V0_INIT(106, 186, GAMMA_2_15, star_a3_s1_rtbl106nit, star_a3_s1_ctbl106nit),
	DIM_LUT_V0_INIT(113, 197, GAMMA_2_15, star_a3_s1_rtbl113nit, star_a3_s1_ctbl113nit),
	DIM_LUT_V0_INIT(120, 209, GAMMA_2_15, star_a3_s1_rtbl120nit, star_a3_s1_ctbl120nit),
	DIM_LUT_V0_INIT(128, 219, GAMMA_2_15, star_a3_s1_rtbl128nit, star_a3_s1_ctbl128nit),
	DIM_LUT_V0_INIT(136, 232, GAMMA_2_15, star_a3_s1_rtbl136nit, star_a3_s1_ctbl136nit),
	DIM_LUT_V0_INIT(145, 242, GAMMA_2_15, star_a3_s1_rtbl145nit, star_a3_s1_ctbl145nit),
	DIM_LUT_V0_INIT(154, 256, GAMMA_2_15, star_a3_s1_rtbl154nit, star_a3_s1_ctbl154nit),
	DIM_LUT_V0_INIT(164, 266, GAMMA_2_15, star_a3_s1_rtbl164nit, star_a3_s1_ctbl164nit),
	DIM_LUT_V0_INIT(174, 280, GAMMA_2_15, star_a3_s1_rtbl174nit, star_a3_s1_ctbl174nit),
	DIM_LUT_V0_INIT(185, 280, GAMMA_2_15, star_a3_s1_rtbl185nit, star_a3_s1_ctbl185nit),
	DIM_LUT_V0_INIT(197, 280, GAMMA_2_15, star_a3_s1_rtbl197nit, star_a3_s1_ctbl197nit),
	DIM_LUT_V0_INIT(210, 280, GAMMA_2_15, star_a3_s1_rtbl210nit, star_a3_s1_ctbl210nit),
	DIM_LUT_V0_INIT(223, 280, GAMMA_2_15, star_a3_s1_rtbl223nit, star_a3_s1_ctbl223nit),
	DIM_LUT_V0_INIT(237, 283, GAMMA_2_15, star_a3_s1_rtbl237nit, star_a3_s1_ctbl237nit),
	DIM_LUT_V0_INIT(253, 298, GAMMA_2_15, star_a3_s1_rtbl253nit, star_a3_s1_ctbl253nit),
	DIM_LUT_V0_INIT(269, 310, GAMMA_2_15, star_a3_s1_rtbl269nit, star_a3_s1_ctbl269nit),
	DIM_LUT_V0_INIT(286, 325, GAMMA_2_15, star_a3_s1_rtbl286nit, star_a3_s1_ctbl286nit),
	DIM_LUT_V0_INIT(301, 341, GAMMA_2_15, star_a3_s1_rtbl301nit, star_a3_s1_ctbl301nit),
	DIM_LUT_V0_INIT(317, 357, GAMMA_2_15, star_a3_s1_rtbl317nit, star_a3_s1_ctbl317nit),
	DIM_LUT_V0_INIT(333, 370, GAMMA_2_15, star_a3_s1_rtbl333nit, star_a3_s1_ctbl333nit),
	DIM_LUT_V0_INIT(340, 380, GAMMA_2_15, star_a3_s1_rtbl340nit, star_a3_s1_ctbl340nit),
	DIM_LUT_V0_INIT(347, 383, GAMMA_2_15, star_a3_s1_rtbl347nit, star_a3_s1_ctbl347nit),
	DIM_LUT_V0_INIT(354, 383, GAMMA_2_15, star_a3_s1_rtbl354nit, star_a3_s1_ctbl354nit),
	DIM_LUT_V0_INIT(362, 383, GAMMA_2_15, star_a3_s1_rtbl362nit, star_a3_s1_ctbl362nit),
	DIM_LUT_V0_INIT(369, 383, GAMMA_2_15, star_a3_s1_rtbl369nit, star_a3_s1_ctbl369nit),
	DIM_LUT_V0_INIT(376, 383, GAMMA_2_15, star_a3_s1_rtbl376nit, star_a3_s1_ctbl376nit),
	DIM_LUT_V0_INIT(384, 386, GAMMA_2_15, star_a3_s1_rtbl384nit, star_a3_s1_ctbl384nit),
	DIM_LUT_V0_INIT(392, 390, GAMMA_2_15, star_a3_s1_rtbl392nit, star_a3_s1_ctbl392nit),
	DIM_LUT_V0_INIT(400, 400, GAMMA_2_20, star_a3_s1_rtbl400nit, star_a3_s1_ctbl400nit),
};

#endif /* __EXYNOS9810_STAR_S1_PANEL_DIMMING_H__ */
