/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The Photos viewer opens from its tile and closes into it (P82). The geometry is read from the
 * viewer's own rectangles: the window the picture shows through starts at the tile's rectangle,
 * ends at the whole viewer, and goes back to the tile. Animations on, off, reversed half way, with
 * a tile that has left the screen, and under reduced motion. */

#include <adwaita.h>
#include <priel.h>

#include "apps/demo-photos.h"
#include "priel-demo-window.h"
#include "priel-test-log.h"

#define TILE 1
#define EPS 0.6

typedef struct
{
  PrielDemoWindow *window;
  DemoPhotos      *page;
  GtkWidget       *tile;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
settle (Fixture *f)
{
  DemoPhotosParts parts;

  for (int i = 0; i < 400; i++) {
    demo_photos_get_parts (f->page, &parts);
    if (parts.viewer_settled)
      break;
    spin (10);
  }
  spin (30);
}

static void
fixture_init (Fixture *f,
              gboolean animations,
              gboolean reduced)
{
  GtkSettings *settings = gtk_settings_get_default ();

  g_object_set (settings, "gtk-enable-animations", animations,
                "gtk-interface-reduced-motion", reduced ? GTK_REDUCED_MOTION_REDUCE : GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  f->window = priel_demo_window_new (NULL, 0, NULL);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  spin (500);
  f->page = DEMO_PHOTOS (priel_demo_window_open_app (f->window, "photos"));
  spin (800);
  f->tile = demo_photos_get_tile (f->page, TILE);
  g_assert_nonnull (f->tile);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE,
                "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
}

static void
tile_in_viewer (Fixture         *f,
                graphene_rect_t *rect)
{
  DemoPhotosParts parts;

  demo_photos_get_parts (f->page, &parts);
  g_assert_true (gtk_widget_compute_bounds (f->tile, parts.viewer, rect));
}

static void
assert_rect (const graphene_rect_t *got,
             const graphene_rect_t *want,
             const char            *what)
{
  if (fabsf (got->origin.x - want->origin.x) > EPS || fabsf (got->origin.y - want->origin.y) > EPS ||
      fabsf (got->size.width - want->size.width) > EPS || fabsf (got->size.height - want->size.height) > EPS)
    g_error ("%s: got %.1f,%.1f %.1fx%.1f, want %.1f,%.1f %.1fx%.1f", what, got->origin.x, got->origin.y,
             got->size.width, got->size.height, want->origin.x, want->origin.y, want->size.width, want->size.height);
}

static void
viewer_rect (GtkWidget       *viewer,
             graphene_rect_t *rect)
{
  graphene_rect_init (rect, 0, 0, gtk_widget_get_width (viewer), gtk_widget_get_height (viewer));
}

/* Waits for a frame on which the clip's width lies strictly between LO and HI, and says whether
 * one came before the animation settled. The spring's clock starts at the first frame the
 * compositor delivers after play, not at the call: a fixed sleep assumes that frame lands in time,
 * and on a loaded CI runner it now and then does not, so the clip still sits on its start
 * rectangle (637 against 637.6). What the check is about is that the picture travels through
 * sizes in between instead of jumping, and that holds for whichever frame comes first; the
 * 2 s bound only stops a broken animation from hanging the test. */
static gboolean
wait_for_clip_between (Fixture *f,
                       float    lo,
                       float    hi)
{
  DemoPhotosParts parts;

  for (int i = 0; i < 400; i++) {
    demo_photos_get_parts (f->page, &parts);
    if (parts.viewer_settled)
      return FALSE;
    if (parts.clip.size.width > lo + EPS && parts.clip.size.width < hi - EPS)
      return TRUE;
    spin (5);
  }

  return FALSE;
}

static void
test_open_close (gconstpointer data)
{
  gboolean        animations = GPOINTER_TO_INT (data);
  Fixture         f;
  DemoPhotosParts parts;
  graphene_rect_t tile, full;

  fixture_init (&f, animations, FALSE);
  tile_in_viewer (&f, &tile);
  demo_photos_get_parts (f.page, &parts);
  viewer_rect (parts.viewer, &full);

  demo_photos_open_viewer (f.page, TILE);
  demo_photos_get_parts (f.page, &parts);
  g_assert_true (parts.viewer_open);
  if (animations) {
    /* The picture starts in the tile ... */
    g_assert_false (parts.viewer_settled);
    assert_rect (&parts.clip, &tile, "open starts on the tile");
    g_assert_true (wait_for_clip_between (&f, tile.size.width, full.size.width));
    settle (&f);
    demo_photos_get_parts (f.page, &parts);
  } else {
    g_assert_true (parts.viewer_settled);
  }
  /* ... and ends on the whole viewer, the picture fitted in it. */
  assert_rect (&parts.clip, &full, "open ends on the viewer");
  g_assert_cmpfloat (parts.picture.size.width, <=, full.size.width + EPS);
  g_assert_cmpfloat (parts.picture.size.height, <=, full.size.height + EPS);
  g_assert_cmpfloat (fabsf (parts.picture.origin.x + parts.picture.size.width / 2 - full.size.width / 2), <, EPS);

  demo_photos_close_viewer (f.page);
  demo_photos_get_parts (f.page, &parts);
  if (animations) {
    g_assert_false (parts.viewer_settled);
    g_assert_true (wait_for_clip_between (&f, tile.size.width, full.size.width));
    settle (&f);
    demo_photos_get_parts (f.page, &parts);
  }
  g_assert_false (parts.viewer_open);
  assert_rect (&parts.clip, &tile, "close ends on the tile");
  g_assert_cmpfloat (parts.picture.size.width, >=, tile.size.width - EPS);
  g_assert_cmpfloat (parts.picture.size.height, >=, tile.size.height - EPS);
  g_assert_cmpfloat (fabsf (parts.picture.origin.x + parts.picture.size.width / 2 - (tile.origin.x + tile.size.width / 2)), <, EPS);
  g_assert_cmpfloat (fabsf (parts.picture.origin.y + parts.picture.size.height / 2 - (tile.origin.y + tile.size.height / 2)), <, EPS);
  fixture_done (&f);
}

/* Back during the opening reverses where it is: no jump, then the tile. */
static void
test_interrupt (void)
{
  Fixture         f;
  DemoPhotosParts before, after;
  graphene_rect_t tile;

  fixture_init (&f, TRUE, FALSE);
  tile_in_viewer (&f, &tile);
  demo_photos_open_viewer (f.page, TILE);
  spin (70);
  demo_photos_get_parts (f.page, &before);
  g_assert_false (before.viewer_settled);
  demo_photos_close_viewer (f.page);
  demo_photos_get_parts (f.page, &after);
  assert_rect (&after.clip, &before.clip, "close keeps the clip where the open was");
  assert_rect (&after.picture, &before.picture, "close keeps the picture where the open was");
  settle (&f);
  demo_photos_get_parts (f.page, &after);
  g_assert_false (after.viewer_open);
  assert_rect (&after.clip, &tile, "an interrupted open ends on the tile");
  fixture_done (&f);
}

/* A tile that has left the screen (media-viewer.md, M9): the picture stays where it is while it
 * fades, and the viewer closes. */
static void
test_tile_gone (void)
{
  Fixture         f;
  DemoPhotosParts parts, before;

  fixture_init (&f, TRUE, FALSE);
  demo_photos_open_viewer (f.page, TILE);
  settle (&f);
  demo_photos_get_parts (f.page, &before);
  gtk_adjustment_set_value (before.vadjustment, gtk_adjustment_get_upper (before.vadjustment));
  spin (300);
  g_assert_null (demo_photos_get_tile (f.page, TILE));
  demo_photos_close_viewer (f.page);
  spin (60);
  demo_photos_get_parts (f.page, &parts);
  if (!parts.viewer_settled) {
    g_assert_cmpfloat (fabsf (parts.picture.origin.x + parts.picture.size.width / 2 - (before.picture.origin.x + before.picture.size.width / 2)), <, EPS);
    g_assert_cmpfloat (fabsf (parts.picture.origin.y + parts.picture.size.height / 2 - (before.picture.origin.y + before.picture.size.height / 2)), <, EPS);
    g_assert_cmpfloat (parts.picture.size.width, <=, before.picture.size.width + EPS);
  }
  settle (&f);
  demo_photos_get_parts (f.page, &parts);
  g_assert_false (parts.viewer_open);
  fixture_done (&f);
}

/* Reduced motion: the picture does not travel, the viewer fades. */
static void
test_reduced (void)
{
  Fixture         f;
  DemoPhotosParts parts;
  graphene_rect_t full;

  fixture_init (&f, TRUE, TRUE);
  demo_photos_open_viewer (f.page, TILE);
  demo_photos_get_parts (f.page, &parts);
  viewer_rect (parts.viewer, &full);
  assert_rect (&parts.clip, &full, "reduced motion: the picture is in place from the start");
  settle (&f);
  demo_photos_close_viewer (f.page);
  spin (60);
  demo_photos_get_parts (f.page, &parts);
  assert_rect (&parts.clip, &full, "reduced motion: the picture stays while the viewer fades");
  settle (&f);
  demo_photos_get_parts (f.page, &parts);
  g_assert_false (parts.viewer_open);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_data_func ("/demo-photos-viewer/animations-on", GINT_TO_POINTER (TRUE), test_open_close);
  g_test_add_data_func ("/demo-photos-viewer/animations-off", GINT_TO_POINTER (FALSE), test_open_close);
  g_test_add_func ("/demo-photos-viewer/interrupt", test_interrupt);
  g_test_add_func ("/demo-photos-viewer/tile-gone", test_tile_gone);
  g_test_add_func ("/demo-photos-viewer/reduced-motion", test_reduced);

  return g_test_run ();
}
