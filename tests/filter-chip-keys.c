/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielFilterChip: the toggle and remove keys of docs/design/filter-chip.md, "Keys", and what the
 * properties and the signal do. */

#include <adwaita.h>
#include <priel.h>

#include "priel-filter-chip-private.h"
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
on_removed (PrielFilterChip *chip G_GNUC_UNUSED,
            guint                *count)
{
  (*count)++;
}

static void
on_notify (GObject *object   G_GNUC_UNUSED,
           GParamSpec *pspec G_GNUC_UNUSED,
           guint            *count)
{
  (*count)++;
}

static gboolean
press (PrielFilterChip *chip,
       guint            keyval)
{
  gboolean handled = FALSE;

  g_signal_emit_by_name (priel_filter_chip_get_key_controller (chip), "key-pressed", keyval, 0, 0, &handled);
  return handled;
}

static void
test_delete_keys (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Unread");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  const guint      keys[] = { GDK_KEY_Delete, GDK_KEY_KP_Delete, GDK_KEY_BackSpace };
  guint            removed = 0;

  g_signal_connect (chip, "removed", G_CALLBACK (on_removed), &removed);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  /* A plain chip passes the keys on. */
  for (guint i = 0; i < G_N_ELEMENTS (keys); i++)
    g_assert_false (press (chip, keys[i]));
  g_assert_cmpuint (removed, ==, 0);

  priel_filter_chip_set_removable (chip, TRUE);
  for (guint i = 0; i < G_N_ELEMENTS (keys); i++) {
    g_assert_true (press (chip, keys[i]));
    g_assert_cmpuint (removed, ==, i + 1);
  }
  g_assert_false (press (chip, GDK_KEY_space));
  g_assert_false (press (chip, GDK_KEY_Escape));
  g_assert_cmpuint (removed, ==, 3);

  /* The chip stays: removal is a request. */
  g_assert_true (gtk_widget_get_parent (widget) == window);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

static void
test_toggle_keys (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Unread");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  GtkWidget       *toggle = priel_filter_chip_get_toggle (chip);
  guint            notified = 0;

  g_signal_connect (chip, "notify::selected", G_CALLBACK (on_notify), &notified);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  /* The chip's one focus stop is the toggle. */
  g_assert_true (gtk_widget_grab_focus (widget));
  g_assert_true (gtk_window_get_focus (GTK_WINDOW (window)) == toggle);

  /* Space and Enter are the stock button's activation. */
  g_signal_emit_by_name (toggle, "clicked");
  g_assert_true (priel_filter_chip_get_selected (chip));
  g_assert_cmpuint (notified, ==, 1);
  g_signal_emit_by_name (toggle, "clicked");
  g_assert_false (priel_filter_chip_get_selected (chip));
  g_assert_cmpuint (notified, ==, 2);

  /* From code too, once per change. */
  priel_filter_chip_set_selected (chip, TRUE);
  priel_filter_chip_set_selected (chip, TRUE);
  g_assert_cmpuint (notified, ==, 3);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

static void
test_remove_button (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Assigned to me");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  GtkWidget       *button = priel_filter_chip_get_remove_button (chip);
  guint            removed = 0;

  g_signal_connect (chip, "removed", G_CALLBACK (on_removed), &removed);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  g_assert_false (gtk_widget_get_visible (button));
  priel_filter_chip_set_removable (chip, TRUE);
  g_assert_true (gtk_widget_get_visible (button));
  spin (100);

  /* It takes no keyboard focus: Tab walks chip by chip. */
  g_assert_false (gtk_widget_get_can_focus (button));
  g_assert_false (gtk_widget_grab_focus (button));

  g_signal_emit_by_name (button, "clicked");
  g_assert_cmpuint (removed, ==, 1);
  g_assert_false (priel_filter_chip_get_selected (chip));

  /* The setters never emit it. */
  priel_filter_chip_set_removable (chip, FALSE);
  priel_filter_chip_set_removable (chip, TRUE);
  priel_filter_chip_set_label (chip, "Mine");
  g_assert_cmpuint (removed, ==, 1);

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
  g_test_add_func ("/filter-chip-keys/delete", test_delete_keys);
  g_test_add_func ("/filter-chip-keys/toggle", test_toggle_keys);
  g_test_add_func ("/filter-chip-keys/remove-button", test_remove_button);
  return g_test_run ();
}
