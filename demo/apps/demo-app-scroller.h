/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The scroller the demo's engine switch asks for, as the apps of the demo build it. */
GtkWidget     *demo_app_scroller_new (PrielDemoEngine engine,
                                      gboolean        mouse_drag);
void           demo_app_scroller_set_child (GtkWidget *scroller,
                                            GtkWidget *child);
GtkAdjustment *demo_app_scroller_get_vadjustment (GtkWidget *scroller);

G_END_DECLS
