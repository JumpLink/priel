/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The presets of docs/design/demo.md: the demo window built for each of `--scene` 0 to 6 holds
 * exactly the widgets of its row, at rest, with a message pushed and with Things to Try open, and
 * flipping every switch of Preferences keeps it so. A widget that is switched off is not built,
 * so the stock presets hold no Priel widget at all. Every swipe bin is one the probe can read. */

#include <adwaita.h>
#include <priel.h>

#include "demo-swipe-registry.h"
#include "priel-demo-window.h"
#include "priel-test-log.h"

typedef struct
{
  guint swipe, context, refresh;
} Counts;

static void
count (GtkWidget *widget,
       Counts    *counts)
{
  if (PRIEL_IS_SWIPE_BIN (widget))
    counts->swipe++;
  else if (PRIEL_IS_CONTEXT_BIN (widget))
    counts->context++;
  else if (PRIEL_IS_REFRESH_VIEW (widget))
    counts->refresh++;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child))
    count (child, counts);
}

static void
count_registered (gpointer bin G_GNUC_UNUSED,
                  gpointer     data)
{
  (*(guint *) data)++;
}

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
check (PrielDemoWindow *window,
       const char      *what)
{
  PrielDemoSwitches sw;
  Counts            counts = { 0 };
  guint             registered = 0;
  g_autofree char  *message = NULL;

  spin (400);
  priel_demo_window_get_switches (window, &sw);
  count (GTK_WIDGET (window), &counts);
  demo_swipe_registry_foreach (GTK_WIDGET (window), count_registered, &registered);
  message = g_strdup_printf ("%s: swipe %u context %u refresh %u", what, counts.swipe, counts.context,
                             counts.refresh);
  g_test_message ("%s", message);

  if (sw.swipe)
    g_assert_cmpuint (counts.swipe, >, 0);
  else
    g_assert_cmpuint (counts.swipe, ==, 0);
  if (sw.context)
    g_assert_cmpuint (counts.context, >, 0);
  else
    g_assert_cmpuint (counts.context, ==, 0);
  g_assert_cmpuint (counts.refresh, ==, sw.pull ? 1 : 0);
  /* The probe reads the swipe offset from the registered bins, not the tree: a bin the demo builds
   * without registering it is a swipe the measurement never sees. */
  g_assert_cmpuint (registered, ==, counts.swipe);
  g_assert_cmpuint (priel_demo_window_get_n_messages (window), ==, sw.long_list ? 1000 : 12);
}

static void
test_preset (gconstpointer data)
{
  int         preset = GPOINTER_TO_INT (data);
  const char *states[] = { NULL, "pushed", "open" };

  for (guint s = 0; s < G_N_ELEMENTS (states); s++) {
    PrielDemoWindow  *window = priel_demo_window_new (NULL, preset, states[s]);
    PrielDemoSwitches base, sw;
    g_autofree char  *what = g_strdup_printf ("preset %d %s", preset, states[s] ? states[s] : "rest");

    gtk_window_present (GTK_WINDOW (window));
    check (window, what);
    if (s == 0) {
      priel_demo_window_get_switches (window, &base);
      for (guint i = 0; i < 5; i++) {
        sw = base;
        switch (i) {
        case 0:
          sw.swipe = !sw.swipe;
          break;
        case 1:
          sw.pull = !sw.pull;
          break;
        case 2:
          sw.context = !sw.context;
          break;
        case 3:
          sw.long_list = !sw.long_list;
          break;
        default:
          sw.mouse_drag = !sw.mouse_drag;
          break;
        }
        priel_demo_window_set_switches (window, &sw);
        check (window, "flipped");
        priel_demo_window_set_switches (window, &base);
        check (window, "flipped back");
      }
    }
    gtk_window_destroy (GTK_WINDOW (window));
    spin (100);
  }
}

/* The demo runs uninstalled on a phone, so its icons come from the gresource: GtkApplication adds
 * <resource-base>/icons to the theme, which the test does by hand. */
static void
test_icon_without_install (void)
{
  GtkIconTheme *theme = gtk_icon_theme_get_for_display (gdk_display_get_default ());

  gtk_icon_theme_add_resource_path (theme, "/eu/jumplink/PrielDemo/icons");
  g_assert_true (gtk_icon_theme_has_icon (theme, "eu.jumplink.PrielDemo"));
  g_assert_true (gtk_icon_theme_has_icon (theme, "eu.jumplink.PrielDemo-symbolic"));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  for (int n = 0; n <= 6; n++) {
    g_autofree char *path = g_strdup_printf ("/demo/presets/%d", n);

    g_test_add_data_func (path, GINT_TO_POINTER (n), test_preset);
  }
  g_test_add_func ("/demo/icon/without-install", test_icon_without_install);
  return g_test_run ();
}
