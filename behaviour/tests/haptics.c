/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <gio/gio.h>
#include <string.h>

#include "haptics-events.h"
#include "priel-adwaita-preset.h"

static const char *fake_xml =
    "<node><interface name='org.sigxcpu.Feedback'>"
    "<method name='TriggerFeedback'>"
    "<arg type='s' direction='in'/><arg type='s' direction='in'/>"
    "<arg type='a{sv}' direction='in'/><arg type='i' direction='in'/>"
    "<arg type='u' direction='out'/></method>"
    "</interface></node>";

typedef struct
{
  GTestDBus       *dbus;
  GDBusConnection *server;
  GPtrArray       *calls; /* "app/name" */
  guint            owner;
  gboolean         owned;
} Fixture;

static void
method_call (GDBusConnection *connection G_GNUC_UNUSED,
             const char *sender          G_GNUC_UNUSED,
             const char *path            G_GNUC_UNUSED,
             const char *iface           G_GNUC_UNUSED,
             const char *method          G_GNUC_UNUSED,
             GVariant                   *params,
             GDBusMethodInvocation      *invocation,
             gpointer                    user_data)
{
  Fixture    *f = user_data;
  const char *app, *name;

  g_variant_get (params, "(&s&sa{sv}i)", &app, &name, NULL, NULL);
  g_ptr_array_add (f->calls, g_strdup_printf ("%s/%s", app, name));
  g_dbus_method_invocation_return_value (invocation, g_variant_new ("(u)", 1));
}

static void
name_acquired (GDBusConnection *c G_GNUC_UNUSED, const char *n G_GNUC_UNUSED, gpointer user_data)
{
  ((Fixture *) user_data)->owned = TRUE;
}

static void
setup_bus (Fixture *f)
{
  f->dbus = g_test_dbus_new (G_TEST_DBUS_NONE);
  g_test_dbus_up (f->dbus);
  f->calls = g_ptr_array_new_with_free_func (g_free);
}

static void
start_service (Fixture *f)
{
  GDBusNodeInfo       *node = g_dbus_node_info_new_for_xml (fake_xml, NULL);
  GDBusInterfaceVTable vtable = { method_call, NULL, NULL, { 0 } };

  f->server = g_dbus_connection_new_for_address_sync (g_test_dbus_get_bus_address (f->dbus),
                                                      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                                                      NULL, NULL, NULL);
  g_assert_nonnull (f->server);
  g_dbus_connection_register_object (f->server, "/org/sigxcpu/Feedback", node->interfaces[0], &vtable, f, NULL, NULL);
  f->owner = g_bus_own_name_on_connection (f->server, "org.sigxcpu.Feedback", G_BUS_NAME_OWNER_FLAGS_NONE, name_acquired, NULL, f, NULL);
  while (!f->owned)
    g_main_context_iteration (NULL, TRUE);
  g_dbus_node_info_unref (node);
}

static void
teardown_bus (Fixture *f)
{
  if (f->owner)
    g_bus_unown_name (f->owner);
  g_clear_object (&f->server);
  g_ptr_array_unref (f->calls);
  g_test_dbus_down (f->dbus);
  g_object_unref (f->dbus);
}

static void
spin_ms (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE);
}

static void
spin_until (Fixture *f, guint n)
{
  gint64 end = g_get_monotonic_time () + 3 * G_USEC_PER_SEC;

  while (f->calls->len < n && g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE);
}

static void
test_names_are_a_parameter (void)
{
  static const char *const names[EBB_HAPTIC_N_EVENTS] = { "x-selection", "x-armed", "x-commit", "x-long-press", "x-limit" };
  Fixture                  f = { 0 };
  GDBusConnection         *bus;
  EbbHaptics              *h;

  setup_bus (&f);
  start_service (&f);
  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  h = ebb_haptics_new ("test.App", names, bus);

  for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++) {
    char *want = g_strdup_printf ("test.App/%s", names[i]);

    ebb_haptics_fire (h, i);
    spin_until (&f, i + 1);
    g_assert_cmpuint (f.calls->len, ==, (guint) i + 1);
    g_assert_cmpstr (g_ptr_array_index (f.calls, i), ==, want);
    g_free (want);
  }
  spin_ms (100);
  g_assert_cmpuint (f.calls->len, ==, EBB_HAPTIC_N_EVENTS); /* one call each */

  ebb_haptics_free (h);
  g_object_unref (bus);
  teardown_bus (&f);
}

static void
test_null_name_is_silent (void)
{
  static const char *const names[EBB_HAPTIC_N_EVENTS] = { NULL, "x-armed", NULL, NULL, NULL };
  Fixture                  f = { 0 };
  GDBusConnection         *bus;
  EbbHaptics              *h;

  setup_bus (&f);
  start_service (&f);
  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  h = ebb_haptics_new ("test.App", names, bus);
  ebb_haptics_fire (h, EBB_HAPTIC_SELECTION);
  ebb_haptics_fire (h, EBB_HAPTIC_ARMED);
  spin_until (&f, 1);
  spin_ms (100);
  g_assert_cmpuint (f.calls->len, ==, 1);

  ebb_haptics_free (h);
  g_object_unref (bus);
  teardown_bus (&f);
}

static void
test_no_feedbackd_is_silent (void)
{
  Fixture          f = { 0 };
  GDBusConnection *bus;
  EbbHaptics      *h;

  /* A bus with nothing on it: g_test_init makes any warning fatal, so silence is asserted. */
  setup_bus (&f);
  bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  h = ebb_haptics_new ("test.App", priel_adwaita_haptic_names (), bus);
  for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++)
    ebb_haptics_fire (h, i);
  spin_ms (200);
  g_assert_cmpuint (f.calls->len, ==, 0);

  ebb_haptics_free (h);
  g_object_unref (bus);
  teardown_bus (&f);
}

static void
test_adwaita_map_matches_doc (void)
{
  char  *text = NULL;
  char **lines;
  guint  found = 0;

  g_assert_true (g_file_get_contents (HAPTICS_DOC, &text, NULL, NULL));
  lines = g_strsplit (text, "\n", -1);
  for (int l = 0; lines[l]; l++) {
    for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++) {
      char *prefix = g_strdup_printf ("| `%s` | `%s` |", event_nicks[i], priel_adwaita_haptic_names ()[i]);

      if (g_str_has_prefix (lines[l], prefix))
        found |= 1u << i;
      g_free (prefix);
    }
  }
  g_assert_cmpuint (found, ==, (1u << EBB_HAPTIC_N_EVENTS) - 1);

  g_strfreev (lines);
  g_free (text);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/haptics/names-are-a-parameter", test_names_are_a_parameter);
  g_test_add_func ("/ebb/haptics/null-name-is-silent", test_null_name_is_silent);
  g_test_add_func ("/ebb/haptics/no-feedbackd-is-silent", test_no_feedbackd_is_silent);
  g_test_add_func ("/ebb/haptics/adwaita-map-matches-doc", test_adwaita_map_matches_doc);
  return g_test_run ();
}
