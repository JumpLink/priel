/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* What the composer's widgets do with the rules of composer-rules.c: keys, defaults, the action
 * button and the slots. Builds widgets, so it needs a display. */

#include <adwaita.h>
#include <priel.h>

#include "priel-composer-bar-private.h"
#include "priel-message-entry-private.h"
#include "priel-test-log.h"

typedef struct
{
  guint count;
  char *text;
} Submitted;

static void
on_submit (PrielMessageEntry *entry G_GNUC_UNUSED,
           const char              *text,
           Submitted               *s)
{
  s->count++;
  g_free (s->text);
  s->text = g_strdup (text);
}

static void
test_entry_keys (void)
{
  GtkWidget         *entry = g_object_ref_sink (priel_message_entry_new ());
  PrielMessageEntry *e = PRIEL_MESSAGE_ENTRY (entry);
  Submitted          s = { 0 };
  g_autofree char   *text = NULL;

  g_signal_connect (e, "submit", G_CALLBACK (on_submit), &s);

  /* blank: consumed, nothing submitted */
  priel_message_entry_set_text (e, " \n ");
  g_assert_true (priel_message_entry_handle_key (e, GDK_KEY_Return, 0, NULL));
  g_assert_cmpuint (s.count, ==, 0);

  /* text: submitted untrimmed, not cleared */
  priel_message_entry_set_text (e, " hi\n");
  g_assert_true (priel_message_entry_handle_key (e, GDK_KEY_KP_Enter, 0, NULL));
  g_assert_cmpuint (s.count, ==, 1);
  g_assert_cmpstr (s.text, ==, " hi\n");
  text = priel_message_entry_get_text (e);
  g_assert_cmpstr (text, ==, " hi\n");

  /* Shift and Ctrl break the line */
  priel_message_entry_set_text (e, "a");
  g_free (text);
  g_assert_true (priel_message_entry_handle_key (e, GDK_KEY_Return, GDK_SHIFT_MASK, NULL));
  g_assert_true (priel_message_entry_handle_key (e, GDK_KEY_Return, GDK_CONTROL_MASK, NULL));
  text = priel_message_entry_get_text (e);
  g_assert_cmpuint (s.count, ==, 1);
  g_assert_cmpint (strlen (text), ==, 3);

  /* Alt, a letter: passed on */
  g_assert_false (priel_message_entry_handle_key (e, GDK_KEY_Return, GDK_ALT_MASK, NULL));
  g_assert_false (priel_message_entry_handle_key (e, GDK_KEY_a, 0, NULL));

  /* read-only and insensitive: passed on */
  priel_message_entry_set_editable (e, FALSE);
  g_assert_false (gtk_text_view_get_editable (GTK_TEXT_VIEW (priel_message_entry_get_text_view (e))));
  g_assert_false (priel_message_entry_handle_key (e, GDK_KEY_Return, 0, NULL));
  priel_message_entry_set_editable (e, TRUE);
  gtk_widget_set_sensitive (entry, FALSE);
  g_assert_false (priel_message_entry_handle_key (e, GDK_KEY_Return, 0, NULL));
  g_assert_cmpuint (s.count, ==, 1);

  g_free (s.text);
  g_object_unref (entry);
}

static void
test_lines_and_defaults (void)
{
  GtkWidget         *entry = g_object_ref_sink (priel_message_entry_new ());
  PrielMessageEntry *e = PRIEL_MESSAGE_ENTRY (entry);

  g_assert_cmpuint (priel_message_entry_get_min_lines (e), ==, 1);
  g_assert_cmpuint (priel_message_entry_get_max_lines (e), ==, 5);
  g_assert_false (priel_message_entry_get_accepts_tab (e));
  g_assert_true (priel_message_entry_get_editable (e));
  g_assert_cmpstr (priel_message_entry_get_hint (e), ==, "Message");
  g_object_unref (entry);
}

static void
on_changed (PrielMessageEntry *e G_GNUC_UNUSED,
            guint               *count)
{
  (*count)++;
}

static void
test_buffer (void)
{
  GtkWidget         *entry = g_object_ref_sink (priel_message_entry_new ());
  PrielMessageEntry *e = PRIEL_MESSAGE_ENTRY (entry);
  GtkTextBuffer     *buffer = priel_message_entry_get_buffer (e);
  GtkTextBuffer     *prop = NULL;
  guint              changed = 0;
  char              *text;

  g_assert_true (buffer == gtk_text_view_get_buffer (GTK_TEXT_VIEW (priel_message_entry_get_text_view (e))));
  g_object_get (entry, "buffer", &prop, NULL);
  g_assert_true (prop == buffer);
  g_object_unref (prop);

  g_signal_connect (e, "changed", G_CALLBACK (on_changed), &changed);
  priel_message_entry_set_text (e, "On way");
  changed = 0;
  {
    GtkTextIter at;

    gtk_text_buffer_get_iter_at_offset (buffer, &at, 3);
    gtk_text_buffer_place_cursor (buffer, &at);
  }
  gtk_text_buffer_insert_at_cursor (buffer, "my ", -1);
  text = priel_message_entry_get_text (e);
  g_assert_cmpstr (text, ==, "On my way");
  g_assert_cmpuint (changed, ==, 1);
  g_free (text);
  g_object_unref (entry);
}

static void
test_bar_action (void)
{
  GtkWidget         *widget = g_object_ref_sink (priel_composer_bar_new ());
  PrielComposerBar  *bar = PRIEL_COMPOSER_BAR (widget);
  PrielMessageEntry *e = priel_composer_bar_get_entry (bar);
  GtkWidget         *button = priel_composer_bar_get_button (bar);
  Submitted          s = { 0 };

  g_signal_connect (e, "submit", G_CALLBACK (on_submit), &s);

  g_assert_false (gtk_widget_get_sensitive (button));
  priel_message_entry_set_text (e, "  ");
  g_assert_false (gtk_widget_get_sensitive (button));
  priel_message_entry_set_text (e, "On my way");
  g_assert_true (gtk_widget_get_sensitive (button));
  g_assert_true (gtk_widget_has_css_class (button, "suggested-action"));

  g_signal_emit_by_name (button, "clicked");
  g_assert_cmpuint (s.count, ==, 1);
  g_assert_cmpstr (s.text, ==, "On my way");

  priel_composer_bar_set_action (bar, "process-stop-symbolic", "Stop", PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE, TRUE);
  g_assert_true (gtk_widget_has_css_class (button, "destructive-action"));
  g_assert_false (gtk_widget_has_css_class (button, "suggested-action"));
  g_assert_cmpstr (gtk_widget_get_tooltip_text (button), ==, "Stop");
  priel_message_entry_set_text (e, "");
  g_assert_true (gtk_widget_get_sensitive (button));
  priel_composer_bar_reset_action (bar);
  g_assert_false (gtk_widget_get_sensitive (button));
  g_assert_cmpstr (gtk_widget_get_tooltip_text (button), ==, "Send");

  g_free (s.text);
  g_object_unref (widget);
}

static void
test_bar_slots (void)
{
  GtkWidget        *widget = g_object_ref_sink (priel_composer_bar_new ());
  PrielComposerBar *bar = PRIEL_COMPOSER_BAR (widget);
  GtkWidget        *attach = g_object_ref_sink (gtk_button_new ());
  GtkWidget        *emoji = g_object_ref_sink (gtk_button_new ());
  GtkWidget        *start, *end;

  priel_composer_bar_pack_start (bar, attach);
  priel_composer_bar_pack_end (bar, emoji);
  start = gtk_widget_get_parent (attach);
  end = gtk_widget_get_parent (emoji);
  g_assert_true (start != end);
  g_assert_true (gtk_widget_get_visible (start));
  g_assert_true (gtk_widget_get_visible (end));

  priel_composer_bar_remove (bar, emoji);
  g_assert_null (gtk_widget_get_parent (emoji));
  g_assert_false (gtk_widget_get_visible (end));
  priel_composer_bar_remove (bar, attach);
  g_assert_null (gtk_widget_get_parent (attach));
  g_assert_false (gtk_widget_get_visible (start));

  g_object_unref (attach);
  g_object_unref (emoji);
  g_object_unref (widget);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/composer-widgets/entry-keys", test_entry_keys);
  g_test_add_func ("/composer-widgets/defaults", test_lines_and_defaults);
  g_test_add_func ("/composer-widgets/buffer", test_buffer);
  g_test_add_func ("/composer-widgets/bar-action", test_bar_action);
  g_test_add_func ("/composer-widgets/bar-slots", test_bar_slots);
  return g_test_run ();
}
