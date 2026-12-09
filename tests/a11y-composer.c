/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielComposerBar and PrielMessageEntry and assistive technology (docs/design/composer.md,
 * "Accessibility"): the text box and its name, the placeholder, the hidden hint, the button's
 * name, the status as description and announcement. */

#include <adwaita.h>
#include <priel.h>

#include "priel-announce-private.h"
#include "priel-composer-bar-private.h"
#include "priel-message-entry-private.h"
#include "priel-test-log.h"

static struct
{
  guint                             count;
  char                             *message;
  GtkAccessibleAnnouncementPriority priority;
} announced;

static void
on_announce (GtkAccessible *accessible         G_GNUC_UNUSED,
             const char                       *message,
             GtkAccessibleAnnouncementPriority priority,
             gpointer data                     G_GNUC_UNUSED)
{
  announced.count++;
  g_free (announced.message);
  announced.message = g_strdup (message);
  announced.priority = priority;
}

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
test_entry (void)
{
  GtkWidget         *window = gtk_window_new ();
  GtkWidget         *widget = priel_message_entry_new ();
  PrielMessageEntry *entry = PRIEL_MESSAGE_ENTRY (widget);
  GtkWidget         *view = priel_message_entry_get_text_view (entry);
  GtkWidget         *hint = priel_message_entry_get_hint_label (entry);
  g_autofree char   *error = NULL;

  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (view)), ==, GTK_ACCESSIBLE_ROLE_TEXT_BOX);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_PROPERTY_LABEL, "Message");
  g_assert_null (error);
  g_assert_false (gtk_test_accessible_has_property (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_PROPERTY_PLACEHOLDER));
  g_assert_true (gtk_test_accessible_has_state (GTK_ACCESSIBLE (hint), GTK_ACCESSIBLE_STATE_HIDDEN));

  priel_message_entry_set_hint (entry, "Write to Anna");
  g_assert_true (gtk_test_accessible_has_property (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_PROPERTY_PLACEHOLDER));
  g_free (error);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_PROPERTY_PLACEHOLDER, "Write to Anna");
  g_assert_null (error);

  gtk_window_destroy (GTK_WINDOW (window));
  spin (50);
}

static void
test_bar (void)
{
  GtkWidget        *window = gtk_window_new ();
  GtkWidget        *widget = priel_composer_bar_new ();
  PrielComposerBar *bar = PRIEL_COMPOSER_BAR (widget);
  GtkWidget        *button = priel_composer_bar_get_button (bar);
  GtkWidget        *view = priel_message_entry_get_text_view (priel_composer_bar_get_entry (bar));
  g_autofree char  *error = NULL;

  memset (&announced, 0, sizeof announced);
  priel_announce_set_hook (on_announce, NULL);
  gtk_window_set_child (GTK_WINDOW (window), widget);
  gtk_window_present (GTK_WINDOW (window));
  spin (200);

  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, "Send");
  g_assert_null (error);
  g_assert_false (gtk_test_accessible_has_relation (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_RELATION_DESCRIBED_BY));

  priel_composer_bar_set_status (bar, "Not connected. The message is kept.");
  g_assert_true (gtk_test_accessible_has_relation (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_RELATION_DESCRIBED_BY));
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Not connected. The message is kept.");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);

  priel_composer_bar_set_status (bar, "");
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_false (gtk_test_accessible_has_relation (GTK_ACCESSIBLE (view), GTK_ACCESSIBLE_RELATION_DESCRIBED_BY));

  priel_composer_bar_set_action (bar, "process-stop-symbolic", "Stop", PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE, TRUE);
  g_free (error);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, "Stop");
  g_assert_null (error);

  /* a press-and-hold action is named like any other and keeps its keyboard path: it is still a
   * focusable button, and its activation is the tap signal (composer-widgets, bar-hold) */
  priel_composer_bar_set_action (bar, "audio-input-microphone-symbolic", "Hold to talk", PRIEL_COMPOSER_ACTION_ROLE_PLAIN, TRUE);
  priel_composer_bar_set_action_hold (bar, TRUE);
  g_free (error);
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, "Hold to talk");
  g_assert_null (error);
  gtk_test_accessible_assert_role (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_ROLE_BUTTON);
  g_assert_true (gtk_widget_get_focusable (button));

  priel_announce_set_hook (NULL, NULL);
  g_clear_pointer (&announced.message, g_free);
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
  g_test_add_func ("/a11y-composer/entry", test_entry);
  g_test_add_func ("/a11y-composer/bar", test_bar);
  return g_test_run ();
}
