/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielFilterChip and assistive technology (docs/design/filter-chip.md, "Accessibility"): the
 * roles, the toggle's name and state, the remove button's name, the Delete shortcut. */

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
test_roles_and_names (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Assigned to me");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  GtkWidget       *toggle = priel_filter_chip_get_toggle (chip);
  GtkWidget       *button = priel_filter_chip_get_remove_button (chip);
  g_autofree char *error = NULL;

  priel_filter_chip_set_removable (chip, TRUE);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (chip)), ==, GTK_ACCESSIBLE_ROLE_GENERIC);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (toggle)), ==, GTK_ACCESSIBLE_ROLE_TOGGLE_BUTTON);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (button)), ==, GTK_ACCESSIBLE_ROLE_BUTTON);

  /* The toggle is named by its label; the state is GTK's pressed. */
  g_assert_true (gtk_test_accessible_has_relation (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_RELATION_LABELLED_BY));
  g_assert_true (gtk_test_accessible_has_state (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_STATE_PRESSED));
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (priel_filter_chip_get_label_widget (chip))), ==,
                   GTK_ACCESSIBLE_ROLE_LABEL);

  /* The remove button's name and tooltip carry the label, and follow it. */
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, "Remove “Assigned to me”");
  g_assert_null (error);
  g_assert_cmpstr (gtk_widget_get_tooltip_text (button), ==, "Remove “Assigned to me”");
  priel_filter_chip_set_label (chip, "Mine");
  g_free (error);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, "Remove “Mine”");
  g_assert_null (error);
  g_assert_cmpstr (gtk_widget_get_tooltip_text (button), ==, "Remove “Mine”");

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

static void
test_pressed_state (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Unread");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  GtkWidget       *toggle = priel_filter_chip_get_toggle (chip);
  g_autofree char *error = NULL;

  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  error = gtk_test_accessible_check_state (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_STATE_PRESSED, GTK_ACCESSIBLE_TRISTATE_FALSE);
  g_assert_null (error);
  priel_filter_chip_set_selected (chip, TRUE);
  g_free (error);
  error = gtk_test_accessible_check_state (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_STATE_PRESSED, GTK_ACCESSIBLE_TRISTATE_TRUE);
  g_assert_null (error);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

static void
test_delete_shortcut (void)
{
  GtkWidget       *window = gtk_window_new ();
  GtkWidget       *widget = priel_filter_chip_new ("Unread");
  PrielFilterChip *chip = PRIEL_FILTER_CHIP (widget);
  GtkWidget       *toggle = priel_filter_chip_get_toggle (chip);
  g_autofree char *error = NULL;

  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  g_assert_false (gtk_test_accessible_has_property (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS));
  priel_filter_chip_set_removable (chip, TRUE);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS, "Delete");
  g_assert_null (error);
  priel_filter_chip_set_removable (chip, FALSE);
  g_assert_false (gtk_test_accessible_has_property (GTK_ACCESSIBLE (toggle), GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS));

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

int
main (int   argc,
      char *argv[])
{
  g_setenv ("GTK_A11Y", "test", TRUE);
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-filter-chip/roles-and-names", test_roles_and_names);
  g_test_add_func ("/a11y-filter-chip/pressed", test_pressed_state);
  g_test_add_func ("/a11y-filter-chip/delete-shortcut", test_delete_shortcut);
  return g_test_run ();
}
