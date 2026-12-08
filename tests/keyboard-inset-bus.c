/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielKeyboardInset against a fake vibeos.Shell on a private session bus (GTestDBus): no shell
 * is a no-op, a shell with KeyboardOverlap only is a jump, a shell with KeyboardMotion is
 * followed. Needs dbus-daemon, so it is built on Linux only; no display. */

#include <adwaita.h>
#include <priel.h>

#include "priel-keyboard-inset-private.h"

#define MS 1000

static const char shell_xml[] =
    "<node><interface name='vibeos.Shell'>"
    "  <property name='KeyboardOverlap' type='u' access='read'/>"
    "  <signal name='KeyboardMotion'>"
    "    <arg type='i' name='from'/><arg type='i' name='to'/><arg type='x' name='start'/>"
    "    <arg type='u' name='duration'/><arg type='s' name='curve'/>"
    "  </signal>"
    "</interface></node>";

/* An older VibeOS: the overlap, no motion. */
static const char old_shell_xml[] =
    "<node><interface name='vibeos.Shell'>"
    "  <property name='KeyboardOverlap' type='u' access='read'/>"
    "</interface></node>";

typedef struct
{
  GDBusConnection *connection;
  GDBusNodeInfo   *node;
  guint            object_id;
  guint            name_id;
  guint            overlap;
  gboolean         owned;
} FakeShell;

static GVariant *
get_property_cb (GDBusConnection *connection G_GNUC_UNUSED,
                 const char *sender          G_GNUC_UNUSED,
                 const char *path            G_GNUC_UNUSED,
                 const char *interface       G_GNUC_UNUSED,
                 const char                 *property,
                 GError **error              G_GNUC_UNUSED,
                 gpointer                    data)
{
  FakeShell *shell = data;

  g_assert_cmpstr (property, ==, "KeyboardOverlap");
  return g_variant_new_uint32 (shell->overlap);
}

static const GDBusInterfaceVTable vtable = { NULL, get_property_cb, NULL, { 0 } };

static void
acquired_cb (GDBusConnection *connection G_GNUC_UNUSED,
             const char *name            G_GNUC_UNUSED,
             gpointer                    data)
{
  ((FakeShell *) data)->owned = TRUE;
}

static gboolean
wait_for (gboolean (*cond) (gpointer),
          gpointer data)
{
  gint64 until = g_get_monotonic_time () + 5 * G_USEC_PER_SEC;

  while (!cond (data) && g_get_monotonic_time () < until)
    g_main_context_iteration (NULL, TRUE);
  return cond (data);
}

static gboolean
owned (gpointer data)
{
  return ((FakeShell *) data)->owned;
}

static FakeShell *
fake_shell_new (const char *xml,
                guint       overlap)
{
  FakeShell *shell = g_new0 (FakeShell, 1);

  shell->connection = g_dbus_connection_new_for_address_sync (
      g_getenv ("DBUS_SESSION_BUS_ADDRESS"),
      G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
      NULL, NULL, NULL);
  g_assert_nonnull (shell->connection);
  shell->overlap = overlap;
  shell->node = g_dbus_node_info_new_for_xml (xml, NULL);
  shell->object_id = g_dbus_connection_register_object (shell->connection, "/vibeos/Shell",
                                                        shell->node->interfaces[0], &vtable, shell,
                                                        NULL, NULL);
  shell->name_id = g_bus_own_name_on_connection (shell->connection, "vibeos.Shell",
                                                 G_BUS_NAME_OWNER_FLAGS_NONE, acquired_cb, NULL,
                                                 shell, NULL);
  g_assert_true (wait_for (owned, shell));
  return shell;
}

static void
fake_shell_free (FakeShell *shell)
{
  g_bus_unown_name (shell->name_id);
  g_dbus_connection_unregister_object (shell->connection, shell->object_id);
  g_dbus_connection_flush_sync (shell->connection, NULL, NULL);
  g_dbus_connection_close_sync (shell->connection, NULL, NULL);
  g_object_unref (shell->connection);
  g_dbus_node_info_unref (shell->node);
  g_free (shell);
}

static void
fake_shell_set_overlap (FakeShell *shell,
                        guint      overlap)
{
  GVariantBuilder changed;

  shell->overlap = overlap;
  g_variant_builder_init (&changed, G_VARIANT_TYPE_VARDICT);
  g_variant_builder_add (&changed, "{sv}", "KeyboardOverlap", g_variant_new_uint32 (overlap));
  g_dbus_connection_emit_signal (shell->connection, NULL, "/vibeos/Shell",
                                 "org.freedesktop.DBus.Properties", "PropertiesChanged",
                                 g_variant_new ("(sa{sv}as)", "vibeos.Shell", &changed, NULL), NULL);
}

static void
fake_shell_motion (FakeShell  *shell,
                   int         from,
                   int         to,
                   gint64      start,
                   guint       duration,
                   const char *curve)
{
  g_dbus_connection_emit_signal (shell->connection, NULL, "/vibeos/Shell", "vibeos.Shell",
                                 "KeyboardMotion",
                                 g_variant_new ("(iixus)", from, to, start, duration, curve), NULL);
}

static gboolean
bound (gpointer data)
{
  return priel_keyboard_inset_get_bound (data);
}

static gboolean
available (gpointer data)
{
  return priel_keyboard_inset_get_available (data);
}

static gboolean
motion_supported (gpointer data)
{
  return priel_keyboard_inset_get_motion_supported (data);
}

static gboolean
moving (gpointer data)
{
  return priel_keyboard_inset_get_moving (data);
}

static gboolean
inset_is_300 (gpointer data)
{
  return priel_keyboard_inset_get_inset (data) == 300;
}

static gboolean
inset_is_0 (gpointer data)
{
  return priel_keyboard_inset_get_inset (data) == 0;
}

static void
count_cb (GObject *object   G_GNUC_UNUSED,
          GParamSpec *pspec G_GNUC_UNUSED,
          int              *count)
{
  (*count)++;
}

static void
settle (guint ms)
{
  gint64 until = g_get_monotonic_time () + ms * MS;

  while (g_get_monotonic_time () < until)
    g_main_context_iteration (NULL, FALSE);
}

/* GNOME, Phosh, KDE, a desktop: nothing on the bus, nothing done. */
static void
test_no_shell (void)
{
  PrielKeyboardInset *self = g_object_new (PRIEL_TYPE_KEYBOARD_INSET, NULL);
  int                 notified = 0;

  g_signal_connect (self, "notify", G_CALLBACK (count_cb), &notified);
  g_assert_true (wait_for (bound, self));
  settle (50);
  g_assert_false (priel_keyboard_inset_get_available (self));
  g_assert_false (priel_keyboard_inset_get_motion_supported (self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);
  g_assert_cmpint (notified, ==, 0);
  g_object_unref (self);
}

/* An older VibeOS: the overlap is applied as a jump, and the keys already up at the start are
 * a state, not a slide. A shell that leaves the bus takes the inset with it. */
static void
test_overlap_only (void)
{
  FakeShell          *shell = fake_shell_new (old_shell_xml, 120);
  PrielKeyboardInset *self = g_object_new (PRIEL_TYPE_KEYBOARD_INSET, NULL);

  g_assert_true (wait_for (available, self));
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 120);
  settle (50);
  g_assert_false (priel_keyboard_inset_get_motion_supported (self));

  fake_shell_set_overlap (shell, 300);
  g_assert_true (wait_for (inset_is_300, self));
  g_assert_false (priel_keyboard_inset_get_moving (self));
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (self), ==, 0);

  fake_shell_free (shell);
  g_assert_true (wait_for (inset_is_0, self));
  g_assert_false (priel_keyboard_inset_get_available (self));
  g_object_unref (self);
}

/* The current VibeOS: the overlap at the slide's start does not jump, the motion is followed
 * and the layout lands at its end. */
static void
test_motion (void)
{
  FakeShell          *shell = fake_shell_new (shell_xml, 0);
  PrielKeyboardInset *self = g_object_new (PRIEL_TYPE_KEYBOARD_INSET, NULL);
  gint64              s = g_get_monotonic_time () + (gint64) 3600 * G_USEC_PER_SEC;

  g_assert_true (wait_for (motion_supported, self));
  fake_shell_set_overlap (shell, 300);
  fake_shell_motion (shell, 0, 300, s, 200, "ease-out-cubic");
  g_assert_true (wait_for (moving, self));
  settle (PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS * 2);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 0);

  priel_keyboard_inset_advance (self, s + 100 * MS);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_get_translation (self), -262.5, 0.006);
  priel_keyboard_inset_advance (self, s + 200 * MS);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);
  settle (PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS * 2);
  g_assert_cmpint (priel_keyboard_inset_get_inset (self), ==, 300);

  /* A malformed signal is ignored. */
  g_dbus_connection_emit_signal (shell->connection, NULL, "/vibeos/Shell", "vibeos.Shell",
                                 "KeyboardMotion", g_variant_new ("(ii)", 1, 2), NULL);
  settle (50);
  g_assert_false (priel_keyboard_inset_get_moving (self));

  fake_shell_free (shell);
  g_object_unref (self);
}

int
main (int   argc,
      char *argv[])
{
  GTestDBus *bus;
  int        status;

  g_test_init (&argc, &argv, NULL);
  bus = g_test_dbus_new (G_TEST_DBUS_NONE);
  g_test_dbus_up (bus);

  g_test_add_func ("/keyboard-inset-bus/no-shell", test_no_shell);
  g_test_add_func ("/keyboard-inset-bus/overlap-only", test_overlap_only);
  g_test_add_func ("/keyboard-inset-bus/motion", test_motion);
  status = g_test_run ();

  g_test_dbus_down (bus);
  g_object_unref (bus);
  return status;
}
