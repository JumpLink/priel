/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-text-guard.h"

#include "ebb-text-guard.h"

/**
 * priel_text_guard_attach:
 * @label: a selectable [class@Gtk.Label]
 *
 * Lets a finger scroll over selectable text instead of selecting it.
 *
 * A selectable `GtkLabel` claims a touch on the press, so a thread of selectable bubbles cannot
 * be scrolled with a finger that lands on a word. While a touch is down on @label, its
 * `selectable` property is switched off, so the sequence goes to the scroll view. A mouse, a
 * touchpad and the keyboard are untouched.
 *
 * Selection on touch is an explicit gesture: a long press on the label selects its whole text
 * and opens the label's own menu ("Select all", "Copy"), once the finger is lifted.
 *
 * The guard lives as long as @label; calling this twice on one label does nothing the second
 * time. Where there is no touch, it has no effect.
 */

typedef struct
{
  EbbTextGuard *guard;
  gboolean      pending;
} State;

static void
state_free (State *state)
{
  ebb_text_guard_free (state->guard);
  g_free (state);
}

static gboolean
reveal_cb (gpointer data)
{
  GWeakRef  *ref = data;
  GtkWidget *label = g_weak_ref_get (ref);
  State     *state = label ? g_object_get_data (G_OBJECT (label), "priel-text-guard") : NULL;

  if (state && gtk_widget_get_mapped (label)) {
    ebb_text_guard_select_all (state->guard);
    gtk_widget_activate_action (label, "menu.popup", NULL);
  }
  g_clear_object (&label);
  g_weak_ref_clear (ref);
  g_free (ref);
  return G_SOURCE_REMOVE;
}

static void
long_pressed_cb (GtkGestureLongPress *gesture G_GNUC_UNUSED,
                 double x                     G_GNUC_UNUSED,
                 double y                     G_GNUC_UNUSED,
                 State                       *state)
{
  state->pending = TRUE;
}

/* The press is still down while the long press fires, and the guard has `selectable` off until
 * the lift: the selection and the menu wait for the sequence to end, outside the handler. */
static void
sequence_end_cb (GtkGesture       *gesture,
                 gpointer sequence G_GNUC_UNUSED,
                 State            *state)
{
  GWeakRef *ref;

  if (!state->pending)
    return;
  state->pending = FALSE;
  ref = g_new0 (GWeakRef, 1);
  g_weak_ref_init (ref, gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (gesture)));
  g_idle_add (reveal_cb, ref);
}

void
priel_text_guard_attach (GtkLabel *label)
{
  State      *state;
  GtkGesture *press;

  g_return_if_fail (GTK_IS_LABEL (label));
  if (g_object_get_data (G_OBJECT (label), "priel-text-guard"))
    return;

  state = g_new0 (State, 1);
  state->guard = ebb_text_guard_new (label);
  g_object_set_data_full (G_OBJECT (label), "priel-text-guard", state, (GDestroyNotify) state_free);

  press = gtk_gesture_long_press_new ();
  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (press), TRUE);
  g_signal_connect (press, "pressed", G_CALLBACK (long_pressed_cb), state);
  g_signal_connect (press, "end", G_CALLBACK (sequence_end_cb), state);
  gtk_widget_add_controller (GTK_WIDGET (label), GTK_EVENT_CONTROLLER (press));
}
