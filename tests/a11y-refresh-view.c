/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielRefreshView and assistive technology (docs/design/refresh-view.md, "Accessibility"): the
 * busy state on the child in both directions, the announcement through the hook of
 * src/priel-announce-private.h for a pull and for an app-set `refreshing` at the top and
 * scrolled, the label of both spinners, and no indicator presented at rest. */

#include <adwaita.h>
#include <priel.h>

#include "priel-announce-private.h"
#include "priel-refresh-view-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget        *window;
  PrielRefreshView *view;
  GtkWidget        *child;
  GtkAdjustment    *vadj;
} Fixture;

typedef struct
{
  guint                             count;
  char                             *message;
  GtkAccessibleAnnouncementPriority priority;
  GtkAccessible                    *accessible;
} Announced;

static Announced announced;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (1000);
  }
}

static void
settle (Fixture *f)
{
  for (int i = 0; i < 400 && priel_refresh_view_get_animating (f->view); i++)
    spin (10);
  spin (300);
}

static void
on_announce (GtkAccessible                    *accessible,
             const char                       *message,
             GtkAccessibleAnnouncementPriority priority,
             gpointer user_data                G_GNUC_UNUSED)
{
  announced.count++;
  g_free (announced.message);
  announced.message = g_strdup (message);
  announced.priority = priority;
  announced.accessible = accessible;
}

static void
fixture_init (Fixture *f)
{
  GtkWidget *list = gtk_list_box_new ();

  memset (f, 0, sizeof *f);
  g_free (announced.message);
  memset (&announced, 0, sizeof announced);
  priel_announce_set_hook (on_announce, NULL);

  for (int i = 0; i < 100; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  f->child = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (f->child), list);
  gtk_widget_set_vexpand (f->child, TRUE);
  f->vadj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (f->child));

  f->view = PRIEL_REFRESH_VIEW (priel_refresh_view_new ());
  priel_refresh_view_set_child (f->view, f->child);

  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 500);
  gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->view));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->view)) && gtk_widget_get_width (GTK_WIDGET (f->view)) > 0); i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  priel_announce_set_hook (NULL, NULL);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static gboolean
busy (Fixture *f)
{
  g_autofree char *error = NULL;

  if (!gtk_test_accessible_has_state (GTK_ACCESSIBLE (f->child), GTK_ACCESSIBLE_STATE_BUSY))
    return FALSE;
  error = gtk_test_accessible_check_state (GTK_ACCESSIBLE (f->child), GTK_ACCESSIBLE_STATE_BUSY, TRUE);
  return error == NULL;
}

static void
assert_announced_once (Fixture *f)
{
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Refreshing");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  g_assert_true (announced.accessible == GTK_ACCESSIBLE (f->view));
}

static void
test_busy_both_ways (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_false (busy (&f));
  priel_refresh_view_set_refreshing (f.view, TRUE);
  g_assert_true (busy (&f));
  settle (&f);
  priel_refresh_view_set_refreshing (f.view, FALSE);
  g_assert_false (busy (&f));
  fixture_done (&f);
}

static void
test_pull_announces (void)
{
  Fixture f;

  fixture_init (&f);
  priel_refresh_view_hold_pull (f.view, 144);
  g_assert_cmpuint (announced.count, ==, 0);
  priel_refresh_view_release_pull (f.view, 0);
  g_assert_true (busy (&f));
  assert_announced_once (&f);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  fixture_done (&f);
}

static void
test_pull_below_arm_is_silent (void)
{
  Fixture f;

  fixture_init (&f);
  priel_refresh_view_hold_pull (f.view, 60);
  priel_refresh_view_release_pull (f.view, 0);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 0);
  g_assert_false (busy (&f));
  fixture_done (&f);
}

static void
test_app_set_at_top_announces (void)
{
  Fixture f;

  fixture_init (&f);
  priel_refresh_view_set_refreshing (f.view, TRUE);
  assert_announced_once (&f);
  settle (&f);
  priel_refresh_view_set_refreshing (f.view, FALSE);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  fixture_done (&f);
}

static void
test_app_set_scrolled_announces (void)
{
  Fixture f;

  fixture_init (&f);
  gtk_adjustment_set_value (f.vadj, 300);
  spin (200);
  priel_refresh_view_set_refreshing (f.view, TRUE);
  assert_announced_once (&f);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_true (busy (&f));
  fixture_done (&f);
}

static void
test_spinner_labels (void)
{
  Fixture          f;
  GtkWidget       *gap_spinner, *floating_spinner;
  g_autofree char *error = NULL;

  fixture_init (&f);
  gap_spinner = gtk_stack_get_child_by_name (GTK_STACK (priel_refresh_view_get_indicator (f.view)), "spinner");
  floating_spinner = adw_bin_get_child (ADW_BIN (gtk_revealer_get_child (GTK_REVEALER (priel_refresh_view_get_floating (f.view)))));
  g_assert_nonnull (gap_spinner);
  g_assert_nonnull (floating_spinner);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (gap_spinner), GTK_ACCESSIBLE_PROPERTY_LABEL, "Refreshing");
  g_assert_null (error);
  g_clear_pointer (&error, g_free);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (floating_spinner), GTK_ACCESSIBLE_PROPERTY_LABEL, "Refreshing");
  g_assert_null (error);
  fixture_done (&f);
}

static void
test_rest_presents_nothing (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_false (gtk_widget_get_child_visible (priel_refresh_view_get_indicator (f.view)));
  g_assert_false (gtk_revealer_get_child_revealed (GTK_REVEALER (priel_refresh_view_get_floating (f.view))));

  priel_refresh_view_set_refreshing (f.view, TRUE);
  settle (&f);
  g_assert_true (gtk_widget_get_child_visible (priel_refresh_view_get_indicator (f.view)));
  g_assert_cmpstr (priel_refresh_view_get_indicator_page (f.view), ==, "spinner");
  priel_refresh_view_set_refreshing (f.view, FALSE);
  settle (&f);
  g_assert_false (gtk_widget_get_child_visible (priel_refresh_view_get_indicator (f.view)));
  g_assert_cmpstr (priel_refresh_view_get_indicator_page (f.view), ==, "cue");

  gtk_adjustment_set_value (f.vadj, 300);
  spin (200);
  priel_refresh_view_set_refreshing (f.view, TRUE);
  settle (&f);
  g_assert_true (gtk_revealer_get_child_revealed (GTK_REVEALER (priel_refresh_view_get_floating (f.view))));
  priel_refresh_view_set_refreshing (f.view, FALSE);
  settle (&f);
  g_assert_false (gtk_revealer_get_child_revealed (GTK_REVEALER (priel_refresh_view_get_floating (f.view))));
  fixture_done (&f);
}

static void
test_large_text_changes_nothing (void)
{
  Fixture f;

  fixture_init (&f);
  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", 2 * 96 * 1024, NULL);
  spin (200);
  priel_refresh_view_hold_pull (f.view, 48);
  g_assert_cmpint (priel_refresh_view_get_gap (f.view), ==, (int) round (priel_refresh_view_travel (f.view, 48)));
  priel_refresh_view_cancel_pull (f.view);
  settle (&f);
  priel_refresh_view_set_refreshing (f.view, TRUE);
  settle (&f);
  g_assert_cmpint (priel_refresh_view_get_gap (f.view), ==, 48);
  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", 96 * 1024, NULL);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_setenv ("GTK_A11Y", "test", TRUE);
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y/refresh-view/busy-both-ways", test_busy_both_ways);
  g_test_add_func ("/a11y/refresh-view/pull-announces", test_pull_announces);
  g_test_add_func ("/a11y/refresh-view/pull-below-arm-is-silent", test_pull_below_arm_is_silent);
  g_test_add_func ("/a11y/refresh-view/app-set-at-top-announces", test_app_set_at_top_announces);
  g_test_add_func ("/a11y/refresh-view/app-set-scrolled-announces", test_app_set_scrolled_announces);
  g_test_add_func ("/a11y/refresh-view/spinner-labels", test_spinner_labels);
  g_test_add_func ("/a11y/refresh-view/rest-presents-nothing", test_rest_presents_nothing);
  g_test_add_func ("/a11y/refresh-view/large-text", test_large_text_changes_nothing);
  return g_test_run ();
}
