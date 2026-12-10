/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielMediaViewer on injected touch and touchpad (docs/design/touch-arbitration.md): the vectors
 * V50 to V55, and the three display tests media-viewer.md adds: the pan handing its surplus to
 * paging, a pinch that claims while a dismiss settles, and a touchpad's downward scroll that
 * dismisses. */

#include <adwaita.h>
#include <priel.h>

#include "ebb-swipe-tracker-private.h"
#include "priel-media-viewer-private.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

#define ITEMS 5

typedef struct
{
  GtkWidget        *window;
  PrielMediaViewer *viewer;
  GListStore       *store;
  guint             closed;
  guint             tick;
  double            max_page, max_dx, max_dy, max_zoom, max_pan;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static GtkWidget *
create_item (gpointer item      G_GNUC_UNUSED,
             gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *picture = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_set_size_request (picture, 360, 240);
  return picture;
}

static void
on_closed (PrielMediaViewer *v G_GNUC_UNUSED,
           gpointer            data)
{
  ((Fixture *) data)->closed++;
}

/* The largest excursion of every axis over the whole run: "has not moved" is a maximum of 0. */
static gboolean
on_tick (GtkWidget *w     G_GNUC_UNUSED,
         GdkFrameClock *c G_GNUC_UNUSED,
         gpointer         data)
{
  Fixture       *f = data;
  PrielMediaView v;

  priel_media_viewer_get_view (f->viewer, &v);
  f->max_page = MAX (f->max_page, fabs (v.page));
  f->max_dx = MAX (f->max_dx, fabs (v.dx));
  f->max_dy = MAX (f->max_dy, fabs (v.dy));
  f->max_zoom = MAX (f->max_zoom, v.zoom);
  f->max_pan = MAX (f->max_pan, fabs (v.pan_x));
  return G_SOURCE_CONTINUE;
}

static void
fixture_init (Fixture *f,
              guint    position,
              double   zoom,
              double   pan_x)
{
  PrielMediaView v = { 0, 0, 0, 1, 1, zoom, pan_x, 0 };

  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE,
                "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  f->store = g_list_store_new (G_TYPE_OBJECT);
  for (int i = 0; i < ITEMS; i++) {
    GObject *o = g_object_new (G_TYPE_OBJECT, NULL);

    g_list_store_append (f->store, o);
    g_object_unref (o);
  }
  f->viewer = PRIEL_MEDIA_VIEWER (priel_media_viewer_new ());
  priel_media_viewer_bind_model (f->viewer, G_LIST_MODEL (f->store), create_item, NULL, NULL);
  g_signal_connect (f->viewer, "closed", G_CALLBACK (on_closed), f);
  /* The traces are written for 360 × 740. */
  gtk_widget_set_size_request (GTK_WIDGET (f->viewer), 360, 740);
  gtk_widget_set_halign (GTK_WIDGET (f->viewer), GTK_ALIGN_START);
  gtk_widget_set_valign (GTK_WIDGET (f->viewer), GTK_ALIGN_START);
  f->window = gtk_window_new ();
  gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->viewer));
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->viewer)) &&
                               gtk_widget_get_width (GTK_WIDGET (f->viewer)) > 0);
       i++)
    spin (10);
  spin (500);
  priel_media_viewer_set_position (f->viewer, position);
  priel_media_viewer_set_view (f->viewer, &v);
  spin (200);
  f->tick = gtk_widget_add_tick_callback (GTK_WIDGET (f->viewer), on_tick, f, NULL);
}

static void
fixture_done (Fixture *f)
{
  gtk_widget_remove_tick_callback (GTK_WIDGET (f->viewer), f->tick);
  gtk_window_destroy (GTK_WINDOW (f->window));
  g_object_unref (f->store);
}

static void
settle (Fixture *f)
{
  PrielMediaMotion m;

  for (int i = 0; i < 300; i++) {
    priel_media_viewer_get_motion (f->viewer, &m);
    if (!m.running)
      break;
    spin (10);
  }
  spin (200);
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

/* The injector's two-finger scroll arrives from a pointer device, which the tracker rightly ignores
 * (it reads a touchpad only), so the stream is fed to the dismiss tracker as a touchpad's events
 * would reach it: through the controllers' own entry points. */
static void
feed_touchpad_scroll (Fixture *f,
                      double   dy,
                      guint    count)
{
  EbbSwipeTracker *tracker = priel_media_viewer_get_tracker (f->viewer, PRIEL_MEDIA_OWNER_DISMISS);
  double           t = 1000;

  /* What the scroll controller's scroll-begin does. */
  priel_media_viewer_prepare_touch (f->viewer);
  for (guint i = 0; i < count; i++, t += 16) {
    ebb_swipe_tracker_feed_scroll (tracker, 0, dy, t);
    spin (16);
  }
  ebb_swipe_tracker_feed_end (tracker, t);
}

static void
assert_rest (Fixture *f)
{
  PrielMediaView v;

  priel_media_viewer_get_view (f->viewer, &v);
  g_assert_cmpfloat (v.page, ==, 0);
  g_assert_cmpfloat (v.dx, ==, 0);
  g_assert_cmpfloat (v.dy, ==, 0);
  g_assert_cmpint (priel_media_viewer_get_owner (f->viewer), ==, PRIEL_MEDIA_OWNER_NONE);
}

/* V50: a drag towards the next picture pages, and the picture has not moved down. */
static void
test_v50_paging (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("media-viewer/slow-drag-left");
  settle (&f);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 3);
  g_assert_cmpfloat (f.max_dy, ==, 0);
  g_assert_cmpuint (f.closed, ==, 0);
  assert_rest (&f);
  fixture_done (&f);
}

/* V51: a drag down dismisses, and the picture has not moved sideways. */
static void
test_v51_dismiss (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("media-viewer/slow-drag-down");
  settle (&f);
  g_assert_cmpuint (f.closed, ==, 1);
  g_assert_cmpfloat (f.max_dx, ==, 0);
  g_assert_cmpfloat (f.max_page, ==, 0);
  fixture_done (&f);
}

/* V52: a vertical scroll upward at fit size: nobody, and nothing moves. */
static void
test_v52_vertical_scroll (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("vertical-scroll");
  settle (&f);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 2);
  g_assert_cmpuint (f.closed, ==, 0);
  g_assert_cmpfloat (f.max_page, ==, 0);
  g_assert_cmpfloat (f.max_dx, ==, 0);
  g_assert_cmpfloat (f.max_dy, ==, 0);
  g_assert_cmpfloat (f.max_zoom, ==, 1);
  assert_rest (&f);
  fixture_done (&f);
}

/* V53: an exact tie goes to the dismiss. */
static void
test_v53_tie (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("media-viewer/diagonal-tie");
  settle (&f);
  g_assert_cmpuint (f.closed, ==, 1);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 2);
  g_assert_cmpfloat (f.max_page, ==, 0);
  fixture_done (&f);
}

/* V54: zoomed in, a slow drag is the pan, and the page has not changed. */
static void
test_v54_zoomed_drag_pans (void)
{
  Fixture f;

  fixture_init (&f, 2, 2.5, 0);
  inject ("slow-drag");
  settle (&f);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 2);
  g_assert_cmpuint (f.closed, ==, 0);
  g_assert_cmpfloat (f.max_pan, >, 0);
  g_assert_cmpfloat (f.max_page, ==, 0);
  g_assert_cmpfloat (f.max_dy, ==, 0);
  fixture_done (&f);
}

/* V55: two fingers apart is the pinch: no paging, no dismiss. */
static void
test_v55_pinch (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("media-viewer/pinch-apart");
  settle (&f);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 2);
  g_assert_cmpuint (f.closed, ==, 0);
  g_assert_cmpfloat (f.max_zoom, >, 1);
  g_assert_cmpfloat (f.max_page, ==, 0);
  g_assert_cmpfloat (f.max_dx, ==, 0);
  g_assert_cmpfloat (f.max_dy, ==, 0);
  fixture_done (&f);
}

/* Zoomed to 2.5 and panned to the limit, 200 px more sideways in one drag: the surplus pages. */
static void
test_pan_hands_surplus_to_paging (void)
{
  Fixture f;

  fixture_init (&f, 2, 2.5, 270);
  inject ("media-viewer/slow-drag-200");
  settle (&f);
  g_assert_cmpfloat (f.max_page, >, 0);
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 1);
  g_assert_cmpuint (f.closed, ==, 0);
  fixture_done (&f);
}

/* A dismiss released at 100 px springs back; two fingers landing 50 ms later pinch. */
static void
test_pinch_during_a_settling_dismiss (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  inject ("media-viewer/dismiss-then-pinch");
  settle (&f);
  g_assert_cmpuint (f.closed, ==, 0);
  g_assert_true (priel_media_viewer_get_open (f.viewer));
  g_assert_cmpuint (priel_media_viewer_get_position (f.viewer), ==, 2);
  g_assert_cmpfloat (f.max_dy, >, 0);
  g_assert_cmpfloat (f.max_zoom, >, 1);
  fixture_done (&f);
}

/* A touchpad scroll that drags the picture down by more than 144 px dismisses. */
static void
test_touchpad_scroll_dismisses (void)
{
  Fixture f;

  fixture_init (&f, 2, 1, 0);
  feed_touchpad_scroll (&f, -8, 25);
  settle (&f);
  g_assert_cmpuint (f.closed, ==, 1);
  g_assert_cmpfloat (f.max_page, ==, 0);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/media-viewer-display/v50-paging", test_v50_paging);
  g_test_add_func ("/media-viewer-display/v51-dismiss", test_v51_dismiss);
  g_test_add_func ("/media-viewer-display/v52-vertical-scroll", test_v52_vertical_scroll);
  g_test_add_func ("/media-viewer-display/v53-tie", test_v53_tie);
  g_test_add_func ("/media-viewer-display/v54-zoomed-drag-pans", test_v54_zoomed_drag_pans);
  g_test_add_func ("/media-viewer-display/v55-pinch", test_v55_pinch);
  g_test_add_func ("/media-viewer-display/pan-hands-surplus-to-paging", test_pan_hands_surplus_to_paging);
  g_test_add_func ("/media-viewer-display/pinch-during-a-settling-dismiss", test_pinch_during_a_settling_dismiss);
  g_test_add_func ("/media-viewer-display/touchpad-scroll-dismisses", test_touchpad_scroll_dismisses);
  return g_test_run ();
}
