/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielViewPager's motion table M1 to M14 (docs/design/view-pager.md) through the test seam: one
 * test per row, the pager put at an offset and released without a touch. */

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
  guint                 announced;
  guint                 changes;
} Fixture;

static Fixture *current;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_announce (GtkAccessible *a G_GNUC_UNUSED, const char *m G_GNUC_UNUSED, GtkAccessibleAnnouncementPriority p, gpointer data)
{
  g_assert_cmpint (p, ==, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  ((Fixture *) data)->announced++;
}

static void
on_changed (GObject *o G_GNUC_UNUSED, GParamSpec *p G_GNUC_UNUSED, gpointer data)
{
  ((Fixture *) data)->changes++;
}

static void
fixture_init (Fixture *f)
{
  static const char *const names[] = { "a", "b", "c" };
  GtkWidget               *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget               *switcher = adw_view_switcher_new ();

  memset (f, 0, sizeof *f);
  current = f;
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE,
                "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, NULL);
  f->stack = ADW_VIEW_STACK (adw_view_stack_new ());
  for (int i = 0; i < 3; i++) {
    f->pages[i] = gtk_label_new (names[i]);
    adw_view_stack_add_titled (f->stack, f->pages[i], names[i], names[i]);
  }
  adw_view_stack_set_visible_child (f->stack, f->pages[1]);
  adw_view_switcher_set_stack (ADW_VIEW_SWITCHER (switcher), f->stack);
  f->pager = PRIEL_VIEW_PAGER (priel_view_pager_new ());
  priel_view_pager_set_stack (f->pager, f->stack);
  f->bin = g_object_new (PRIEL_TYPE_VIEW_SWITCHER_BIN, "child", switcher, "pager", f->pager, NULL);
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (f->bin));
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (f->pager));
  gtk_widget_set_vexpand (GTK_WIDGET (f->pager), TRUE);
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
  g_signal_connect (f->stack, "notify::visible-child", G_CALLBACK (on_changed), f);
  priel_announce_set_hook (on_announce, f);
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

static GtkWidget *
visible (Fixture *f)
{
  return adw_view_stack_get_visible_child (f->stack);
}

static void
assert_rest (Fixture *f)
{
  g_assert_cmpint (priel_view_pager_get_phase (f->pager), ==, PRIEL_VIEW_PHASE_REST);
  g_assert_cmpint (priel_view_pager_get_offset (f->pager), ==, 0);
  g_assert_null (priel_view_pager_get_neighbour (f->pager));
  g_assert_false (priel_view_switcher_bin_is_sliding (f->bin));
}

static void
assert_spring (Fixture *f, double to)
{
  PrielViewMotion m;

  priel_view_pager_get_motion (f->pager, &m);
  g_assert_true (m.running);
  g_assert_cmpfloat (m.value_to, ==, to);
  g_assert_cmpfloat (m.damping, ==, 1);
  g_assert_cmpfloat (m.mass, ==, 1);
  g_assert_cmpfloat (m.stiffness, ==, 1000);
  g_assert_true (m.clamp);
}

static void
test_m1_claim (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 1);
  g_assert_true (priel_view_pager_get_neighbour (f.pager) == f.pages[2]);
  g_assert_true (priel_view_pager_get_start_page (f.pager) == f.pages[1]);
  g_assert_true (priel_view_switcher_bin_is_sliding (f.bin));
  fixture_done (&f);
}

static void
test_m2_follow (void)
{
  Fixture         f;
  graphene_rect_t a, b;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 40);
  spin (50);
  g_assert_true (priel_view_switcher_bin_get_indicator_bounds (f.bin, &a));
  priel_view_pager_hold (f.pager, 120);
  spin (50);
  g_assert_cmpint (priel_view_pager_get_offset (f.pager), ==, 120);
  g_assert_cmpfloat (priel_view_switcher_bin_get_fraction (f.bin), ==, priel_view_pager_get_fraction (f.pager));
  g_assert_true (priel_view_switcher_bin_get_indicator_bounds (f.bin, &b));
  g_assert_cmpfloat (b.origin.x, >, a.origin.x);
  fixture_done (&f);
}

static void
test_m3_sign_change (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 60);
  g_assert_true (priel_view_pager_get_neighbour (f.pager) == f.pages[2]);
  priel_view_pager_hold (f.pager, -60);
  g_assert_true (priel_view_pager_get_neighbour (f.pager) == f.pages[0]);
  fixture_done (&f);

  /* With no page on the other side nothing changes and the offset holds at 0. */
  fixture_init (&f);
  adw_view_stack_set_visible_child (f.stack, f.pages[0]);
  spin (300);
  priel_view_pager_hold (f.pager, 60);
  priel_view_pager_hold (f.pager, -60);
  g_assert_cmpint (priel_view_pager_get_offset (f.pager), ==, 0);
  g_assert_true (priel_view_pager_get_neighbour (f.pager) == f.pages[1]);
  fixture_done (&f);
}

static void
test_m4_forward (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_FORWARD);
  assert_spring (&f, 1);
  fixture_done (&f);
}

static void
test_m5_back (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 40);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_BACK);
  assert_spring (&f, 0);
  fixture_done (&f);
}

static void
test_m6_through (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, -60);
  priel_view_pager_release (f.pager, 3000, EBB_DEVICE_TOUCHSCREEN);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_THROUGH);
  assert_spring (&f, 1);
  settle (&f);
  g_assert_true (visible (&f) == f.pages[2]);
  assert_rest (&f);
  fixture_done (&f);
}

static void
test_m7_landing (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  for (int i = 0; i < 300 && visible (&f) == f.pages[1]; i++)
    spin (2);
  g_assert_true (visible (&f) == f.pages[2]);
  g_assert_cmpuint (f.announced, ==, 1);
  g_assert_cmpuint (f.changes, ==, 1);
  settle (&f);
  assert_rest (&f);
  g_assert_false (priel_view_switcher_bin_is_landed (f.bin));
  fixture_done (&f);
}

static void
test_m8_return (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 40);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  settle (&f);
  g_assert_true (visible (&f) == f.pages[1]);
  g_assert_cmpuint (f.changes, ==, 0);
  g_assert_cmpuint (f.announced, ==, 0);
  assert_rest (&f);
  fixture_done (&f);
}

static void
test_m9_second_touch (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  spin (30);
  priel_view_pager_hold (f.pager, 20);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_DRAG);
  g_assert_true (visible (&f) == f.pages[1]);
  g_assert_true (priel_view_pager_get_start_page (f.pager) == f.pages[1]);
  priel_view_pager_hold (f.pager, -20);
  g_assert_true (priel_view_pager_get_neighbour (f.pager) == f.pages[0]);
  fixture_done (&f);
}

static void
test_m10_cancel (void)
{
  Fixture         f;
  PrielViewMotion m;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 100);
  priel_view_pager_cancel (f.pager);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_BACK);
  priel_view_pager_get_motion (f.pager, &m);
  g_assert_cmpfloat (m.initial_velocity, ==, 0);
  assert_spring (&f, 0);
  settle (&f);
  g_assert_cmpuint (f.announced, ==, 0);
  assert_rest (&f);
  fixture_done (&f);

  /* A neighbour hidden during a settle turns it round. */
  fixture_init (&f);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  gtk_widget_set_visible (f.pages[2], FALSE);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_BACK);
  settle (&f);
  g_assert_true (visible (&f) == f.pages[1]);
  g_assert_cmpuint (f.announced, ==, 0);
  fixture_done (&f);
}

static void
test_m11_unmap (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 200);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  gtk_widget_set_visible (f.window, FALSE);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  g_assert_true (visible (&f) == f.pages[2]);
  fixture_done (&f);

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 40);
  priel_view_pager_release (f.pager, 0, EBB_DEVICE_TOUCHSCREEN);
  gtk_widget_set_visible (f.window, FALSE);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  g_assert_true (visible (&f) == f.pages[1]);
  fixture_done (&f);
}

static void
test_m12_drop (void)
{
  Fixture f;

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 100);
  adw_view_stack_set_visible_child (f.stack, f.pages[0]);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  g_assert_cmpint (priel_view_pager_get_offset (f.pager), ==, 0);
  g_assert_cmpuint (f.announced, ==, 0);
  fixture_done (&f);

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 100);
  gtk_widget_set_visible (f.pages[1], FALSE);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  fixture_done (&f);

  fixture_init (&f);
  priel_view_pager_hold (f.pager, 100);
  priel_view_pager_set_stack (f.pager, NULL);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  fixture_done (&f);
}

static void
test_m13_no_page_that_way (void)
{
  Fixture f;

  fixture_init (&f);
  adw_view_stack_set_visible_child (f.stack, f.pages[0]);
  spin (300);
  g_assert_false (priel_view_pager_get_openable (f.pager, -1));
  g_assert_true (priel_view_pager_get_openable (f.pager, 1));
  assert_rest (&f);
  fixture_done (&f);
}

static void
test_m14_page_without_swipe (void)
{
  Fixture f;

  fixture_init (&f);
  adw_view_stack_set_visible_child (f.stack, f.pages[2]);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  g_assert_cmpuint (f.announced, ==, 0);
  gtk_widget_activate_action (GTK_WIDGET (f.pager), "pager.previous", NULL);
  g_assert_true (visible (&f) == f.pages[1]);
  g_assert_cmpuint (f.announced, ==, 1);
  g_assert_cmpint (priel_view_pager_get_phase (f.pager), ==, PRIEL_VIEW_PHASE_REST);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/view-pager-motion/m1-claim", test_m1_claim);
  g_test_add_func ("/view-pager-motion/m2-follow", test_m2_follow);
  g_test_add_func ("/view-pager-motion/m3-sign-change", test_m3_sign_change);
  g_test_add_func ("/view-pager-motion/m4-forward", test_m4_forward);
  g_test_add_func ("/view-pager-motion/m5-back", test_m5_back);
  g_test_add_func ("/view-pager-motion/m6-through", test_m6_through);
  g_test_add_func ("/view-pager-motion/m7-landing", test_m7_landing);
  g_test_add_func ("/view-pager-motion/m8-return", test_m8_return);
  g_test_add_func ("/view-pager-motion/m9-second-touch", test_m9_second_touch);
  g_test_add_func ("/view-pager-motion/m10-cancel", test_m10_cancel);
  g_test_add_func ("/view-pager-motion/m11-unmap", test_m11_unmap);
  g_test_add_func ("/view-pager-motion/m12-drop", test_m12_drop);
  g_test_add_func ("/view-pager-motion/m13-no-page-that-way", test_m13_no_page_that_way);
  g_test_add_func ("/view-pager-motion/m14-page-without-swipe", test_m14_page_without_swipe);
  return g_test_run ();
}
