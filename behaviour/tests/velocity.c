/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-velocity.h"

static void
constant_trace (EbbVelocityEstimator estimator)
{
  EbbVelocity v;
  double      t;

  ebb_velocity_init (&v, estimator, 100, 40);
  /* 1000 px/s: 10 px every 10 ms */
  for (t = 0; t <= 200; t += 10)
    ebb_velocity_add (&v, t, t == 0 ? 0 : 10);

  g_assert_cmpfloat (fabs (ebb_velocity_get (&v, 200) - 1000), <, 10);
}

static void
test_constant_mean (void)
{
  constant_trace (EBB_VELOCITY_MEAN);
}

static void
test_constant_lsq (void)
{
  constant_trace (EBB_VELOCITY_LEAST_SQUARES);
}

/* A sample exactly on the window edge is kept (adw-swipe-tracker.c:287 keeps time >= threshold), one
 * millisecond older is not; the window is measured from the release, not the newest sample. */
static void
test_from_release_edge (void)
{
  EbbVelocity v;

  ebb_velocity_init (&v, EBB_VELOCITY_MEAN, 150, 0);
  v.from_release = true;
  ebb_velocity_add (&v, 100, 0);
  ebb_velocity_add (&v, 200, 100);
  ebb_velocity_add (&v, 250, 50);
  /* release at 250: the sample at 100 sits exactly on the edge, so 150 px over 150 ms */
  g_assert_cmpfloat (fabs (ebb_velocity_get (&v, 250) - 1000), <, 1e-6);
  /* release at 251: 100 is out, 50 px over 50 ms */
  g_assert_cmpfloat (fabs (ebb_velocity_get (&v, 251) - 1000), <, 1e-6);
  /* release at 300: only 200 and 250 remain; the window starts at the release, not at 250 */
  g_assert_cmpfloat (fabs (ebb_velocity_get (&v, 300) - 1000), <, 1e-6);
  /* release at 351: nothing left in the window */
  g_assert_cmpfloat (ebb_velocity_get (&v, 351), ==, 0);
}

static void
idle_trace (EbbVelocityEstimator estimator)
{
  EbbVelocity v;
  double      t;

  ebb_velocity_init (&v, estimator, 100, 40);
  for (t = 0; t <= 100; t += 10)
    ebb_velocity_add (&v, t, t == 0 ? 0 : 10);

  g_assert_cmpfloat (ebb_velocity_get (&v, 110), >, 0);
  g_assert_cmpfloat (ebb_velocity_get (&v, 140), >, 0);
  g_assert_cmpfloat (ebb_velocity_get (&v, 141), ==, 0);
}

static void
test_idle_mean (void)
{
  idle_trace (EBB_VELOCITY_MEAN);
}

static void
test_idle_lsq (void)
{
  idle_trace (EBB_VELOCITY_LEAST_SQUARES);
}

static void
test_empty (void)
{
  EbbVelocity v;

  ebb_velocity_init (&v, EBB_VELOCITY_MEAN, 100, 40);
  g_assert_cmpfloat (ebb_velocity_get (&v, 0), ==, 0);
  ebb_velocity_add (&v, 5, 3);
  g_assert_cmpfloat (ebb_velocity_get (&v, 5), ==, 0);
}

/* A decelerating drag: 20, 18, 16, 14, 12, 10, 8 px every 10 ms. */
static void
test_decelerating (void)
{
  static const double deltas[] = { 0, 20, 18, 16, 14, 12, 10, 8 };
  EbbVelocity         mean, lsq;
  double              mean_v, lsq_v;
  guint               i;

  ebb_velocity_init (&mean, EBB_VELOCITY_MEAN, 150, 40);
  ebb_velocity_init (&lsq, EBB_VELOCITY_LEAST_SQUARES, 150, 40);
  for (i = 0; i < G_N_ELEMENTS (deltas); i++) {
    ebb_velocity_add (&mean, i * 10, deltas[i]);
    ebb_velocity_add (&lsq, i * 10, deltas[i]);
  }

  mean_v = ebb_velocity_get (&mean, 70);
  lsq_v = ebb_velocity_get (&lsq, 70);

  /* Pinned: the mean is the average over the window, the fit is the slope at the end. */
  g_assert_cmpfloat_with_epsilon (mean_v, 1400.0, 1e-6);
  g_assert_cmpfloat_with_epsilon (lsq_v, 700.0, 1e-3);
  g_assert_cmpfloat (fabs (mean_v - lsq_v), >, 100);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/velocity/from-release-edge", test_from_release_edge);
  g_test_add_func ("/ebb/velocity/constant-mean", test_constant_mean);
  g_test_add_func ("/ebb/velocity/constant-least-squares", test_constant_lsq);
  g_test_add_func ("/ebb/velocity/idle-mean", test_idle_mean);
  g_test_add_func ("/ebb/velocity/idle-least-squares", test_idle_lsq);
  g_test_add_func ("/ebb/velocity/empty", test_empty);
  g_test_add_func ("/ebb/velocity/decelerating", test_decelerating);
  return g_test_run ();
}
