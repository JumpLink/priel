/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-haptics.h"

#include "priel-adwaita-preset.h"

static EbbHaptics *haptics;
static guint       counts[EBB_HAPTIC_N_EVENTS];

void
demo_haptics_fire (EbbHapticEvent event)
{
  g_return_if_fail (event >= 0 && event < EBB_HAPTIC_N_EVENTS);

  counts[event]++;
  if (!haptics) {
    GApplication *app = g_application_get_default ();
    const char   *id = app ? g_application_get_application_id (app) : NULL;

    haptics = ebb_haptics_new (id ? id : "eu.jumplink.Priel", priel_adwaita_haptic_names (), NULL);
  }
  ebb_haptics_fire (haptics, event);
}

guint
demo_haptics_get_count (EbbHapticEvent event)
{
  g_return_val_if_fail (event >= 0 && event < EBB_HAPTIC_N_EVENTS, 0);

  return counts[event];
}

gboolean
demo_haptics_is_touch (GtkGesture *gesture)
{
  GdkDevice *device = gtk_gesture_get_device (gesture);

  return device && gdk_device_get_source (device) == GDK_SOURCE_TOUCHSCREEN;
}

/* How long after the lift a flip still counts as the finger's: the row activates on the release, a
 * scroll view or a list between may hand it over a frame or two later. */
#define WATCH_GRACE_MS 250

typedef struct
{
  gboolean touched;
  guint    timeout_id;
} Watch;

static void
watch_free (Watch *watch)
{
  g_clear_handle_id (&watch->timeout_id, g_source_remove);
  g_free (watch);
}

static gboolean
watch_clear (gpointer data)
{
  Watch *watch = data;

  watch->touched = FALSE;
  watch->timeout_id = 0;

  return G_SOURCE_REMOVE;
}

/* A legacy controller sees the touch whoever claims it. A touch that scrolls flips nothing, so it
 * leaves nothing behind. */
static gboolean
watch_event_cb (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
                GdkEvent                            *event,
                Watch                               *watch)
{
  switch (gdk_event_get_event_type (event)) {
  case GDK_TOUCH_BEGIN:
    g_clear_handle_id (&watch->timeout_id, g_source_remove);
    watch->touched = TRUE;
    break;
  case GDK_TOUCH_END:
  case GDK_TOUCH_CANCEL:
    if (watch->touched && !watch->timeout_id)
      watch->timeout_id = g_timeout_add (WATCH_GRACE_MS, watch_clear, watch);
    break;
  default:
    break;
  }

  return GDK_EVENT_PROPAGATE;
}

static void
watch_active_cb (AdwSwitchRow *row G_GNUC_UNUSED,
                 GParamSpec *pspec G_GNUC_UNUSED,
                 Watch            *watch)
{
  if (!watch->touched)
    return;
  watch->touched = FALSE;
  demo_haptics_fire (EBB_HAPTIC_SELECTION);
}

void
demo_haptics_watch_switch (AdwSwitchRow *row)
{
  GtkEventController *legacy = gtk_event_controller_legacy_new ();
  Watch              *watch = g_new0 (Watch, 1);

  gtk_event_controller_set_propagation_phase (legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (legacy, "event", G_CALLBACK (watch_event_cb), watch);
  g_object_set_data_full (G_OBJECT (row), "demo-haptics-watch", watch, (GDestroyNotify) watch_free);
  gtk_widget_add_controller (GTK_WIDGET (row), legacy);
  g_signal_connect (row, "notify::active", G_CALLBACK (watch_active_cb), watch);
}
