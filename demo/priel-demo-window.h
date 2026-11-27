/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define PRIEL_TYPE_DEMO_WINDOW (priel_demo_window_get_type ())
G_DECLARE_FINAL_TYPE (PrielDemoWindow, priel_demo_window, PRIEL, DEMO_WINDOW, AdwApplicationWindow)

/* The switches of Preferences, as a preset sets them. */
typedef struct
{
  gboolean swipe;
  gboolean pull;
  gboolean context;
  gboolean long_list;
  gboolean mouse_drag;
  gboolean scroll_view;
} PrielDemoSwitches;

/* The preset of `--scene` (0 to 6) as switches. FALSE when N is no preset. */
gboolean priel_demo_preset (int                n,
                            PrielDemoSwitches *switches);

/* Whether STATE is a state of the demo, and whether PRESET (0 to 6) has what it needs. */
gboolean priel_demo_state_known (const char *state);
gboolean priel_demo_state_possible (int         preset,
                                    const char *state);

/* SCENE is the preset (0 to 6), STATE a name of docs/design/demo.md or NULL. Neither is checked
 * here: main () refuses what priel_demo_state_possible () does not allow. */
PrielDemoWindow *priel_demo_window_new (AdwApplication *app,
                                        int             scene,
                                        const char     *state);

void  priel_demo_window_get_switches (PrielDemoWindow   *self,
                                      PrielDemoSwitches *switches);
guint priel_demo_window_get_n_messages (PrielDemoWindow *self);
void  priel_demo_window_set_switches (PrielDemoWindow         *self,
                                      const PrielDemoSwitches *switches);

void priel_demo_window_show_preferences (PrielDemoWindow *self);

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
