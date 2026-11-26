/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielSwipeBin and assistive technology (docs/design/swipe-bin.md, "Accessibility"): the role,
 * the menu for zero, one and two actions, the two widget actions and their enabled state, the
 * announcement of both kinds of commit and its absence for M15 and a cancel, and the icon at a
 * doubled text scale. */

#include <adwaita.h>
#include <priel.h>

#include "priel-announce-private.h"
#include "priel-swipe-bin-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget        *window;
  PrielSwipeBin    *bin;
  PrielSwipeAction *start;
  PrielSwipeAction *end;
  guint             started;
  guint             ended;
} Fixture;

typedef struct
{
  guint                             count;
  char                             *message;
  GtkAccessibleAnnouncementPriority priority;
  GtkAccessible                    *accessible;
} Announced;

static Announced announced;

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
settle (Fixture *f)
{
  for (int i = 0; i < 400 && priel_swipe_bin_get_phase (f->bin) != PRIEL_SWIPE_PHASE_REST; i++)
    spin (10);
  spin (50);
}

static void
on_announce (GtkAccessible                    *accessible,
             const char                       *message,
             GtkAccessibleAnnouncementPriority priority,
             gpointer user_data                G_GNUC_UNUSED)
{
  announced.count++;
  g_free (announced.message);
  announced.message = g_strdup (message);
  announced.priority = priority;
  announced.accessible = accessible;
}

static void
on_start (GSimpleAction *a G_GNUC_UNUSED, GVariant *p G_GNUC_UNUSED, gpointer data)
{
  ((Fixture *) data)->started++;
}

static void
on_end (GSimpleAction *a G_GNUC_UNUSED, GVariant *p G_GNUC_UNUSED, gpointer data)
{
  ((Fixture *) data)->ended++;
}

static void
fixture_init (Fixture *f)
{
  GSimpleActionGroup *group = g_simple_action_group_new ();
  GSimpleAction      *sa = g_simple_action_new ("start", NULL);
  GSimpleAction      *ea = g_simple_action_new ("end", NULL);
  GtkWidget          *content = gtk_label_new ("Row");
  GtkWidget          *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  memset (f, 0, sizeof *f);
  g_free (announced.message);
  memset (&announced, 0, sizeof announced);
  priel_announce_set_hook (on_announce, NULL);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, "gtk-xft-dpi", 98304, NULL);
  g_signal_connect (sa, "activate", G_CALLBACK (on_start), f);
  g_signal_connect (ea, "activate", G_CALLBACK (on_end), f);
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (sa));
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (ea));
  g_object_unref (sa);
  g_object_unref (ea);

  gtk_widget_set_size_request (content, -1, 75);
  f->start = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "_Mark as Read", "icon-name", "mail-read-symbolic",
                           "action-name", "test.start", NULL);
  f->end = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Delete", "icon-name", "user-trash-symbolic",
                         "action-name", "test.end", "role", PRIEL_SWIPE_ROLE_DESTRUCTIVE, "dismisses", TRUE, NULL);
  f->bin = PRIEL_SWIPE_BIN (g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", content,
                                          "start-action", f->start, "end-action", f->end, NULL));
  gtk_widget_set_valign (GTK_WIDGET (f->bin), GTK_ALIGN_START);
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (f->bin));

  f->window = gtk_window_new ();
  gtk_widget_insert_action_group (f->window, "test", G_ACTION_GROUP (group));
  g_object_unref (group);
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 300);
  gtk_window_set_child (GTK_WINDOW (f->window), box);
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->bin)) && gtk_widget_get_width (GTK_WIDGET (f->bin)) > 0); i++)
    spin (10);
  spin (200);
}

static void
fixture_done (Fixture *f)
{
  priel_announce_set_hook (NULL, NULL);
  g_object_set (gtk_settings_get_default (), "gtk-xft-dpi", -1, NULL);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static void
test_role (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.bin)), ==, GTK_ACCESSIBLE_ROLE_GROUP);
  fixture_done (&f);
}

static char *
item_label (GMenuModel *m, int i)
{
  char *label = NULL;

  g_menu_model_get_item_attribute (m, i, G_MENU_ATTRIBUTE_LABEL, "s", &label);
  return label;
}

static void
assert_label (GMenuModel *m, int i, const char *expected)
{
  g_autofree char *label = item_label (m, i);

  g_assert_cmpstr (label, ==, expected);
}

static void
test_menu (void)
{
  Fixture     f;
  GMenuModel *m;

  fixture_init (&f);
  m = priel_swipe_bin_get_menu_model (f.bin);
  g_assert_cmpint (g_menu_model_get_n_items (m), ==, 2);
  assert_label (m, 0, "_Mark as Read");
  assert_label (m, 1, "Delete");

  g_object_set (f.end, "title", "Remove", NULL);
  assert_label (m, 1, "Remove");

  g_object_set (f.bin, "end-action", NULL, NULL);
  g_assert_cmpint (g_menu_model_get_n_items (m), ==, 1);
  g_object_set (f.bin, "start-action", NULL, NULL);
  g_assert_cmpint (g_menu_model_get_n_items (m), ==, 0);
  fixture_done (&f);
}

static void
test_menu_action_names (void)
{
  Fixture     f;
  GMenuModel *m;

  fixture_init (&f);
  m = priel_swipe_bin_get_menu_model (f.bin);
  for (int i = 0; i < 2; i++) {
    g_autofree char *action = NULL;

    g_assert_true (g_menu_model_get_item_attribute (m, i, G_MENU_ATTRIBUTE_ACTION, "s", &action));
    g_assert_cmpstr (action, ==, i == 0 ? "test.start" : "test.end");
  }
  fixture_done (&f);
}

static void
test_widget_actions (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_true (gtk_widget_activate_action (GTK_WIDGET (f.bin), "swipe.start", NULL));
  g_assert_true (gtk_widget_activate_action (GTK_WIDGET (f.bin), "swipe.end", NULL));
  spin (50);
  g_assert_cmpuint (f.started, ==, 1);
  g_assert_cmpuint (f.ended, ==, 1);

  g_object_set (f.bin, "end-action", NULL, NULL);
  gtk_widget_activate_action (GTK_WIDGET (f.bin), "swipe.end", NULL);
  spin (50);
  g_assert_cmpuint (f.ended, ==, 1);
  g_assert_cmpuint (announced.count, ==, 0);
  fixture_done (&f);
}

static void
test_announce_commit_back (void)
{
  Fixture f;

  fixture_init (&f);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_START, 100, FALSE, 0);
  priel_swipe_bin_release (f.bin, 1667);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Mark as Read");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  g_assert_true (announced.accessible == GTK_ACCESSIBLE (f.bin));
  g_assert_cmpuint (f.started, ==, 1);
  fixture_done (&f);
}

static void
test_announce_dismiss (void)
{
  Fixture f;

  fixture_init (&f);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_END, 250, FALSE, 0);
  priel_swipe_bin_release (f.bin, 800);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Delete");
  g_assert_cmpint (announced.priority, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  fixture_done (&f);
}

static void
test_silent_cancel_and_activation (void)
{
  Fixture f;

  fixture_init (&f);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_START, 20, FALSE, 0);
  priel_swipe_bin_release (f.bin, 0);
  settle (&f);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_END, 250, FALSE, 0);
  priel_swipe_bin_cancel (f.bin);
  settle (&f);
  gtk_widget_activate_action (GTK_WIDGET (f.bin), "swipe.start", NULL);
  spin (50);
  g_assert_cmpuint (announced.count, ==, 0);
  g_assert_cmpuint (f.started, ==, 1);
  fixture_done (&f);
}

static void
test_icon_large_text (void)
{
  Fixture         f;
  graphene_rect_t r;
  GtkWidget      *image;

  fixture_init (&f);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_START, 100, FALSE, 0);
  spin (100);
  image = priel_swipe_bin_get_strip_image (f.bin);
  g_assert_nonnull (image);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (image)), ==, GTK_ACCESSIBLE_ROLE_PRESENTATION);
  g_assert_true (gtk_widget_compute_bounds (image, GTK_WIDGET (f.bin), &r));
  g_assert_cmpfloat_with_epsilon (r.size.width, 16, 0.5);
  g_assert_cmpfloat_with_epsilon (r.size.height, 16, 0.5);
  g_assert_cmpfloat_with_epsilon (r.origin.y + r.size.height / 2, gtk_widget_get_height (GTK_WIDGET (f.bin)) / 2.0, 1.0);
  g_assert_cmpfloat (r.origin.y, >=, 0);
  g_assert_cmpfloat (r.origin.y + r.size.height, <=, gtk_widget_get_height (GTK_WIDGET (f.bin)));
  priel_swipe_bin_cancel (f.bin);
  settle (&f);
  fixture_done (&f);
}

static void
test_rtl (void)
{
  Fixture         f;
  graphene_rect_t r;
  GtkWidget      *image;
  int             width;

  gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);
  fixture_init (&f);
  width = gtk_widget_get_width (GTK_WIDGET (f.bin));
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_START, 100, FALSE, 0);
  spin (100);
  image = priel_swipe_bin_get_strip_image (f.bin);
  g_assert_true (gtk_widget_compute_bounds (image, GTK_WIDGET (f.bin), &r));
  /* the start side is the right edge, the icon 14 px in from it */
  g_assert_cmpfloat_with_epsilon (r.origin.x + r.size.width, width - 14, 1.0);
  priel_swipe_bin_cancel (f.bin);
  settle (&f);

  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_END, 100, FALSE, 0);
  spin (100);
  image = priel_swipe_bin_get_strip_image (f.bin);
  g_assert_true (gtk_widget_compute_bounds (image, GTK_WIDGET (f.bin), &r));
  g_assert_cmpfloat_with_epsilon (r.origin.x, 14, 1.0);
  priel_swipe_bin_cancel (f.bin);
  settle (&f);
  g_assert_cmpint (gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (f.bin)), ==, GTK_ACCESSIBLE_ROLE_GROUP);
  fixture_done (&f);
  gtk_widget_set_default_direction (GTK_TEXT_DIR_LTR);
}

static void
test_animations_off (void)
{
  Fixture f;

  fixture_init (&f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_END, 250, FALSE, 0);
  priel_swipe_bin_release (f.bin, 800);
  g_assert_cmpint (priel_swipe_bin_get_phase (f.bin), ==, PRIEL_SWIPE_PHASE_REST);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Delete");
  g_assert_cmpuint (f.ended, ==, 1);
  fixture_done (&f);
}

static void
test_reduced_motion (void)
{
  Fixture f;

  fixture_init (&f);
  g_object_set (gtk_settings_get_default (), "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_REDUCE, NULL);
  priel_swipe_bin_hold (f.bin, PRIEL_SWIPE_SIDE_END, 250, FALSE, 0);
  priel_swipe_bin_release (f.bin, 800);
  /* the spring that continues the finger stays, the announcement waits for it */
  g_assert_cmpint (priel_swipe_bin_get_phase (f.bin), !=, PRIEL_SWIPE_PHASE_REST);
  g_assert_cmpuint (announced.count, ==, 0);
  settle (&f);
  g_assert_cmpuint (announced.count, ==, 1);
  g_assert_cmpstr (announced.message, ==, "Delete");
  g_object_set (gtk_settings_get_default (), "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-swipe-bin/role", test_role);
  g_test_add_func ("/a11y-swipe-bin/menu", test_menu);
  g_test_add_func ("/a11y-swipe-bin/menu-action-names", test_menu_action_names);
  g_test_add_func ("/a11y-swipe-bin/widget-actions", test_widget_actions);
  g_test_add_func ("/a11y-swipe-bin/announce-commit-back", test_announce_commit_back);
  g_test_add_func ("/a11y-swipe-bin/announce-dismiss", test_announce_dismiss);
  g_test_add_func ("/a11y-swipe-bin/silent-cancel-and-activation", test_silent_cancel_and_activation);
  g_test_add_func ("/a11y-swipe-bin/icon-large-text", test_icon_large_text);
  g_test_add_func ("/a11y-swipe-bin/rtl", test_rtl);
  g_test_add_func ("/a11y-swipe-bin/animations-off", test_animations_off);
  g_test_add_func ("/a11y-swipe-bin/reduced-motion", test_reduced_motion);
  return g_test_run ();
}
