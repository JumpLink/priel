/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define PRIEL_TYPE_DEMO_WINDOW (priel_demo_window_get_type ())
G_DECLARE_FINAL_TYPE (PrielDemoWindow, priel_demo_window, PRIEL, DEMO_WINDOW, AdwApplicationWindow)

/* SCENE is the concept's scene number (1 to 6), STATE "rest" or "sidebar". */
PrielDemoWindow *priel_demo_window_new (AdwApplication *app,
                                        int             scene,
                                        const char     *state);

gboolean priel_demo_window_start_recording (PrielDemoWindow *self,
                                            const char      *path,
                                            GError         **error);
gboolean priel_demo_window_stop_recording (PrielDemoWindow *self,
                                           GError         **error);

/* Plays TRACE as touch (bench/inject) and, when it ends, stops the recording
 * and closes the window. */
void priel_demo_window_replay (PrielDemoWindow *self,
                               const char      *trace);

G_END_DECLS
