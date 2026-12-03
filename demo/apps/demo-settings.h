/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "demo-large-title.h"
#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The settings of the app suite (docs/plan/v2/p73-app-suite.md): the sections of a phone as GNOME
 * Settings shows them on a narrow screen, a subpage per section. */
#define DEMO_TYPE_SETTINGS (demo_settings_get_type ())
G_DECLARE_FINAL_TYPE (DemoSettings, demo_settings, DEMO, SETTINGS, AdwNavigationPage)

DemoSettings *demo_settings_new (void);

/* Whether the mouse drags the lists. Rebuilds the pages when it changed. */
void demo_settings_set_mouse_drag (DemoSettings *self,
                                   gboolean      mouse_drag);

/* For the self-test: the pieces a touch is aimed at. */
typedef struct
{
  GtkWidget      *root_scroller;
  GtkWidget      *wifi_refresh_view;
  GtkWidget      *wifi_list;
  GtkWidget      *style_group;
  guint           n_networks;
  guint           n_refreshes;
  GtkWidget      *root_content;
  GtkWidget      *header;
  GtkWidget      *title_widget;
  DemoLargeTitle *large_title;
} DemoSettingsParts;

void demo_settings_get_parts (DemoSettings      *self,
                              DemoSettingsParts *parts);
/* Pushes a section ("wifi", "display", "sound", "notifications", "about") onto the window's navigation. */
void demo_settings_show_section (DemoSettings *self,
                                 const char   *name);

G_END_DECLS
