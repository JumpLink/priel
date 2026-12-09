/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* priel_text_guard_attach: attaching twice is harmless, the label stays selectable at rest, and
 * a long press selects the whole text once the sequence ends (never inside the handler). */

#include <gtk/gtk.h>
#include <priel.h>

#include "priel-test-log.h"

static GtkGesture *
long_press_of (GtkWidget *label)
{
  GListModel *controllers = gtk_widget_observe_controllers (label);
  GtkGesture *found = NULL;

  for (guint i = 0; i < g_list_model_get_n_items (controllers); i++) {
    GtkEventController *c = g_list_model_get_item (controllers, i);

    if (GTK_IS_GESTURE_LONG_PRESS (c))
      found = GTK_GESTURE (c);
    g_object_unref (c);
  }
  g_object_unref (controllers);
  return found;
}

/* Presentation is asynchronous and the guard reveals only on a mapped label, so wait on the
 * conditions with a deadline instead of a fixed number of iterations. */
static gboolean
wait_mapped (GtkWidget *label)
{
  gint64 deadline = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;

  while (!gtk_widget_get_mapped (label) && g_get_monotonic_time () < deadline)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
  return gtk_widget_get_mapped (label);
}

static gboolean
wait_selected (GtkLabel *label)
{
  gint64 deadline = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;
  int    start, end;

  while (!gtk_label_get_selection_bounds (label, &start, &end) &&
         g_get_monotonic_time () < deadline)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
  return gtk_label_get_selection_bounds (label, &start, &end);
}

static void
test_attach (void)
{
  GtkWidget  *label = gtk_label_new ("Hello selectable world");
  GtkWidget  *window = gtk_window_new ();
  GtkGesture *press;
  int         start = 0, end = 0;

  gtk_label_set_selectable (GTK_LABEL (label), TRUE);
  gtk_window_set_child (GTK_WINDOW (window), label);
  gtk_window_present (GTK_WINDOW (window));
  g_assert_true (wait_mapped (label));

  priel_text_guard_attach (GTK_LABEL (label));
  priel_text_guard_attach (GTK_LABEL (label));
  g_assert_true (gtk_label_get_selectable (GTK_LABEL (label)));

  press = long_press_of (label);
  g_assert_nonnull (press);
  g_assert_true (gtk_gesture_single_get_touch_only (GTK_GESTURE_SINGLE (press)));

  /* a focused selectable label starts with its text selected; clear that first */
  gtk_label_select_region (GTK_LABEL (label), 0, 0);
  g_assert_false (gtk_label_get_selection_bounds (GTK_LABEL (label), &start, &end));

  g_signal_emit_by_name (press, "pressed", 1.0, 1.0);
  g_signal_emit_by_name (press, "end", NULL);
  g_assert_false (gtk_label_get_selection_bounds (GTK_LABEL (label), &start, &end));
  g_assert_true (wait_selected (GTK_LABEL (label)));
  g_assert_true (gtk_label_get_selection_bounds (GTK_LABEL (label), &start, &end));
  g_assert_cmpint (start, ==, 0);
  g_assert_cmpint (end, ==, 22);

  gtk_window_destroy (GTK_WINDOW (window));
}

int
main (int argc, char **argv)
{
  gtk_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  g_test_add_func ("/text-guard/attach", test_attach);
  return g_test_run ();
}
