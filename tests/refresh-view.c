/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielRefreshView on real widgets, fed by touch injected through the private compositor
 * (bench/inject): the traces of docs/design/refresh-view.md "The gesture". A pull to the arm
 * distance emits `refresh-requested` exactly once, one pixel short emits nothing. */

#include <adwaita.h>
#include <priel.h>

#include "priel-refresh-view-private.h"
#include "priel-test-log.h"
#include "priel-test-inject.h"

typedef struct
{
  GtkWidget     *window;
  GtkWidget     *view;
  GtkWidget     *scrolled;
  GtkAdjustment *vadj;
  guint          requests;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_requested (PrielRefreshView *view G_GNUC_UNUSED,
              Fixture               *f)
{
  f->requests++;
}

static void
fixture_init (Fixture *f)
{
  GtkWidget *list = gtk_list_box_new ();

  memset (f, 0, sizeof *f);
  /* The traces of bench/gen-trace.py claim at 16 px; the widget reads the setting at drag-begin. */
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  for (int i = 0; i < 100; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);

  f->scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (f->scrolled), list);
  gtk_widget_set_vexpand (f->scrolled, TRUE);
  f->vadj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (f->scrolled));

  f->view = priel_refresh_view_new ();
  priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (f->view), f->scrolled);
  g_signal_connect (f->view, "refresh-requested", G_CALLBACK (on_requested), f);

  f->window = gtk_window_new ();
  gtk_window_set_child (GTK_WINDOW (f->window), f->view);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (f->view) && gtk_widget_get_width (f->view) > 0); i++)
    spin (10);
  spin (300);
}

static void
inject (const char *name)
{
  char *trace = g_strdup_printf ("%s.trace", name);
  char *path = g_build_filename (TRACE_DIR, trace, NULL);

  priel_test_inject_trace (path, 1500);
  g_free (path);
  g_free (trace);
}

static void
settle (Fixture *f)
{
  /* The hold, or the return to 0, has to be done before the next assertion. */
  for (int i = 0; i < 300 && priel_refresh_view_get_animating (PRIEL_REFRESH_VIEW (f->view)); i++)
    spin (10);
}

static void
test_pull_144_refreshes_once (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("pull-144px");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 1);
  g_assert_true (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (f.view)));
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 48);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 0);

  priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (f.view), FALSE);
  settle (&f);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_143_does_not (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("pull-143px");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_false (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (f.view)));
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_release_early_does_not (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("pull-release-early");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_scrolled_list_is_not_pulled (void)
{
  Fixture f;

  fixture_init (&f);
  gtk_adjustment_set_value (f.vadj, 300);
  spin (200);
  inject ("pull-144px");
  settle (&f);
  /* Not at the top: the touch is the list's. The finger moved the list, no pull claimed it. */
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), <, 300);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

/* The least a scroller that is not a GtkScrolledWindow does, as libspongy's view does: it gives
 * its GtkScrollable child its own size and leaves the scrolling to the child's adjustment. */
#define TEST_TYPE_SCROLLER (test_scroller_get_type ())
G_DECLARE_FINAL_TYPE (TestScroller, test_scroller, TEST, SCROLLER, GtkWidget)

struct _TestScroller
{
  GtkWidget parent_instance;
};

G_DEFINE_FINAL_TYPE (TestScroller, test_scroller, GTK_TYPE_WIDGET)

static void
test_scroller_measure (GtkWidget *widget          G_GNUC_UNUSED,
                       GtkOrientation orientation G_GNUC_UNUSED,
                       int for_size               G_GNUC_UNUSED,
                       int                       *minimum,
                       int                       *natural,
                       int                       *minimum_baseline,
                       int                       *natural_baseline)
{
  *minimum = *natural = 0;
  *minimum_baseline = *natural_baseline = -1;
}

static void
test_scroller_size_allocate (GtkWidget *widget,
                             int        width,
                             int        height,
                             int        baseline)
{
  gtk_widget_allocate (gtk_widget_get_first_child (widget), width, height, baseline, NULL);
}

static void
test_scroller_dispose (GObject *object)
{
  GtkWidget *child;

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (object))))
    gtk_widget_unparent (child);
  G_OBJECT_CLASS (test_scroller_parent_class)->dispose (object);
}

static void
test_scroller_class_init (TestScrollerClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = test_scroller_dispose;
  GTK_WIDGET_CLASS (klass)->measure = test_scroller_measure;
  GTK_WIDGET_CLASS (klass)->size_allocate = test_scroller_size_allocate;
}

static void
test_scroller_init (TestScroller *self)
{
  gtk_widget_set_vexpand (GTK_WIDGET (self), TRUE);
}

static void
setup_row_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
              GtkListItem                      *item,
              gpointer data                     G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new ("Row");

  gtk_widget_set_size_request (label, -1, 48);
  gtk_list_item_set_child (item, label);
}

/* A scroller that is not a GtkScrolledWindow (PrielScrollView, libspongy's view) scrolls a
 * GtkScrollable child through its adjustment. Scrolled away from the top, a drag downwards is the
 * list's, never a pull: on the 6T, with libspongy, every drag back up refreshed. */
static void
test_foreign_scroller_below_top_is_not_pulled (void)
{
  Fixture             f;
  const char *const   strings[] = { NULL };
  GtkStringList      *model = gtk_string_list_new (strings);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *scroller = g_object_new (TEST_TYPE_SCROLLER, NULL);
  GtkWidget          *list;
  GtkAdjustment      *adj = gtk_adjustment_new (0, 0, 0, 0, 0, 0);

  for (int i = 0; i < 200; i++)
    gtk_string_list_append (model, "Row");
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row_cb), NULL);
  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (model))), factory);
  gtk_scrollable_set_vadjustment (GTK_SCROLLABLE (list), adj);
  gtk_widget_set_parent (list, scroller);

  fixture_init (&f);
  priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (f.view), scroller);
  spin (200);
  gtk_adjustment_set_value (adj, 300);
  spin (200);
  g_assert_cmpfloat (gtk_adjustment_get_value (adj), ==, 300);
  inject ("pull-144px");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_drag_up_scrolls (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("vertical-scroll");
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), >, 50);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_diagonal_is_not_a_pull (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("diagonal");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.view)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_disabled_view_ignores_the_pull (void)
{
  Fixture f;

  fixture_init (&f);
  priel_refresh_view_set_enabled (PRIEL_REFRESH_VIEW (f.view), FALSE);
  inject ("pull-144px");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_false (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (f.view)));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/refresh-view/pull-144-refreshes-once", test_pull_144_refreshes_once);
  g_test_add_func ("/refresh-view/pull-143-does-not", test_pull_143_does_not);
  g_test_add_func ("/refresh-view/release-early-does-not", test_release_early_does_not);
  g_test_add_func ("/refresh-view/scrolled-list-is-not-pulled", test_scrolled_list_is_not_pulled);
  g_test_add_func ("/refresh-view/foreign-scroller-below-top-is-not-pulled", test_foreign_scroller_below_top_is_not_pulled);
  g_test_add_func ("/refresh-view/drag-up-scrolls", test_drag_up_scrolls);
  g_test_add_func ("/refresh-view/diagonal-is-not-a-pull", test_diagonal_is_not_a_pull);
  g_test_add_func ("/refresh-view/disabled-view-ignores-the-pull", test_disabled_view_ignores_the_pull);
  return g_test_run ();
}
