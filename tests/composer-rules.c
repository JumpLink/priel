/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The key table, the submittable text and the height range of docs/design/composer.md, as the
 * vectors of chat-entry-rules. No widget and no display: this runs in the core suite on every OS.
 * What the widgets do with the rules is in composer-widgets.c. */

#include <adwaita.h>
#include <priel.h>

#include "priel-message-entry-private.h"

static void
test_key_table (void)
{
  const guint enters[] = { GDK_KEY_Return, GDK_KEY_KP_Enter, GDK_KEY_ISO_Enter };

  for (guint i = 0; i < G_N_ELEMENTS (enters); i++) {
    g_assert_cmpint (priel_message_entry_key_action (enters[i], 0), ==, PRIEL_MESSAGE_ENTRY_KEY_SUBMIT);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_SHIFT_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_NEWLINE);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_CONTROL_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_NEWLINE);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_SHIFT_MASK | GDK_CONTROL_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_NEWLINE);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_ALT_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_SUPER_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_META_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
    g_assert_cmpint (priel_message_entry_key_action (enters[i], GDK_ALT_MASK | GDK_SHIFT_MASK), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
  }
  g_assert_cmpint (priel_message_entry_key_action (GDK_KEY_a, 0), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
  g_assert_cmpint (priel_message_entry_key_action (GDK_KEY_Tab, 0), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
  g_assert_cmpint (priel_message_entry_key_action (GDK_KEY_Escape, 0), ==, PRIEL_MESSAGE_ENTRY_KEY_PASS);
}

static void
test_submittable (void)
{
  const char *hi = " hi\n";

  g_assert_null (priel_message_entry_submittable_text (NULL));
  g_assert_null (priel_message_entry_submittable_text (""));
  g_assert_null (priel_message_entry_submittable_text (" \n\t "));
  g_assert_true (priel_message_entry_submittable_text (hi) == hi);
  g_assert_nonnull (priel_message_entry_submittable_text ("x"));
}

static void
test_height_range (void)
{
  int inset, floor_height, cap;

  priel_message_entry_height_range (18, 1, 5, &inset, &floor_height, &cap);
  g_assert_cmpint (inset, ==, 8);
  g_assert_cmpint (floor_height, ==, 34);
  g_assert_cmpint (cap, ==, 106);

  priel_message_entry_height_range (35, 1, 5, &inset, &floor_height, &cap);
  g_assert_cmpint (inset, ==, 6);
  g_assert_cmpint (floor_height, ==, 47);
  g_assert_cmpint (cap, ==, 187);

  /* lines below 1 count as 1; a maximum below the minimum counts as the minimum */
  priel_message_entry_height_range (18, 0, 0, &inset, &floor_height, &cap);
  g_assert_cmpint (floor_height, ==, 34);
  g_assert_cmpint (cap, ==, 34);
  priel_message_entry_height_range (18, 3, 2, &inset, &floor_height, &cap);
  g_assert_cmpint (floor_height, ==, 3 * 18 + 16);
  g_assert_cmpint (cap, ==, floor_height);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/composer-rules/key-table", test_key_table);
  g_test_add_func ("/composer-rules/submittable", test_submittable);
  g_test_add_func ("/composer-rules/height-range", test_height_range);
  return g_test_run ();
}
