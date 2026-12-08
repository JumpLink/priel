/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielKeyboardInset on real widgets: without a shell the bottom widget is never touched; a
 * motion moves it on the frame clock by a transform alone, the layout changes once, and the
 * scroller stays at its end. Runs under headless-run, whose private session bus has no
 * vibeos.Shell. */

#include <adwaita.h>
#include <priel.h>

#include "priel-keyboard-inset-private.h"

#define MS 1000

typedef struct
{
  GtkWidget          *window;
  GtkWidget          *scroller;
  GtkWidget          *bottom;
  PrielKeyboardInset *inset;
} Fixture;

static gboolean
wait_for (gboolean (*cond) (Fixture *),
          Fixture *f)
{
  gint64 until = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;

  while (!cond (f) && g_get_monotonic_time () < until)
    g_main_context_iteration (NULL, TRUE);
  return cond (f);
}

static gboolean
ready (Fixture *f)
{
  return gtk_widget_get_mapped (f->bottom) && gtk_widget_get_height (f->scroller) > 0;
}

static gboolean
bound (Fixture *f)
{
  return priel_keyboard_inset_get_bound (f->inset);
}

static gboolean
idle (Fixture *f)
{
  return !priel_keyboard_inset_get_moving (f->inset);
}

static void
frames (Fixture *f,
        int      n)
{
  GdkFrameClock *clock = gtk_widget_get_frame_clock (f->window);

  for (int i = 0; i < n; i++) {
    gint64 frame = gdk_frame_clock_get_frame_counter (clock);

    gtk_widget_queue_draw (f->window);
    while (gdk_frame_clock_get_frame_counter (clock) == frame)
      g_main_context_iteration (NULL, TRUE);
  }
}

static double
bottom_y (Fixture *f)
{
  graphene_rect_t bounds;

  g_assert_true (gtk_widget_compute_bounds (f->bottom, f->window, &bounds));
  return bounds.origin.y;
}

static double
to_end (Fixture *f)
{
  GtkAdjustment *adj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (f->scroller));

  return gtk_adjustment_get_upper (adj) - gtk_adjustment_get_page_size (adj) -
         gtk_adjustment_get_value (adj);
}

static void
fixture_setup (Fixture *f)
{
  GtkWidget     *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget     *list = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkAdjustment *adj;

  for (int i = 0; i < 60; i++) {
    char *text = g_strdup_printf ("Message %d", i);

    gtk_box_append (GTK_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  f->scroller = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (f->scroller), list);
  gtk_widget_set_vexpand (f->scroller, TRUE);
  f->bottom = gtk_entry_new ();
  gtk_widget_set_margin_bottom (f->bottom, 12);
  gtk_box_append (GTK_BOX (box), f->scroller);
  gtk_box_append (GTK_BOX (box), f->bottom);

  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 700);
  gtk_window_set_child (GTK_WINDOW (f->window), box);
  gtk_window_present (GTK_WINDOW (f->window));
  g_assert_true (wait_for (ready, f));

  f->inset = priel_keyboard_inset_new (GTK_WINDOW (f->window));
  priel_keyboard_inset_assume_active (f->inset);
  priel_keyboard_inset_set_bottom_widget (f->inset, f->bottom);
  priel_keyboard_inset_set_scroller (f->inset, GTK_SCROLLED_WINDOW (f->scroller));
  g_assert_true (wait_for (bound, f));

  adj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (f->scroller));
  gtk_adjustment_set_value (adj, gtk_adjustment_get_upper (adj));
  frames (f, 2);
}

static void
fixture_teardown (Fixture *f)
{
  g_clear_object (&f->inset);
  gtk_window_destroy (GTK_WINDOW (f->window));
}

/* No shell on this bus: no inset, no margin, no transform. */
static void
test_no_shell (void)
{
  Fixture f = { 0 };
  double  y;

  fixture_setup (&f);
  y = bottom_y (&f);
  frames (&f, 5);
  g_assert_false (priel_keyboard_inset_get_available (f.inset));
  g_assert_cmpint (priel_keyboard_inset_get_inset (f.inset), ==, 0);
  g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 12);
  g_assert_cmpfloat (bottom_y (&f), ==, y);
  fixture_teardown (&f);
}

static void
check_frame (Fixture *f,
             double   rest)
{
  double translation = priel_keyboard_inset_get_translation (f->inset);

  /* The bottom widget is where its layout puts it plus the transform: nothing else moved. */
  g_assert_cmpfloat_with_epsilon (bottom_y (f), rest + translation, 0.01);
}

/* Show and hide on the frame clock: the composer follows the keys frame by frame and the layout
 * changes once each way; the transcript stays at its end. */
static void
test_show_hide (void)
{
  Fixture f = { 0 };
  double  y, scroller_height;
  int     sampled = 0;

  fixture_setup (&f);
  y = bottom_y (&f);
  scroller_height = gtk_widget_get_height (f.scroller);
  g_assert_cmpfloat (to_end (&f), <, 0.5);

  priel_keyboard_inset_feed_motion (f.inset, 0, 300, g_get_monotonic_time (), 200, "ease-out-cubic");
  while (priel_keyboard_inset_get_moving (f.inset)) {
    frames (&f, 1);
    if (priel_keyboard_inset_get_moving (f.inset)) {
      check_frame (&f, y);
      g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 12);
      g_assert_cmpfloat (gtk_widget_get_height (f.scroller), ==, scroller_height);
      sampled++;
    }
  }
  g_assert_cmpint (sampled, >, 0);
  frames (&f, 2);
  g_assert_cmpint (priel_keyboard_inset_get_inset (f.inset), ==, 300);
  g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 312);
  g_assert_cmpfloat (priel_keyboard_inset_get_translation (f.inset), ==, 0);
  g_assert_cmpfloat_with_epsilon (bottom_y (&f), y - 300, 0.01);
  g_assert_cmpfloat_with_epsilon (gtk_widget_get_height (f.scroller), scroller_height - 300, 0.01);
  g_assert_cmpfloat (to_end (&f), <, 0.5);

  priel_keyboard_inset_feed_motion (f.inset, 300, 0, g_get_monotonic_time (), 190, "ease-in-quad");
  g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 12);
  frames (&f, 1);
  sampled = 0;
  while (priel_keyboard_inset_get_moving (f.inset)) {
    check_frame (&f, y);
    frames (&f, 1);
    sampled++;
  }
  g_assert_cmpint (sampled, >, 0);
  frames (&f, 2);
  g_assert_cmpfloat_with_epsilon (bottom_y (&f), y, 0.01);
  g_assert_cmpfloat (to_end (&f), <, 0.5);
  g_assert_true (wait_for (idle, &f));

  /* Unset, the widget gets its own margin back. */
  priel_keyboard_inset_feed_motion (f.inset, 0, 200, g_get_monotonic_time (), 0, "linear");
  g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 212);
  priel_keyboard_inset_set_bottom_widget (f.inset, NULL);
  g_assert_cmpint (gtk_widget_get_margin_bottom (f.bottom), ==, 12);
  fixture_teardown (&f);
}

int
main (int   argc,
      char *argv[])
{
  gtk_test_init (&argc, &argv, NULL);
  adw_init ();

  g_test_add_func ("/keyboard-inset-display/no-shell", test_no_shell);
  g_test_add_func ("/keyboard-inset-display/show-hide", test_show_hide);

  return g_test_run ();
}
