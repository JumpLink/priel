/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The demo in preset 0, fed by touch injected through the private compositor (bench/inject): a
 * tap on a row pushes its message page, a horizontal flick, a pull past 72 px and a long press push
 * nothing (docs/design/demo.md, "Who takes which touch"). */

#include <adwaita.h>
#include <priel.h>

#include "priel-demo-window.h"
#include "priel-test-log.h"

typedef enum {
  TAP,
  FLICK,
  PULL,
  LONG_PRESS,
} Gesture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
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

static void
on_injected (GObject      *source G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer      done)
{
  *(gboolean *) done = TRUE;
}

static void
inject_trace (const char *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-demo-touches.trace", NULL);
  g_autoptr (GError) error = NULL;
  GSubprocess     *proc;
  gboolean         done = FALSE;

  g_assert_true (g_file_set_contents (path, trace, -1, &error));
  proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM, path, NULL);
  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  g_object_unref (proc);
  spin (1500);
}

static void
test_gesture (gconstpointer data)
{
  Gesture          gesture = GPOINTER_TO_INT (data);
  PrielDemoWindow *window = priel_demo_window_new (NULL, 0, NULL);
  GtkWidget       *nav, *row;
  graphene_rect_t  bounds;
  GString         *trace = g_string_new ("# surface 360x740\n");
  double           x, y;

  gtk_window_fullscreen (GTK_WINDOW (window));
  gtk_window_present (GTK_WINDOW (window));
  nav = find_type (GTK_WIDGET (window), ADW_TYPE_NAVIGATION_VIEW);
  g_assert_nonnull (nav);
  row = find_type (GTK_WIDGET (window), PRIEL_TYPE_SWIPE_BIN);
  for (int i = 0; i < 200 && !row; i++) {
    spin (10);
    row = find_type (GTK_WIDGET (window), PRIEL_TYPE_SWIPE_BIN);
  }
  g_assert_nonnull (row);
  spin (500);
  g_assert_true (gtk_widget_compute_bounds (row, GTK_WIDGET (window), &bounds));
  x = bounds.origin.x + bounds.size.width * 0.8;
  y = bounds.origin.y + bounds.size.height / 2;

  switch (gesture) {
  case TAP:
    g_string_append_printf (trace, "0 %d %d\n", (int) (bounds.origin.x + bounds.size.width / 2), (int) y);
    break;
  case FLICK:
    for (int i = 0; i <= 14; i++)
      g_string_append_printf (trace, "%d %d %d\n", i * 8, (int) (x - i * 12), (int) y);
    break;
  case PULL:
    for (int i = 0; i <= 40; i++)
      g_string_append_printf (trace, "%d %d %d\n", i * 16, (int) x, (int) (y + i * 5));
    break;
  case LONG_PRESS:
    for (int i = 0; i <= 20; i++)
      g_string_append_printf (trace, "%d %d %d\n", i * 50, (int) x, (int) y);
    break;
  }
  inject_trace (trace->str);
  g_string_free (trace, TRUE);

  if (gesture == TAP)
    g_assert_true (adw_navigation_view_get_visible_page (ADW_NAVIGATION_VIEW (nav)) !=
                   adw_navigation_view_find_page (ADW_NAVIGATION_VIEW (nav), "root"));
  else
    g_assert_true (adw_navigation_view_get_visible_page (ADW_NAVIGATION_VIEW (nav)) ==
                   adw_navigation_view_find_page (ADW_NAVIGATION_VIEW (nav), "root"));
  gtk_window_destroy (GTK_WINDOW (window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  g_test_add_data_func ("/demo/touches/tap-pushes", GINT_TO_POINTER (TAP), test_gesture);
  g_test_add_data_func ("/demo/touches/flick-pushes-nothing", GINT_TO_POINTER (FLICK), test_gesture);
  g_test_add_data_func ("/demo/touches/pull-pushes-nothing", GINT_TO_POINTER (PULL), test_gesture);
  g_test_add_data_func ("/demo/touches/long-press-pushes-nothing", GINT_TO_POINTER (LONG_PRESS), test_gesture);
  return g_test_run ();
}
