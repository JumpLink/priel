/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielScrollView and assistive technology (docs/design/scroll-view.md, "Accessibility"): the
 * generic role, the scrollbar below it that follows the adjustment, a write the way an assistive
 * tool makes it stops a fling, Page Down as stock, the bounce under reduced motion, and no
 * displacement with animations off. */

#include <adwaita.h>
#include <math.h>
#include <priel.h>

#include "priel-scroll-view-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget       *window;
  PrielScrollView *view;
  GtkAdjustment   *vadj;
} Fixture;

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
fixture_init (Fixture *f)
{
  GtkWidget *list = gtk_list_box_new ();

  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  for (int i = 0; i < 100; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  f->view = PRIEL_SCROLL_VIEW (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (f->view, GTK_POLICY_NEVER);
  priel_scroll_view_set_child (f->view, list);
  gtk_widget_set_vexpand (GTK_WIDGET (f->view), TRUE);
  f->vadj = priel_scroll_view_get_vadjustment (f->view);

  f->window = gtk_window_new ();
  gtk_window_set_decorated (GTK_WINDOW (f->window), FALSE);
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 294);
  gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->view));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->view)) && gtk_widget_get_height (GTK_WIDGET (f->view)) > 0); i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static GtkWidget *
vscrollbar (Fixture *f)
{
  return gtk_scrolled_window_get_vscrollbar (GTK_SCROLLED_WINDOW (priel_scroll_view_get_window (f->view)));
}

static double
end_value (Fixture *f)
{
  return gtk_adjustment_get_upper (f->vadj) - gtk_adjustment_get_page_size (f->vadj);
}

static void
test_role (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.view)), ==, GTK_ACCESSIBLE_ROLE_GENERIC);
  g_assert_false (gtk_widget_get_focusable (GTK_WIDGET (f.view)));
  fixture_done (&f);
}

static void
test_scrollbar_follows (void)
{
  Fixture    f;
  GtkWidget *bar;

  fixture_init (&f);
  bar = vscrollbar (&f);
  g_assert_true (gtk_widget_is_ancestor (bar, GTK_WIDGET (f.view)));
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (bar)), ==, GTK_ACCESSIBLE_ROLE_SCROLLBAR);
  g_assert_true (gtk_scrollbar_get_adjustment (GTK_SCROLLBAR (bar)) == f.vadj);
  gtk_adjustment_set_value (f.vadj, 123);
  g_assert_cmpfloat (gtk_adjustment_get_value (gtk_scrollbar_get_adjustment (GTK_SCROLLBAR (bar))), ==, 123);
  fixture_done (&f);
}

static void
test_tool_write_stops_fling (void)
{
  Fixture f;
  double  value;

  fixture_init (&f);
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -3000);
  spin (100);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_FLING);
  /* GtkAccessibleRange::set_current_value of a scrollbar writes the adjustment the same way. */
  gtk_adjustment_set_value (gtk_scrollbar_get_adjustment (GTK_SCROLLBAR (vscrollbar (&f))), 40);
  spin (50);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_NONE);
  value = gtk_adjustment_get_value (f.vadj);
  spin (200);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, value);
  g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
  fixture_done (&f);
}

static void
test_page_down_as_stock (void)
{
  Fixture  f;
  gboolean handled = FALSE;

  fixture_init (&f);
  /* The Page Down binding of GtkScrolledWindow emits this signal on the internal window. */
  g_signal_emit_by_name (priel_scroll_view_get_window (f.view), "scroll-child", GTK_SCROLL_PAGE_FORWARD, FALSE, &handled);
  spin (800);
  g_assert_true (handled);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, gtk_adjustment_get_page_increment (f.vadj));
  fixture_done (&f);
}

static double
bounce_peak (Fixture *f)
{
  double peak = 0;

  gtk_adjustment_set_value (f->vadj, end_value (f) - 20);
  priel_scroll_view_start_fling (f->view, GTK_ORIENTATION_VERTICAL, -2000);
  for (int i = 0; i < 100; i++) {
    peak = MAX (peak, fabs (priel_scroll_view_get_displacement (f->view, GTK_ORIENTATION_VERTICAL)));
    spin (4);
  }
  return peak;
}

static void
test_reduced_motion_bounces (void)
{
  Fixture f;
  double  plain, reduced;

  fixture_init (&f);
  plain = bounce_peak (&f);
  gtk_adjustment_set_value (f.vadj, 0);
  spin (100);
  g_object_set (gtk_settings_get_default (), "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_REDUCE, NULL);
  reduced = bounce_peak (&f);
  g_assert_cmpfloat (plain, >, 5);
  g_assert_cmpfloat (fabs (plain - reduced), <, 2);
  fixture_done (&f);
}

static void
test_animations_off_no_displacement (void)
{
  Fixture f;

  fixture_init (&f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  g_assert_cmpfloat (bounce_peak (&f), ==, 0);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y/scroll-view/role", test_role);
  g_test_add_func ("/a11y/scroll-view/scrollbar-follows", test_scrollbar_follows);
  g_test_add_func ("/a11y/scroll-view/tool-write-stops-fling", test_tool_write_stops_fling);
  g_test_add_func ("/a11y/scroll-view/page-down-as-stock", test_page_down_as_stock);
  g_test_add_func ("/a11y/scroll-view/reduced-motion-bounces", test_reduced_motion_bounces);
  g_test_add_func ("/a11y/scroll-view/animations-off-no-displacement", test_animations_off_no_displacement);
  return g_test_run ();
}
