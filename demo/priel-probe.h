/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* The in-app half of the measurement (concept section 3.4): one CSV row per frame
 * of a window, with the event that reached it, the presentation time GDK reports
 * and the value that the widget under test animates. It lives in the demo and is
 * never part of a library. */
typedef struct _PrielProbe PrielProbe;

/* Returns the animated value (a scroll offset, a translation) or NAN when the
 * visible scene has none. Called once per frame. */
typedef double (*PrielProbeValueFunc) (gpointer user_data);

/* Returns the velocity (px/s) a release handed to the animation under test, once, or NAN when
 * there was none since the last call. Called once per frame. */
typedef double (*PrielProbeReleaseFunc) (gpointer user_data);

/* Returns the px a claim moved the animated value by while it took over a settle, once, or NAN. */
typedef double (*PrielProbeClaimFunc) (gpointer user_data);

typedef void (*PrielProbeReplayDone) (gpointer user_data);

PrielProbe *priel_probe_new (GtkWidget          *widget,
                             PrielProbeValueFunc value_func,
                             gpointer            user_data);
void        priel_probe_free (PrielProbe *self);
void        priel_probe_set_release_func (PrielProbe           *self,
                                          PrielProbeReleaseFunc func,
                                          gpointer              user_data);

/* Names what is under test (the scroll engine); it is the `engine` column of every row. */
void priel_probe_set_label (PrielProbe *self,
                            const char *label);

void priel_probe_set_claim_func (PrielProbe         *self,
                                 PrielProbeClaimFunc func,
                                 gpointer            user_data);

gboolean priel_probe_start (PrielProbe *self,
                            const char *path,
                            GError    **error);
gboolean priel_probe_stop (PrielProbe *self,
                           GError    **error);
gboolean priel_probe_is_recording (PrielProbe *self);

/* Plays TRACE through bench/inject as touch on the private compositor. DONE runs
 * when the injector has exited. */
gboolean priel_probe_replay (const char          *trace,
                             PrielProbeReplayDone done,
                             gpointer             user_data,
                             GError             **error);

G_END_DECLS
