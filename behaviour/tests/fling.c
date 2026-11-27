/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-fling.h"

/* docs/design/scroll-view.md "Parity vectors": density 1, friction 0.015, ppi 160. */
static void
make (EbbFling *f,
      double    v)
{
  ebb_fling_init (f, 0.015, 160);
  ebb_fling_start (f, v);
}

static void
test_distance_duration (void)
{
  static const double rows[][4] = {
    { 50, 1.1, 61.2, 1.1 },
    { 500, 58.3, 333.3, 58.3 },
    { 1000, 194.3, 555.2, 194.3 },
    { 1666.667, 471.7, 808.7, 471.7 },
    { 2000, 647.4, 924.9, 647.4 },
    { 4000, 2157.0, 1540.7, 2157.0 },
    { 8000, 7186.4, 2566.6, 7186.4 },
  };
  EbbFling f;

  for (unsigned i = 0; i < G_N_ELEMENTS (rows); i++) {
    make (&f, rows[i][0]);
    g_assert_cmpfloat (fabs (ebb_fling_distance (&f) - rows[i][1]), <, 0.1);
    g_assert_cmpfloat (fabs (ebb_fling_duration (&f) - rows[i][2]), <, 0.1);
    make (&f, -rows[i][0]);
    g_assert_cmpfloat (fabs (ebb_fling_distance (&f) + rows[i][1]), <, 0.1);
  }
}

static void
test_value_at (void)
{
  static const double rows[][4] = {
    { 1000, 193.5, 194.3, 194.3 },
    { 2000, 572.8, 647.4, 647.4 },
    { 4000, 1490.1, 2024.3, 2157.0 },
    { 8000, 3490.6, 5496.6, 7027.5 },
    { 1666.667, 436.6, 471.7, 471.7 },
  };
  static const double times[] = { 500, 1000, 2000 };
  EbbFling            f;

  for (unsigned i = 0; i < G_N_ELEMENTS (rows); i++) {
    make (&f, rows[i][0]);
    for (unsigned j = 0; j < 3; j++)
      g_assert_cmpfloat (fabs (ebb_fling_value_at (&f, times[j]) - rows[i][j + 1]), <, 0.1);
  }
}

static void
test_velocity_at (void)
{
  static const double times[] = { 0, 100, 200, 300, 500, 1000 };
  static const double rows[][7] = {
    { 1000, 998.8, 699.7, 386.8, 207.4, 28.6, 0 },
    { 2000, 1997.7, 1747.6, 1272.0, 884.0, 414.8, 0 },
    { 4000, 3995.3, 3785.5, 3326.9, 2708.4, 1768.0, 567.4 },
    { 8000, 7990.7, 7869.8, 7444.0, 6822.1, 5416.8, 2894.8 },
  };
  EbbFling f;

  for (unsigned i = 0; i < G_N_ELEMENTS (rows); i++) {
    make (&f, rows[i][0]);
    for (unsigned j = 0; j < G_N_ELEMENTS (times); j++)
      g_assert_cmpfloat (fabs (ebb_fling_velocity_at (&f, times[j]) - rows[i][j + 1]), <, 0.15);
    make (&f, -rows[i][0]);
    g_assert_cmpfloat (fabs (ebb_fling_velocity_at (&f, 200) + rows[i][3]), <, 0.15);
  }
}

static void
test_ends (void)
{
  EbbFling f;

  make (&f, 2000);
  g_assert_cmpfloat (ebb_fling_value_at (&f, 0), ==, 0);
  g_assert_cmpfloat (ebb_fling_value_at (&f, f.duration), ==, f.distance);
  g_assert_cmpfloat (ebb_fling_value_at (&f, f.duration + 1000), ==, f.distance);
  g_assert_cmpfloat (ebb_fling_velocity_at (&f, f.duration), ==, 0);
  g_assert_cmpfloat (ebb_fling_velocity_at (&f, f.duration + 5), ==, 0);

  /* a stopped finger */
  make (&f, 0);
  g_assert_cmpfloat (ebb_fling_distance (&f), ==, 0);
  g_assert_cmpfloat (ebb_fling_duration (&f), ==, 0);
  g_assert_cmpfloat (ebb_fling_value_at (&f, 100), ==, 0);
  g_assert_cmpfloat (ebb_fling_velocity_at (&f, 100), ==, 0);
}

static void
test_monotonic (void)
{
  EbbFling f;
  double   prev = 0;

  make (&f, 3000);
  for (double t = 0; t <= f.duration + 10; t += 1) {
    double x = ebb_fling_value_at (&f, t);

    g_assert_cmpfloat (x, >=, prev - 1e-9);
    g_assert_cmpfloat (x, <=, f.distance + 1e-9);
    prev = x;
  }
}

/* The table: SPLINE_POSITION at 1, 2, 10, 25, 50, 75, 90, 99, seen through the position at
 * t = i / 100 of the duration (distance 1 is not needed: divide). */
static void
test_spline_samples (void)
{
  static const int    idx[] = { 1, 2, 10, 25, 50, 75, 90, 99 };
  static const double want[] = { 0.028561, 0.057052, 0.274002, 0.583811, 0.858411, 0.971068, 0.995811, 0.99996 };
  EbbFling            f;

  make (&f, 2000);
  for (unsigned i = 0; i < G_N_ELEMENTS (idx); i++) {
    double got = ebb_fling_value_at (&f, f.duration * idx[i] / 100.0) / f.distance;

    g_assert_cmpfloat (fabs (got - want[i]), <, 1e-5);
  }
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/fling/distance-duration", test_distance_duration);
  g_test_add_func ("/ebb/fling/value-at", test_value_at);
  g_test_add_func ("/ebb/fling/velocity-at", test_velocity_at);
  g_test_add_func ("/ebb/fling/ends", test_ends);
  g_test_add_func ("/ebb/fling/monotonic", test_monotonic);
  g_test_add_func ("/ebb/fling/spline-samples", test_spline_samples);
  return g_test_run ();
}
