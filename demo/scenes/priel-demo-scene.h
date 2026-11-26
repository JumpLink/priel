/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define PRIEL_TYPE_DEMO_SCENE (priel_demo_scene_get_type ())
G_DECLARE_FINAL_TYPE (PrielDemoScene, priel_demo_scene, PRIEL, DEMO_SCENE, AdwBin)

/* A scene's page: header bar and the list of twelve at rest. The phases that
 * own a scene replace its content. */
GtkWidget *priel_demo_scene_new (const char *title);

void priel_demo_scene_set_sidebar_button_visible (PrielDemoScene *self,
                                                  gboolean        visible);

void priel_demo_scene_set_subtitle (PrielDemoScene *self,
                                    const char     *subtitle);

/* The scroll offset of the list, or NAN. The probe records it per frame. */
double priel_demo_scene_get_scroll_value (PrielDemoScene *self);

/* Scene 3: wraps the list in a PrielRefreshView and adds the refresh action
 * (scene.refresh, Ctrl+R and F5) and its button. */
void priel_demo_scene_add_refresh (PrielDemoScene *self);

/* The state of `--state=`: "refreshing" holds the spinner for as long as the
 * window is open, "refreshed" runs one refresh and stops. */
void priel_demo_scene_set_refresh_state (PrielDemoScene *self,
                                         const char     *state);

/* Scene 2: puts every row's content in a PrielSwipeBin, and shows a status page when the
 * last message is gone. */
void priel_demo_scene_add_swipe_actions (PrielDemoScene *self);

/* Scene 6: puts every row's content in a PrielContextBin with the row menu. */
void priel_demo_scene_add_context_menu (PrielDemoScene *self);

/* The state `menu-open` of scene 6: opens row 4's menu once the window has shown. */
void priel_demo_scene_open_row_menu (PrielDemoScene *self);

/* The velocity the last release handed to the spring, once; NAN when there was none. */
double priel_demo_scene_take_release_velocity (PrielDemoScene *self);

/* The px a claim moved the row by while it took over a settling spring, once; NAN when no claim
 * caught one. */
double priel_demo_scene_take_claim_jump (PrielDemoScene *self);

G_END_DECLS
