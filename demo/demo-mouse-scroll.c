/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-mouse-scroll.h"

#include <math.h>

#define DATA_KEY "demo-mouse-scroll"

/* The coast copies the model of GTK's gtk/gtkkineticscrolling.c in its deceleration phase:
 * position(t) = x0 + v0 / f * (1 - exp (-f t)), velocity(t) = v0 * exp (-f t), f = 4
 * (DECELERATION_FRICTION), stopped below 1 px/s. GTK's overshoot and bounce phase is left out: the
 * list stops hard at its ends. */
#define FRICTION 4.0
#define STOP_VELOCITY 1.0

/* A release after the pointer rested this long starts no coast. */
#define REST_US 100000
#define SAMPLES 8

typedef struct
{
  gint64 time;
  double value;
} Sample;

typedef struct
{
  GtkScrolledWindow  *scrolled;
  GtkEventController *drag;
  GtkAdjustment      *adjustment;
  double              start_value;
  gboolean            claimed;
  Sample              samples[SAMPLES];
  guint               n_samples;
  guint               tick_id;
  gint64              fling_start;
  double              fling_x0;
  double              fling_v0;
} MouseScroll;

static void
stop_fling (MouseScroll *s)
{
  if (s->tick_id) {
    gtk_widget_remove_tick_callback (GTK_WIDGET (s->scrolled), s->tick_id);
    s->tick_id = 0;
  }
}

static void
push_sample (MouseScroll *s,
             double       value)
{
  if (s->n_samples == SAMPLES) {
    memmove (s->samples, s->samples + 1, (SAMPLES - 1) * sizeof (Sample));
    s->n_samples--;
  }
  s->samples[s->n_samples].time = g_get_monotonic_time ();
  s->samples[s->n_samples].value = value;
  s->n_samples++;
}

static void
set_clamped (MouseScroll *s,
             double       value)
{
  double lower = gtk_adjustment_get_lower (s->adjustment);
  double upper = gtk_adjustment_get_upper (s->adjustment) - gtk_adjustment_get_page_size (s->adjustment);

  gtk_adjustment_set_value (s->adjustment, CLAMP (value, lower, MAX (lower, upper)));
}

static gboolean
fling_tick (GtkWidget *widget G_GNUC_UNUSED,
            GdkFrameClock    *clock,
            gpointer          data)
{
  MouseScroll *s = data;
  double       t = (gdk_frame_clock_get_frame_time (clock) - s->fling_start) / 1e6;
  double       decay = exp (-FRICTION * t);
  double       position = s->fling_x0 + s->fling_v0 / FRICTION * (1 - decay);
  double       lower = gtk_adjustment_get_lower (s->adjustment);
  double       upper = gtk_adjustment_get_upper (s->adjustment) - gtk_adjustment_get_page_size (s->adjustment);

  set_clamped (s, position);
  if (fabs (s->fling_v0 * decay) < STOP_VELOCITY || position <= lower || position >= upper) {
    s->tick_id = 0;
    return G_SOURCE_REMOVE;
  }
  return G_SOURCE_CONTINUE;
}

static void
start_fling (MouseScroll *s)
{
  Sample  *last, *first;
  gboolean reduced = FALSE;
  double   seconds;

  g_object_get (gtk_widget_get_settings (GTK_WIDGET (s->scrolled)), "gtk-interface-reduced-motion", &reduced, NULL);
  if (reduced || s->n_samples < 2)
    return;

  last = &s->samples[s->n_samples - 1];
  if (g_get_monotonic_time () - last->time > REST_US)
    return;

  first = last;
  while (first > s->samples && last->time - (first - 1)->time <= REST_US)
    first--;
  seconds = (last->time - first->time) / 1e6;
  if (seconds <= 0)
    return;

  s->fling_v0 = (last->value - first->value) / seconds;
  if (fabs (s->fling_v0) < STOP_VELOCITY)
    return;
  s->fling_x0 = gtk_adjustment_get_value (s->adjustment);
  s->fling_start = gdk_frame_clock_get_frame_time (gtk_widget_get_frame_clock (GTK_WIDGET (s->scrolled)));
  s->tick_id = gtk_widget_add_tick_callback (GTK_WIDGET (s->scrolled), fling_tick, s, NULL);
}

static void
drag_begin_cb (GtkGestureDrag *gesture,
               double x        G_GNUC_UNUSED,
               double y        G_GNUC_UNUSED,
               MouseScroll    *s)
{
  GdkDevice *device = gtk_event_controller_get_current_event_device (GTK_EVENT_CONTROLLER (gesture));

  s->claimed = FALSE;
  /* A finger scrolls through GTK's own touch drag and keeps the real feel. */
  if (device && gdk_device_get_source (device) == GDK_SOURCE_TOUCHSCREEN) {
    gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_DENIED);
    return;
  }

  stop_fling (s);
  s->n_samples = 0;
  s->start_value = gtk_adjustment_get_value (s->adjustment);
}

static void
drag_update_cb (GtkGestureDrag *gesture,
                double          dx,
                double          dy,
                MouseScroll    *s)
{
  if (!s->claimed) {
    int threshold = 0;

    g_object_get (gtk_widget_get_settings (GTK_WIDGET (s->scrolled)), "gtk-dnd-drag-threshold", &threshold, NULL);
    if (hypot (dx, dy) < threshold)
      return;

    /* A mostly horizontal drag is the row swipe's. */
    if (fabs (dy) < fabs (dx)) {
      gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_DENIED);
      return;
    }

    /* Claiming cancels the click of the list item, so the release opens nothing. */
    gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_CLAIMED);
    s->claimed = TRUE;
  }

  set_clamped (s, s->start_value - dy);
  push_sample (s, gtk_adjustment_get_value (s->adjustment));
}

static void
drag_end_cb (GtkGestureDrag *gesture G_GNUC_UNUSED,
             double dx               G_GNUC_UNUSED,
             double dy               G_GNUC_UNUSED,
             MouseScroll            *s)
{
  if (s->claimed)
    start_fling (s);
  s->claimed = FALSE;
}

void
demo_mouse_scroll_set_enabled (GtkScrolledWindow *scrolled,
                               gboolean           enabled)
{
  MouseScroll *s = g_object_get_data (G_OBJECT (scrolled), DATA_KEY);

  g_return_if_fail (GTK_IS_SCROLLED_WINDOW (scrolled));

  if (!!s == !!enabled)
    return;

  if (!enabled) {
    stop_fling (s);
    gtk_widget_remove_controller (GTK_WIDGET (scrolled), s->drag);
    g_object_set_data (G_OBJECT (scrolled), DATA_KEY, NULL);
    return;
  }

  s = g_new0 (MouseScroll, 1);
  s->scrolled = scrolled;
  s->adjustment = gtk_scrolled_window_get_vadjustment (scrolled);
  s->drag = GTK_EVENT_CONTROLLER (gtk_gesture_drag_new ());
  gtk_gesture_single_set_button (GTK_GESTURE_SINGLE (s->drag), GDK_BUTTON_PRIMARY);
  /* Bubble, so the row swipe below claims its horizontal drag first; the refresh view's capture
   * gesture above has claimed a downward pull at the top before this one gets to decide. */
  gtk_event_controller_set_propagation_phase (s->drag, GTK_PHASE_BUBBLE);
  g_signal_connect (s->drag, "drag-begin", G_CALLBACK (drag_begin_cb), s);
  g_signal_connect (s->drag, "drag-update", G_CALLBACK (drag_update_cb), s);
  g_signal_connect (s->drag, "drag-end", G_CALLBACK (drag_end_cb), s);
  gtk_widget_add_controller (GTK_WIDGET (scrolled), s->drag);
  g_object_set_data_full (G_OBJECT (scrolled), DATA_KEY, s, g_free);
}
