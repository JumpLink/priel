/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-overscroll.h"

/* A wheel step of a 400 px page is 400^(2/3), GTK's own detent. */
static void
test_wheel_step (void)
{
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_wheel_step (400), pow (400, 2.0 / 3.0), 1e-9);
  g_assert_cmpfloat (ebb_overscroll_wheel_step (0), ==, 0);
}

static void
test_wheel_accumulates (void)
{
  EbbOverscroll o;
  double        step = ebb_overscroll_wheel_step (400);

  ebb_overscroll_init (&o, 150);
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, step, 0, true));
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_get_pull (&o), step, 1e-9);
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, step, 50, true));
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_get_pull (&o), 2 * step, 1e-9);
  g_assert_false (ebb_overscroll_expired (&o, 150));
  g_assert_true (ebb_overscroll_expired (&o, 200));
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_end (&o), 2 * step, 1e-9);
  g_assert_false (ebb_overscroll_is_open (&o));
  g_assert_cmpfloat (ebb_overscroll_get_pull (&o), ==, 0);
}

/* P50 point 6: a run that began on a scrolled list never arms, however long it goes on at the top. */
static void
test_began_scrolled_never_arms (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, 0, false));
  for (int i = 1; i < 10; i++)
    g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, i * 40, true));
  g_assert_cmpfloat (ebb_overscroll_get_pull (&o), ==, 0);
  g_assert_cmpfloat (ebb_overscroll_end (&o), ==, 0);
}

static void
test_pause_starts_a_new_run (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, 0, false));
  /* After the pause the list is at its top: this is a new run, and it began there. */
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, 400, true));
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_get_pull (&o), 54, 1e-9);
}

static void
test_smooth_run (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  ebb_overscroll_begin (&o, true);
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 30, 0, true));
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 30, 16, true));
  /* The fingers reverse: the pull goes back and floors at 0. */
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, -20, 32, true));
  g_assert_cmpfloat_with_epsilon (ebb_overscroll_get_pull (&o), 40, 1e-9);
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, -100, 48, true));
  g_assert_cmpfloat (ebb_overscroll_get_pull (&o), ==, 0);
  /* A smooth run does not end on a pause. */
  g_assert_false (ebb_overscroll_expired (&o, 10000));
  g_assert_cmpfloat (ebb_overscroll_end (&o), ==, 0);
}

static void
test_smooth_began_scrolled (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  ebb_overscroll_begin (&o, false);
  g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 30, 0, true));
  g_assert_cmpfloat (ebb_overscroll_end (&o), ==, 0);
}

/* Smooth events with no begin are the kinetic tail. */
static void
test_kinetic_tail_never_arms (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  ebb_overscroll_begin (&o, true);
  ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 20, 0, true);
  ebb_overscroll_end (&o);
  for (int i = 0; i < 20; i++)
    g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 30, 16 * i, true));
  g_assert_cmpfloat (ebb_overscroll_get_pull (&o), ==, 0);
  g_assert_false (ebb_overscroll_is_open (&o));
}

static void
test_wheel_and_smooth_do_not_mix (void)
{
  EbbOverscroll o;

  ebb_overscroll_init (&o, 150);
  ebb_overscroll_begin (&o, true);
  g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, 0, true));
  ebb_overscroll_end (&o);
  g_assert_true (ebb_overscroll_feed (&o, EBB_OVERSCROLL_WHEEL, 54, 0, true));
  g_assert_false (ebb_overscroll_feed (&o, EBB_OVERSCROLL_SMOOTH, 54, 10, true));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/overscroll/wheel-step", test_wheel_step);
  g_test_add_func ("/ebb/overscroll/wheel-accumulates", test_wheel_accumulates);
  g_test_add_func ("/ebb/overscroll/began-scrolled-never-arms", test_began_scrolled_never_arms);
  g_test_add_func ("/ebb/overscroll/pause-starts-a-new-run", test_pause_starts_a_new_run);
  g_test_add_func ("/ebb/overscroll/smooth-run", test_smooth_run);
  g_test_add_func ("/ebb/overscroll/smooth-began-scrolled", test_smooth_began_scrolled);
  g_test_add_func ("/ebb/overscroll/kinetic-tail-never-arms", test_kinetic_tail_never_arms);
  g_test_add_func ("/ebb/overscroll/wheel-and-smooth-do-not-mix", test_wheel_and_smooth_do_not_mix);
  return g_test_run ();
}
