/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* A window that gets shorter and taller again, as it does when the on-screen keyboard opens in a
 * `fit` shell (docs/design/scroll-view.md, "Resize"): a view at its end stays at its end, a view
 * that is not stays where it is, and the focused widget is not left outside the viewport. */

#include <adwaita.h>
#include <math.h>
#include <priel.h>

#include "priel-test-log.h"

#define WIDTH 360
#define TALL 600
#define SHORT 360 /* 40 % less */

typedef struct
{
  GtkWidget       *window;
  PrielScrollView *view;
  GtkAdjustment   *vadj;
  GtkWidget       *focus;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
resize_to (Fixture *f,
           int      height)
{
  gtk_window_set_default_size (GTK_WINDOW (f->window), WIDTH, height);
  for (int i = 0; i < 300 && gtk_widget_get_height (GTK_WIDGET (f->view)) > height; i++)
    spin (10);
  /* The window is the toolbar-less case: the view is all of it, bar the frame the compositor adds. */
  for (int i = 0; i < 300; i++) {
    if (gtk_widget_get_height (GTK_WIDGET (f->view)) <= height &&
        gtk_adjustment_get_page_size (f->vadj) == gtk_widget_get_height (GTK_WIDGET (f->view)))
      break;
    spin (10);
  }
  spin (300);
}

static double
end_value (Fixture *f)
{
  return gtk_adjustment_get_upper (f->vadj) - gtk_adjustment_get_page_size (f->vadj);
}

static GtkWidget *
make_list_box (void)
{
  GtkWidget *list = gtk_list_box_new ();

  for (int i = 0; i < 60; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  return list;
}

/* A form: not a list, so nothing in the child scrolls to a focused field by itself. */
static GtkWidget *
make_form (GtkWidget **entries,
           int         n)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);

  for (int i = 0; i < n; i++) {
    entries[i] = gtk_entry_new ();
    gtk_box_append (GTK_BOX (box), entries[i]);
  }
  return box;
}

static void
fixture_init (Fixture   *f,
              GtkWidget *child)
{
  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);

  f->view = PRIEL_SCROLL_VIEW (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (f->view, GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (f->view, GTK_POLICY_EXTERNAL);
  priel_scroll_view_set_child (f->view, child);
  f->vadj = priel_scroll_view_get_vadjustment (f->view);

  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), WIDTH, TALL);
  gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->view));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->view)) && gtk_widget_get_width (GTK_WIDGET (f->view)) > 0); i++)
    spin (10);
  spin (300);
}

static void
test_end_stays_end (void)
{
  Fixture f;
  double  tall_page, tall_end;

  fixture_init (&f, make_list_box ());
  tall_page = gtk_adjustment_get_page_size (f.vadj);
  gtk_adjustment_set_value (f.vadj, end_value (&f));
  spin (200);
  tall_end = end_value (&f);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, tall_end);

  resize_to (&f, SHORT);
  g_assert_cmpfloat (gtk_adjustment_get_page_size (f.vadj), <, tall_page * 0.7);
  /* (a) the latest row is still the last thing in the viewport */
  g_assert_cmpfloat (fabs (gtk_adjustment_get_value (f.vadj) - end_value (&f)), <, 0.5);

  /* (c) and the keyboard going away does not move it off the end either */
  resize_to (&f, TALL);
  g_assert_cmpfloat (fabs (gtk_adjustment_get_page_size (f.vadj) - tall_page), <, 1);
  g_assert_cmpfloat (fabs (gtk_adjustment_get_value (f.vadj) - end_value (&f)), <, 0.5);
  g_assert_cmpfloat (fabs (gtk_adjustment_get_value (f.vadj) - tall_end), <, 1);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

/* The other half of the rule: a view in the middle of its content is not dragged anywhere. */
static void
test_middle_stays_put (void)
{
  Fixture f;

  fixture_init (&f, make_list_box ());
  gtk_adjustment_set_value (f.vadj, 300);
  spin (200);

  resize_to (&f, SHORT);
  g_assert_cmpfloat (fabs (gtk_adjustment_get_value (f.vadj) - 300), <, 0.5);
  resize_to (&f, TALL);
  g_assert_cmpfloat (fabs (gtk_adjustment_get_value (f.vadj) - 300), <, 0.5);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static gboolean
fully_inside (Fixture   *f,
              GtkWidget *widget)
{
  graphene_rect_t b;

  g_assert_true (gtk_widget_compute_bounds (widget, GTK_WIDGET (f->view), &b));
  return b.origin.y >= -0.5 &&
         b.origin.y + b.size.height <= gtk_widget_get_height (GTK_WIDGET (f->view)) + 0.5;
}

static void
test_focus_stays_visible (void)
{
  Fixture         f;
  GtkWidget      *entries[40];
  GtkWidget      *target;
  graphene_rect_t b;
  double          value;

  fixture_init (&f, make_form (entries, 40));
  target = entries[20];
  gtk_widget_grab_focus (target);
  spin (300);

  /* Put the field at the bottom edge of the viewport, in the middle of the content: the place the
   * keyboard covers first. */
  g_assert_true (gtk_widget_compute_bounds (target, gtk_widget_get_parent (target), &b));
  value = b.origin.y + b.size.height - gtk_adjustment_get_page_size (f.vadj);
  gtk_adjustment_set_value (f.vadj, value);
  spin (200);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), <, end_value (&f) - 50);
  g_assert_true (fully_inside (&f, target));

  resize_to (&f, SHORT);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), <, end_value (&f) - 50);
  g_assert_true (fully_inside (&f, target));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
item_setup (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
            GtkListItem                      *item)
{
  GtkWidget *entry = gtk_entry_new ();

  gtk_list_item_set_child (item, entry);
}

/* A GtkListView child does not scroll to its focused row when the viewport shrinks either. */
static void
test_list_view_focus_stays_visible (void)
{
  Fixture             f;
  GtkStringList      *strings = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *list;
  GtkWidget          *focus;
  graphene_rect_t     b;

  for (int i = 0; i < 400; i++)
    gtk_string_list_append (strings, "Row");
  g_signal_connect (factory, "setup", G_CALLBACK (item_setup), NULL);
  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (strings))), factory);
  fixture_init (&f, list);

  gtk_list_view_scroll_to (GTK_LIST_VIEW (list), 20, GTK_LIST_SCROLL_FOCUS, NULL);
  spin (300);
  focus = gtk_root_get_focus (gtk_widget_get_root (f.window));
  g_assert_nonnull (focus);
  g_assert_true (gtk_widget_is_ancestor (focus, list));
  g_assert_true (gtk_widget_compute_bounds (focus, GTK_WIDGET (f.view), &b));
  gtk_adjustment_set_value (f.vadj, gtk_adjustment_get_value (f.vadj) + b.origin.y + b.size.height - gtk_widget_get_height (GTK_WIDGET (f.view)));
  spin (300);
  g_assert_true (fully_inside (&f, focus));

  resize_to (&f, SHORT);
  g_assert_true (fully_inside (&f, focus));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/scroll-view-resize/end-stays-end", test_end_stays_end);
  g_test_add_func ("/scroll-view-resize/middle-stays-put", test_middle_stays_put);
  g_test_add_func ("/scroll-view-resize/focus-stays-visible", test_focus_stays_visible);
  g_test_add_func ("/scroll-view-resize/list-view-focus-stays-visible", test_list_view_focus_stays_visible);
  return g_test_run ();
}
