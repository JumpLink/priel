/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* EbbTextGuard through its seam (docs/design/touch-arbitration.md, C20 and decision 14): a touch
 * on the label suspends `selectable`, the lift gives it back with the selection, detaching leaves
 * the label as found, and the keyboard actions stay. The real touch and pointer paths run in
 * priel-text-guard-demo --self-test. */

#include <gtk/gtk.h>

#include "ebb-text-guard-private.h"

typedef struct
{
  GtkWidget    *window;
  GtkWidget    *label;
  EbbTextGuard *guard;
} Fixture;

static void
setup (Fixture *f,
       gboolean selectable)
{
  f->label = gtk_label_new ("Hello selectable world");
  gtk_label_set_selectable (GTK_LABEL (f->label), selectable);
  f->window = gtk_window_new ();
  gtk_window_set_child (GTK_WINDOW (f->window), f->label);
  gtk_window_present (GTK_WINDOW (f->window));
  f->guard = ebb_text_guard_new (GTK_LABEL (f->label));
  g_assert_nonnull (f->guard);
}

static void
teardown (Fixture *f)
{
  ebb_text_guard_free (f->guard);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
test_touch_suspends_and_restores (void)
{
  Fixture f;
  int     s, e;

  setup (&f, TRUE);
  gtk_label_select_region (GTK_LABEL (f.label), 2, 5);

  ebb_text_guard_feed_begin (f.guard);
  g_assert_true (ebb_text_guard_is_touching (f.guard));
  g_assert_false (gtk_label_get_selectable (GTK_LABEL (f.label)));

  ebb_text_guard_feed_end (f.guard);
  g_assert_false (ebb_text_guard_is_touching (f.guard));
  g_assert_true (gtk_label_get_selectable (GTK_LABEL (f.label)));
  g_assert_true (gtk_label_get_selection_bounds (GTK_LABEL (f.label), &s, &e));
  g_assert_cmpint (s, ==, 2);
  g_assert_cmpint (e, ==, 5);
  teardown (&f);
}

static void
test_two_fingers (void)
{
  Fixture f;

  setup (&f, TRUE);
  ebb_text_guard_feed_begin (f.guard);
  ebb_text_guard_feed_begin (f.guard);
  ebb_text_guard_feed_end (f.guard);
  g_assert_false (gtk_label_get_selectable (GTK_LABEL (f.label)));
  ebb_text_guard_feed_end (f.guard);
  g_assert_true (gtk_label_get_selectable (GTK_LABEL (f.label)));
  teardown (&f);
}

static void
test_not_selectable_is_left_alone (void)
{
  Fixture f;

  setup (&f, FALSE);
  ebb_text_guard_feed_begin (f.guard);
  g_assert_false (ebb_text_guard_is_touching (f.guard));
  ebb_text_guard_feed_end (f.guard);
  g_assert_false (gtk_label_get_selectable (GTK_LABEL (f.label)));
  teardown (&f);
}

static void
test_detach_mid_touch_restores (void)
{
  Fixture f;
  int     s, e;

  setup (&f, TRUE);
  gtk_label_select_region (GTK_LABEL (f.label), 1, 4);
  ebb_text_guard_feed_begin (f.guard);
  ebb_text_guard_free (f.guard);
  f.guard = NULL;
  g_assert_true (gtk_label_get_selectable (GTK_LABEL (f.label)));
  g_assert_true (gtk_label_get_selection_bounds (GTK_LABEL (f.label), &s, &e));
  g_assert_cmpint (s, ==, 1);
  g_assert_cmpint (e, ==, 4);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_second_path_and_keyboard (void)
{
  Fixture f;
  int     s, e;

  setup (&f, TRUE);
  /* The keyboard path is the label's own and is never suspended outside a touch. */
  g_assert_true (gtk_widget_activate_action (f.label, "selection.select-all", NULL));
  g_assert_true (gtk_label_get_selection_bounds (GTK_LABEL (f.label), &s, &e));
  g_assert_cmpint (s, ==, 0);
  g_assert_cmpint (e, ==, (int) g_utf8_strlen (gtk_label_get_text (GTK_LABEL (f.label)), -1));

  gtk_label_select_region (GTK_LABEL (f.label), 0, 0);
  ebb_text_guard_select_all (f.guard);
  g_assert_true (gtk_label_get_selection_bounds (GTK_LABEL (f.label), &s, &e));

  /* While a finger is down the second path waits. */
  gtk_label_select_region (GTK_LABEL (f.label), 3, 3);
  ebb_text_guard_feed_begin (f.guard);
  ebb_text_guard_select_all (f.guard);
  ebb_text_guard_feed_end (f.guard);
  teardown (&f);
}

int
main (int    argc,
      char **argv)
{
  g_test_init (&argc, &argv, NULL);
  gtk_init ();
  g_test_add_func ("/ebb/text-guard/touch", test_touch_suspends_and_restores);
  g_test_add_func ("/ebb/text-guard/two-fingers", test_two_fingers);
  g_test_add_func ("/ebb/text-guard/not-selectable", test_not_selectable_is_left_alone);
  g_test_add_func ("/ebb/text-guard/detach", test_detach_mid_touch_restores);
  g_test_add_func ("/ebb/text-guard/second-path", test_second_path_and_keyboard);
  return g_test_run ();
}
