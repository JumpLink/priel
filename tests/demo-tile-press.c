/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* A tile and a card show a press, and a press that turns into a scroll leaves nothing pressed (P82).
 * The Photos tiles and a .card.activatable in a PrielScrollView, fed a finger through the private
 * compositor (bench/inject). Every frame the test walks the tree and counts the widgets carrying
 * :active. */

#include <adwaita.h>
#include <priel.h>

#include "apps/demo-photos.h"
#include "priel-demo-window.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget     *root;
  guint          lit_frames, lit_after_scroll, frames;
  guint          tick;
  const char    *css_class;
  GtkAdjustment *adjustment;
} Run;

static void
spin (guint ms)
{
  priel_test_inject_spin (ms);
}

/* GTK itself marks the ancestors of a touched widget :active while a finger is down, so only the
 * widgets the test cares about, by style class, count. */
static guint
count_active (GtkWidget  *widget,
              const char *css_class)
{
  guint n = (gtk_widget_get_state_flags (widget) & GTK_STATE_FLAG_ACTIVE) != 0 && gtk_widget_has_css_class (widget, css_class);

  for (GtkWidget *c = gtk_widget_get_first_child (widget); c; c = gtk_widget_get_next_sibling (c))
    n += count_active (c, css_class);
  return n;
}

static gboolean
on_tick (GtkWidget *widget    G_GNUC_UNUSED,
         GdkFrameClock *clock G_GNUC_UNUSED,
         gpointer             data)
{
  Run  *run = data;
  guint lit = count_active (run->root, run->css_class);

  run->frames++;
  if (lit)
    run->lit_frames++;
  if (run->adjustment && gtk_adjustment_get_value (run->adjustment) > 30 && lit)
    run->lit_after_scroll++;
  return G_SOURCE_CONTINUE;
}

static void
play (GString *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-demo-tile-press.trace", NULL);

  g_assert_true (g_file_set_contents (path, trace->str, -1, NULL));
  priel_test_inject_trace (path, 1500);
}

/* Down at X Y, still for HOLD ms, then UP px upwards over 300 ms (0: lift without moving). */
static GString *
press_trace (double x,
             double y,
             int    hold,
             int    up)
{
  GString *trace = g_string_new ("# surface 360x740\n");

  g_string_append_printf (trace, "0 %d %d\n", (int) x, (int) y);
  g_string_append_printf (trace, "%d %d %d\n", hold, (int) x, (int) y);
  for (int i = 1; i <= (up ? 20 : 0); i++)
    g_string_append_printf (trace, "%d %d %d\n", hold + i * 15, (int) x, (int) (y - up * i / 20.0));
  if (!up)
    g_string_append_printf (trace, "%d %d %d\n", hold + 30, (int) x, (int) y);
  return trace;
}

static void
open_window (PrielDemoWindow **window)
{
  *window = priel_demo_window_new (NULL, 0, NULL);
  gtk_window_fullscreen (GTK_WINDOW (*window));
  gtk_window_present (GTK_WINDOW (*window));
  spin (500);
}

static void
tile_centre (PrielDemoWindow *window,
             DemoPhotos      *page,
             double          *x,
             double          *y)
{
  GtkWidget      *tile = demo_photos_get_tile (page, 4);
  graphene_rect_t bounds;

  g_assert_nonnull (tile);
  g_assert_true (gtk_widget_compute_bounds (tile, GTK_WIDGET (window), &bounds));
  *x = bounds.origin.x + bounds.size.width / 2;
  *y = bounds.origin.y + bounds.size.height / 2;
}

/* The tile is pressed while the finger rests, and not any more once the touch has become a scroll. */
static void
test_tile_scroll (void)
{
  PrielDemoWindow *window;
  DemoPhotos      *page;
  DemoPhotosParts  parts;
  Run              run = { 0 };
  GString         *trace;
  double           x, y;

  open_window (&window);
  page = DEMO_PHOTOS (priel_demo_window_open_app (window, "photos"));
  spin (800);
  demo_photos_get_parts (page, &parts);
  tile_centre (window, page, &x, &y);
  run.root = GTK_WIDGET (page);
  run.css_class = "priel-tile";
  run.adjustment = parts.vadjustment;
  run.tick = gtk_widget_add_tick_callback (run.root, on_tick, &run, NULL);

  trace = press_trace (x, y, 250, 260);
  play (trace);
  g_string_free (trace, TRUE);
  demo_photos_get_parts (page, &parts);
  g_assert_cmpfloat (gtk_adjustment_get_value (parts.vadjustment), >, 30);
  g_assert_cmpuint (run.lit_frames, >, 0);
  g_assert_cmpuint (run.lit_after_scroll, ==, 0);
  g_assert_cmpuint (count_active (run.root, run.css_class), ==, 0);
  g_assert_false (parts.viewer_open);

  gtk_widget_remove_tick_callback (run.root, run.tick);
  gtk_window_destroy (GTK_WINDOW (window));
}

/* A tap that lifts leaves the tile released as well. */
static void
test_tile_tap (void)
{
  PrielDemoWindow *window;
  DemoPhotos      *page;
  Run              run = { 0 };
  GString         *trace;
  double           x, y;

  open_window (&window);
  page = DEMO_PHOTOS (priel_demo_window_open_app (window, "photos"));
  spin (800);
  tile_centre (window, page, &x, &y);
  run.root = GTK_WIDGET (page);
  run.css_class = "priel-tile";
  run.tick = gtk_widget_add_tick_callback (run.root, on_tick, &run, NULL);

  trace = press_trace (x, y, 300, 0);
  play (trace);
  g_string_free (trace, TRUE);
  g_assert_cmpuint (run.lit_frames, >, 0);
  g_assert_cmpuint (count_active (run.root, run.css_class), ==, 0);

  gtk_widget_remove_tick_callback (run.root, run.tick);
  gtk_window_destroy (GTK_WINDOW (window));
}

/* A .card.activatable in a scroll view takes :active on a press and drops it when the touch scrolls. */
static void
test_card (gconstpointer data)
{
  gboolean   scroll = GPOINTER_TO_INT (data);
  GtkWidget *window, *view, *box;
  Run        run = { 0 };
  GString   *trace;

  window = gtk_window_new ();
  view = priel_scroll_view_new ();
  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
  for (int i = 0; i < 30; i++) {
    GtkWidget *card = gtk_label_new ("Card");

    gtk_widget_add_css_class (card, "card");
    gtk_widget_add_css_class (card, "activatable");
    gtk_widget_set_size_request (card, -1, 80);
    gtk_box_append (GTK_BOX (box), card);
  }
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (view), box);
  gtk_window_set_child (GTK_WINDOW (window), view);
  gtk_window_fullscreen (GTK_WINDOW (window));
  gtk_window_present (GTK_WINDOW (window));
  spin (600);

  run.root = view;
  run.css_class = "card";
  run.adjustment = priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (view));
  run.tick = gtk_widget_add_tick_callback (window, on_tick, &run, NULL);
  trace = press_trace (180, 120, 250, scroll ? 260 : 0);
  play (trace);
  g_string_free (trace, TRUE);

  g_assert_cmpuint (run.lit_frames, >, 0);
  g_assert_cmpuint (count_active (view, run.css_class), ==, 0);
  if (scroll) {
    g_assert_cmpfloat (gtk_adjustment_get_value (run.adjustment), >, 30);
    g_assert_cmpuint (run.lit_after_scroll, ==, 0);
  }
  gtk_widget_remove_tick_callback (window, run.tick);
  gtk_window_destroy (GTK_WINDOW (window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/demo-tile-press/tile-scroll", test_tile_scroll);
  g_test_add_func ("/demo-tile-press/tile-tap", test_tile_tap);
  g_test_add_data_func ("/demo-tile-press/card-scroll", GINT_TO_POINTER (TRUE), test_card);
  g_test_add_data_func ("/demo-tile-press/card-hold", GINT_TO_POINTER (FALSE), test_card);

  return g_test_run ();
}
