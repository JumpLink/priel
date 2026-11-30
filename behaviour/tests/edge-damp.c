/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-edge-damp.h"

/* Computed from spongy_edge_damp's formula: 0.016 o + 0.016 (1 - exp (-o e / 0.33)). */
static void
test_vectors (void)
{
  static const double vectors[][2] = {
    { 0.01, 0.0014251336542405468 },
    { 0.05, 0.0062013372326120845 },
    { 0.1, 0.01057927172144907 },
    { 0.25, 0.017959317508135845 },
    { 0.5, 0.023739725935462443 },
    { 1.0, 0.03199576608820807 },
  };

  g_assert_cmpfloat (ebb_edge_damp (0), ==, 0);
  for (guint i = 0; i < G_N_ELEMENTS (vectors); i++) {
    g_assert_cmpfloat_with_epsilon (ebb_edge_damp (vectors[i][0]), vectors[i][1], 1e-12);
    g_assert_cmpfloat_with_epsilon (ebb_edge_damp (-vectors[i][0]), -vectors[i][1], 1e-12);
  }
}

static void
test_slope_at_zero (void)
{
  g_assert_cmpfloat_with_epsilon (ebb_edge_damp_slope (0), 0.1477954825919537, 1e-12);
  g_assert_cmpfloat_with_epsilon (ebb_edge_damp_slope (0.1), 0.07383126697616227, 1e-12);
}

static void
test_slope_is_derivative (void)
{
  for (double x = 0.02; x < 2; x *= 1.7) {
    double h = 1e-6;
    double numeric = (ebb_edge_damp (x + h) - ebb_edge_damp (x - h)) / (2 * h);

    g_assert_cmpfloat_with_epsilon (ebb_edge_damp_slope (x), numeric, 1e-6);
  }
}

static void
test_inverse (void)
{
  g_assert_cmpfloat (ebb_edge_damp_inverse (0), ==, 0);
  for (double x = 0.001; x < 5; x *= 1.9) {
    g_assert_cmpfloat_with_epsilon (ebb_edge_damp_inverse (ebb_edge_damp (x)), x, 1e-9);
    g_assert_cmpfloat_with_epsilon (ebb_edge_damp_inverse (ebb_edge_damp (-x)), -x, 1e-9);
  }
}

int
main (int    argc,
      char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/edge-damp/vectors", test_vectors);
  g_test_add_func ("/ebb/edge-damp/slope-at-zero", test_slope_at_zero);
  g_test_add_func ("/ebb/edge-damp/slope-is-derivative", test_slope_is_derivative);
  g_test_add_func ("/ebb/edge-damp/inverse", test_inverse);

  return g_test_run ();
}
