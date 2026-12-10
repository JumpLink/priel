/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The demo's haptic ticks (P85, docs/haptics.md "Where each event fires"): a finger makes them, a
 * pointer, a key and a program do not. A touch is injected through the private compositor and the
 * demo's own counter (demo-haptics.h) is read before and after. */

#include <adwaita.h>
#include <stdarg.h>
#include <priel.h>

#include "apps/demo-clock.h"
#include "apps/demo-photos.h"
#include "demo-haptics.h"
#include "priel-demo-window.h"
#include "priel-media-viewer-private.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

typedef struct
{
  PrielDemoWindow *window;
  guint            before[EBB_HAPTIC_N_EVENTS];
  /* The Photos viewer counts its own ticks; its count is read with the demo's. */
  PrielMediaViewer *viewer;
} Fixture;

static guint
count_of (Fixture       *f,
          EbbHapticEvent event)
{
  guint n = demo_haptics_get_count (event);

  if (f->viewer)
    n += priel_media_viewer_get_haptic_count (f->viewer, event);

  return n;
}

static void
spin (guint ms)
{
  priel_test_inject_spin (ms);
}

static void
mark (Fixture *f)
{
  for (int e = 0; e < EBB_HAPTIC_N_EVENTS; e++)
    f->before[e] = count_of (f, e);
}

/* How many ticks of EVENT since mark (), and whether any other event went out. */
static guint
ticks (Fixture       *f,
       EbbHapticEvent event)
{
  guint others = 0;

  for (int e = 0; e < EBB_HAPTIC_N_EVENTS; e++)
    if (e != (int) event)
      others += count_of (f, e) - f->before[e];
  g_assert_cmpuint (others, ==, 0);

  return count_of (f, event) - f->before[event];
}

static GtkWidget *
fixture_init (Fixture    *f,
              const char *app)
{
  GtkWidget *page;

  f->viewer = NULL;
  f->window = priel_demo_window_new (NULL, 0, NULL);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  spin (500);
  page = priel_demo_window_open_app (f->window, app);
  spin (800);

  return page;
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
play (const char *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-demo-haptics.trace", NULL);

  g_assert_true (g_file_set_contents (path, trace, -1, NULL));
  priel_test_inject_trace (path, 1200);
}

/* A touch: down at X Y, still for HOLD ms, then DX, DY over 300 ms (0, 0: lift where it went down). */
static void
touch (double x,
       double y,
       int    hold,
       double dx,
       double dy)
{
  GString *trace = g_string_new ("# surface 360x740\n");

  g_string_append_printf (trace, "0 %d %d\n", (int) x, (int) y);
  g_string_append_printf (trace, "%d %d %d\n", hold, (int) x, (int) y);
  if (dx == 0 && dy == 0) {
    g_string_append_printf (trace, "%d %d %d\n", hold + 30, (int) x, (int) y);
  } else {
    for (int i = 1; i <= 20; i++)
      g_string_append_printf (trace, "%d %d %d\n", hold + i * 15, (int) (x + dx * i / 20), (int) (y + dy * i / 20));
    g_string_append_printf (trace, "%d %d %d\n", hold + 330, (int) (x + dx), (int) (y + dy));
  }
  play (trace->str);
  g_string_free (trace, TRUE);
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

/* A pointer action of bench/inject: "--click 272 X Y", "--press 272 X Y SECONDS", "--drag X Y X Y". */
static void
pointer (const char *first,
         ...)
{
  g_autoptr (GPtrArray) argv = g_ptr_array_new ();
  GError      *error = NULL;
  GSubprocess *proc;
  gboolean     done = FALSE;
  va_list      args;

  g_ptr_array_add (argv, (gpointer) "python3");
  g_ptr_array_add (argv, (gpointer) INJECT_PROGRAM);
  va_start (args, first);
  for (const char *a = first; a; a = va_arg (args, const char *))
    g_ptr_array_add (argv, (gpointer) a);
  va_end (args);
  g_ptr_array_add (argv, NULL);
  proc = g_subprocess_newv ((const char *const *) argv->pdata, G_SUBPROCESS_FLAGS_NONE, &error);
  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  g_object_unref (proc);
  spin (1200);
}

static void
centre (GtkWidget *window,
        GtkWidget *widget,
        double    *x,
        double    *y)
{
  graphene_rect_t bounds;

  g_assert_true (gtk_widget_compute_bounds (widget, window, &bounds));
  *x = bounds.origin.x + bounds.size.width / 2;
  *y = bounds.origin.y + bounds.size.height / 2;
}

static GtkWidget *
find_type (GtkWidget *widget,
           GType      type)
{
  if (G_TYPE_CHECK_INSTANCE_TYPE (widget, type))
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_type (child, type);

    if (found)
      return found;
  }
  return NULL;
}

/* ---- Photos: a tile's long press ---- */

typedef enum {
  TILE_TOUCH_LONG,
  TILE_TOUCH_TAP,
  TILE_TOUCH_SCROLL,
  TILE_MOUSE_LONG,
} TileCase;

static void
test_tile (gconstpointer data)
{
  TileCase         which = GPOINTER_TO_INT (data);
  Fixture          f;
  DemoPhotos      *page;
  DemoPhotosParts  parts;
  double           x, y;
  g_autofree char *xs = NULL, *ys = NULL;

  page = DEMO_PHOTOS (fixture_init (&f, "photos"));
  centre (GTK_WIDGET (f.window), demo_photos_get_tile (page, 4), &x, &y);
  xs = g_strdup_printf ("%d", (int) x);
  ys = g_strdup_printf ("%d", (int) y);
  mark (&f);

  switch (which) {
  case TILE_TOUCH_LONG:
    touch (x, y, 900, 0, 0);
    demo_photos_get_parts (page, &parts);
    g_assert_true (parts.selecting);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_LONG_PRESS), ==, 1);
    break;
  case TILE_TOUCH_TAP:
    touch (x, y, 120, 0, 0);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_LONG_PRESS), ==, 0);
    break;
  case TILE_TOUCH_SCROLL:
    touch (x, y, 100, 0, -260);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_LONG_PRESS), ==, 0);
    break;
  case TILE_MOUSE_LONG:
    pointer ("--press", "272", xs, ys, "1.0", NULL);
    demo_photos_get_parts (page, &parts);
    g_assert_true (parts.selecting);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_LONG_PRESS), ==, 0);
    break;
  }
  fixture_done (&f);
}

/* ---- Photos: the viewer ---- */

typedef enum {
  VIEWER_TOUCH_DISMISS,
  VIEWER_TOUCH_SHORT,
  VIEWER_TOUCH_PAGE,
  VIEWER_MOUSE_DISMISS,
  VIEWER_BUTTON_CLOSE,
} ViewerCase;

static void
test_viewer (gconstpointer data)
{
  ViewerCase      which = GPOINTER_TO_INT (data);
  Fixture         f;
  DemoPhotos     *page;
  DemoPhotosParts parts;

  page = DEMO_PHOTOS (fixture_init (&f, "photos"));
  demo_photos_open_viewer (page, 4);
  spin (1200);
  demo_photos_get_parts (page, &parts);
  g_assert_true (parts.viewer_open);
  f.viewer = PRIEL_MEDIA_VIEWER (parts.viewer);
  mark (&f);

  switch (which) {
  case VIEWER_TOUCH_DISMISS:
    touch (180, 300, 100, 0, 300);
    demo_photos_get_parts (page, &parts);
    g_assert_false (parts.viewer_open);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_COMMIT), ==, 1);
    break;
  case VIEWER_TOUCH_SHORT:
    touch (180, 300, 100, 0, 20);
    demo_photos_get_parts (page, &parts);
    g_assert_true (parts.viewer_open);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_COMMIT), ==, 0);
    break;
  case VIEWER_TOUCH_PAGE:
    touch (300, 300, 100, -240, 0);
    demo_photos_get_parts (page, &parts);
    g_assert_cmpuint (parts.viewer_index, ==, 4 + 1);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_COMMIT), ==, 0);
    break;
  case VIEWER_MOUSE_DISMISS:
    pointer ("--drag", "180", "300", "180", "600", NULL);
    demo_photos_get_parts (page, &parts);
    g_assert_false (parts.viewer_open);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_COMMIT), ==, 0);
    break;
  case VIEWER_BUTTON_CLOSE:
    demo_photos_close_viewer (page);
    spin (800);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_COMMIT), ==, 0);
    break;
  }
  fixture_done (&f);
}

/* ---- Clock: an alarm's switch ---- */

typedef enum {
  SWITCH_TOUCH_TAP,
  SWITCH_TOUCH_SCROLL,
  SWITCH_MOUSE_CLICK,
  SWITCH_KEY,
  SWITCH_PROGRAM,
} SwitchCase;

static void
test_switch (gconstpointer data)
{
  SwitchCase       which = GPOINTER_TO_INT (data);
  Fixture          f;
  AdwSwitchRow    *row;
  gboolean         was;
  double           x, y;
  g_autofree char *xs = NULL, *ys = NULL;

  fixture_init (&f, "clock");
  row = ADW_SWITCH_ROW (find_type (GTK_WIDGET (f.window), ADW_TYPE_SWITCH_ROW));
  g_assert_nonnull (row);
  was = adw_switch_row_get_active (row);
  centre (GTK_WIDGET (f.window), GTK_WIDGET (row), &x, &y);
  xs = g_strdup_printf ("%d", (int) x);
  ys = g_strdup_printf ("%d", (int) y);
  mark (&f);

  switch (which) {
  case SWITCH_TOUCH_TAP:
    touch (x, y, 100, 0, 0);
    g_assert_true (adw_switch_row_get_active (row) != was);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_SELECTION), ==, 1);
    break;
  case SWITCH_TOUCH_SCROLL:
    touch (x, y, 80, 0, -200);
    g_assert_true (adw_switch_row_get_active (row) == was);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_SELECTION), ==, 0);
    break;
  case SWITCH_MOUSE_CLICK:
    pointer ("--click", "272", xs, ys, NULL);
    g_assert_true (adw_switch_row_get_active (row) != was);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_SELECTION), ==, 0);
    break;
  case SWITCH_KEY:
    gtk_widget_grab_focus (GTK_WIDGET (row));
    pointer ("--keys", "0x20", NULL);
    g_assert_true (adw_switch_row_get_active (row) != was);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_SELECTION), ==, 0);
    break;
  case SWITCH_PROGRAM:
    adw_switch_row_set_active (row, !was);
    g_assert_cmpuint (ticks (&f, EBB_HAPTIC_SELECTION), ==, 0);
    break;
  }
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_data_func ("/demo-haptics/tile/touch-long-press", GINT_TO_POINTER (TILE_TOUCH_LONG), test_tile);
  g_test_add_data_func ("/demo-haptics/tile/touch-tap", GINT_TO_POINTER (TILE_TOUCH_TAP), test_tile);
  g_test_add_data_func ("/demo-haptics/tile/touch-scroll", GINT_TO_POINTER (TILE_TOUCH_SCROLL), test_tile);
  g_test_add_data_func ("/demo-haptics/tile/mouse-long-press", GINT_TO_POINTER (TILE_MOUSE_LONG), test_tile);
  g_test_add_data_func ("/demo-haptics/viewer/touch-dismiss", GINT_TO_POINTER (VIEWER_TOUCH_DISMISS), test_viewer);
  g_test_add_data_func ("/demo-haptics/viewer/touch-short-drag", GINT_TO_POINTER (VIEWER_TOUCH_SHORT), test_viewer);
  g_test_add_data_func ("/demo-haptics/viewer/touch-page", GINT_TO_POINTER (VIEWER_TOUCH_PAGE), test_viewer);
  g_test_add_data_func ("/demo-haptics/viewer/mouse-dismiss", GINT_TO_POINTER (VIEWER_MOUSE_DISMISS), test_viewer);
  g_test_add_data_func ("/demo-haptics/viewer/button-close", GINT_TO_POINTER (VIEWER_BUTTON_CLOSE), test_viewer);
  g_test_add_data_func ("/demo-haptics/switch/touch-tap", GINT_TO_POINTER (SWITCH_TOUCH_TAP), test_switch);
  g_test_add_data_func ("/demo-haptics/switch/touch-scroll", GINT_TO_POINTER (SWITCH_TOUCH_SCROLL), test_switch);
  g_test_add_data_func ("/demo-haptics/switch/mouse-click", GINT_TO_POINTER (SWITCH_MOUSE_CLICK), test_switch);
  g_test_add_data_func ("/demo-haptics/switch/key", GINT_TO_POINTER (SWITCH_KEY), test_switch);
  g_test_add_data_func ("/demo-haptics/switch/program", GINT_TO_POINTER (SWITCH_PROGRAM), test_switch);

  return g_test_run ();
}
