/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-long-press-private.h"

/* GtkGestureLongPress is enough: it reads gtk-long-press-time at every press, unscaled, cancels
 * on the drag threshold and on a second touch, and is denied when another gesture claims. What it
 * lacks is the unmap, the haptic, the one-per-touch rule and the consumed flag. */

struct _EbbLongPress
{
  GObject parent_instance;

  GtkWidget          *widget;
  GtkGesture         *gesture;
  GtkEventController *legacy;
  EbbHaptics         *haptics;
  gboolean            pending;
  gboolean            fired;
  gboolean            consumed;
  guint               haptic_count;
};

G_DEFINE_FINAL_TYPE (EbbLongPress, ebb_long_press, G_TYPE_OBJECT)

enum {
  SIGNAL_ACTIVATED,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

void
ebb_long_press_feed_begin (EbbLongPress *self)
{
  self->pending = TRUE;
  self->fired = FALSE;
  self->consumed = FALSE;
}

void
ebb_long_press_feed_pressed (EbbLongPress *self)
{
  if (!self->pending || self->fired)
    return;

  self->fired = TRUE;
  self->pending = FALSE;
  self->consumed = TRUE;

  if (self->gesture)
    gtk_gesture_set_state (self->gesture, GTK_EVENT_SEQUENCE_CLAIMED);

  if (self->haptics) {
    self->haptic_count++;
    ebb_haptics_fire (self->haptics, EBB_HAPTIC_LONG_PRESS);
  }
  g_signal_emit (self, signals[SIGNAL_ACTIVATED], 0);
}

void
ebb_long_press_feed_cancelled (EbbLongPress *self)
{
  self->pending = FALSE;
}

gboolean
ebb_long_press_is_pending (EbbLongPress *self)
{
  return self->pending;
}

guint
ebb_long_press_get_haptic_count (EbbLongPress *self)
{
  return self->haptic_count;
}

gboolean
ebb_long_press_get_consumed (EbbLongPress *self)
{
  g_return_val_if_fail (EBB_IS_LONG_PRESS (self), FALSE);
  return self->consumed;
}

static void
begin_cb (GtkGesture *gesture G_GNUC_UNUSED,
          GdkEventSequence *s G_GNUC_UNUSED,
          EbbLongPress       *self)
{
  ebb_long_press_feed_begin (self);
}

static void
pressed_cb (GtkGestureLongPress *g G_GNUC_UNUSED,
            double x               G_GNUC_UNUSED,
            double y               G_GNUC_UNUSED,
            EbbLongPress          *self)
{
  ebb_long_press_feed_pressed (self);
}

static void
cancelled_cb (GtkGestureLongPress *g G_GNUC_UNUSED,
              EbbLongPress          *self)
{
  ebb_long_press_feed_cancelled (self);
}

/* Our gesture sees no begin when another one claims the touch in the capture phase, so the flag
 * is also cleared by the next press itself, whoever gets it. */
static gboolean
press_seen_cb (GtkEventControllerLegacy *c G_GNUC_UNUSED,
               GdkEvent                   *event,
               EbbLongPress               *self)
{
  GdkEventType type = gdk_event_get_event_type (event);

  if (type == GDK_TOUCH_BEGIN || type == GDK_BUTTON_PRESS)
    self->consumed = FALSE;
  return GDK_EVENT_PROPAGATE;
}

static void
unmap_cb (GtkWidget *widget G_GNUC_UNUSED,
          EbbLongPress     *self)
{
  /* The widget left the screen while a finger rested on it: nothing fires. */
  if (self->gesture)
    gtk_event_controller_reset (GTK_EVENT_CONTROLLER (self->gesture));
  ebb_long_press_feed_cancelled (self);
}

static void
widget_gone_cb (gpointer       data,
                GObject *where G_GNUC_UNUSED)
{
  EbbLongPress *self = data;

  self->widget = NULL;
  g_clear_object (&self->gesture);
  g_clear_object (&self->legacy);
  self->pending = FALSE;
}

static void
ebb_long_press_dispose (GObject *object)
{
  EbbLongPress *self = EBB_LONG_PRESS (object);

  if (self->widget) {
    g_signal_handlers_disconnect_by_data (self->widget, self);
    if (self->gesture)
      gtk_widget_remove_controller (self->widget, GTK_EVENT_CONTROLLER (self->gesture));
    if (self->legacy)
      gtk_widget_remove_controller (self->widget, self->legacy);
    g_object_weak_unref (G_OBJECT (self->widget), widget_gone_cb, self);
    self->widget = NULL;
  }
  if (self->gesture)
    g_signal_handlers_disconnect_by_data (self->gesture, self);
  if (self->legacy)
    g_signal_handlers_disconnect_by_data (self->legacy, self);
  g_clear_object (&self->gesture);
  g_clear_object (&self->legacy);
  self->haptics = NULL;
  self->pending = FALSE;

  G_OBJECT_CLASS (ebb_long_press_parent_class)->dispose (object);
}

static void
ebb_long_press_class_init (EbbLongPressClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = ebb_long_press_dispose;

  signals[SIGNAL_ACTIVATED] = g_signal_new ("activated", EBB_TYPE_LONG_PRESS, G_SIGNAL_RUN_LAST, 0,
                                            NULL, NULL, NULL, G_TYPE_NONE, 0);
}

static void
ebb_long_press_init (EbbLongPress *self G_GNUC_UNUSED)
{
}

EbbLongPress *
ebb_long_press_new (GtkWidget  *widget,
                    EbbHaptics *haptics)
{
  EbbLongPress *self = g_object_new (EBB_TYPE_LONG_PRESS, NULL);

  self->haptics = haptics;
  if (!widget)
    return self;

  self->widget = widget;
  g_object_weak_ref (G_OBJECT (widget), widget_gone_cb, self);

  self->gesture = gtk_gesture_long_press_new ();
  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (self->gesture), TRUE);
  gtk_event_controller_set_propagation_phase (GTK_EVENT_CONTROLLER (self->gesture), GTK_PHASE_BUBBLE);
  g_signal_connect (self->gesture, "begin", G_CALLBACK (begin_cb), self);
  g_signal_connect (self->gesture, "pressed", G_CALLBACK (pressed_cb), self);
  g_signal_connect (self->gesture, "cancelled", G_CALLBACK (cancelled_cb), self);
  gtk_widget_add_controller (widget, GTK_EVENT_CONTROLLER (g_object_ref (self->gesture)));
  self->legacy = gtk_event_controller_legacy_new ();
  gtk_event_controller_set_propagation_phase (self->legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (self->legacy, "event", G_CALLBACK (press_seen_cb), self);
  gtk_widget_add_controller (widget, g_object_ref (self->legacy));
  g_signal_connect (widget, "unmap", G_CALLBACK (unmap_cb), self);

  return self;
}
