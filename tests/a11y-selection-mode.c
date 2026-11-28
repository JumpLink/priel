/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielSelectionGesture and assistive technology (docs/design/selection-mode.md,
 * "Accessibility"): the three announcements at MEDIUM priority, the count once per loop turn,
 * the check's role, and the keyboard path on a GtkListBox. */

#include <adwaita.h>
#include <priel.h>

#include "priel-announce-private.h"
#include "priel-selection-check-private.h"
#include "priel-selection-gesture-private.h"
#include "priel-test-log.h"

static struct
{
  guint                             count;
  char                             *message;
  GtkAccessibleAnnouncementPriority priority;
} announced;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_announce (GtkAccessible *a G_GNUC_UNUSED, const char *message, GtkAccessibleAnnouncementPriority priority, gpointer d G_GNUC_UNUSED)
{
  announced.count++;
  g_free (announced.message);
  announced.message = g_strdup (message);
  announced.priority = priority;
}

typedef struct
{
  GtkWidget             *window, *list, *rows[5];
  PrielSelectionGesture *gesture;
} Fixture;

static void
fixture_init (Fixture *f)
{
  g_free (announced.message);
  memset (&announced, 0, sizeof announced);
  priel_announce_set_hook (on_announce, NULL);
  f->window = gtk_window_new ();
  f->list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (f->list), GTK_SELECTION_NONE);
  for (int i = 0; i < 5; i++) {
    GtkWidget *grid = gtk_grid_new ();

    gtk_grid_attach (GTK_GRID (grid), priel_selection_check_new (), 0, 0, 1, 1);
    gtk_grid_attach (GTK_GRID (grid), gtk_label_new ("Row"), 1, 0, 1, 1);
    gtk_list_box_append (GTK_LIST_BOX (f->list), grid);
    f->rows[i] = gtk_widget_get_parent (grid);
  }
  f->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (f->gesture, f->list);
  gtk_window_set_child (GTK_WINDOW (f->window), f->list);
  gtk_window_present (GTK_WINDOW (f->window));
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  priel_announce_set_hook (NULL, NULL);
  g_object_unref (f->gesture);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
test_announcements (void)
{
  Fixture f;

  fixture_init (&f);
  priel_selection_gesture_press_row (f.gesture, f.rows[1], 1000);
  spin (50);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Selection mode, 1 item selected");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);

  /* During the drag the count is not read; after the lift it is, once. */
  priel_selection_gesture_move_to_row (f.gesture, f.rows[3], 1300);
  spin (50);
  g_assert_cmpuint (announced.count, ==, 1);
  priel_selection_gesture_lift (f.gesture);
  spin (50);
  g_assert_cmpuint (announced.count, ==, 2);
  g_assert_cmpstr (announced.message, ==, "3 items selected");

  priel_selection_gesture_set_active (f.gesture, FALSE);
  spin (50);
  g_assert_cmpuint (announced.count, ==, 3);
  g_assert_cmpstr (announced.message, ==, "Selection mode ended");
  fixture_done (&f);
}

static void
test_check_role_and_focus_guard (void)
{
  Fixture    f;
  GtkWidget *check;

  fixture_init (&f);
  check = gtk_widget_get_first_child (gtk_widget_get_first_child (f.rows[0]));
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (check)), ==, GTK_ACCESSIBLE_ROLE_PRESENTATION);

  /* Tab into the list while the mode is on must not select the row it lands on. */
  priel_selection_gesture_set_active (f.gesture, TRUE);
  gtk_widget_grab_focus (f.rows[2]);
  spin (100);
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 0);

  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (priel_selection_gesture_get_active (f.gesture));
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-selection-mode/announcements", test_announcements);
  g_test_add_func ("/a11y-selection-mode/check-role-and-focus-guard", test_check_role_and_focus_guard);
  return g_test_run ();
}
