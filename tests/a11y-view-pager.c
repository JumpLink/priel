/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielViewPager and assistive technology (docs/design/view-pager.md, "Accessibility"): the two
 * roles and the indicator's, the two accessible actions on the first, a middle and the last page,
 * the announcement at M7 and after each action, its text for a page without a title, its absence
 * for M8, M10, M12 and a click on the stack, and every page reached with `enabled` FALSE. */

#include <adwaita.h>
#include <priel.h>

#include "priel-announce-private.h"
#include "priel-test-log.h"
#include "priel-view-pager-private.h"
#include "priel-view-switcher-bin-private.h"

typedef struct
{
  GtkWidget            *window;
  PrielViewPager       *pager;
  PrielViewSwitcherBin *bin;
  AdwViewStack         *stack;
  GtkWidget            *pages[3];
} Fixture;

static struct
{
  guint                             count;
  char                             *message;
  GtkAccessibleAnnouncementPriority priority;
  GtkAccessible                    *accessible;
} announced;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_announce (GtkAccessible *accessible, const char *message, GtkAccessibleAnnouncementPriority priority, gpointer data G_GNUC_UNUSED)
{
  announced.count++;
  g_free (announced.message);
  announced.message = g_strdup (message);
  announced.priority = priority;
  announced.accessible = accessible;
}

static void
fixture_init (Fixture *f, gboolean titled, gboolean underline)
{
  GtkWidget               *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget               *switcher = adw_view_switcher_new ();
  static const char *const titles[] = { "First", "_Second", "Third" };

  memset (f, 0, sizeof *f);
  g_free (announced.message);
  memset (&announced, 0, sizeof announced);
  priel_announce_set_hook (on_announce, NULL);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);
  f->stack = ADW_VIEW_STACK (adw_view_stack_new ());
  for (int i = 0; i < 3; i++) {
    AdwViewStackPage *page;

    f->pages[i] = gtk_label_new ("Page");
    page = adw_view_stack_add_named (f->stack, f->pages[i], titled ? titles[i] : NULL);
    if (titled) {
      adw_view_stack_page_set_title (page, titles[i]);
      adw_view_stack_page_set_use_underline (page, underline);
    }
  }
  adw_view_switcher_set_stack (ADW_VIEW_SWITCHER (switcher), f->stack);
  f->pager = PRIEL_VIEW_PAGER (priel_view_pager_new ());
  priel_view_pager_set_stack (f->pager, f->stack);
  f->bin = g_object_new (PRIEL_TYPE_VIEW_SWITCHER_BIN, "child", switcher, "pager", f->pager, NULL);
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (f->bin));
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (f->pager));
  /* The commit distance is a share of the width: pin it, whatever the window is. */
  gtk_widget_set_halign (box, GTK_ALIGN_START);
  gtk_widget_set_size_request (box, 360, 400);
  f->window = gtk_window_new ();
  gtk_window_set_child (GTK_WINDOW (f->window), box);
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->pager)) &&
                               gtk_widget_get_width (GTK_WIDGET (f->pager)) > 0);
       i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  priel_announce_set_hook (NULL, NULL);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
settle (Fixture *f)
{
  for (int i = 0; i < 300 && priel_view_pager_get_phase (f->pager) != PRIEL_VIEW_PHASE_REST; i++)
    spin (10);
  spin (100);
}

static void
go_to (Fixture *f, int index)
{
  adw_view_stack_set_visible_child (f->stack, f->pages[index]);
  spin (300);
  announced.count = 0;
}

static GtkWidget *
find_class (GtkWidget *w, const char *name)
{
  for (GtkWidget *c = gtk_widget_get_first_child (w); c; c = gtk_widget_get_next_sibling (c)) {
    GtkWidget *hit = gtk_widget_has_css_class (c, name) ? c : find_class (c, name);

    if (hit)
      return hit;
  }
  return NULL;
}

static void
test_roles (void)
{
  Fixture    f;
  GtkWidget *indicator;

  fixture_init (&f, TRUE, FALSE);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.pager)), ==, GTK_ACCESSIBLE_ROLE_GROUP);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.bin)), ==, GTK_ACCESSIBLE_ROLE_GROUP);
  priel_view_pager_hold (f.pager, 50);
  spin (100);
  indicator = find_class (GTK_WIDGET (f.bin), "indicator");
  g_assert_nonnull (indicator);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (indicator)), ==,
                   GTK_ACCESSIBLE_ROLE_PRESENTATION);
  fixture_done (&f);
}

/* An action that has no page that way does nothing; one that has turns the page and announces. */
static void
test_actions_on_first_middle_last (void)
{
  Fixture f;

  fixture_init (&f, TRUE, FALSE);
  go_to (&f, 0);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.previous", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[0]);
  g_assert_cmpuint (announced.count, ==, 0);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[1]);
  g_assert_cmpuint (announced.count, ==, 1);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[2]);
  announced.count = 0;
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[2]);
  g_assert_cmpuint (announced.count, ==, 0);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.previous", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[1]);
  fixture_done (&f);
}

static void
test_announcement_at_landing (void)
{
  Fixture f;

  fixture_init (&f, TRUE, TRUE);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  /* The mnemonic's underscore is not read out. */
  g_assert_cmpstr (announced.message, ==, "Second");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  g_assert_true (announced.accessible == GTK_ACCESSIBLE (f.pager));
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_cmpuint (announced.count, ==, 2);
  g_assert_cmpstr (announced.message, ==, "Third");
  fixture_done (&f);
}

static void
test_untitled_page (void)
{
  Fixture f;

  fixture_init (&f, FALSE, FALSE);
  go_to (&f, 1);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Page 3");
  fixture_done (&f);
}

static void
test_nothing_announced (void)
{
  Fixture f;

  /* M8 */
  fixture_init (&f, TRUE, FALSE);
  priel_view_pager_hold (f.pager, 40);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 0);
  /* M10 */
  priel_view_pager_hold (f.pager, 100);
  priel_view_pager_cancel (f.pager);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 0);
  /* M12 */
  priel_view_pager_hold (f.pager, 100);
  adw_view_stack_set_visible_child (f.stack, f.pages[2]);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 0);
  /* A click on the stack's switcher is the stack's own change. */
  adw_view_stack_set_visible_child (f.stack, f.pages[0]);
  spin (300);
  g_assert_cmpuint (announced.count, ==, 0);
  fixture_done (&f);
}

static void
test_every_page_with_enabled_false (void)
{
  Fixture f;

  fixture_init (&f, TRUE, FALSE);
  priel_view_pager_set_enabled (f.pager, FALSE);
  g_assert_false (priel_view_pager_get_openable (f.pager, 1));
  g_assert_false (priel_view_pager_get_openable (f.pager, -1));
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.next", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[2]);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.previous", NULL);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.previous", NULL);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[0]);
  adw_view_stack_set_visible_child (f.stack, f.pages[1]);
  g_assert_true (adw_view_stack_get_visible_child (f.stack) == f.pages[1]);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-view-pager/roles", test_roles);
  g_test_add_func ("/a11y-view-pager/actions-on-first-middle-last", test_actions_on_first_middle_last);
  g_test_add_func ("/a11y-view-pager/announcement-at-landing", test_announcement_at_landing);
  g_test_add_func ("/a11y-view-pager/untitled-page", test_untitled_page);
  g_test_add_func ("/a11y-view-pager/nothing-announced", test_nothing_announced);
  g_test_add_func ("/a11y-view-pager/every-page-with-enabled-false", test_every_page_with_enabled_false);
  return g_test_run ();
}
