/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include "priel-macros.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_REFRESH_VIEW (priel_refresh_view_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielRefreshView, priel_refresh_view, PRIEL, REFRESH_VIEW, GtkWidget)

PRIEL_API GtkWidget *priel_refresh_view_new (void);

PRIEL_API GtkWidget *priel_refresh_view_get_child (PrielRefreshView *self);
PRIEL_API void       priel_refresh_view_set_child (PrielRefreshView *self,
                                                   GtkWidget        *child);

PRIEL_API gboolean priel_refresh_view_get_refreshing (PrielRefreshView *self);
PRIEL_API void     priel_refresh_view_set_refreshing (PrielRefreshView *self,
                                                      gboolean          refreshing);

PRIEL_API gboolean priel_refresh_view_get_enabled (PrielRefreshView *self);
PRIEL_API void     priel_refresh_view_set_enabled (PrielRefreshView *self,
                                                   gboolean          enabled);

PRIEL_API gboolean priel_refresh_view_get_allow_mouse_drag (PrielRefreshView *self);
PRIEL_API void     priel_refresh_view_set_allow_mouse_drag (PrielRefreshView *self,
                                                            gboolean          allow_mouse_drag);

G_END_DECLS
