/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-haptics.h"

#define FEEDBACK_NAME "org.sigxcpu.Feedback"
#define FEEDBACK_PATH "/org/sigxcpu/Feedback"
#define FEEDBACK_IFACE "org.sigxcpu.Feedback"

struct _EbbHaptics
{
  char            *app_id;
  char            *names[EBB_HAPTIC_N_EVENTS];
  GDBusConnection *bus;
};

EbbHaptics *
ebb_haptics_new (const char        *app_id,
                 const char *const *names,
                 GDBusConnection   *bus)
{
  EbbHaptics *self = g_new0 (EbbHaptics, 1);

  self->app_id = g_strdup (app_id);
  for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++)
    self->names[i] = g_strdup (names ? names[i] : NULL);

  if (bus)
    self->bus = g_object_ref (bus);
  else {
    /* No session bus is a normal case (a build sandbox, a test): stay silent. */
    GError *error = NULL;

    self->bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, &error);
    g_clear_error (&error);
  }

  return self;
}

static void
fired (GObject           *source,
       GAsyncResult      *result,
       gpointer user_data G_GNUC_UNUSED)
{
  GError   *error = NULL;
  GVariant *reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), result, &error);

  /* feedbackd absent or unwilling is not our problem. */
  g_clear_pointer (&reply, g_variant_unref);
  g_clear_error (&error);
}

void
ebb_haptics_fire (EbbHaptics    *self,
                  EbbHapticEvent event)
{
  GVariantBuilder hints;

  g_return_if_fail (self != NULL);
  g_return_if_fail ((int) event >= 0 && (int) event < EBB_HAPTIC_N_EVENTS);

  if (!self->bus || g_dbus_connection_is_closed (self->bus) || !self->names[event])
    return;

  g_variant_builder_init (&hints, G_VARIANT_TYPE ("a{sv}"));
  g_dbus_connection_call (self->bus,
                          FEEDBACK_NAME,
                          FEEDBACK_PATH,
                          FEEDBACK_IFACE,
                          "TriggerFeedback",
                          g_variant_new ("(ssa{sv}i)", self->app_id, self->names[event], &hints, -1),
                          NULL,
                          G_DBUS_CALL_FLAGS_NO_AUTO_START,
                          -1,
                          NULL,
                          fired,
                          NULL);
}

void
ebb_haptics_free (EbbHaptics *self)
{
  if (!self)
    return;

  for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++)
    g_free (self->names[i]);
  g_free (self->app_id);
  g_clear_object (&self->bus);
  g_free (self);
}
