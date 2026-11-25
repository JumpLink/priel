/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P19, a throwaway: can a widget claim a downward pull at the top of a GtkScrolledWindow
 * without breaking scrolling, using public API only? A capture-phase touch drag on a wrapper
 * decides at the touch's start whether the adjustment sits at its lower bound, and claims only a
 * downward first movement past the threshold. The content follows 1:1 (a margin); nothing else is
 * drawn.
 *
 *   priel-refresh-spike               a window to try by hand
 *   priel-refresh-spike --self-test   injected traces; run under dev/headless-run --size 360x740 */

#include <adwaita.h>
#include <math.h>
#include <string.h>

#include "ebb-swipe-tracker-private.h"
#include "priel-adwaita-preset.h"
#include "stats.h"

typedef enum {
  HOST_LIST_VIEW,
  HOST_LIST_BOX,
  HOST_NESTED,
} HostKind;

typedef struct
{
  GtkWidget       *window, *wrapper, *scrolled, *inner;
  GtkAdjustment   *vadj;
  EbbSwipeTracker *tracker;
  gboolean         armed;
  guint            begins, ends, cancels, overshoots;
  double           max_offset, min_offset, max_margin;
  gboolean         shot_pending;
  char            *shot_path;
} Host;

typedef struct
{
  double x0, y0, x1, y1;
  int    ms;
} Seg;

static int      failures;
static double   claim_threshold = 8;
static GArray  *intervals;
static gint64   last_frame;
static gboolean sampling;

#define CHECK(cond, ...)                               \
  G_STMT_START                                         \
  {                                                    \
    if (!(cond)) {                                     \
      failures++;                                      \
      g_printerr ("refresh-spike: FAIL " __VA_ARGS__); \
      g_printerr ("\n");                               \
    }                                                  \
  }                                                    \
  G_STMT_END

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
set_pull (Host *h,
          int   px)
{
  if (gtk_widget_get_margin_top (h->scrolled) != px)
    gtk_widget_set_margin_top (h->scrolled, px);
}

static void
on_begin (EbbSwipeTracker *t G_GNUC_UNUSED,
          int device         G_GNUC_UNUSED,
          Host              *h)
{
  h->begins++;
}

static void
on_update (EbbSwipeTracker *t G_GNUC_UNUSED,
           double             offset,
           int device         G_GNUC_UNUSED,
           Host              *h)
{
  int px = offset > 0 ? (int) offset : 0;

  h->max_offset = MAX (h->max_offset, offset);
  h->min_offset = MIN (h->min_offset, offset);
  set_pull (h, px);
  h->max_margin = MAX (h->max_margin, px);
}

static void
on_end (EbbSwipeTracker *t G_GNUC_UNUSED,
        double offset      G_GNUC_UNUSED,
        double velocity    G_GNUC_UNUSED,
        int device         G_GNUC_UNUSED,
        Host              *h)
{
  h->ends++;
}

static void
drag_begin_cb (GtkGestureDrag *gesture,
               double start_x  G_GNUC_UNUSED,
               double start_y  G_GNUC_UNUSED,
               Host           *h)
{
  h->armed = gtk_adjustment_get_value (h->vadj) <= gtk_adjustment_get_lower (h->vadj) + 0.5;
  if (h->armed)
    ebb_swipe_tracker_feed_begin (h->tracker, EBB_DEVICE_TOUCHSCREEN,
                                  gtk_event_controller_get_current_event_time (GTK_EVENT_CONTROLLER (gesture)));
}

static void
drag_update_cb (GtkGestureDrag *gesture,
                double          dx,
                double          dy,
                Host           *h)
{
  EbbSwipeState before, after;

  if (!h->armed) {
    gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_DENIED);
    return;
  }

  before = ebb_swipe_tracker_get_state (h->tracker);
  after = ebb_swipe_tracker_feed_update (h->tracker, dx, dy,
                                         gtk_event_controller_get_current_event_time (GTK_EVENT_CONTROLLER (gesture)));
  if (after == EBB_SWIPE_STATE_REJECTED) {
    h->armed = FALSE;
    gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_DENIED);
  } else if (before == EBB_SWIPE_STATE_PENDING && after == EBB_SWIPE_STATE_ACTIVE) {
    gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_CLAIMED);
  }
}

static void
drag_end_cb (GtkGestureDrag *gesture,
             double offset_x G_GNUC_UNUSED,
             double offset_y G_GNUC_UNUSED,
             Host           *h)
{
  if (h->armed)
    ebb_swipe_tracker_feed_end (h->tracker,
                                gtk_event_controller_get_current_event_time (GTK_EVENT_CONTROLLER (gesture)));
  h->armed = FALSE;
  set_pull (h, 0);
}

static void
drag_cancel_cb (GtkGesture *gesture        G_GNUC_UNUSED,
                GdkEventSequence *sequence G_GNUC_UNUSED,
                Host                      *h)
{
  ebb_swipe_tracker_feed_cancel (h->tracker);
  h->armed = FALSE;
  set_pull (h, 0);
}

static void
edge_overshot_cb (GtkScrolledWindow *sw G_GNUC_UNUSED,
                  GtkPositionType pos   G_GNUC_UNUSED,
                  Host                 *h)
{
  h->overshoots++;
}

static void
setup_row (GtkSignalListItemFactory *f G_GNUC_UNUSED,
           GtkListItem                *item)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_set_margin_top (label, 12);
  gtk_widget_set_margin_bottom (label, 12);
  gtk_list_item_set_child (item, label);
}

static void
bind_row (GtkSignalListItemFactory *f G_GNUC_UNUSED,
          GtkListItem                *item)
{
  gtk_label_set_text (GTK_LABEL (gtk_list_item_get_child (item)),
                      gtk_string_object_get_string (GTK_STRING_OBJECT (gtk_list_item_get_item (item))));
}

static GtkWidget *
make_list_view (void)
{
  GtkStringList      *model = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();

  for (int i = 0; i < 1000; i++) {
    char *s = g_strdup_printf ("Row %d", i);

    gtk_string_list_append (model, s);
    g_free (s);
  }
  g_signal_connect (factory, "setup", G_CALLBACK (setup_row), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_row), NULL);
  return gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (model))), factory);
}

static GtkWidget *
make_list_box (void)
{
  GtkWidget *box = gtk_list_box_new ();

  for (int i = 0; i < 1000; i++) {
    char      *s = g_strdup_printf ("Row %d", i);
    GtkWidget *label = gtk_label_new (s);

    gtk_label_set_xalign (GTK_LABEL (label), 0);
    gtk_widget_set_margin_top (label, 12);
    gtk_widget_set_margin_bottom (label, 12);
    gtk_list_box_append (GTK_LIST_BOX (box), label);
    g_free (s);
  }
  return box;
}

static GtkWidget *
make_nested (Host *h)
{
  GtkWidget *column = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *wide = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  GtkWidget *filler = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_set_size_request (wide, 3000, 740);
  gtk_widget_set_size_request (filler, -1, 6000);
  h->inner = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (h->inner), GTK_POLICY_AUTOMATIC, GTK_POLICY_NEVER);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (h->inner), wide);
  gtk_widget_set_size_request (h->inner, -1, 740);
  gtk_box_append (GTK_BOX (column), h->inner);
  gtk_box_append (GTK_BOX (column), filler);
  return column;
}

static Host *
host_new (HostKind kind)
{
  Host       *h = g_new0 (Host, 1);
  GtkGesture *drag;
  EbbPreset   preset;
  GtkWidget  *content;

  h->window = gtk_window_new ();
  h->wrapper = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  h->scrolled = gtk_scrolled_window_new ();
  gtk_widget_set_vexpand (h->scrolled, TRUE);
  gtk_widget_set_hexpand (h->scrolled, TRUE);
  content = kind == HOST_LIST_VIEW ? make_list_view () : kind == HOST_LIST_BOX ? make_list_box ()
                                                                               : make_nested (h);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (h->scrolled), content);
  gtk_box_append (GTK_BOX (h->wrapper), h->scrolled);
  gtk_window_set_child (GTK_WINDOW (h->window), h->wrapper);
  h->vadj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (h->scrolled));
  g_signal_connect (h->scrolled, "edge-overshot", G_CALLBACK (edge_overshot_cb), h);

  /* The seam of the tracker, fed by our own capture-phase gesture: it decides the threshold, the
   * axis and the direction; the gesture decides "at the top". */
  priel_adwaita_preset (TRUE, &preset);
  preset.drag_threshold = claim_threshold;
  h->tracker = ebb_swipe_tracker_new (NULL, GTK_ORIENTATION_VERTICAL, &preset);
  ebb_swipe_tracker_set_direction_enabled (h->tracker, EBB_SWIPE_NEGATIVE, FALSE);
  g_signal_connect (h->tracker, "begin", G_CALLBACK (on_begin), h);
  g_signal_connect (h->tracker, "update", G_CALLBACK (on_update), h);
  g_signal_connect (h->tracker, "end", G_CALLBACK (on_end), h);

  drag = gtk_gesture_drag_new ();
  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (drag), TRUE);
  gtk_event_controller_set_propagation_phase (GTK_EVENT_CONTROLLER (drag), GTK_PHASE_CAPTURE);
  g_signal_connect (drag, "drag-begin", G_CALLBACK (drag_begin_cb), h);
  g_signal_connect (drag, "drag-update", G_CALLBACK (drag_update_cb), h);
  g_signal_connect (drag, "drag-end", G_CALLBACK (drag_end_cb), h);
  g_signal_connect (drag, "cancel", G_CALLBACK (drag_cancel_cb), h);
  gtk_widget_add_controller (h->wrapper, GTK_EVENT_CONTROLLER (drag));
  return h;
}

static void
host_show (Host *h)
{
  gtk_window_fullscreen (GTK_WINDOW (h->window));
  gtk_window_present (GTK_WINDOW (h->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (h->scrolled) && gtk_widget_get_width (h->scrolled) > 0); i++)
    spin (10);
  spin (500);
}

static void
host_free (Host *h)
{
  gtk_window_destroy (GTK_WINDOW (h->window));
  g_object_unref (h->tracker);
  g_free (h->shot_path);
  g_free (h);
}

static void
host_reset (Host  *h,
            double vadj_value)
{
  h->begins = h->ends = h->cancels = h->overshoots = 0;
  h->max_offset = h->min_offset = h->max_margin = 0;
  set_pull (h, 0);
  /* Kinetic scrolling of an earlier trace may still run: set the value until it holds. */
  for (int still = 0, i = 0; still < 4 && i < 100; i++) {
    gtk_adjustment_set_value (h->vadj, vadj_value);
    spin (100);
    still = fabs (gtk_adjustment_get_value (h->vadj) - vadj_value) < 0.5 ? still + 1 : 0;
  }
  h->begins = h->ends = h->cancels = h->overshoots = 0;
  h->max_offset = h->min_offset = h->max_margin = 0;
}

/* A trace file from segments: 8 ms samples, first line the down, last the up. */
static char *
write_trace (const char *dir,
             const char *name,
             const Seg  *segs,
             int         n_segs)
{
  GString *s = g_string_new ("# surface 360x740\n# format t_ms x y [touch_id]\n");
  char    *path = g_build_filename (dir, name, NULL);
  int      t = 0;

  for (int i = 0; i < n_segs; i++) {
    int steps = segs[i].ms / 8;

    for (int k = (i == 0 ? 0 : 1); k <= steps; k++) {
      double f = (double) k / steps;

      char xs[G_ASCII_DTOSTR_BUF_SIZE], ys[G_ASCII_DTOSTR_BUF_SIZE];

      g_ascii_formatd (xs, sizeof xs, "%.3f", segs[i].x0 + (segs[i].x1 - segs[i].x0) * f);
      g_ascii_formatd (ys, sizeof ys, "%.3f", segs[i].y0 + (segs[i].y1 - segs[i].y0) * f);
      g_string_append_printf (s, "%d %s %s\n", t + k * 8, xs, ys);
    }
    t += steps * 8;
  }
  g_file_set_contents (path, s->str, -1, NULL);
  g_string_free (s, TRUE);
  return path;
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

static void
inject (const char *trace)
{
  GError      *error = NULL;
  GSubprocess *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM, trace, NULL);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  CHECK (g_subprocess_get_successful (proc), "injection of %s failed", trace);
  g_object_unref (proc);
}

static void
take_shot (Host *h)
{
  GtkSnapshot   *snapshot = gtk_snapshot_new ();
  GdkPaintable  *paintable = gtk_widget_paintable_new (h->window);
  GskRenderNode *node;
  GskRenderer   *renderer = gtk_native_get_renderer (GTK_NATIVE (h->window));
  GdkTexture    *texture;

  gdk_paintable_snapshot (paintable, snapshot, gtk_widget_get_width (h->window), gtk_widget_get_height (h->window));
  node = gtk_snapshot_free_to_node (snapshot);
  texture = gsk_renderer_render_texture (renderer, node, NULL);
  if (texture && gdk_texture_save_to_png (texture, h->shot_path))
    g_print ("refresh-spike: screenshot %s (margin now %d)\n", h->shot_path, gtk_widget_get_margin_top (h->scrolled));
  else
    CHECK (FALSE, "screenshot not written");
  g_clear_object (&texture);
  gsk_render_node_unref (node);
  g_object_unref (paintable);
}

static gboolean
shot_cb (gpointer data)
{
  take_shot (data);
  return G_SOURCE_REMOVE;
}

static void
run_trace (const char *dir,
           const char *name,
           const Seg  *segs,
           int         n,
           guint       settle_ms)
{
  char *path = write_trace (dir, name, segs, n);

  inject (path);
  spin (settle_ms);
  g_free (path);
}

static void
report (const char *host,
        const char *trace,
        Host       *h)
{
  g_print ("refresh-spike: %-9s %-22s begins=%u ends=%u offset[%.0f..%.0f] margin<=%.0f vadj=%.1f overshot=%u\n",
           host, trace, h->begins, h->ends, h->min_offset, h->max_offset, h->max_margin,
           gtk_adjustment_get_value (h->vadj), h->overshoots);
}

static void
scenarios (HostKind    kind,
           const char *name,
           const char *dir)
{
  Host  *h = host_new (kind);
  double a, b;

  host_show (h);

  {
    const Seg s[] = { { 180, 200, 180, 320, 300 } };

    host_reset (h, 0);
    run_trace (dir, "pull-top.trace", s, 1, 600);
    report (name, "pull down at top", h);
    CHECK (h->begins == 1 && h->ends == 1, "%s: pull at top: begins %u ends %u", name, h->begins, h->ends);
    CHECK (h->max_margin >= 100, "%s: content followed only %.0f px", name, h->max_margin);
    CHECK (gtk_adjustment_get_value (h->vadj) < 1, "%s: the list scrolled during a pull", name);
    CHECK (gtk_widget_get_margin_top (h->scrolled) == 0, "%s: margin not reset after the pull", name);
  }
  {
    const Seg s[] = { { 180, 200, 180, 420, 300 } };

    host_reset (h, 300);
    run_trace (dir, "drag-down-scrolled.trace", s, 1, 800);
    report (name, "drag down at 300", h);
    CHECK (h->begins == 0, "%s: claimed a drag while scrolled", name);
    CHECK (gtk_adjustment_get_value (h->vadj) < 250, "%s: list did not scroll (%.1f)", name,
           gtk_adjustment_get_value (h->vadj));
  }
  {
    const Seg s[] = { { 180, 500, 180, 300, 300 } };

    host_reset (h, 0);
    run_trace (dir, "drag-up-top.trace", s, 1, 800);
    report (name, "drag up at top", h);
    CHECK (h->begins == 0, "%s: claimed an upward drag", name);
    CHECK (gtk_adjustment_get_value (h->vadj) > 50, "%s: list did not scroll (%.1f)", name,
           gtk_adjustment_get_value (h->vadj));
  }
  {
    const Seg s[] = { { 180, 150, 180, 650, 120 } };

    host_reset (h, 300);
    run_trace (dir, "fling-to-top.trace", s, 1, 2500);
    a = gtk_adjustment_get_value (h->vadj);
    spin (300);
    b = gtk_adjustment_get_value (h->vadj);
    report (name, "fling to top", h);
    CHECK (h->begins == 0, "%s: claimed while the kinetic scroll arrived at the top", name);
    CHECK (a == b && a < 300, "%s: kinetic scrolling did not end cleanly (%.1f, %.1f)", name, a, b);
    CHECK (gtk_widget_get_margin_top (h->scrolled) == 0, "%s: margin moved during a fling", name);
  }
  {
    const Seg s[] = { { 180, 200, 180, 240, 200 }, { 180, 240, 180, 100, 400 } };

    host_reset (h, 0);
    run_trace (dir, "pull-then-up.trace", s, 2, 800);
    report (name, "pull 40 then up", h);
    g_print ("refresh-spike: %-9s recorded: after pull 40 then up, scrolling %s in the same touch (vadj %.1f)\n", name,
             gtk_adjustment_get_value (h->vadj) > 1 ? "resumed" : "did not resume",
             gtk_adjustment_get_value (h->vadj));
  }
  {
    const Seg s[] = { { 180, 200, 180, 320, 300 }, { 180, 320, 180, 320, 800 } };

    host_reset (h, 0);
    h->shot_pending = TRUE;
    h->shot_path = g_strdup (g_getenv ("PRIEL_SPIKE_SHOT")
                                 ? g_getenv ("PRIEL_SPIKE_SHOT")
                                 : g_build_filename (dir, "pull-glow.png", NULL));
    {
      char        *path = write_trace (dir, "pull-glow.trace", s, 2);
      GSubprocess *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, NULL, "python3", INJECT_PROGRAM, path, NULL);
      gboolean     done = FALSE, shot = FALSE;

      g_subprocess_wait_async (proc, NULL, on_injected, &done);
      while (!done) {
        g_main_context_iteration (NULL, TRUE);
        if (!shot && h->max_margin >= 100) {
          shot = TRUE;
          g_timeout_add (300, shot_cb, h);
        }
      }
      spin (800);
      g_object_unref (proc);
      g_free (path);
    }
    report (name, "pull with glow", h);
    g_print ("refresh-spike: %-9s recorded: edge-overshot emitted %u time(s) during a pull; the claim denies the "
             "scrolled window's own drag, so its glow is not drawn (see the screenshot)\n",
             name, h->overshoots);
  }

  host_free (h);
}

static void
nested_scenario (const char *dir)
{
  Host     *h = host_new (HOST_NESTED);
  const Seg s[] = { { 320, 300, 40, 300, 300 } };
  double    hv;

  host_show (h);
  host_reset (h, 0);
  run_trace (dir, "horizontal.trace", s, 1, 1000);
  hv = gtk_adjustment_get_value (gtk_scrolled_window_get_hadjustment (GTK_SCROLLED_WINDOW (h->inner)));
  report ("nested", "horizontal drag", h);
  g_print ("refresh-spike: nested    inner hadjustment %.1f\n", hv);
  CHECK (h->begins == 0, "nested: claimed a horizontal drag");
  CHECK (hv > 50, "nested: the inner scroller did not scroll (%.1f)", hv);
  host_free (h);
}

static gboolean
tick_cb (GtkWidget *w   G_GNUC_UNUSED,
         GdkFrameClock *clock,
         gpointer data  G_GNUC_UNUSED)
{
  gint64 now = gdk_frame_clock_get_frame_time (clock);

  if (sampling && last_frame) {
    double ms = (now - last_frame) / 1000.0;

    g_array_append_val (intervals, ms);
  }
  last_frame = now;
  return G_SOURCE_CONTINUE;
}

static BenchStats
measure_fling (Host       *h,
               const char *dir,
               double      refresh_ms)
{
  const Seg  s[] = { { 180, 650, 180, 150, 80 } };
  BenchStats st;

  host_reset (h, 0);
  g_array_set_size (intervals, 0);
  sampling = TRUE;
  run_trace (dir, "fling-stat.trace", s, 1, 1500);
  sampling = FALSE;
  bench_stats_compute ((double *) intervals->data, intervals->len, refresh_ms, &st);
  g_print ("refresh-spike: fling frames n=%zu p50=%.2f p95=%.2f max=%.2f missed=%zu\n", st.n, st.p50, st.p95, st.max,
           st.missed);
  return st;
}

static void
stats_scenario (const char *dir)
{
  Host       *h = host_new (HOST_LIST_VIEW);
  GdkMonitor *monitor;
  double      refresh_ms = 1000.0 / 60;
  BenchStats  base, after;
  const Seg   pull[] = { { 180, 200, 180, 320, 300 } };

  host_show (h);
  monitor = g_list_model_get_item (gdk_display_get_monitors (gdk_display_get_default ()), 0);
  if (monitor && gdk_monitor_get_refresh_rate (monitor) > 0)
    refresh_ms = 1000000.0 / gdk_monitor_get_refresh_rate (monitor);
  g_clear_object (&monitor);
  intervals = g_array_new (FALSE, FALSE, sizeof (double));
  gtk_widget_add_tick_callback (h->window, tick_cb, NULL, NULL);

  g_print ("refresh-spike: refresh period %.2f ms\n", refresh_ms);
  base = measure_fling (h, dir, refresh_ms);
  for (int i = 0; i < 10; i++) {
    host_reset (h, 0);
    run_trace (dir, "pull-stat.trace", pull, 1, 100);
    CHECK (h->begins == 1, "stats: pull %d was not claimed", i);
  }
  after = measure_fling (h, dir, refresh_ms);
  CHECK (after.p50 <= base.p50 + 2, "fling p50 %.2f after pulls vs %.2f untouched", after.p50, base.p50);
  CHECK (after.p95 <= base.p95 + 4, "fling p95 %.2f after pulls vs %.2f untouched", after.p95, base.p95);
  CHECK (after.missed <= base.missed + 3, "fling missed %zu after pulls vs %zu untouched", after.missed, base.missed);
  g_array_free (intervals, TRUE);
  host_free (h);
}

static int
self_test (void)
{
  GError *error = NULL;
  char   *dir = g_dir_make_tmp ("priel-refresh-spike-XXXXXX", &error);

  g_assert_no_error (error);
  scenarios (HOST_LIST_VIEW, "listview", dir);
  scenarios (HOST_LIST_BOX, "listbox", dir);
  nested_scenario (dir);
  stats_scenario (dir);
  g_free (dir);
  g_print ("refresh-spike: %s\n", failures ? "self-test FAILED" : "self-test passed");
  return failures ? 1 : 0;
}

int
main (int   argc,
      char *argv[])
{
  adw_init ();
  if (argc > 1 && !strcmp (argv[1], "--self-test"))
    return self_test ();

  {
    Host      *h = host_new (HOST_LIST_VIEW);
    GMainLoop *loop = g_main_loop_new (NULL, FALSE);

    g_signal_connect_swapped (h->window, "destroy", G_CALLBACK (g_main_loop_quit), loop);
    gtk_window_present (GTK_WINDOW (h->window));
    g_main_loop_run (loop);
  }
  return 0;
}
