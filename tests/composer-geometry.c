/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The geometry table of docs/design/composer.md, measured at 100 % and 200 % text. */

#include <adwaita.h>
#include <priel.h>

#include "priel-composer-bar-private.h"
#include "priel-message-entry-private.h"
#include "priel-test-log.h"

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (1000);
  }
}

static void
measure_at (int dpi,
            int line,
            int floor_height,
            int cap,
            int bar_one)
{
  GtkWidget         *window = gtk_window_new ();
  GtkWidget         *widget = priel_composer_bar_new ();
  PrielComposerBar  *bar = PRIEL_COMPOSER_BAR (widget);
  PrielMessageEntry *entry = priel_composer_bar_get_entry (bar);
  GtkWidget         *button = priel_composer_bar_get_button (bar);
  int                h, w;

  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", dpi, NULL);
  gtk_widget_set_valign (widget, GTK_ALIGN_END);
  gtk_window_set_default_size (GTK_WINDOW (window), 360, 400);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (400);

  g_assert_cmpint (priel_message_entry_get_line_height (entry), ==, line);
  g_assert_cmpint (gtk_widget_get_height (GTK_WIDGET (entry)), ==, floor_height);
  gtk_widget_measure (widget, GTK_ORIENTATION_VERTICAL, -1, &h, NULL, NULL, NULL);
  g_assert_cmpint (h, ==, bar_one);
  gtk_widget_measure (button, GTK_ORIENTATION_VERTICAL, -1, &h, NULL, NULL, NULL);
  gtk_widget_measure (button, GTK_ORIENTATION_HORIZONTAL, -1, &w, NULL, NULL, NULL);
  g_assert_cmpint (h, ==, 34);
  g_assert_cmpint (w, ==, 34);

  priel_message_entry_set_text (entry, "1\n2\n3\n4\n5\n6\n7\n8");
  spin (400);
  g_assert_cmpint (gtk_widget_get_height (GTK_WIDGET (entry)), ==, cap);

  priel_message_entry_set_text (entry, "1\n2\n3");
  spin (400);
  g_assert_cmpint (gtk_widget_get_height (GTK_WIDGET (entry)), ==, 3 * line + 2 * priel_message_entry_get_inset (entry));

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", -1, NULL);
}

static void
test_100 (void)
{
  measure_at (96 * 1024, 18, 34, 106, 46);
}

static void
test_200 (void)
{
  measure_at (2 * 96 * 1024, 35, 47, 187, 59);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/composer-geometry/100", test_100);
  g_test_add_func ("/composer-geometry/200", test_200);
  return g_test_run ();
}
