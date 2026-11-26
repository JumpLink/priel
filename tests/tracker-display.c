/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The tracker on real widgets, fed by touch injected through the private compositor (bench/inject).
 * What the seam cannot show: that a claim happens at the right moment and that an ancestor's
 * gesture keeps the sequences the tracker does not take. */

#include <adwaita.h>
#include <math.h>

#include "ebb-swipe-tracker.h"
#include "priel-adwaita-preset.h"

typedef struct
{
  guint  begins, updates, ends;
  double first_update;
} Seen;

static void
on_begin (EbbSwipeTracker *t G_GNUC_UNUSED,
          int device         G_GNUC_UNUSED,
          Seen              *seen)
{
  seen->begins++;
}

static void
on_update (EbbSwipeTracker *t G_GNUC_UNUSED,
           double             offset,
           int device         G_GNUC_UNUSED,
           Seen              *seen)
{
  if (seen->updates++ == 0)
    seen->first_update = offset;
}

static void
on_end (EbbSwipeTracker *t G_GNUC_UNUSED,
        double offset      G_GNUC_UNUSED,
        double velocity    G_GNUC_UNUSED,
        int device         G_GNUC_UNUSED,
        Seen              *seen)
{
  seen->ends++;
}

static EbbSwipeTracker *
attach (GtkWidget     *widget,
        GtkOrientation orientation,
        Seen          *seen)
{
  EbbPreset        preset;
  EbbSwipeTracker *t;

  priel_adwaita_preset (orientation == GTK_ORIENTATION_VERTICAL, &preset);
  t = ebb_swipe_tracker_new (widget, orientation, &preset);
  g_signal_connect (t, "begin", G_CALLBACK (on_begin), seen);
  g_signal_connect (t, "update", G_CALLBACK (on_update), seen);
  g_signal_connect (t, "end", G_CALLBACK (on_end), seen);
  return t;
}

static GtkWidget *
fill (void)
{
  GtkWidget *w = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_set_hexpand (w, TRUE);
  gtk_widget_set_vexpand (w, TRUE);
  return w;
}

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static GtkWidget *
show (GtkWidget *child)
{
  GtkWidget *window = gtk_window_new ();

  gtk_window_set_child (GTK_WINDOW (window), child);
  gtk_window_fullscreen (GTK_WINDOW (window));
  gtk_window_present (GTK_WINDOW (window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (child) && gtk_widget_get_width (child) > 0); i++)
    spin (10);
  spin (300);
  return window;
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

static void
on_played (GObject      *source,
           GAsyncResult *result,
           gpointer      played)
{
  g_free (g_data_input_stream_read_line_finish (G_DATA_INPUT_STREAM (source), result, NULL, NULL));
  *(gboolean *) played = TRUE;
}

/* The injector runs with --hold: it prints a line when the trace is played and keeps its virtual
 * touchscreen until its stdin closes. Without that, the device is removed the moment the process
 * exits, while this process, slow to render a fullscreen window, may still hold touch events
 * queued for it; GDK then dispatches an event whose device has no seat and gtk_main_do_event
 * dereferences it (SIGSEGV, about one run in fifteen). Draining before the device goes ends it. */
static void
inject (const char *name)
{
  char             *trace = g_strdup_printf ("%s.trace", name);
  char             *path = g_build_filename (TRACE_DIR, trace, NULL);
  GError           *error = NULL;
  GSubprocess      *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE,
                                             &error, "python3", INJECT_PROGRAM, "--hold", path, NULL);
  GDataInputStream *lines;
  gboolean          played = FALSE;
  gboolean          done = FALSE;

  g_assert_no_error (error);
  lines = g_data_input_stream_new (g_subprocess_get_stdout_pipe (proc));
  g_data_input_stream_read_line_async (lines, G_PRIORITY_DEFAULT, NULL, on_played, &played);
  while (!played)
    g_main_context_iteration (NULL, TRUE);
  spin (800);
  g_assert_true (g_output_stream_close (g_subprocess_get_stdin_pipe (proc), NULL, NULL));
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  spin (200);
  g_object_unref (lines);
  g_object_unref (proc);
  g_free (path);
  g_free (trace);
}

static void
test_begins_after_threshold (void)
{
  Seen             seen = { 0 };
  GtkWidget       *area = fill ();
  EbbSwipeTracker *t = attach (area, GTK_ORIENTATION_HORIZONTAL, &seen);
  GtkWidget       *window = show (area);

  inject ("slow-drag");
  g_assert_cmpuint (seen.begins, ==, 1);
  g_assert_cmpuint (seen.ends, ==, 1);
  /* The first report is at the threshold, never before it. */
  g_assert_cmpfloat (seen.first_update, >=, 16);
  g_assert_cmpfloat (seen.first_update, <, 16 + 8);

  gtk_window_destroy (GTK_WINDOW (window));
  g_object_unref (t);
}

static void
test_other_axis_leaves_scrolling (void)
{
  Seen             seen = { 0 };
  GtkWidget       *wrapper = fill ();
  GtkWidget       *scrolled = gtk_scrolled_window_new ();
  GtkWidget       *content = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  EbbSwipeTracker *t = attach (wrapper, GTK_ORIENTATION_HORIZONTAL, &seen);
  GtkWidget       *window;
  double           value;

  gtk_widget_set_size_request (content, -1, 6000);
  gtk_widget_set_hexpand (scrolled, TRUE);
  gtk_widget_set_vexpand (scrolled, TRUE);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), content);
  gtk_box_append (GTK_BOX (wrapper), scrolled);
  window = show (wrapper);

  inject ("vertical-scroll");
  value = gtk_adjustment_get_value (gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (scrolled)));
  g_test_message ("vadjustment %.1f", value);
  g_assert_cmpuint (seen.begins, ==, 0);
  g_assert_cmpuint (seen.ends, ==, 0);
  g_assert_cmpfloat (value, >, 50);

  gtk_window_destroy (GTK_WINDOW (window));
  g_object_unref (t);
}

static void
test_disabled_direction_pops (void)
{
  Seen               seen = { 0 };
  GtkWidget         *view = adw_navigation_view_new ();
  GtkWidget         *root_content = fill ();
  GtkWidget         *top_content = fill ();
  AdwNavigationPage *root = adw_navigation_page_new (root_content, "Root");
  AdwNavigationPage *top = adw_navigation_page_new (top_content, "Top");
  EbbSwipeTracker   *t = attach (top_content, GTK_ORIENTATION_HORIZONTAL, &seen);
  GtkWidget         *window;

  /* The back swipe goes right; this direction is the tracker's to give up. */
  ebb_swipe_tracker_set_direction_enabled (t, EBB_SWIPE_POSITIVE, FALSE);
  adw_navigation_view_add (ADW_NAVIGATION_VIEW (view), root);
  adw_navigation_view_push (ADW_NAVIGATION_VIEW (view), top);
  gtk_widget_set_hexpand (view, TRUE);
  gtk_widget_set_vexpand (view, TRUE);
  window = show (view);
  g_assert_true (adw_navigation_view_get_visible_page (ADW_NAVIGATION_VIEW (view)) == top);

  inject ("flick");
  g_assert_cmpuint (seen.begins, ==, 0);
  g_assert_cmpuint (seen.ends, ==, 0);
  g_assert_true (adw_navigation_view_get_visible_page (ADW_NAVIGATION_VIEW (view)) == root);

  gtk_window_destroy (GTK_WINDOW (window));
  g_object_unref (t);
}

static gboolean
dispose_now (gpointer data)
{
  g_object_run_dispose (G_OBJECT (data));
  return G_SOURCE_REMOVE;
}

static void
on_update_dispose (EbbSwipeTracker *t,
                   double offset    G_GNUC_UNUSED,
                   int device       G_GNUC_UNUSED,
                   gpointer         armed)
{
  if (!g_atomic_int_compare_and_exchange ((int *) armed, 0, 1))
    return;
  g_idle_add (dispose_now, t);
}

static void
test_dispose_during_gesture (void)
{
  Seen             seen = { 0 };
  GtkWidget       *area = fill ();
  EbbSwipeTracker *t = attach (area, GTK_ORIENTATION_HORIZONTAL, &seen);
  GtkWidget       *window = show (area);
  int              armed = 0;

  g_signal_connect (t, "update", G_CALLBACK (on_update_dispose), &armed);
  inject ("slow-drag");
  g_assert_cmpuint (seen.begins, ==, 1);
  /* The tracker is gone from the widget: the rest of the touch reaches nobody, and a second touch
   * is harmless. */
  inject ("flick");

  gtk_window_destroy (GTK_WINDOW (window));
  g_object_unref (t);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  adw_init ();
  g_test_add_func ("/tracker-display/begins-after-threshold", test_begins_after_threshold);
  g_test_add_func ("/tracker-display/other-axis-leaves-scrolling", test_other_axis_leaves_scrolling);
  g_test_add_func ("/tracker-display/disabled-direction-pops", test_disabled_direction_pops);
  g_test_add_func ("/tracker-display/dispose-during-gesture", test_dispose_during_gesture);
  return g_test_run ();
}
