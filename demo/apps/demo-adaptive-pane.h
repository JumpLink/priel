/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The adaptive pane of docs/design/adaptive-pane.md on a page: a list of berths, and a pane that
 * opens for one of them as a sheet, a dialog or beside the list, by the width of the page. */
#define DEMO_TYPE_ADAPTIVE_PANE (demo_adaptive_pane_get_type ())
G_DECLARE_FINAL_TYPE (DemoAdaptivePane, demo_adaptive_pane, DEMO, ADAPTIVE_PANE, AdwNavigationPage)

DemoAdaptivePane *demo_adaptive_pane_new (void);

void demo_adaptive_pane_set_mouse_drag (DemoAdaptivePane *self,
                                        gboolean          mouse_drag);

G_END_DECLS
