/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielKeyboardInset against a fake of the shell's service. The session bus is the private one of
 * dev/headless-run, which the display suite runs under. */

#include <adwaita.h>
#include <gio/gio.h>
#include <priel.h>

#include "priel-keyboard-inset-private.h"
#include "priel-test-log.h"

#define BUS_NAME "eu.jumplink.Atoll"
#define OBJECT_PATH "/eu/jumplink/Atoll/KeyboardInset"
#define INTERFACE "eu.jumplink.Atoll.KeyboardInset1"

typedef struct
{
  GDBusConnection *connection;
  guint            owner_id;
  guint            object_id;
  GString         *calls;
  guint            height;
} Fake;

typedef gboolean (*Predicate) (gpointer data);

static gboolean
wait_for (Predicate predicate,
          gpointer  data)
{
  gint64 end = g_get_monotonic_time () + 5 * G_USEC_PER_SEC;

  while (!predicate (data)) {
    if (g_get_monotonic_time () > end)
      return FALSE;
    g_main_context_iteration (NULL, FALSE);
    g_usleep (500);
  }
  return TRUE;
}

static void
spin (int ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (500);
  }
}

static void
fake_method_call (GDBusConnection *connection G_GNUC_UNUSED,
                  const char *sender          G_GNUC_UNUSED,
                  const char *object_path     G_GNUC_UNUSED,
                  const char *interface_name  G_GNUC_UNUSED,
                  const char                 *method_name,
                  GVariant                   *parameters,
                  GDBusMethodInvocation      *invocation,
                  gpointer                    data)
{
  Fake       *fake = data;
  const char *app_id;

  g_variant_get (parameters, "(&s)", &app_id);
  g_string_append_printf (fake->calls, "%s:%s;", method_name, app_id);
  g_dbus_method_invocation_return_value (invocation, NULL);
}

static GVariant *
fake_get_property (GDBusConnection *connection G_GNUC_UNUSED,
                   const char *sender          G_GNUC_UNUSED,
                   const char *object_path     G_GNUC_UNUSED,
                   const char *interface_name  G_GNUC_UNUSED,
                   const char *property_name   G_GNUC_UNUSED,
                   GError **error              G_GNUC_UNUSED,
                   gpointer                    data)
{
  Fake *fake = data;

  return g_variant_new_uint32 (fake->height);
}

static Fake *
fake_start (void)
{
  static const GDBusInterfaceVTable vtable = { fake_method_call, fake_get_property, NULL, { 0 } };
  Fake                             *fake = g_new0 (Fake, 1);
  char                             *address = g_dbus_address_get_for_bus_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  GDBusNodeInfo                    *node;
  char                             *xml = NULL;
  GError                           *error = NULL;

  g_assert_nonnull (address);
  fake->connection = g_dbus_connection_new_for_address_sync (address,
                                                             G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
                                                                 G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                                                             NULL, NULL, &error);
  g_assert_no_error (error);
  g_free (address);

  g_assert_true (g_file_get_contents (XML_PATH, &xml, NULL, &error));
  g_assert_no_error (error);
  node = g_dbus_node_info_new_for_xml (xml, &error);
  g_assert_no_error (error);
  g_free (xml);

  fake->calls = g_string_new (NULL);
  fake->object_id = g_dbus_connection_register_object (fake->connection, OBJECT_PATH, node->interfaces[0],
                                                       &vtable, fake, NULL, &error);
  g_assert_no_error (error);
  g_dbus_node_info_unref (node);

  fake->owner_id = g_bus_own_name_on_connection (fake->connection, BUS_NAME, G_BUS_NAME_OWNER_FLAGS_NONE,
                                                 NULL, NULL, NULL, NULL);
  return fake;
}

static void
fake_stop (Fake *fake)
{
  g_bus_unown_name (fake->owner_id);
  g_dbus_connection_unregister_object (fake->connection, fake->object_id);
  g_dbus_connection_close_sync (fake->connection, NULL, NULL);
  g_object_unref (fake->connection);
  g_string_free (fake->calls, TRUE);
  g_free (fake);
}

static void
fake_animation (Fake  *fake,
                guint  from,
                guint  to,
                gint64 start,
                guint  duration)
{
  GError *error = NULL;

  fake->height = to;
  g_dbus_connection_emit_signal (fake->connection, NULL, OBJECT_PATH, INTERFACE, "Animation",
                                 g_variant_new ("(uuxu(dddd))", from, to, start, duration, 0.25, 0.1, 0.25, 1.0),
                                 &error);
  g_assert_no_error (error);
}

static void
fake_height (Fake *fake,
             guint height)
{
  GVariantBuilder builder;
  GError         *error = NULL;

  fake->height = height;
  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{sv}"));
  g_variant_builder_add (&builder, "{sv}", "Height", g_variant_new_uint32 (height));
  g_dbus_connection_emit_signal (fake->connection, NULL, OBJECT_PATH, "org.freedesktop.DBus.Properties",
                                 "PropertiesChanged",
                                 g_variant_new ("(sa{sv}as)", INTERFACE, &builder, NULL), &error);
  g_assert_no_error (error);
}

static gboolean
is_available (gpointer data)
{
  return priel_keyboard_inset_get_available (data);
}

static gboolean
is_animating (gpointer data)
{
  return priel_keyboard_inset_get_animating (data);
}

static gboolean
is_idle (gpointer data)
{
  return !priel_keyboard_inset_get_animating (data);
}

static gboolean
is_target_zero (gpointer data)
{
  return priel_keyboard_inset_get_target_inset (data) == 0;
}

static gboolean
is_target_200 (gpointer data)
{
  return priel_keyboard_inset_get_target_inset (data) == 200;
}

static gboolean
has_register (gpointer data)
{
  return strstr (((Fake *) data)->calls->str, "Register:eu.example.Chat;") != NULL;
}

static gboolean
has_unregister (gpointer data)
{
  return strstr (((Fake *) data)->calls->str, "Unregister:eu.example.Chat;") != NULL;
}

static gboolean
is_mapped (gpointer data)
{
  return gtk_widget_get_mapped (data);
}

/* Without a service: nothing happens, and a warning would abort the test. */
static void
test_no_service (void)
{
  PrielKeyboardInset *inset = priel_keyboard_inset_new (NULL);

  spin (300);
  g_assert_false (priel_keyboard_inset_get_available (inset));
  g_assert_false (priel_keyboard_inset_get_animating (inset));
  g_assert_cmpuint (priel_keyboard_inset_get_target_inset (inset), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_get_inset (inset), ==, 0.0);
  g_object_unref (inset);
  spin (50);
}

static void
test_register (void)
{
  Fake               *fake = fake_start ();
  PrielKeyboardInset *inset = priel_keyboard_inset_new (NULL);

  priel_keyboard_inset_set_app_id (inset, "eu.example.Chat");
  g_assert_true (wait_for (is_available, inset));
  g_assert_true (wait_for (has_register, fake));

  g_object_unref (inset);
  g_assert_true (wait_for (has_unregister, fake));
  fake_stop (fake);
}

static void
test_vanish (void)
{
  Fake               *fake = fake_start ();
  PrielKeyboardInset *inset = priel_keyboard_inset_new (NULL);

  g_assert_true (wait_for (is_available, inset));
  fake_height (fake, 200);
  g_assert_true (wait_for (is_target_200, inset));
  g_assert_cmpfloat (priel_keyboard_inset_get_inset (inset), ==, 200.0);

  fake_stop (fake);
  g_assert_true (wait_for (is_target_zero, inset));
  g_assert_false (priel_keyboard_inset_get_available (inset));
  g_object_unref (inset);
}

static void
test_animation (void)
{
  Fake                  *fake = fake_start ();
  GtkWidget             *window = gtk_window_new ();
  GtkWidget             *content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget             *body = gtk_label_new ("body");
  PrielKeyboardInsetBin *bar = PRIEL_KEYBOARD_INSET_BIN (priel_keyboard_inset_bin_new ());
  PrielKeyboardInset    *inset;

  g_object_set (gtk_settings_get_for_display (gtk_widget_get_display (window)), "gtk-enable-animations", TRUE, NULL);
  gtk_widget_set_vexpand (body, TRUE);
  gtk_box_append (GTK_BOX (content), body);
  priel_keyboard_inset_bin_set_child (bar, gtk_button_new_with_label ("bar"));
  gtk_box_append (GTK_BOX (content), GTK_WIDGET (bar));
  gtk_window_set_child (GTK_WINDOW (window), content);
  gtk_window_set_default_size (GTK_WINDOW (window), 360, 640);
  gtk_window_present (GTK_WINDOW (window));
  g_assert_true (wait_for (is_mapped, bar));

  inset = priel_keyboard_inset_new (GTK_WINDOW (window));
  priel_keyboard_inset_set_app_id (inset, "eu.example.Chat");
  priel_keyboard_inset_set_bar (inset, bar);
  priel_keyboard_inset_set_content (inset, content);
  g_assert_true (wait_for (is_available, inset));
  spin (50);

  /* Show: animating at once, the bar rises with the inset, the layout ends with the margin. */
  fake_animation (fake, 0, 200, g_get_monotonic_time (), 250);
  g_assert_true (wait_for (is_animating, inset));
  g_assert_cmpuint (priel_keyboard_inset_get_target_inset (inset), ==, 200);
  spin (120);
  g_assert_true (priel_keyboard_inset_get_animating (inset));
  g_assert_cmpfloat (priel_keyboard_inset_get_inset (inset), >, 0.0);
  g_assert_cmpfloat (priel_keyboard_inset_bin_get_translation (bar), >, 0.0);
  g_assert_true (wait_for (is_idle, inset));
  g_assert_cmpfloat (priel_keyboard_inset_get_inset (inset), ==, 200.0);
  g_assert_cmpfloat (priel_keyboard_inset_bin_get_translation (bar), ==, 0.0);
  g_assert_cmpint (gtk_widget_get_margin_bottom (content), ==, 200);

  /* Hide: the margin of the lower end, a translation that falls to 0. */
  fake_animation (fake, 200, 0, g_get_monotonic_time (), 250);
  g_assert_true (wait_for (is_animating, inset));
  g_assert_cmpint (gtk_widget_get_margin_bottom (content), ==, 0);
  g_assert_cmpfloat (priel_keyboard_inset_bin_get_translation (bar), >, 0.0);
  g_assert_true (wait_for (is_idle, inset));
  g_assert_cmpfloat (priel_keyboard_inset_get_inset (inset), ==, 0.0);
  g_assert_cmpfloat (priel_keyboard_inset_bin_get_translation (bar), ==, 0.0);
  g_assert_cmpint (gtk_widget_get_margin_bottom (content), ==, 0);

  /* A bare height is a jump. */
  fake_height (fake, 120);
  g_assert_true (wait_for (is_target_200, inset) == FALSE);
  g_assert_cmpuint (priel_keyboard_inset_get_target_inset (inset), ==, 120);
  g_assert_cmpint (gtk_widget_get_margin_bottom (content), ==, 120);

  g_object_unref (inset);
  g_assert_cmpint (gtk_widget_get_margin_bottom (content), ==, 0);
  gtk_window_destroy (GTK_WINDOW (window));
  fake_stop (fake);
}

static void
test_ease (void)
{
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease (0, 0, 1, 1, 0.3), 0.3, 1e-4);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease (0.25, 0.1, 0.25, 1, 0), 0.0, 1e-6);
  g_assert_cmpfloat_with_epsilon (priel_keyboard_inset_ease (0.25, 0.1, 0.25, 1, 1), 1.0, 1e-6);
  g_assert_cmpfloat (priel_keyboard_inset_ease (0.25, 0.1, 0.25, 1, 0.5), >, 0.5);
}

int
main (int   argc,
      char *argv[])
{
  int result;

  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/keyboard-inset/ease", test_ease);
  g_test_add_func ("/keyboard-inset/no-service", test_no_service);
  g_test_add_func ("/keyboard-inset/register", test_register);
  g_test_add_func ("/keyboard-inset/vanish", test_vanish);
  g_test_add_func ("/keyboard-inset/animation", test_animation);
  result = g_test_run ();
  return result;
}
