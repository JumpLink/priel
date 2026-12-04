/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The key table of docs/design/filter-chip.md, "Keys", as vectors. */

#include <gdk/gdk.h>
#include <priel.h>

#include "priel-filter-chip-private.h"

static void
test_key_table (void)
{
  g_assert_true (priel_filter_chip_key_removes (GDK_KEY_Delete));
  g_assert_true (priel_filter_chip_key_removes (GDK_KEY_KP_Delete));
  g_assert_true (priel_filter_chip_key_removes (GDK_KEY_BackSpace));

  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_space));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_Return));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_KP_Enter));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_Tab));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_Escape));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_Left));
  g_assert_false (priel_filter_chip_key_removes (GDK_KEY_a));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/filter-chip-rules/key-table", test_key_table);
  return g_test_run ();
}
