/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielScrollView on real widgets, fed by touch injected through the private compositor
 * (bench/inject): the traces of docs/design/scroll-view.md "The gesture", "Fling" and "Meeting the
 * others". A flick coasts after the lift, a second flick on the coast adds to it, a sideways drag on
 * a vertical list is not the view's, and a PrielRefreshView around it keeps its pull. */

#include <adwaita.h>
#include <math.h>
#include <priel.h>

#include "priel-refresh-view-private.h"
#include "priel-scroll-view-private.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget       *window;
  GtkWidget       *refresh;
  PrielScrollView *view;
  GtkAdjustment   *vadj;
  guint            requests;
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

static GtkWidget *
make_list_box (void)
{
  GtkWidget *list = gtk_list_box_new ();

  for (int i = 0; i < 400; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  return list;
}

static void
item_setup (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
            GtkListItem                      *item)
{
  gtk_list_item_set_child (item, gtk_label_new ("Row"));
}

/* What an application puts in the view: a GtkListView, here in the AdwClampScrollable the demo
 * uses. A GtkListView re-derives the scroll value from its anchor item in every allocation, so the
 * value the widget reads back is a pixel or two off the one it wrote. */
static GtkWidget *
make_clamped_list_view (void)
{
  GtkStringList      *strings = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *clamp = adw_clamp_scrollable_new ();

  for (int i = 0; i < 400; i++)
    gtk_string_list_append (strings, "Row");
  g_signal_connect (factory, "setup", G_CALLBACK (item_setup), NULL);
  adw_clamp_scrollable_set_child (ADW_CLAMP_SCROLLABLE (clamp),
                                  gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (strings))),
                                                     factory));
  return clamp;
}

static void
fixture_init_child (Fixture   *f,
                    gboolean   refresh,
                    GtkWidget *list)
{
  memset (f, 0, sizeof *f);
  /* The traces of bench/gen-trace.py claim at 16 px; the widget reads the setting at drag-begin. */
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);

  f->view = PRIEL_SCROLL_VIEW (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (f->view, GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (f->view, GTK_POLICY_EXTERNAL);
  priel_scroll_view_set_child (f->view, list);
  gtk_widget_set_vexpand (GTK_WIDGET (f->view), TRUE);
  f->vadj = priel_scroll_view_get_vadjustment (f->view);

  f->window = gtk_window_new ();
  if (refresh) {
    f->refresh = priel_refresh_view_new ();
    priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (f->refresh), GTK_WIDGET (f->view));
    g_signal_connect (f->refresh, "refresh-requested", G_CALLBACK (on_requested), f);
    gtk_window_set_child (GTK_WINDOW (f->window), f->refresh);
  } else {
    gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->view));
  }
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->view)) && gtk_widget_get_width (GTK_WIDGET (f->view)) > 0); i++)
    spin (10);
  spin (300);
}

static void
fixture_init (Fixture *f,
              gboolean refresh)
{
  fixture_init_child (f, refresh, make_list_box ());
}

static void
inject (const char *name)
{
  char *trace = g_strdup_printf ("%s.trace", name);
  char *path = g_build_filename (TRACE_DIR, trace, NULL);

  priel_test_inject_trace (path, 2500);
  g_free (path);
  g_free (trace);
}

static void
settle (Fixture *f)
{
  for (int i = 0; i < 300 && priel_scroll_view_get_motion (f->view, GTK_ORIENTATION_VERTICAL) != PRIEL_SCROLL_MOTION_NONE; i++)
    spin (10);
}

static double
displacement (Fixture *f)
{
  return priel_scroll_view_get_displacement (f->view, GTK_ORIENTATION_VERTICAL);
}

static void
test_drag_scrolls (void)
{
  Fixture f;

  fixture_init (&f, FALSE);
  inject ("vertical-scroll");
  settle (&f);
  /* 300 px of travel less the 16 px swallowed, and a short coast at the end of the trace. */
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), >, 250);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_fling_coasts_after_the_lift (void)
{
  Fixture f;

  fixture_init (&f, FALSE);
  inject ("fling");
  settle (&f);
  /* 200 px dragged (184 after the slop), then AOSP's 471.7 px at 1667 px/s. The bound is well under
   * that sum: the velocity the trace hands over depends on how the frames fall across its move
   * events, and the OnePlus 6T lands anywhere in 582..622 px where the workstation reaches 656. A
   * cut coast is ~200 px, so this still catches the one thing the test is for (P72). */
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), >, 500);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

/* The same flick, once on a child that leaves the adjustment alone and once on the stack an
 * application really has. The engine drives the adjustment and reads it back to notice a scroll from
 * outside; a GtkListView's per-allocation anchor arithmetic lands up to ~2 px off every frame, which
 * used to read as that outside scroll and cut the coast after two frames: 78 px of 444 on the
 * device, where libspongy coasted 438 (docs/plan/v2/p72-scroll-stutter.md).
 *
 * The two are compared against each other, not against a distance: which child is underneath may
 * not change how far a flick carries. An absolute bound would have to hold the velocity estimate's
 * jitter too -- the same trace hands the device anything from 582 to 622 px, depending on how the
 * frames fall across the move events -- and would be either loose enough to pass the bug or tight
 * enough to fail at random. Before the fix the list view reached 35% of the list box. */
static void
test_fling_coasts_on_a_list_view (void)
{
  Fixture f;
  double  list_box, list_view;

  fixture_init (&f, FALSE);
  inject ("fling");
  settle (&f);
  list_box = gtk_adjustment_get_value (f.vadj);
  gtk_window_destroy (GTK_WINDOW (f.window));

  fixture_init_child (&f, FALSE, make_clamped_list_view ());
  inject ("fling");
  settle (&f);
  list_view = gtk_adjustment_get_value (f.vadj);
  g_test_message ("list box %.1f px, list view %.1f px (%.0f%%)",
                  list_box, list_view, 100.0 * list_view / list_box);
  g_assert_cmpfloat (list_view, >, list_box * 0.8);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_wind_up_does_not_add (void)
{
  Fixture f;
  double  single, twice;

  fixture_init (&f, FALSE);
  inject ("fling");
  settle (&f);
  single = gtk_adjustment_get_value (f.vadj);
  gtk_window_destroy (GTK_WINDOW (f.window));

  fixture_init (&f, FALSE);
  inject ("fling-wind-up");
  settle (&f);
  twice = gtk_adjustment_get_value (f.vadj);
  /* The second flick lands on the coast of the first and stands alone: no flywheel. */
  g_assert_cmpfloat (twice, <, single * 1.8);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_sideways_is_not_the_views (void)
{
  Fixture f;

  fixture_init (&f, FALSE);
  inject ("flick");
  settle (&f);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 0);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_NONE);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_at_top_arms_the_refresh (void)
{
  Fixture f;

  fixture_init (&f, TRUE);
  inject ("pull-144px");
  for (int i = 0; i < 300 && priel_refresh_view_get_animating (PRIEL_REFRESH_VIEW (f.refresh)); i++)
    spin (10);
  g_assert_cmpuint (f.requests, ==, 1);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_with_refresh_off_stretches_the_band (void)
{
  Fixture f;

  fixture_init (&f, TRUE);
  priel_refresh_view_set_enabled (PRIEL_REFRESH_VIEW (f.refresh), FALSE);
  inject ("pull-144px");
  settle (&f);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 0);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

/* end-of-content.md E8: a fling that reaches the top of a refreshable list bounces and arms nothing. */
static void
test_fling_bounce_at_top_never_arms (void)
{
  Fixture  f;
  double   peak = 0;
  gboolean reached = FALSE;

  fixture_init (&f, TRUE);
  gtk_adjustment_set_value (f.vadj, 150);
  spin (100);
  /* A finger velocity downwards moves the content towards its top. */
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, 4000);
  for (int i = 0; i < 200; i++) {
    peak = MAX (peak, fabs (displacement (&f)));
    reached |= gtk_adjustment_get_value (f.vadj) == 0;
    g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.refresh)), ==, 0);
    spin (4);
  }
  g_assert_true (reached);
  g_assert_cmpfloat (peak, >, 1);
  g_assert_cmpfloat (displacement (&f), ==, 0);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 0);
  g_assert_cmpuint (f.requests, ==, 0);
  g_assert_false (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (f.refresh)));
  g_assert_cmpint (priel_refresh_view_get_gap (PRIEL_REFRESH_VIEW (f.refresh)), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/scroll-view/drag-scrolls", test_drag_scrolls);
  g_test_add_func ("/scroll-view/fling-coasts-after-the-lift", test_fling_coasts_after_the_lift);
  g_test_add_func ("/scroll-view/fling-coasts-on-a-list-view", test_fling_coasts_on_a_list_view);
  g_test_add_func ("/scroll-view/wind-up-stands-alone", test_wind_up_does_not_add);
  g_test_add_func ("/scroll-view/sideways-is-not-the-views", test_sideways_is_not_the_views);
  g_test_add_func ("/scroll-view/pull-at-top-arms-the-refresh", test_pull_at_top_arms_the_refresh);
  g_test_add_func ("/scroll-view/fling-bounce-at-top-never-arms", test_fling_bounce_at_top_never_arms);
  g_test_add_func ("/scroll-view/pull-with-refresh-off-stretches-the-band", test_pull_with_refresh_off_stretches_the_band);
  return g_test_run ();
}
