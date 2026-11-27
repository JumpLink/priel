/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <gtk/gtk.h>
#include <math.h>

#include "ebb-swipe-tracker-private.h"
#include "priel-adwaita-preset.h"

typedef struct
{
  guint  begins, ends, cancels, interrupts, updates;
  double first_update, end_offset, end_velocity, interrupt_value, interrupt_velocity;
  int    end_device;
} Seen;

static void
on_begin (EbbSwipeTracker *t G_GNUC_UNUSED, int device G_GNUC_UNUSED, Seen *seen)
{
  seen->begins++;
}

static void
on_update (EbbSwipeTracker *t G_GNUC_UNUSED, double offset, int device G_GNUC_UNUSED, Seen *seen)
{
  if (seen->updates++ == 0)
    seen->first_update = offset;
}

static void
on_end (EbbSwipeTracker *t G_GNUC_UNUSED, double offset, double velocity, int device, Seen *seen)
{
  seen->ends++;
  seen->end_offset = offset;
  seen->end_velocity = velocity;
  seen->end_device = device;
}

static void
on_cancel (EbbSwipeTracker *t G_GNUC_UNUSED, int device G_GNUC_UNUSED, Seen *seen)
{
  seen->cancels++;
}

static void
on_interrupt (EbbSwipeTracker *t G_GNUC_UNUSED, double value, double velocity, Seen *seen)
{
  seen->interrupts++;
  seen->interrupt_value = value;
  seen->interrupt_velocity = velocity;
}

static EbbSwipeTracker *
make_tracker (GtkOrientation orientation,
              Seen          *seen)
{
  EbbPreset        preset;
  EbbSwipeTracker *t;

  priel_adwaita_preset (orientation == GTK_ORIENTATION_VERTICAL, &preset);
  t = ebb_swipe_tracker_new (NULL, orientation, &preset);
  g_signal_connect (t, "begin", G_CALLBACK (on_begin), seen);
  g_signal_connect (t, "update", G_CALLBACK (on_update), seen);
  g_signal_connect (t, "end", G_CALLBACK (on_end), seen);
  g_signal_connect (t, "cancel", G_CALLBACK (on_cancel), seen);
  g_signal_connect (t, "interrupt", G_CALLBACK (on_interrupt), seen);
  return t;
}

typedef struct
{
  double t, x, y;
} Sample;

typedef struct
{
  GArray  *samples; /* touch id 0 only */
  double   expect_displacement, expect_velocity;
  gboolean has_displacement, has_velocity, vertical;
} Trace;

static Trace *
load_trace (const char *path)
{
  char   *contents, **lines;
  Trace  *trace = g_new0 (Trace, 1);
  GError *error = NULL;

  trace->samples = g_array_new (FALSE, FALSE, sizeof (Sample));
  g_file_get_contents (path, &contents, NULL, &error);
  g_assert_no_error (error);
  lines = g_strsplit (contents, "\n", -1);
  for (char **l = lines; *l; l++) {
    char **f;

    g_strstrip (*l);
    if (g_str_has_prefix (*l, "# axis vertical")) {
      trace->vertical = TRUE;
    } else if (g_str_has_prefix (*l, "# expect-displacement ")) {
      trace->expect_displacement = g_ascii_strtod (*l + 22, NULL);
      trace->has_displacement = TRUE;
    } else if (g_str_has_prefix (*l, "# expect-velocity ")) {
      trace->expect_velocity = g_ascii_strtod (*l + 18, NULL);
      trace->has_velocity = TRUE;
    }
    if (!**l || **l == '#')
      continue;
    f = g_strsplit_set (*l, " \t", -1);
    if (g_strv_length (f) < 3 || g_strv_length (f) == 3 || atoi (f[3]) == 0) {
      Sample s = { g_ascii_strtod (f[0], NULL), g_ascii_strtod (f[1], NULL), g_ascii_strtod (f[2], NULL) };

      g_array_append_val (trace->samples, s);
    }
    g_strfreev (f);
  }
  g_strfreev (lines);
  g_free (contents);
  return trace;
}

static void
free_trace (Trace *trace)
{
  g_array_free (trace->samples, TRUE);
  g_free (trace);
}

/* Feeds a whole trace as one touch; returns the state after the last update. */
static void
play (EbbSwipeTracker *t,
      const Trace     *trace,
      double          *claim_at)
{
  const Sample *s = &g_array_index (trace->samples, Sample, 0);
  double        x0 = s->x, y0 = s->y;

  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, s->t);
  for (guint i = 1; i < trace->samples->len; i++) {
    const Sample *p = &g_array_index (trace->samples, Sample, i);
    EbbSwipeState before = ebb_swipe_tracker_get_state (t);

    ebb_swipe_tracker_feed_update (t, p->x - x0, p->y - y0, p->t);
    if (claim_at && before == EBB_SWIPE_STATE_PENDING && ebb_swipe_tracker_get_state (t) == EBB_SWIPE_STATE_ACTIVE)
      *claim_at = hypot (p->x - x0, p->y - y0);
  }
  ebb_swipe_tracker_feed_end (t, g_array_index (trace->samples, Sample, trace->samples->len - 1).t);
}

static void
test_corpus (void)
{
  GDir       *dir = g_dir_open (TRACE_DIR, 0, NULL);
  const char *name;
  guint       velocities = 0;

  g_assert_nonnull (dir);
  while ((name = g_dir_read_name (dir))) {
    Seen             seen = { 0 };
    char            *path;
    Trace           *trace;
    EbbSwipeTracker *t;

    if (!g_str_has_suffix (name, ".trace"))
      continue;
    path = g_build_filename (TRACE_DIR, name, NULL);
    trace = load_trace (path);
    t = make_tracker (trace->vertical ? GTK_ORIENTATION_VERTICAL : GTK_ORIENTATION_HORIZONTAL, &seen);
    play (t, trace, NULL);
    g_test_message ("%s: begins=%u ends=%u offset=%.2f velocity=%.1f", name, seen.begins, seen.ends,
                    seen.end_offset, seen.end_velocity);

    if (g_str_has_prefix (name, "vertical-scroll")) {
      g_assert_cmpuint (seen.begins, ==, 0);
      g_assert_cmpuint (seen.ends, ==, 0);
    } else {
      g_assert_cmpuint (seen.begins, ==, 1);
      g_assert_cmpuint (seen.ends, ==, 1);
      g_assert_cmpint (seen.end_device, ==, EBB_DEVICE_TOUCHSCREEN);
      if (trace->has_displacement)
        g_assert_cmpfloat_with_epsilon (seen.end_offset, trace->expect_displacement, 0.6);
      if (trace->has_velocity) {
        g_assert_cmpfloat_with_epsilon (seen.end_velocity, trace->expect_velocity,
                                        fabs (trace->expect_velocity) * 0.02);
        velocities++;
      }
    }
    g_object_unref (t);
    free_trace (trace);
    g_free (path);
  }
  g_dir_close (dir);
  g_assert_cmpuint (velocities, >=, 3);
}

static void
test_threshold (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 0);
  ebb_swipe_tracker_feed_update (t, 15, 0, 8);
  g_assert_cmpuint (seen.begins, ==, 0);
  g_assert_cmpint (ebb_swipe_tracker_get_state (t), ==, EBB_SWIPE_STATE_PENDING);
  ebb_swipe_tracker_feed_update (t, 16, 0, 16);
  g_assert_cmpuint (seen.begins, ==, 1);
  g_assert_cmpfloat (seen.first_update, ==, 16);
  g_object_unref (t);
}

static void
test_other_axis (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 0);
  ebb_swipe_tracker_feed_update (t, 4, 20, 8);
  g_assert_cmpint (ebb_swipe_tracker_get_state (t), ==, EBB_SWIPE_STATE_REJECTED);
  /* Once rejected, a later horizontal move does not claim. */
  ebb_swipe_tracker_feed_update (t, 100, 20, 16);
  ebb_swipe_tracker_feed_end (t, 24);
  g_assert_cmpuint (seen.begins, ==, 0);
  g_assert_cmpuint (seen.ends, ==, 0);
  g_object_unref (t);
}

static void
test_disabled_direction (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_set_direction_enabled (t, EBB_SWIPE_POSITIVE, FALSE);
  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 0);
  ebb_swipe_tracker_feed_update (t, 20, 0, 8);
  g_assert_cmpint (ebb_swipe_tracker_get_state (t), ==, EBB_SWIPE_STATE_REJECTED);
  ebb_swipe_tracker_feed_end (t, 16);

  /* The other direction still works. */
  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 100);
  ebb_swipe_tracker_feed_update (t, -20, 0, 108);
  g_assert_cmpint (ebb_swipe_tracker_get_state (t), ==, EBB_SWIPE_STATE_ACTIVE);
  ebb_swipe_tracker_feed_end (t, 116);
  g_assert_cmpuint (seen.begins, ==, 1);
  g_object_unref (t);
}

static void
test_reversed (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_set_reversed (t, TRUE);
  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 0);
  ebb_swipe_tracker_feed_update (t, 20, 0, 8);
  ebb_swipe_tracker_feed_end (t, 16);
  g_assert_cmpfloat (seen.end_offset, ==, -20);
  g_object_unref (t);
}

static void
test_touchpad (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_set_extent (t, 400);
  /* Mostly vertical: the orientation factor 1.2 rejects it. */
  ebb_swipe_tracker_feed_scroll (t, 1, 1, 0);
  g_assert_cmpint (ebb_swipe_tracker_get_state (t), ==, EBB_SWIPE_STATE_REJECTED);
  ebb_swipe_tracker_feed_end (t, 8);

  ebb_swipe_tracker_feed_scroll (t, 10, 1, 100);
  g_assert_cmpuint (seen.begins, ==, 1);
  ebb_swipe_tracker_feed_scroll (t, 10, 1, 108);
  ebb_swipe_tracker_feed_end (t, 116);
  g_assert_cmpint (seen.end_device, ==, EBB_DEVICE_TOUCHPAD);
  /* 20 scroll units of a 400 base distance on a 400 px extent, against the axis. */
  g_assert_cmpfloat_with_epsilon (seen.end_offset, -20, 1e-6);
  g_object_unref (t);
}

static void
query (double            *value,
       double            *velocity,
       gpointer user_data G_GNUC_UNUSED)
{
  *value = 0.4;
  *velocity = 123;
}

static void
test_second_touch_on_settle (void)
{
  Seen             seen = { 0 };
  EbbSwipeTracker *t = make_tracker (GTK_ORIENTATION_HORIZONTAL, &seen);

  ebb_swipe_tracker_set_settle_query (t, query, NULL);
  ebb_swipe_tracker_set_settling (t, TRUE);
  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 0);
  g_assert_cmpuint (seen.interrupts, ==, 1);
  g_assert_cmpfloat (seen.interrupt_value, ==, 0.4);
  g_assert_cmpfloat (seen.interrupt_velocity, ==, 123);
  ebb_swipe_tracker_feed_end (t, 8);

  /* Not settling: no interrupt. */
  ebb_swipe_tracker_feed_begin (t, EBB_DEVICE_TOUCHSCREEN, 100);
  g_assert_cmpuint (seen.interrupts, ==, 1);
  g_object_unref (t);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/tracker/corpus", test_corpus);
  g_test_add_func ("/ebb/tracker/threshold", test_threshold);
  g_test_add_func ("/ebb/tracker/other-axis", test_other_axis);
  g_test_add_func ("/ebb/tracker/disabled-direction", test_disabled_direction);
  g_test_add_func ("/ebb/tracker/reversed", test_reversed);
  g_test_add_func ("/ebb/tracker/touchpad", test_touchpad);
  g_test_add_func ("/ebb/tracker/second-touch-on-settle", test_second_touch_on_settle);
  return g_test_run ();
}
