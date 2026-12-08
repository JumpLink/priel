/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielKeyboardInset's curve and state machine, fed directly as the D-Bus layer would feed it
 * (docs/design/keyboard-inset.md). No widget, no display, no bus: this runs in the core suite on
 * every OS. The bus itself is in keyboard-inset-bus.c, the widgets in keyboard-inset-display.c. */

#include <adwaita.h>
#include <priel.h>

#include "priel-keyboard-inset-private.h"

/* Far in the future, so g_get_monotonic_time() never overtakes a test's samples. */
#define START (g_get_monotonic_time () + (gint64) 3600 * G_USEC_PER_SEC)
#define MS 1000

static PrielKeyboardInset *
helper_new (void)
{
  /* No window: always "in front", and only the test advances the clock. */
  return g_object_new (PRIEL_TYPE_KEYBOARD_INSET, NULL);
}

static void
test_curve (void)
{
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease ("ease-out-cubic", 0.5), 0.875, 1e-9);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease ("ease-in-quad", 0.5), 0.25, 1e-9);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease ("linear", 0.3), 0.3, 1e-9);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease ("no-such-curve", 0.3), 0.3, 1e-9);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease (NULL, 0.3), 0.3, 1e-9);
  g_assert_cmpfloat (priel_keyboard_inset_ease ("ease-out-back", 0.7), >, 1.0);
  for (double t = 0; t <= 1.0; t += 0.125)
    g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease ("ease-out-expo", t),
                                    adw_easing_ease (ADW_EASE_OUT_EXPO, t), 1e-12);
}

static void
test_edge (void)
{
  const gint64 s = 5000000123000;

  /* Show: 200 ms, ease-out-cubic, as VibeOS sends it. */
  g_assert_cmpfloat (priel_keyboard_inset_edge_at (0, 300, s, 200, "ease-out-cubic", s - 1), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_edge_at (0, 300, s, 200, "ease-out-cubic", s), ==, 0);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_edge_at (0, 300, s, 200, "ease-out-cubic", s + 100 * MS),
                                  262.5, 1e-9);
  g_assert_cmpfloat (priel_keyboard_inset_edge_at (0, 300, s, 200, "ease-out-cubic", s + 200 * MS), ==, 300);
  g_assert_cmpfloat (priel_keyboard_inset_edge_at (0, 300, s, 200, "ease-out-cubic", s + 900 * MS), ==, 300);
  /* Hide: 190 ms, ease-in-quad, and an edge below the window's bottom. */
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_edge_at (300, -48, s, 190, "ease-in-quad", s + 95 * MS),
                                  300 - 348 * 0.25, 1e-9);
  /* A 0 ms motion is a jump. */
  g_assert_cmpfloat (priel_keyboard_inset_edge_at (0, 280, s, 0, "linear", s - 10 * MS), ==, 280);
}

static void
count_cb (GObject *object   G_GNUC_UNUSED,
          GParamSpec *pspec G_GNUC_UNUSED,
          int              *count)
{
  (*count)++;
}

/* A shell that announces its slides: the composer follows the curve at the sampled frame times
 * and the layout changes once, at the end. */
static void
test_show (void)
{
  PrielKeyboardInset *self = helper_new ();
  const gint64        s = START;
  int                 notified = 0;

  g_signal_connect (self, "notify::inset", G_CALLBACK (count_cb), &notified);
  priel_keyboard_inset_feed_motion (self, 0, 300, s, 200, "ease-out-cubic");
  g_assert_true (priel_keyboard_inset_get_moving (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);

  for (int ms = 0; ms < 200; ms += 16) {
    double expected = -300 * adw_easing_ease (ADW_EASE_OUT_CUBIC, ms / 200.0);

    priel_keyboard_inset_advance (self, s + ms * MS);
    g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self), expected, 0.006);
    g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  }
  priel_keyboard_inset_advance (self, s + 200 * MS);
  g_assert_false (priel_keyboard_inset_get_moving (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);
  g_assert_cmpint (notified, ==, 1);
  g_object_unref (self);
}

/* Hide: the layout gives the space back at the start, under the keys, and the composer is
 * translated down to it. */
static void
test_hide (void)
{
  PrielKeyboardInset *self = helper_new ();
  const gint64        s = START;
  int                 notified = 0;

  priel_keyboard_inset_feed_motion (self, 0, 300, s, 0, "linear");
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);
  g_signal_connect (self, "notify::inset", G_CALLBACK (count_cb), &notified);

  priel_keyboard_inset_feed_motion (self, 300, 0, s + 1000 * MS, 190, "ease-in-quad");
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, -300);
  for (int ms = 0; ms < 190; ms += 16) {
    double expected = -(300 - 300 * adw_easing_ease (ADW_EASE_IN_QUAD, ms / 190.0));

    priel_keyboard_inset_advance (self, s + (1000 + ms) * MS);
    g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self), expected, 0.006);
  }
  priel_keyboard_inset_advance (self, s + 1190 * MS);
  g_assert_false (priel_keyboard_inset_get_moving (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);
  g_assert_cmpint (notified, ==, 1);
  g_object_unref (self);
}

/* A hide that takes over a running show starts where the keys are; a show re-announced with
 * new keys' height keeps its start and ends at the new height. */
static void
test_takeover (void)
{
  PrielKeyboardInset *self = helper_new ();
  const gint64        s = START;
  double              at50 = 300 * adw_easing_ease (ADW_EASE_OUT_CUBIC, 0.25);

  priel_keyboard_inset_feed_motion (self, 0, 300, s, 200, "ease-out-cubic");
  priel_keyboard_inset_advance (self, s + 50 * MS);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self), -at50, 0.006);

  priel_keyboard_inset_feed_motion (self, (int) at50, 0, s + 50 * MS, 190, "ease-in-quad");
  g_assert_true (priel_keyboard_inset_get_moving (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self), -(int) at50, 0.006);
  priel_keyboard_inset_advance (self, s + 145 * MS);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self),
                                  -((int) at50 * 0.75), 0.006);
  priel_keyboard_inset_advance (self, s + 240 * MS);
  g_assert_false (priel_keyboard_inset_get_moving (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);

  priel_keyboard_inset_feed_motion (self, 0, 300, s + 1000 * MS, 200, "ease-out-cubic");
  priel_keyboard_inset_advance (self, s + 1100 * MS);
  priel_keyboard_inset_feed_motion (self, 0, 350, s + 1000 * MS, 200, "ease-out-cubic");
  priel_keyboard_inset_advance (self, s + 1150 * MS);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self),
                                  -350 * adw_easing_ease (ADW_EASE_OUT_CUBIC, 0.75), 0.006);
  priel_keyboard_inset_advance (self, s + 1200 * MS);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 350);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);
  g_object_unref (self);
}

/* A swipe down let go back up (ease-out-back) overshoots: the composer follows; the layout only
 * gives back what the slide's lower end needs. */
static void
test_overshoot (void)
{
  PrielKeyboardInset *self = helper_new ();
  const gint64        s = START;

  priel_keyboard_inset_feed_motion (self, 0, 300, s, 0, "linear");
  priel_keyboard_inset_feed_motion (self, 250, 300, s + 1000 * MS, 200, "ease-out-back");
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 250);
  priel_keyboard_inset_advance (self, s + 1140 * MS);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), <, -50);
  priel_keyboard_inset_advance (self, s + 1200 * MS);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);
  g_object_unref (self);
}

static gboolean
quit_cb (gpointer data)
{
  g_main_loop_quit (data);
  return G_SOURCE_REMOVE;
}

static void
spin (guint ms)
{
  GMainLoop *loop = g_main_loop_new (NULL, FALSE);

  g_timeout_add (ms, quit_cb, loop);
  g_main_loop_run (loop);
  g_main_loop_unref (loop);
}

/* With a shell that announces slides, an overlap waits for the slide; with none coming (a turn
 * of the screen) it is a jump after the grace. */
static void
test_overlap_grace (void)
{
  PrielKeyboardInset *self = helper_new ();
  const gint64        s = START;

  priel_keyboard_inset_feed_motion (self, 0, 0, s, 0, "linear");
  g_assert_true (priel_keyboard_inset_get_motion_supported (self));

  priel_keyboard_inset_feed_overlap (self, 300);
  priel_keyboard_inset_feed_motion (self, 0, 300, s, 200, "ease-out-cubic");
  spin (PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS * 2);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_true (priel_keyboard_inset_get_moving (self));
  priel_keyboard_inset_advance (self, s + 200 * MS);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);

  priel_keyboard_inset_feed_overlap (self, 180);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);
  spin (PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS * 2);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 180);
  g_assert_false (priel_keyboard_inset_get_moving (self));
  g_object_unref (self);
}

int
main (int   argc,
      char *argv[])
{
  /* No session bus here: the helper's bind fails, quietly, and the state machine is fed by hand. */
  g_setenv ("DBUS_SESSION_BUS_ADDRESS", "unix:path=/nonexistent/priel-test-bus", TRUE);
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/keyboard-inset/curve", test_curve);
  g_test_add_func ("/keyboard-inset/edge", test_edge);
  g_test_add_func ("/keyboard-inset/show", test_show);
  g_test_add_func ("/keyboard-inset/hide", test_hide);
  g_test_add_func ("/keyboard-inset/takeover", test_takeover);
  g_test_add_func ("/keyboard-inset/overshoot", test_overshoot);
  g_test_add_func ("/keyboard-inset/overlap-grace", test_overlap_grace);

  return g_test_run ();
}
