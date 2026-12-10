/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The row's second strip (docs/design/sidebar-gesture.md, "The second strip, exactly"): on a root
 * page, a touch that starts inside the show strip of a collapsed AdwOverlaySplitView does not open
 * the side of the row that points at the sidebar. The same touch outside the strip does, and so
 * does one with the sidebar open or docked, with the gesture off, or a scroll. Each case feeds the
 * tracker the touch the row prepared for and reads whether it claims. */

#include <adwaita.h>
#include <priel.h>

#include "ebb-swipe-tracker-private.h"
#include "priel-swipe-bin-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget           *window;
  AdwOverlaySplitView *split;
  PrielSwipeBin       *bin;
  gboolean             rtl;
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

static void
fixture_init (Fixture    *f,
              gboolean    rtl,
              GtkPackType position,
              gboolean    collapsed,
              gboolean    show_sidebar,
              gboolean    show_gesture)
{
  GtkWidget *nav = adw_navigation_view_new ();
  GtkWidget *page;
  GtkWidget *content = gtk_label_new ("Row");

  memset (f, 0, sizeof *f);
  f->rtl = rtl;
  gtk_widget_set_default_direction (rtl ? GTK_TEXT_DIR_RTL : GTK_TEXT_DIR_LTR);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);

  gtk_widget_set_size_request (content, -1, 75);
  {
    PrielSwipeAction *start = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Mark as Read", "icon-name",
                                            "mail-read-symbolic", "action-name", "test.start", NULL);
    PrielSwipeAction *end = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Delete", "icon-name",
                                          "user-trash-symbolic", "action-name", "test.end", NULL);

    f->bin = PRIEL_SWIPE_BIN (g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", content, "start-action", start,
                                            "end-action", end, NULL));
    g_object_unref (start);
    g_object_unref (end);
  }
  gtk_widget_set_valign (GTK_WIDGET (f->bin), GTK_ALIGN_START);

  f->split = ADW_OVERLAY_SPLIT_VIEW (adw_overlay_split_view_new ());
  adw_overlay_split_view_set_content (f->split, GTK_WIDGET (f->bin));
  adw_overlay_split_view_set_sidebar (f->split, gtk_label_new ("Sidebar"));
  adw_overlay_split_view_set_sidebar_position (f->split, position);
  adw_overlay_split_view_set_collapsed (f->split, collapsed);
  adw_overlay_split_view_set_show_sidebar (f->split, show_sidebar);
  adw_overlay_split_view_set_enable_show_gesture (f->split, show_gesture);

  page = GTK_WIDGET (adw_navigation_page_new (GTK_WIDGET (f->split), "Root"));
  adw_navigation_view_add (ADW_NAVIGATION_VIEW (nav), ADW_NAVIGATION_PAGE (page));

  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 400);
  gtk_window_set_child (GTK_WINDOW (f->window), nav);
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->bin)) && gtk_widget_get_width (GTK_WIDGET (f->bin)) > 0); i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
  gtk_widget_set_default_direction (GTK_TEXT_DIR_LTR);
}

/* Where the show strip is, and a place well inside the row beyond it. */
static double
strip_x (Fixture    *f,
         GtkPackType position)
{
  gboolean left = (position == GTK_PACK_START) != f->rtl;
  int      width = gtk_widget_get_width (GTK_WIDGET (f->bin));

  return left ? 10 : width - 10;
}

static double
beyond_x (Fixture    *f,
          GtkPackType position)
{
  gboolean left = (position == GTK_PACK_START) != f->rtl;
  int      width = gtk_widget_get_width (GTK_WIDGET (f->bin));

  return left ? 100 : width - 100;
}

/* Whether a touch at X, a drag of 20 px towards the side's open direction, is claimed by the row. */
static gboolean
claims (Fixture       *f,
        PrielSwipeSide side,
        double         x)
{
  EbbSwipeTracker *tracker = priel_swipe_bin_get_tracker (f->bin);
  /* The start side opens towards the end: right in LTR, left in RTL. */
  double   dx = ((side == PRIEL_SWIPE_SIDE_START) != f->rtl) ? 20 : -20;
  gboolean claimed;

  priel_swipe_bin_prepare_touch_at (f->bin, x, 20);
  ebb_swipe_tracker_feed_begin (tracker, EBB_DEVICE_TOUCHSCREEN, 0);
  claimed = ebb_swipe_tracker_feed_update (tracker, dx, 0, 20) == EBB_SWIPE_STATE_ACTIVE;
  ebb_swipe_tracker_feed_cancel (tracker);
  for (int i = 0; i < 400 && priel_swipe_bin_get_phase (f->bin) != PRIEL_SWIPE_PHASE_REST; i++)
    spin (10);
  spin (50);
  return claimed;
}

static void
check_strip (gboolean    rtl,
             GtkPackType position)
{
  Fixture        f;
  PrielSwipeSide towards = position == GTK_PACK_START ? PRIEL_SWIPE_SIDE_START : PRIEL_SWIPE_SIDE_END;
  PrielSwipeSide away = position == GTK_PACK_START ? PRIEL_SWIPE_SIDE_END : PRIEL_SWIPE_SIDE_START;

  fixture_init (&f, rtl, position, TRUE, FALSE, TRUE);
  g_assert_false (claims (&f, towards, strip_x (&f, position)));
  g_assert_true (claims (&f, towards, beyond_x (&f, position)));
  /* The other side is the row's own, strip or not. */
  g_assert_true (claims (&f, away, strip_x (&f, position)));
  /* A scroll has no position. */
  g_assert_true (claims (&f, towards, -1));
  fixture_done (&f);
}

static void
test_strip_ltr_start (void)
{
  check_strip (FALSE, GTK_PACK_START);
}

static void
test_strip_rtl_start (void)
{
  check_strip (TRUE, GTK_PACK_START);
}

static void
test_strip_ltr_end (void)
{
  check_strip (FALSE, GTK_PACK_END);
}

static void
test_strip_rtl_end (void)
{
  check_strip (TRUE, GTK_PACK_END);
}

static void
test_docked_leaves_row (void)
{
  Fixture f;

  fixture_init (&f, FALSE, GTK_PACK_START, FALSE, TRUE, TRUE);
  g_assert_true (claims (&f, PRIEL_SWIPE_SIDE_START, strip_x (&f, GTK_PACK_START)));
  fixture_done (&f);
}

static void
test_open_sidebar_leaves_row (void)
{
  Fixture f;

  fixture_init (&f, FALSE, GTK_PACK_START, TRUE, TRUE, TRUE);
  g_assert_cmpfloat (adw_swipeable_get_progress (ADW_SWIPEABLE (f.split)), ==, 1.0);
  g_assert_true (claims (&f, PRIEL_SWIPE_SIDE_START, strip_x (&f, GTK_PACK_START)));
  fixture_done (&f);
}

static void
test_gesture_off_leaves_row (void)
{
  Fixture f;

  fixture_init (&f, FALSE, GTK_PACK_START, TRUE, FALSE, FALSE);
  g_assert_true (claims (&f, PRIEL_SWIPE_SIDE_START, strip_x (&f, GTK_PACK_START)));
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/swipe-bin-second-strip/ltr-start", test_strip_ltr_start);
  g_test_add_func ("/swipe-bin-second-strip/rtl-start", test_strip_rtl_start);
  g_test_add_func ("/swipe-bin-second-strip/ltr-end", test_strip_ltr_end);
  g_test_add_func ("/swipe-bin-second-strip/rtl-end", test_strip_rtl_end);
  g_test_add_func ("/swipe-bin-second-strip/docked", test_docked_leaves_row);
  g_test_add_func ("/swipe-bin-second-strip/open", test_open_sidebar_leaves_row);
  g_test_add_func ("/swipe-bin-second-strip/gesture-off", test_gesture_off_leaves_row);
  return g_test_run ();
}
