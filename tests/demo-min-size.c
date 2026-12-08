/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */
/* Every app of the demo fits the demo window's smallest size, 360 × 294. A page that asks for more
 * makes the window taller than a phone in landscape has room for (the status bar and the home bar
 * take their share of the 360 px), and whatever sits at the window's bottom, a bottom sheet first,
 * ends up below the screen's edge. */

#include <adwaita.h>
#include <priel.h>

#include "demo-apps.h"
#include "priel-test-log.h"

#define MIN_WIDTH 360
#define MIN_HEIGHT 294

static void
test_fits (gconstpointer data)
{
  const DemoApp     *app = data;
  GtkWidget         *window = adw_window_new ();
  GtkWidget         *view = adw_navigation_view_new ();
  AdwNavigationPage *page = app->create ();
  int                min_w, min_h;

  /* as the demo window does: an app builds its scrollers only here */
  app->set_mouse_drag (page, FALSE);
  adw_navigation_view_add (ADW_NAVIGATION_VIEW (view), page);
  adw_window_set_content (ADW_WINDOW (window), view);
  gtk_widget_measure (view, GTK_ORIENTATION_HORIZONTAL, -1, &min_w, NULL, NULL, NULL);
  gtk_widget_measure (view, GTK_ORIENTATION_VERTICAL, MIN_WIDTH, &min_h, NULL, NULL, NULL);
  g_test_message ("%s: minimum %d x %d", app->id, min_w, min_h);
  g_assert_cmpint (min_w, <=, MIN_WIDTH);
  g_assert_cmpint (min_h, <=, MIN_HEIGHT);
  gtk_window_destroy (GTK_WINDOW (window));
}

int
main (int   argc,
      char *argv[])
{
  gtk_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  for (guint i = 0; i < demo_apps_get_n (); i++) {
    const DemoApp   *app = demo_apps_get (i);
    g_autofree char *path = g_strdup_printf ("/demo/min-size/%s", app->id);

    g_test_add_data_func (path, app, test_fits);
  }

  return g_test_run ();
}
