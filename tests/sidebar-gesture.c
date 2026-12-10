/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The sidebar gesture in Messages (docs/design/sidebar-gesture.md): vectors V26 to V30 of
 * docs/design/touch-arbitration.md and the measured rows of the motion table, replayed as touch on
 * a 360 × 740 surface and read through adw_swipeable_get_progress and show-sidebar. The split view
 * is libadwaita's own; the only Priel part is the row's second strip. */

#include <adwaita.h>
#include <priel.h>

#include "apps/demo-messages.h"
#include "priel-demo-window.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

#define CLAIM 16
#define WIDTH 280

typedef struct
{
  PrielDemoWindow   *window;
  DemoMessages      *page;
  AdwNavigationView *nav;
  DemoMessagesParts  parts;
  double             max_progress;
  guint              tick;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static double
progress (Fixture *f)
{
  return adw_swipeable_get_progress (ADW_SWIPEABLE (f->parts.split));
}

static gboolean
tick_cb (GtkWidget *widget    G_GNUC_UNUSED,
         GdkFrameClock *clock G_GNUC_UNUSED,
         gpointer             data)
{
  Fixture *f = data;

  f->max_progress = MAX (f->max_progress, progress (f));
  return G_SOURCE_CONTINUE;
}

static gboolean
shown (Fixture *f)
{
  return adw_overlay_split_view_get_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (f->parts.split));
}

static const char *
visible_tag (Fixture *f)
{
  return adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (f->nav));
}

static void
fixture_init (Fixture *f)
{
  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, "gtk-dnd-drag-threshold", CLAIM,
                "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  f->window = priel_demo_window_new (NULL, 0, NULL);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  spin (500);
  f->page = DEMO_MESSAGES (priel_demo_window_open_app (f->window, "messages"));
  f->nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (GTK_WIDGET (f->page), ADW_TYPE_NAVIGATION_VIEW));
  spin (1000);
  demo_messages_get_parts (f->page, &f->parts);
  g_assert_true (adw_overlay_split_view_get_collapsed (ADW_OVERLAY_SPLIT_VIEW (f->parts.split)));
  g_assert_false (shown (f));
  f->tick = gtk_widget_add_tick_callback (GTK_WIDGET (f->window), tick_cb, f, NULL);
}

static void
fixture_done (Fixture *f)
{
  gtk_widget_remove_tick_callback (GTK_WIDGET (f->window), f->tick);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
set_open (Fixture *f,
          gboolean open)
{
  adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (f->parts.split), open);
  spin (700);
  g_assert_cmpfloat (progress (f), ==, open ? 1.0 : 0.0);
}

/* A drag in constant steps of STEP_MS per pixel-step, then 10 resting samples. */
static void
drag (int x0,
      int x1,
      int ms)
{
  GString *s = g_string_new ("# surface 360x740\n# format t_ms x y [touch_id]\n");
  char    *path = g_build_filename (g_get_tmp_dir (), "priel-sidebar-gesture.trace", NULL);
  int      n = abs (x1 - x0), t = 0;

  for (int i = 0; i <= n; i++) {
    g_string_append_printf (s, "%d %d 400\n", ms * i / MAX (n, 1), x0 + (x1 > x0 ? i : -i));
    t = ms * i / MAX (n, 1);
  }
  for (int i = 1; i <= 10; i++)
    g_string_append_printf (s, "%d %d 400\n", t + i * 10, x1);
  g_assert_true (g_file_set_contents (path, s->str, -1, NULL));
  priel_test_inject_trace (path, 1200);
  g_free (path);
  g_string_free (s, TRUE);
}

static void
tap (int x)
{
  char *path = g_build_filename (g_get_tmp_dir (), "priel-sidebar-tap.trace", NULL);
  char *text = g_strdup_printf ("# surface 360x740\n0 %d 400\n", x);

  g_assert_true (g_file_set_contents (path, text, -1, NULL));
  priel_test_inject_trace (path, 1200);
  g_free (text);
  g_free (path);
}

/* V26 and the edge: the sidebar opens, the page stays, the row beneath does not move. */
static void
test_edge_opens (void)
{
  Fixture f;

  fixture_init (&f);
  drag (10, 210, 300);
  spin (500);
  g_assert_true (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 1.0);
  g_assert_cmpstr (visible_tag (&f), ==, "messages");
  fixture_done (&f);
}

/* V27: beyond the strip the row has the touch and the sidebar stays closed. */
static void
test_row_swipe_beyond_strip (void)
{
  Fixture f;

  fixture_init (&f);
  drag (60, 300, 400);
  spin (500);
  g_assert_false (shown (&f));
  g_assert_cmpfloat (f.max_progress, ==, 0.0);
  g_assert_cmpstr (visible_tag (&f), ==, "messages");
  fixture_done (&f);
}

/* Beyond the strip with no row under the finger the back swipe takes it: the page pops. Archived
 * is empty at the start. */
static void
test_beyond_strip_pops (void)
{
  Fixture f;

  fixture_init (&f);
  gtk_list_box_select_row (GTK_LIST_BOX (f.parts.sidebar_list),
                           gtk_list_box_get_row_at_index (GTK_LIST_BOX (f.parts.sidebar_list), 2));
  spin (500);
  drag (60, 300, 300);
  spin (900);
  g_assert_false (shown (&f));
  g_assert_cmpfloat (f.max_progress, ==, 0.0);
  g_assert_cmpstr (visible_tag (&f), !=, "messages");
  fixture_done (&f);
}

/* V29: a drag on the open sidebar closes it. */
static void
test_drag_closes (void)
{
  Fixture f;

  fixture_init (&f);
  set_open (&f, TRUE);
  drag (250, 40, 300);
  spin (500);
  g_assert_false (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 0.0);
  g_assert_cmpstr (visible_tag (&f), ==, "messages");
  fixture_done (&f);
}

/* V30: a tap on the dimmed content closes it and activates nothing under the dim. */
static void
test_tap_on_dim_closes (void)
{
  Fixture f;

  fixture_init (&f);
  set_open (&f, TRUE);
  tap (340);
  spin (500);
  g_assert_false (shown (&f));
  g_assert_cmpstr (visible_tag (&f), ==, "messages");
  fixture_done (&f);
}

/* A drag that starts on the dimmed content closes at the release and activates nothing. */
static void
test_drag_on_dim_closes_at_release (void)
{
  Fixture f;

  fixture_init (&f);
  set_open (&f, TRUE);
  drag (340, 200, 300);
  spin (500);
  g_assert_false (shown (&f));
  g_assert_cmpstr (visible_tag (&f), ==, "messages");
  fixture_done (&f);
}

/* Motion table: a release past half opens, short of half closes, a flick opens from a short
 * way, a reversal back past the start closes. */
static void
test_release_past_half_opens (void)
{
  Fixture f;

  fixture_init (&f);
  drag (10, 10 + CLAIM + 170, 2500);
  spin (500);
  g_assert_true (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 1.0);
  fixture_done (&f);
}

static void
test_release_short_closes (void)
{
  Fixture f;

  fixture_init (&f);
  drag (10, 10 + CLAIM + 100, 2000);
  spin (500);
  g_assert_cmpfloat (f.max_progress, >, 0.25);
  g_assert_cmpfloat (f.max_progress, <, 0.5);
  g_assert_false (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 0.0);
  fixture_done (&f);
}

static void
test_flick_opens (void)
{
  Fixture f;

  fixture_init (&f);
  drag (10, 10 + CLAIM + 40, 56);
  spin (500);
  g_assert_true (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 1.0);
  fixture_done (&f);
}

static void
test_closing_drag_follows (void)
{
  Fixture f;

  fixture_init (&f);
  set_open (&f, TRUE);
  f.max_progress = 0;
  drag (250, 250 - CLAIM - 100, 2000);
  spin (500);
  /* Closed by a slow drag of 100 px past the claim, 0.36 of the width, short of half: it settles back open. */
  g_assert_true (shown (&f));
  g_assert_cmpfloat (progress (&f), ==, 1.0);
  fixture_done (&f);
}

static void
test_gesture_property_off (void)
{
  Fixture f;

  fixture_init (&f);
  adw_overlay_split_view_set_enable_show_gesture (ADW_OVERLAY_SPLIT_VIEW (f.parts.split), FALSE);
  drag (10, 210, 300);
  spin (500);
  g_assert_false (shown (&f));
  g_assert_cmpfloat (f.max_progress, ==, 0.0);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/sidebar-gesture/v26-edge-opens", test_edge_opens);
  g_test_add_func ("/sidebar-gesture/v27-row-beyond-strip", test_row_swipe_beyond_strip);
  g_test_add_func ("/sidebar-gesture/beyond-strip-pops", test_beyond_strip_pops);
  g_test_add_func ("/sidebar-gesture/v29-drag-closes", test_drag_closes);
  g_test_add_func ("/sidebar-gesture/v30-tap-on-dim", test_tap_on_dim_closes);
  g_test_add_func ("/sidebar-gesture/drag-on-dim", test_drag_on_dim_closes_at_release);
  g_test_add_func ("/sidebar-gesture/motion-past-half", test_release_past_half_opens);
  g_test_add_func ("/sidebar-gesture/motion-short-of-half", test_release_short_closes);
  g_test_add_func ("/sidebar-gesture/motion-flick", test_flick_opens);
  g_test_add_func ("/sidebar-gesture/motion-closing-short", test_closing_drag_follows);
  g_test_add_func ("/sidebar-gesture/gesture-off", test_gesture_property_off);
  return g_test_run ();
}
