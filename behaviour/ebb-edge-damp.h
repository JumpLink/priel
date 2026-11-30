/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-FileCopyrightText: 2026 pulpoff
 * SPDX-FileCopyrightText: 2006 The Android Open Source Project
 * SPDX-License-Identifier: MIT AND Apache-2.0
 */

#pragma once

/*
 * The resistance at the end of a list as libspongy's spongy_edge_damp () has it: a pull of x (its
 * share of the view's size) is worth a linear part plus an exponential one. The constants are those
 * of Android's EdgeEffect (Apache-2.0, see NOTICE). Only the curve is ported: the caller turns the
 * result into a translation, never into a stretch. Odd in x; the argument is not clamped.
 */
double ebb_edge_damp (double x);

/* The pull whose damp is y. */
double ebb_edge_damp_inverse (double y);

/* d (ebb_edge_damp) / dx, for x >= 0 (and so for x <= 0, the curve being odd). */
double ebb_edge_damp_slope (double x);
