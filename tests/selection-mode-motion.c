/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The checks' motion (docs/design/selection-mode.md, "Motion", S1, S2, S8, S9, S10): the
 * revealer's 250 ms, a check that opens in its first frame on a row created while the mode is
 * on, a check that turns round where it is, and animations off jumping at once. */

#include <adwaita.h>
#include <priel.h>

#include "priel-selection-check-private.h"
#include "priel-selection-gesture-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget             *window, *list;
  PrielSelectionGesture *gesture;
  GtkWidget             *checks[3];
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static GtkWidget *
add_row (Fixture *f, GtkWidget **check)
{
  GtkWidget *grid = gtk_grid_new ();

  *check = priel_selection_check_new ();
  gtk_grid_attach (GTK_GRID (grid), *check, 0, 0, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), gtk_label_new ("Row"), 1, 0, 1, 1);
  gtk_list_box_append (GTK_LIST_BOX (f->list), grid);
  return gtk_widget_get_parent (grid);
}

static GtkRevealer *
revealer (GtkWidget *check)
{
  return GTK_REVEALER (priel_selection_check_get_revealer (PRIEL_SELECTION_CHECK (check)));
}

static void
fixture_init (Fixture *f, gboolean animations)
{
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", animations, NULL);
  f->window = gtk_window_new ();
  f->list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (f->list), GTK_SELECTION_NONE);
  for (int i = 0; i < 3; i++)
    add_row (f, &f->checks[i]);
  f->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (f->gesture, f->list);
  gtk_window_set_child (GTK_WINDOW (f->window), f->list);
  gtk_window_present (GTK_WINDOW (f->window));
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  g_object_unref (f->gesture);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
test_s1_s8_duration (void)
{
  Fixture f;

  fixture_init (&f, TRUE);
  for (int i = 0; i < 3; i++) {
    g_assert_cmpuint (gtk_revealer_get_transition_duration (revealer (f.checks[i])), ==, 250);
    g_assert_cmpint (gtk_revealer_get_transition_type (revealer (f.checks[i])), ==, GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT);
  }
  priel_selection_gesture_set_active (f.gesture, TRUE);
  for (int i = 0; i < 3; i++) {
    g_assert_true (gtk_revealer_get_reveal_child (revealer (f.checks[i])));
    g_assert_false (gtk_revealer_get_child_revealed (revealer (f.checks[i])));
  }
  spin (400);
  g_assert_true (gtk_revealer_get_child_revealed (revealer (f.checks[0])));
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (gtk_revealer_get_reveal_child (revealer (f.checks[0])));
  spin (400);
  g_assert_false (gtk_revealer_get_child_revealed (revealer (f.checks[0])));
  fixture_done (&f);
}

static void
test_s9_row_made_while_on (void)
{
  Fixture    f;
  GtkWidget *check;

  fixture_init (&f, TRUE);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  spin (400);
  add_row (&f, &check);
  /* Rooted: open in the first frame, no transition to wait for. */
  g_assert_true (gtk_revealer_get_reveal_child (revealer (check)));
  spin (50);
  g_assert_true (gtk_revealer_get_child_revealed (revealer (check)));
  fixture_done (&f);
}

static void
test_s10_turns_round (void)
{
  Fixture f;

  fixture_init (&f, TRUE);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  spin (100);
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (gtk_revealer_get_reveal_child (revealer (f.checks[0])));
  /* Half way it is still on its way, and it arrives at closed. */
  spin (400);
  g_assert_false (gtk_revealer_get_child_revealed (revealer (f.checks[0])));
  fixture_done (&f);
}

static void
test_animations_off_jump (void)
{
  Fixture f;

  fixture_init (&f, FALSE);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  spin (30);
  g_assert_true (gtk_revealer_get_child_revealed (revealer (f.checks[0])));
  priel_selection_gesture_set_active (f.gesture, FALSE);
  spin (30);
  g_assert_false (gtk_revealer_get_child_revealed (revealer (f.checks[0])));
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/selection-mode-motion/s1-s8-duration", test_s1_s8_duration);
  g_test_add_func ("/selection-mode-motion/s9-row-made-while-on", test_s9_row_made_while_on);
  g_test_add_func ("/selection-mode-motion/s10-turns-round", test_s10_turns_round);
  g_test_add_func ("/selection-mode-motion/animations-off-jump", test_animations_off_jump);
  return g_test_run ();
}
