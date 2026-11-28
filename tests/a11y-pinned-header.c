/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielPinnedHeader and assistive technology (docs/design/pinned-header.md, "Accessibility"):
 * the wrapper is GENERIC, the pinned copy is hidden, and nothing is announced when the pinned
 * section changes. */

#include "pinned-header-fixture.h"
#include "priel-announce-private.h"
#include "priel-test-log.h"

static guint announced;

static void
on_announce (GtkAccessible *a G_GNUC_UNUSED, const char *m G_GNUC_UNUSED, GtkAccessibleAnnouncementPriority p G_GNUC_UNUSED, gpointer d G_GNUC_UNUSED)
{
  announced++;
}

static GtkWidget *
find_copy (PinFixture *f)
{
  for (GtkWidget *c = gtk_widget_get_first_child (GTK_WIDGET (f->wrapper)); c; c = gtk_widget_get_next_sibling (c))
    if (gtk_widget_has_css_class (c, "pinned"))
      return c;
  return NULL;
}

static void
test_roles (void)
{
  PinFixture f;
  GtkWidget *copy;

  pin_fixture_init (&f, NULL, 0, "rich-list");
  pin_scroll_to (&f, 202);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.wrapper)), ==, GTK_ACCESSIBLE_ROLE_GENERIC);
  copy = find_copy (&f);
  g_assert_nonnull (copy);
  g_assert_false (gtk_widget_get_can_focus (copy));
  pin_fixture_finish (&f);
}

static void
test_no_announcement (void)
{
  PinFixture f;

  priel_announce_set_hook (on_announce, NULL);
  announced = 0;
  pin_fixture_init (&f, NULL, 0, "rich-list");
  for (int v = 0; v < 900; v += 40)
    pin_scroll_to (&f, v);
  g_assert_cmpuint (announced, ==, 0);
  pin_fixture_finish (&f);
  priel_announce_set_hook (NULL, NULL);
}

int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-pinned-header/roles", test_roles);
  g_test_add_func ("/a11y-pinned-header/no-announcement", test_no_announcement);
  return g_test_run ();
}
