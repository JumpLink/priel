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
  /* The list's scroll engine: scroll_view is PrielScrollView; without it, spongy is libspongy's
   * SpongyScrollView, and without both it is the stock GtkScrolledWindow. */
  gboolean scroll_view;
  gboolean spongy;
  /* Two experiments on the Priel engine's feel, stored negated so that zero is today's behaviour:
   * a flick no longer adds to a running fling, and the list ends are libspongy's. */
  gboolean no_flywheel;
  gboolean soft_edges;
} PrielDemoSwitches;

typedef enum {
  PRIEL_DEMO_ENGINE_PRIEL,
  PRIEL_DEMO_ENGINE_SPONGY,
  PRIEL_DEMO_ENGINE_GTK,
} PrielDemoEngine;

PrielDemoEngine priel_demo_switches_get_engine (const PrielDemoSwitches *switches);
void            priel_demo_switches_set_engine (PrielDemoSwitches *switches,
                                                PrielDemoEngine    engine);
/* "priel", "spongy" or "gtk"; FALSE for anything else. */
gboolean    priel_demo_engine_from_name (const char      *name,
                                         PrielDemoEngine *engine);
const char *priel_demo_engine_name (PrielDemoEngine engine);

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

/* The demo opens on its home page of apps (docs/plan/v2/p73-app-suite.md). ID is an app of
 * demo-apps.c, opened straight away, or NULL for the home page. STATE is one of
 * demo_contacts_state_known () and applies to the contacts app. */
PrielDemoWindow *priel_demo_window_new_app (AdwApplication *app,
                                            const char     *id,
                                            const char     *state);

/* Pushes the app ID on the home page (creating it once) and returns it; NULL for an unknown ID. */
GtkWidget *priel_demo_window_open_app (PrielDemoWindow *self,
                                       const char      *id);
/* The app's page once opened, else NULL. */
GtkWidget *priel_demo_window_get_app (PrielDemoWindow *self,
                                      const char      *id);

/* TRUE: the catalogue of presets 0 to 6; FALSE: the home page. */
void     priel_demo_window_set_catalogue (PrielDemoWindow *self,
                                          gboolean         catalogue);
gboolean priel_demo_window_get_catalogue (PrielDemoWindow *self);
/* The contacts page, or NULL while it has not been opened. */
GtkWidget *priel_demo_window_get_contacts (PrielDemoWindow *self);

void  priel_demo_window_get_switches (PrielDemoWindow   *self,
                                      PrielDemoSwitches *switches);
guint priel_demo_window_get_n_messages (PrielDemoWindow *self);
void  priel_demo_window_set_switches (PrielDemoWindow         *self,
                                      const PrielDemoSwitches *switches);

/* The list's scroll container, whichever engine, and the adjustment it scrolls the list by. */
GtkWidget     *priel_demo_window_get_scroller (PrielDemoWindow *self);
GtkAdjustment *priel_demo_window_get_vadjustment (PrielDemoWindow *self);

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
