/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The geometry table of docs/design/filter-chip.md, measured at 100 % and 200 % text, and in RTL. */

#include <adwaita.h>
#include <priel.h>

#include "priel-filter-chip-private.h"
#include "priel-test-log.h"

typedef struct
{
  int height;
  int unread;
  int assigned;
  int min_plain;
  int min_removable;
} Expected;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (1000);
  }
}

static int
natural_width (GtkWidget *widget)
{
  int nat;

  gtk_widget_measure (widget, GTK_ORIENTATION_HORIZONTAL, -1, NULL, &nat, NULL, NULL);
  return nat;
}

static int
minimum_width (GtkWidget *widget)
{
  int min;

  gtk_widget_measure (widget, GTK_ORIENTATION_HORIZONTAL, -1, &min, NULL, NULL, NULL);
  return min;
}

static GtkWidget *
make_chip (GtkWidget  *box,
           const char *label,
           gboolean    removable)
{
  GtkWidget *chip = priel_filter_chip_new (label);

  priel_filter_chip_set_removable (PRIEL_FILTER_CHIP (chip), removable);
  gtk_widget_set_halign (chip, GTK_ALIGN_START);
  gtk_box_append (GTK_BOX (box), chip);
  return chip;
}

static void
measure_at (int             dpi,
            const Expected *expected,
            gboolean        rtl)
{
  GtkWidget      *window = gtk_window_new ();
  GtkWidget      *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  GtkWidget      *unread, *assigned, *plain, *removable, *button, *label;
  graphene_rect_t bounds;
  int             w, h;

  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", dpi, NULL);
  if (rtl)
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  unread = make_chip (box, "Unread", FALSE);
  assigned = make_chip (box, "Assigned to me", TRUE);
  plain = make_chip (box, "", FALSE);
  removable = make_chip (box, "", TRUE);
  gtk_window_set_default_size (GTK_WINDOW (window), 360, 400);
  gtk_window_set_child (GTK_WINDOW (window), box);
  gtk_window_present (GTK_WINDOW (window));
  spin (400);

  gtk_widget_measure (unread, GTK_ORIENTATION_VERTICAL, -1, &h, NULL, NULL, NULL);
  g_assert_cmpint (h, ==, expected->height);
  g_assert_cmpint (natural_width (unread), ==, expected->unread);
  g_assert_cmpint (natural_width (assigned), ==, expected->assigned);
  g_assert_cmpint (gtk_widget_get_height (unread), ==, expected->height);
  g_assert_cmpint (gtk_widget_get_width (assigned), ==, expected->assigned);

  /* The minimum is the padding and an ellipsis. */
  g_assert_cmpint (minimum_width (unread), <=, expected->min_plain);
  g_assert_cmpint (minimum_width (assigned), <=, expected->min_removable);

  /* The remove button: 34 x 34, centred, at the end edge. */
  button = priel_filter_chip_get_remove_button (PRIEL_FILTER_CHIP (assigned));
  w = gtk_widget_get_width (button);
  h = gtk_widget_get_height (button);
  g_assert_cmpint (w, ==, 34);
  g_assert_cmpint (h, ==, 34);
  g_assert_true (gtk_widget_compute_bounds (button, assigned, &bounds));
  g_assert_cmpint ((int) bounds.origin.y, ==, (expected->height - 34) / 2);
  label = priel_filter_chip_get_label_widget (PRIEL_FILTER_CHIP (assigned));
  if (rtl) {
    g_assert_cmpint ((int) bounds.origin.x, ==, 0);
    g_assert_true (gtk_widget_compute_bounds (label, assigned, &bounds));
    g_assert_cmpint ((int) bounds.origin.x, ==, 37);
  } else {
    g_assert_cmpint ((int) bounds.origin.x, ==, expected->assigned - 34);
    g_assert_true (gtk_widget_compute_bounds (label, assigned, &bounds));
    g_assert_cmpint ((int) bounds.origin.x, ==, 12);
  }

  /* An empty label: the padding alone. */
  g_assert_cmpint (minimum_width (plain), >=, 24);
  g_assert_cmpint (minimum_width (removable), >=, 12 + 37);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
  gtk_widget_set_default_direction (GTK_TEXT_DIR_LTR);
  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", -1, NULL);
}

static const Expected at_100 = { 34, 77, 160, 40, 65 };
static const Expected at_200 = { 46, 129, 271, 54, 79 };

static void
test_100 (void)
{
  measure_at (96 * 1024, &at_100, FALSE);
}

static void
test_200 (void)
{
  measure_at (2 * 96 * 1024, &at_200, FALSE);
}

static void
test_rtl (void)
{
  measure_at (96 * 1024, &at_100, TRUE);
}

static void
test_squeezed (void)
{
  GtkWidget *window = gtk_window_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *chip;

  chip = make_chip (box, "Everything the harbour office sent since the dredger left the old jetty", TRUE);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);
  gtk_window_set_default_size (GTK_WINDOW (window), 360, 200);
  gtk_window_set_child (GTK_WINDOW (window), box);
  gtk_window_present (GTK_WINDOW (window));
  spin (400);

  g_assert_cmpint (gtk_widget_get_width (chip), ==, 336);
  g_assert_cmpint (gtk_widget_get_height (chip), ==, 34);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/filter-chip-geometry/100", test_100);
  g_test_add_func ("/filter-chip-geometry/200", test_200);
  g_test_add_func ("/filter-chip-geometry/rtl", test_rtl);
  g_test_add_func ("/filter-chip-geometry/squeezed", test_squeezed);
  return g_test_run ();
}
