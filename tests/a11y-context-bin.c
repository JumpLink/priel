/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielContextBin and assistive technology (docs/design/context-bin.md, "Accessibility"): the
 * role, `has-popup` on the row while there is a menu and on the bin when there is no row, and
 * nothing claimed without a menu. */

#include <adwaita.h>
#include <priel.h>

#include "priel-context-bin-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget *window, *list, *row, *bin;
  GMenu     *menu;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (1000);
  }
}

static Fixture
fixture_new (gboolean in_row,
             gboolean with_menu)
{
  Fixture f = { 0 };

  f.window = gtk_window_new ();
  f.bin = priel_context_bin_new ();
  priel_context_bin_set_child (PRIEL_CONTEXT_BIN (f.bin), gtk_label_new ("Message"));
  f.menu = g_menu_new ();
  g_menu_append (f.menu, "Reply", "ctx.reply");
  if (with_menu)
    priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (f.bin), G_MENU_MODEL (f.menu));
  if (in_row) {
    f.list = gtk_list_box_new ();
    f.row = gtk_list_box_row_new ();
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (f.row), f.bin);
    gtk_list_box_append (GTK_LIST_BOX (f.list), f.row);
    gtk_window_set_child (GTK_WINDOW (f.window), f.list);
  } else {
    gtk_window_set_child (GTK_WINDOW (f.window), f.bin);
  }
  gtk_window_present (GTK_WINDOW (f.window));
  spin (300);
  return f;
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
  spin (50);
  g_object_unref (f->menu);
}

static gboolean
has_popup (GtkWidget *widget)
{
  g_autofree char *error = NULL;

  if (!gtk_test_accessible_has_property (GTK_ACCESSIBLE (widget), GTK_ACCESSIBLE_PROPERTY_HAS_POPUP))
    return FALSE;
  error = gtk_test_accessible_check_property (GTK_ACCESSIBLE (widget), GTK_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE);
  return error == NULL;
}

static void
test_role (void)
{
  Fixture f = fixture_new (TRUE, TRUE);

  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.bin)), ==, GTK_ACCESSIBLE_ROLE_GROUP);
  fixture_done (&f);
}

static void
test_row_has_popup (void)
{
  Fixture f = fixture_new (TRUE, TRUE);

  g_assert_true (has_popup (f.row));
  g_assert_false (has_popup (f.bin));
  g_assert_true (priel_context_bin_get_host (PRIEL_CONTEXT_BIN (f.bin)) == f.row);

  g_menu_remove (f.menu, 0);
  spin (100);
  g_assert_false (has_popup (f.row));

  g_menu_append (f.menu, "Reply", "ctx.reply");
  spin (100);
  g_assert_true (has_popup (f.row));

  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (f.bin), NULL);
  g_assert_false (has_popup (f.row));
  fixture_done (&f);
}

static void
test_no_menu_claims_nothing (void)
{
  Fixture f = fixture_new (TRUE, FALSE);

  g_assert_false (has_popup (f.row));
  g_assert_false (has_popup (f.bin));
  fixture_done (&f);
}

static void
test_bin_without_row (void)
{
  Fixture f = fixture_new (FALSE, TRUE);

  g_assert_null (priel_context_bin_get_host (PRIEL_CONTEXT_BIN (f.bin)));
  g_assert_true (has_popup (f.bin));

  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (f.bin), NULL);
  g_assert_false (has_popup (f.bin));
  fixture_done (&f);
}

static void
test_unroot_gives_back (void)
{
  Fixture f = fixture_new (TRUE, TRUE);

  g_object_ref (f.bin);
  gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (f.row), NULL);
  spin (50);
  g_assert_false (has_popup (f.row));
  g_assert_false (gtk_widget_has_css_class (f.row, "has-open-popup"));
  g_assert_null (priel_context_bin_get_host (PRIEL_CONTEXT_BIN (f.bin)));
  g_object_unref (f.bin);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_setenv ("GTK_A11Y", "test", TRUE);
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-context-bin/role", test_role);
  g_test_add_func ("/a11y-context-bin/row-has-popup", test_row_has_popup);
  g_test_add_func ("/a11y-context-bin/no-menu-claims-nothing", test_no_menu_claims_nothing);
  g_test_add_func ("/a11y-context-bin/bin-without-row", test_bin_without_row);
  g_test_add_func ("/a11y-context-bin/unroot-gives-back", test_unroot_gives_back);
  return g_test_run ();
}
