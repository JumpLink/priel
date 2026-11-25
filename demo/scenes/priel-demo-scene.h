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

G_END_DECLS
