/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-FileCopyrightText: 2026 pulpoff
 * SPDX-FileCopyrightText: 2006 The Android Open Source Project
 * SPDX-License-Identifier: MIT AND Apache-2.0
 */

#include "ebb-edge-damp.h"

#include <math.h>

/* From libspongy's spongy.c (spongy_edge_damp), which took them from EdgeEffect. */
#define LINEAR_STRETCH_INTENSITY 0.016
#define EXP_STRETCH_INTENSITY 0.016
#define SCROLL_DIST_AFFECTED_BY_EXP 0.33
#define EXP_RATE (2.71828182845904523536 / SCROLL_DIST_AFFECTED_BY_EXP)

double
ebb_edge_damp (double x)
{
  double o = fabs (x);
  double y = LINEAR_STRETCH_INTENSITY * o + EXP_STRETCH_INTENSITY * (1 - exp (-o * EXP_RATE));

  return x > 0 ? y : -y;
}

double
ebb_edge_damp_slope (double x)
{
  return LINEAR_STRETCH_INTENSITY + EXP_STRETCH_INTENSITY * EXP_RATE * exp (-fabs (x) * EXP_RATE);
}

/* Monotonic, and never below its linear part, so the pull is at most y / the linear intensity. */
double
ebb_edge_damp_inverse (double y)
{
  double lo = 0, hi = fabs (y) / LINEAR_STRETCH_INTENSITY;

  for (int i = 0; i < 80; i++) {
    double mid = (lo + hi) / 2;

    if (ebb_edge_damp (mid) < fabs (y))
      lo = mid;
    else
      hi = mid;
  }

  return y < 0 ? -(lo + hi) / 2 : (lo + hi) / 2;
}
