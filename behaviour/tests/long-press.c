/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The logic behind the gesture, through the seam, no display. The timing, the real cancellations
 * and the arbitration run in demo/prototypes/long-press-demo.c --self-test, on injected touch. */

#include "ebb-long-press-private.h"

static void
count_cb (EbbLongPress *p G_GNUC_UNUSED, guint *n)
{
  (*n)++;
}

static EbbLongPress *
make (guint *activated)
{
  EbbLongPress *p = ebb_long_press_new (NULL, NULL);

  g_signal_connect (p, "activated", G_CALLBACK (count_cb), activated);
  return p;
}

static void
test_fires_once_and_consumes (void)
{
  guint         n = 0;
  EbbLongPress *p = make (&n);

  ebb_long_press_feed_begin (p);
  g_assert_true (ebb_long_press_is_pending (p));
  g_assert_false (ebb_long_press_get_consumed (p));
  ebb_long_press_feed_pressed (p);
  ebb_long_press_feed_pressed (p);
  g_assert_cmpuint (n, ==, 1);
  g_assert_true (ebb_long_press_get_consumed (p));
  ebb_long_press_feed_begin (p);
  g_assert_false (ebb_long_press_get_consumed (p));
  g_object_unref (p);
}

static void
test_cancel_does_not_fire (void)
{
  guint         n = 0;
  EbbLongPress *p = make (&n);

  ebb_long_press_feed_begin (p);
  ebb_long_press_feed_cancelled (p);
  ebb_long_press_feed_pressed (p);
  g_assert_cmpuint (n, ==, 0);
  g_assert_false (ebb_long_press_get_consumed (p));
  g_object_unref (p);
}

static void
test_pressed_without_begin_is_ignored (void)
{
  guint         n = 0;
  EbbLongPress *p = make (&n);

  ebb_long_press_feed_pressed (p);
  g_assert_cmpuint (n, ==, 0);
  g_object_unref (p);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/long-press/fires-once-and-consumes", test_fires_once_and_consumes);
  g_test_add_func ("/ebb/long-press/cancel-does-not-fire", test_cancel_does_not_fire);
  g_test_add_func ("/ebb/long-press/no-begin-no-fire", test_pressed_without_begin_is_ignored);
  return g_test_run ();
}
