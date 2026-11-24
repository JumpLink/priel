/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-spring.h"

static void
test_critically_damped (void)
{
  EbbSpring s;

  ebb_spring_init (&s, 1, 1, 1000, 0.001);
  ebb_spring_start (&s, 360, 0, 0, false);

  g_assert_cmpfloat_with_epsilon (ebb_spring_value_at (&s, 0), 360.0, 1e-9);
  g_assert_cmpfloat_with_epsilon (ebb_spring_velocity_at (&s, 0), 0.0, 1e-9);
  /* beta = omega0 = sqrt (1000): x(t) = x0 (1 + beta t) e^(-beta t) */
  g_assert_cmpfloat_with_epsilon (ebb_spring_value_at (&s, 50),
                                  360 * (1 + sqrt (1000) * 0.05) * exp (-sqrt (1000) * 0.05), 1e-9);
  g_assert_cmpfloat (fabs (ebb_spring_value_at (&s, 2000)), <, 0.001);
}

static void
test_underdamped_overshoots (void)
{
  EbbSpring s;
  double    t, lowest = 0;

  ebb_spring_init (&s, 0.8, 1, 400, 0.001);
  ebb_spring_start (&s, 360, 0, 0, false);

  for (t = 0; t < 2000; t++)
    lowest = fmin (lowest, ebb_spring_value_at (&s, t));
  g_assert_cmpfloat (lowest, <, 0);
}

static void
test_clamp (void)
{
  EbbSpring s;
  double    t, lowest = 0;

  ebb_spring_init (&s, 0.8, 1, 400, 0.001);
  ebb_spring_start (&s, 360, 0, 0, true);

  g_assert_true (isfinite (ebb_spring_duration (&s)));
  for (t = 0; t < 2000; t++)
    lowest = fmin (lowest, ebb_spring_value_at (&s, t));
  g_assert_cmpfloat (lowest, >=, 0);
  g_assert_cmpfloat (ebb_spring_value_at (&s, ebb_spring_duration (&s)), ==, 0);
  g_assert_cmpfloat (ebb_spring_velocity_at (&s, ebb_spring_duration (&s) + 5), ==, 0);
}

static void
test_retarget_continuous (void)
{
  static const double velocities[] = { 0, 500, -3000 };
  static const double times[] = { 1, 37, 120, 400 };
  guint               i, j;

  for (i = 0; i < G_N_ELEMENTS (velocities); i++) {
    for (j = 0; j < G_N_ELEMENTS (times); j++) {
      EbbSpring s;
      double    v_before, x_before;

      ebb_spring_init (&s, 0.8, 1, 400, 0.001);
      ebb_spring_start (&s, 360, 0, velocities[i], false);
      x_before = ebb_spring_value_at (&s, times[j]);
      v_before = ebb_spring_velocity_at (&s, times[j]);

      ebb_spring_retarget (&s, times[j], 200);

      g_assert_cmpfloat (fabs (ebb_spring_value_at (&s, 0) - x_before), <, 1e-6);
      g_assert_cmpfloat (fabs (ebb_spring_velocity_at (&s, 0) - v_before), <, 1e-6);
      g_assert_cmpfloat (fabs (ebb_spring_value_at (&s, 5000) - 200), <, 0.01);
    }
  }
}

static void
test_retarget_clamped (void)
{
  EbbSpring s;
  double    x, v;

  ebb_spring_init (&s, 1, 1, 1000, 0.001);
  ebb_spring_start (&s, 360, 0, -200, true);
  x = ebb_spring_value_at (&s, 60);
  v = ebb_spring_velocity_at (&s, 60);
  ebb_spring_retarget (&s, 60, 100);

  g_assert_cmpfloat (fabs (ebb_spring_value_at (&s, 0) - x), <, 1e-6);
  g_assert_cmpfloat (fabs (ebb_spring_velocity_at (&s, 0) - v), <, 1e-6);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/spring/critically-damped", test_critically_damped);
  g_test_add_func ("/ebb/spring/underdamped-overshoots", test_underdamped_overshoots);
  g_test_add_func ("/ebb/spring/clamp", test_clamp);
  g_test_add_func ("/ebb/spring/retarget-continuous", test_retarget_continuous);
  g_test_add_func ("/ebb/spring/retarget-clamped", test_retarget_clamped);
  return g_test_run ();
}
