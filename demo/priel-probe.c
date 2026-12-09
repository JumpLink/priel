/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-probe.h"

#include <errno.h>
#include <math.h>

/* CSV columns: frame, frame_time_us, presentation_us, event_time_ms, event, x, y, value, handed, claim.
 * handed is the velocity a release handed to the animation, where the scene reports one; claim is the
 * px a claim moved the row by when it took over a settling spring.
 * event_time_ms is the GDK timestamp of the first input event since the previous
 * frame; event is the strongest kind among them (begin, end, update), x and y the
 * position of the last one. presentation_us is 0 where the compositor gives no
 * presentation feedback. */
typedef struct
{
  gint64      counter;
  gint64      frame_us;
  gint64      present_us;
  gboolean    has_event;
  guint32     event_ms;
  const char *kind;
  double      x, y;
  double      value;
  double      handed;
  double      claim;
  gboolean    resolved;
} Row;

struct _PrielProbe
{
  GtkWidget            *widget;
  PrielProbeValueFunc   value_func;
  gpointer              user_data;
  PrielProbeReleaseFunc release_func;
  gpointer              release_data;
  PrielProbeClaimFunc   claim_func;
  gpointer              claim_data;

  GtkEventController *legacy;
  guint               tick_id;
  GArray             *rows;
  guint               first_unresolved;
  char               *path;
  char               *label;

  gboolean    has_event;
  guint32     event_ms;
  int         event_rank;
  const char *event_kind;
  double      event_x, event_y;
};

PrielProbe *
priel_probe_new (GtkWidget          *widget,
                 PrielProbeValueFunc value_func,
                 gpointer            user_data)
{
  PrielProbe *self = g_new0 (PrielProbe, 1);

  self->widget = widget;
  self->value_func = value_func;
  self->user_data = user_data;

  return self;
}

gboolean
priel_probe_is_recording (PrielProbe *self)
{
  return self->path != NULL;
}

static void
note_event (PrielProbe *self,
            GdkEvent   *event,
            const char *kind,
            int         rank)
{
  if (!self->has_event) {
    self->has_event = TRUE;
    self->event_ms = gdk_event_get_time (event);
    self->event_rank = 0;
  }
  if (rank > self->event_rank) {
    self->event_rank = rank;
    self->event_kind = kind;
  }
  gdk_event_get_position (event, &self->event_x, &self->event_y);
}

static gboolean
event_cb (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
          GdkEvent                            *event,
          gpointer                             data)
{
  PrielProbe *self = data;

  switch (gdk_event_get_event_type (event)) {
  case GDK_TOUCH_BEGIN:
  case GDK_BUTTON_PRESS:
    note_event (self, event, "begin", 3);
    break;
  case GDK_TOUCH_END:
  case GDK_TOUCH_CANCEL:
  case GDK_BUTTON_RELEASE:
    note_event (self, event, "end", 2);
    break;
  case GDK_TOUCH_UPDATE:
    note_event (self, event, "update", 1);
    break;
  case GDK_MOTION_NOTIFY:
    if (gdk_event_get_modifier_state (event) & GDK_BUTTON1_MASK)
      note_event (self, event, "update", 1);
    break;
  default:
    break;
  }

  return GDK_EVENT_PROPAGATE;
}

/* GDK fills a frame's presentation time some frames after it, and only for a
 * frame it painted; the history is finite, so a frame that falls out of it stays 0. */
static void
resolve_pending (PrielProbe    *self,
                 GdkFrameClock *clock)
{
  if (!clock)
    return;

  while (self->first_unresolved < self->rows->len) {
    Row             *row = &g_array_index (self->rows, Row, self->first_unresolved);
    GdkFrameTimings *timings = gdk_frame_clock_get_timings (clock, row->counter);

    if (timings && !gdk_frame_timings_get_complete (timings))
      break;
    if (timings)
      row->present_us = gdk_frame_timings_get_presentation_time (timings);
    row->resolved = TRUE;
    self->first_unresolved++;
  }
}

static gboolean
tick_cb (GtkWidget *widget G_GNUC_UNUSED,
         GdkFrameClock    *clock,
         gpointer          data)
{
  PrielProbe *self = data;
  Row         row = {
    .counter = gdk_frame_clock_get_frame_counter (clock),
    .frame_us = gdk_frame_clock_get_frame_time (clock),
    .has_event = self->has_event,
    .event_ms = self->event_ms,
    .kind = self->has_event ? self->event_kind : "",
    .x = self->event_x,
    .y = self->event_y,
    .value = self->value_func ? self->value_func (self->user_data) : NAN,
    .handed = self->release_func ? self->release_func (self->release_data) : NAN,
    .claim = self->claim_func ? self->claim_func (self->claim_data) : NAN,
  };

  g_array_append_val (self->rows, row);
  self->has_event = FALSE;
  resolve_pending (self, clock);

  return G_SOURCE_CONTINUE;
}

gboolean
priel_probe_start (PrielProbe *self,
                   const char *path,
                   GError    **error)
{
  g_autofree char *dir = g_path_get_dirname (path);

  g_return_val_if_fail (!priel_probe_is_recording (self), FALSE);

  if (g_mkdir_with_parents (dir, 0755) != 0) {
    g_set_error (error, G_FILE_ERROR, g_file_error_from_errno (errno),
                 "Cannot create %s: %s", dir, g_strerror (errno));
    return FALSE;
  }

  self->path = g_strdup (path);
  self->rows = g_array_new (FALSE, FALSE, sizeof (Row));
  self->first_unresolved = 0;
  self->has_event = FALSE;
  self->legacy = gtk_event_controller_legacy_new ();
  gtk_event_controller_set_propagation_phase (self->legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (self->legacy, "event", G_CALLBACK (event_cb), self);
  gtk_widget_add_controller (self->widget, self->legacy);
  self->tick_id = gtk_widget_add_tick_callback (self->widget, tick_cb, self, NULL);

  return TRUE;
}

gboolean
priel_probe_stop (PrielProbe *self,
                  GError    **error)
{
  g_autoptr (GString) csv = g_string_new ("frame,frame_time_us,presentation_us,event_time_ms,event,x,y,value,handed,claim,engine\n");
  g_autofree char *path = NULL;
  gboolean         ok;

  if (!priel_probe_is_recording (self))
    return TRUE;

  gtk_widget_remove_tick_callback (self->widget, self->tick_id);
  self->tick_id = 0;
  gtk_widget_remove_controller (self->widget, self->legacy);
  self->legacy = NULL;
  resolve_pending (self, gtk_widget_get_frame_clock (self->widget));

  for (guint i = 0; i < self->rows->len; i++) {
    Row *row = &g_array_index (self->rows, Row, i);
    char xbuf[G_ASCII_DTOSTR_BUF_SIZE], ybuf[G_ASCII_DTOSTR_BUF_SIZE], vbuf[G_ASCII_DTOSTR_BUF_SIZE];

    g_string_append_printf (csv, "%" G_GINT64_FORMAT ",%" G_GINT64_FORMAT ",%" G_GINT64_FORMAT ",",
                            row->counter, row->frame_us, row->present_us);
    if (row->has_event)
      g_string_append_printf (csv, "%u,%s,%s,%s,", row->event_ms, row->kind,
                              g_ascii_formatd (xbuf, sizeof xbuf, "%.2f", row->x),
                              g_ascii_formatd (ybuf, sizeof ybuf, "%.2f", row->y));
    else
      g_string_append (csv, ",,,,");
    if (!isnan (row->value))
      g_string_append (csv, g_ascii_formatd (vbuf, sizeof vbuf, "%.3f", row->value));
    g_string_append_c (csv, ',');
    if (!isnan (row->handed))
      g_string_append (csv, g_ascii_formatd (vbuf, sizeof vbuf, "%.3f", row->handed));
    g_string_append_c (csv, ',');
    if (!isnan (row->claim))
      g_string_append (csv, g_ascii_formatd (vbuf, sizeof vbuf, "%.3f", row->claim));
    g_string_append_printf (csv, ",%s\n", self->label ? self->label : "");
  }

  path = g_steal_pointer (&self->path);
  g_array_free (self->rows, TRUE);
  self->rows = NULL;
  ok = g_file_set_contents (path, csv->str, csv->len, error);

  return ok;
}

void
priel_probe_set_label (PrielProbe *self,
                       const char *label)
{
  g_free (self->label);
  self->label = g_strdup (label);
}

void
priel_probe_set_release_func (PrielProbe           *self,
                              PrielProbeReleaseFunc func,
                              gpointer              user_data)
{
  self->release_func = func;
  self->release_data = user_data;
}

void
priel_probe_free (PrielProbe *self)
{
  if (priel_probe_is_recording (self)) {
    g_autoptr (GError) error = NULL;

    if (!priel_probe_stop (self, &error))
      g_warning ("probe: %s", error->message);
  }
  g_free (self->label);
  g_free (self);
}

static char *
find_injector (void)
{
  const char      *env = g_getenv ("PRIEL_INJECT");
  g_autofree char *exe = g_file_read_link ("/proc/self/exe", NULL);

  if (env)
    return g_strdup (env);

  if (exe) {
    g_autofree char *dir = g_path_get_dirname (exe);
    char            *candidate = g_build_filename (dir, "..", "..", "bench", "inject", NULL);

    if (g_file_test (candidate, G_FILE_TEST_IS_EXECUTABLE))
      return candidate;
    g_free (candidate);
  }

  return g_strdup ("bench/inject");
}

typedef struct
{
  PrielProbeReplayDone done;
  gpointer             user_data;
  GSubprocess         *process;
  GDataInputStream    *out;
  int                  refs;
} ReplayData;

static void
replay_unref (ReplayData *replay)
{
  if (--replay->refs > 0)
    return;
  g_object_unref (replay->out);
  g_object_unref (replay->process);
  g_free (replay);
}

/* The injector prints "played" and keeps its touchscreen until its stdin closes. Letting it exit
 * at once removes the device while events are still queued, and GDK then dispatches a touch
 * event whose seat is gone: gdk_event_get_seat () is NULL in gtk_main_do_event (). */
static gboolean
replay_release_cb (gpointer data)
{
  ReplayData    *replay = data;
  GOutputStream *in = g_subprocess_get_stdin_pipe (replay->process);

  g_output_stream_close (in, NULL, NULL);
  replay_unref (replay);

  return G_SOURCE_REMOVE;
}

static void
replay_played_cb (GObject      *source,
                  GAsyncResult *result,
                  gpointer      data)
{
  ReplayData      *replay = data;
  g_autofree char *line = g_data_input_stream_read_line_finish (G_DATA_INPUT_STREAM (source), result, NULL, NULL);

  /* Let the client drain the events first; a failed read releases at once. */
  replay->refs++;
  g_timeout_add (line ? 300 : 0, replay_release_cb, replay);
  replay_unref (replay);
}

static void
replay_exited_cb (GObject      *source,
                  GAsyncResult *result,
                  gpointer      data)
{
  ReplayData *replay = data;
  g_autoptr (GError) error = NULL;

  if (!g_subprocess_wait_finish (G_SUBPROCESS (source), result, &error))
    g_warning ("replay: %s", error->message);
  else if (!g_subprocess_get_if_exited (G_SUBPROCESS (source)) ||
           g_subprocess_get_exit_status (G_SUBPROCESS (source)) != 0)
    g_warning ("replay: the injector failed");

  if (replay->done)
    replay->done (replay->user_data);
  replay_unref (replay);
}

gboolean
priel_probe_replay (const char          *trace,
                    PrielProbeReplayDone done,
                    gpointer             user_data,
                    GError             **error)
{
  g_autofree char *injector = find_injector ();
  GSubprocess     *process = g_subprocess_new (G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE,
                                               error, injector, "--hold", trace, NULL);
  ReplayData      *replay;

  if (!process)
    return FALSE;

  replay = g_new0 (ReplayData, 1);
  replay->done = done;
  replay->user_data = user_data;
  replay->process = process;
  replay->refs = 2;
  replay->out = g_data_input_stream_new (g_subprocess_get_stdout_pipe (process));
  g_data_input_stream_read_line_async (replay->out, G_PRIORITY_DEFAULT, NULL, replay_played_cb, replay);
  g_subprocess_wait_async (process, NULL, replay_exited_cb, replay);

  return TRUE;
}

void
priel_probe_set_claim_func (PrielProbe         *self,
                            PrielProbeClaimFunc func,
                            gpointer            user_data)
{
  self->claim_func = func;
  self->claim_data = user_data;
}
