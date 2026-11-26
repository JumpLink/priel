/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Does a swipe on Ebb's tracker behave like a stock Adwaita swipe? A real AdwSwipeTracker drives an
 * AdwSwipeable fixture with snap points -1, 0, 1 and distance = 2 × the arm distance, which puts
 * its midpoint on Priel's arm distance. Each corpus trace is injected once per width; a
 * non-claiming observer in the capture phase feeds the very same touch events (positions and
 * times) to an Ebb tracker through its test seam, so both see one input and a compositor that
 * coalesces motion differently between two runs cannot explain a difference. The widget-level
 * claim is covered by tracker-display.c. See docs/results/conformance.md for the mapping. */

#include <adwaita.h>
#include <math.h>

#include "adw-swipeable-fixture.h"
#include "ebb-decision.h"
#include "ebb-swipe-tracker-private.h"
#include "priel-adwaita-preset.h"
#include "priel-test-log.h"

#define MAX_UPDATES 1024

/* One tracker's account of a trace; offsets in px, velocity in px/s. */
typedef struct
{
  guint  begins, ends, n_updates;
  guint  begin_event; /* the number of the touch update on which begin fired */
  double updates[MAX_UPDATES];
  double end_offset, end_velocity;
  double to; /* AdwSwipeTracker only: the snap point it ends on */
} Run;

typedef struct
{
  guint             events;
  double            distance;
  Run               adw, ebb;
  EbbSwipeTracker  *ebb_tracker;
  GdkEventSequence *seq;
  double            x0, y0;
  double            prev_axis, axis; /* touch offset along x, one event apart */
  double            origin;          /* touch offset just before the claiming event */
} Probe;

static void
adw_begin (AdwSwipeTracker *t G_GNUC_UNUSED,
           Probe             *p)
{
  p->adw.begins++;
  p->adw.begin_event = p->events;
}

static void
adw_update (AdwSwipeTracker *t G_GNUC_UNUSED,
            double             progress,
            Probe             *p)
{
  if (p->adw.n_updates < MAX_UPDATES)
    p->adw.updates[p->adw.n_updates++] = progress * p->distance;
}

static void
adw_end (AdwSwipeTracker *t G_GNUC_UNUSED,
         double             velocity,
         double             to,
         Probe             *p)
{
  p->adw.ends++;
  /* AdwSwipeTracker's velocity is px/ms (docs/results/conformance.md). */
  p->adw.end_velocity = velocity * 1000;
  p->adw.to = to;
}

static void
ebb_begin (EbbSwipeTracker *t G_GNUC_UNUSED,
           int device         G_GNUC_UNUSED,
           Probe             *p)
{
  p->ebb.begins++;
  p->ebb.begin_event = p->events;
  /* AdwSwipeTracker counts progress from its claim; Ebb counts from touch-down. */
  p->origin = p->prev_axis;
}

static void
ebb_update (EbbSwipeTracker *t G_GNUC_UNUSED,
            double             offset,
            int device         G_GNUC_UNUSED,
            Probe             *p)
{
  if (p->ebb.n_updates < MAX_UPDATES)
    p->ebb.updates[p->ebb.n_updates++] = offset - p->origin;
}

static void
ebb_end (EbbSwipeTracker *t G_GNUC_UNUSED,
         double             offset,
         double             velocity,
         int device         G_GNUC_UNUSED,
         Probe             *p)
{
  p->ebb.ends++;
  p->ebb.end_offset = offset;
  p->ebb.end_velocity = velocity;
}

/* Capture phase, never claims and is never cancelled: it hands AdwSwipeTracker's own input to the
 * seam. Like GtkGestureDrag it follows the first touch only. */
static gboolean
observe (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
         GdkEvent                            *event,
         Probe                               *p)
{
  GdkEventType      type = gdk_event_get_event_type (event);
  GdkEventSequence *seq;
  double            x, y;
  guint32           time;

  if (type != GDK_TOUCH_BEGIN && type != GDK_TOUCH_UPDATE && type != GDK_TOUCH_END &&
      type != GDK_TOUCH_CANCEL)
    return GDK_EVENT_PROPAGATE;

  seq = gdk_event_get_event_sequence (event);
  time = gdk_event_get_time (event);
  gdk_event_get_position (event, &x, &y);

  if (type == GDK_TOUCH_BEGIN) {
    if (p->seq)
      return GDK_EVENT_PROPAGATE;
    p->seq = seq;
    p->x0 = x;
    p->y0 = y;
    ebb_swipe_tracker_feed_begin (p->ebb_tracker, EBB_DEVICE_TOUCHSCREEN, time);
    return GDK_EVENT_PROPAGATE;
  }

  if (seq != p->seq)
    return GDK_EVENT_PROPAGATE;

  if (type == GDK_TOUCH_UPDATE) {
    p->events++;
    p->prev_axis = p->axis;
    p->axis = x - p->x0;
    ebb_swipe_tracker_feed_update (p->ebb_tracker, x - p->x0, y - p->y0, time);
  } else {
    p->seq = NULL;
    if (type == GDK_TOUCH_END)
      ebb_swipe_tracker_feed_end (p->ebb_tracker, time);
    else
      ebb_swipe_tracker_feed_cancel (p->ebb_tracker);
  }
  return GDK_EVENT_PROPAGATE;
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
inject (const char *name)
{
  char        *trace = g_strdup_printf ("%s.trace", name);
  char        *path = g_build_filename (TRACE_DIR, trace, NULL);
  GError      *error = NULL;
  GSubprocess *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM,
                                        path, NULL);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  spin (600);
  g_object_unref (proc);
  g_free (path);
  g_free (trace);
}

typedef struct
{
  const char *trace;
  int         width;
} Case;

static const char *const traces[] = {
  "slow-drag",
  "flick",
  "hesitation",
  "diagonal",
  "reversal",
  "vertical-scroll",
  "second-touch",
  "boundary-w100-71px",
  "boundary-w100-72px",
  "boundary-w400-139px",
  "boundary-w400-140px",
  "boundary-299-pxs",
  "boundary-300-pxs",
};

static const int widths[] = { 100, 360, 400 };

static double
sign (double v)
{
  return v > 0 ? 1 : (v < 0 ? -1 : 0);
}

/* One injection of one trace: a real AdwSwipeTracker on a fixture with snap points first..last,
 * and an Ebb tracker fed the same touch through the seam. */
static void
run_pass (const Case      *c,
          const EbbPreset *preset,
          int              first,
          int              last,
          gboolean         long_swipes,
          Probe           *p)
{
  GtkWidget          *fixture, *window;
  AdwSwipeTracker    *adw;
  GtkEventController *legacy;

  p->distance = 2 * MAX (preset->arm_px, preset->arm_fraction * c->width);

  fixture = swipeable_fixture_new (p->distance, first, last);
  adw = adw_swipe_tracker_new (ADW_SWIPEABLE (fixture));
  /* Positive progress along the axis, as Ebb's offset. */
  adw_swipe_tracker_set_reversed (adw, TRUE);
  adw_swipe_tracker_set_lower_overshoot (adw, FALSE);
  adw_swipe_tracker_set_upper_overshoot (adw, FALSE);
  adw_swipe_tracker_set_allow_long_swipes (adw, long_swipes);
  g_signal_connect (adw, "begin-swipe", G_CALLBACK (adw_begin), p);
  g_signal_connect (adw, "update-swipe", G_CALLBACK (adw_update), p);
  g_signal_connect (adw, "end-swipe", G_CALLBACK (adw_end), p);

  p->ebb_tracker = ebb_swipe_tracker_new (NULL, GTK_ORIENTATION_HORIZONTAL, preset);
  g_signal_connect (p->ebb_tracker, "begin", G_CALLBACK (ebb_begin), p);
  g_signal_connect (p->ebb_tracker, "update", G_CALLBACK (ebb_update), p);
  g_signal_connect (p->ebb_tracker, "end", G_CALLBACK (ebb_end), p);

  legacy = gtk_event_controller_legacy_new ();
  gtk_event_controller_set_propagation_phase (legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (legacy, "event", G_CALLBACK (observe), p);
  gtk_widget_add_controller (fixture, legacy);

  window = show (fixture);
  inject (c->trace);

  gtk_window_destroy (GTK_WINDOW (window));
  g_object_unref (adw);
  g_object_unref (p->ebb_tracker);
}

static void
check_begin (const Probe *p,
             GString     *why)
{
  if (p->adw.begins != p->ebb.begins)
    g_string_append_printf (why, "begins adw %u ebb %u; ", p->adw.begins, p->ebb.begins);
  else if (p->adw.begins && p->adw.begin_event != p->ebb.begin_event)
    g_string_append_printf (why, "begin event adw %u ebb %u; ", p->adw.begin_event, p->ebb.begin_event);
}

/* Cases where AdwSwipeTracker itself ends on a different snap point from one identical run to the
 * next (5 runs each, docs/results/conformance.md): velocity is still compared, the outcome is
 * not. Named one by one on purpose. */
static gboolean
outcome_unstable (const Case *c)
{
  return c->width == 400 &&
         (g_str_equal (c->trace, "boundary-299-pxs") || g_str_equal (c->trace, "boundary-300-pxs"));
}

/* Measured spread of AdwSwipeTracker's own velocity over 5 identical runs reaches 3.5 %. */
#define VELOCITY_TOLERANCE 0.04

static void
run_case (gconstpointer data)
{
  const Case *c = data;
  /* One injection: offsets, velocity and outcome all come from the same events. Snap points far
   * enough away that nothing clamps, so the velocity is the tracker's own; the outcome is the side
   * of the snap point AdwSwipeTracker ends on. */
  Probe    *p = g_new0 (Probe, 1);
  EbbPreset preset;
  GString  *why = g_string_new (NULL);
  double    max_diff = 0, vdiff, m;
  int       ebb_to = 0;
  guint     n;

  priel_adwaita_preset (FALSE, &preset);
  run_pass (c, &preset, -20, 20, TRUE, p);

  /* 1. Whether and at which event a swipe begins. */
  check_begin (p, why);

  /* 2. Offset per update. */
  if (p->adw.n_updates != p->ebb.n_updates)
    g_string_append_printf (why, "updates adw %u ebb %u; ", p->adw.n_updates, p->ebb.n_updates);
  n = MIN (p->adw.n_updates, p->ebb.n_updates);
  for (guint i = 0; i < n; i++)
    max_diff = MAX (max_diff, fabs (p->adw.updates[i] - p->ebb.updates[i]));
  if (max_diff > 0.5)
    g_string_append_printf (why, "offset differs by up to %.2f px; ", max_diff);

  /* 3. Release velocity. */
  if (p->adw.ends != p->ebb.ends)
    g_string_append_printf (why, "ends adw %u ebb %u; ", p->adw.ends, p->ebb.ends);
  else if (p->ebb.ends) {
    m = MAX (fabs (p->adw.end_velocity), fabs (p->ebb.end_velocity));
    vdiff = fabs (p->adw.end_velocity - p->ebb.end_velocity);
    if (vdiff > VELOCITY_TOLERANCE * m)
      g_string_append_printf (why, "velocity adw %.1f ebb %.1f px/s; ", p->adw.end_velocity,
                              p->ebb.end_velocity);

    /* 4. Outcome: the side AdwSwipeTracker settles on against the commit decision. */
    ebb_to = ebb_settle_direction (p->ebb.end_offset, p->ebb.end_velocity, c->width,
                                   EBB_DEVICE_TOUCHSCREEN, &preset);
    if (!outcome_unstable (c) && sign (p->adw.to) != ebb_to)
      g_string_append_printf (why, "outcome adw to %.0f ebb %d; ", p->adw.to, ebb_to);
  }

  g_print ("| %s | %d | %u/%u | %u/%u | %.2f | %.1f/%.1f | %.0f/%d | %s |\n", c->trace, c->width,
           p->adw.begins, p->ebb.begins, p->adw.begin_event, p->ebb.begin_event, max_diff,
           p->adw.end_velocity, p->ebb.end_velocity, p->adw.to, ebb_to,
           why->len ? why->str : (outcome_unstable (c) ? "agree (outcome not compared)" : "agree"));

  g_assert_cmpstr (why->str, ==, "");
  g_string_free (why, TRUE);
  g_free (p);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  /* Every trace reports, not only the first that disagrees; the test still fails. */
  g_test_set_nonfatal_assertions ();
  adw_init ();

  for (guint i = 0; i < G_N_ELEMENTS (traces); i++) {
    for (guint j = 0; j < G_N_ELEMENTS (widths); j++) {
      Case *c = g_new (Case, 1);
      char *path = g_strdup_printf ("/conformance-tracker/%s/w%d", traces[i], widths[j]);

      c->trace = traces[i];
      c->width = widths[j];
      g_test_add_data_func_full (path, c, run_case, g_free);
      g_free (path);
    }
  }
  return g_test_run ();
}
