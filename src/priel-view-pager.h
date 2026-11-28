/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

#include <adwaita.h>

#include "priel-macros.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_VIEW_PAGER (priel_view_pager_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielViewPager, priel_view_pager, PRIEL, VIEW_PAGER, GtkWidget)

PRIEL_API GtkWidget *priel_view_pager_new (void);

PRIEL_API AdwViewStack *priel_view_pager_get_stack (PrielViewPager *self);
PRIEL_API void          priel_view_pager_set_stack (PrielViewPager *self,
                                                    AdwViewStack   *stack);

PRIEL_API gboolean priel_view_pager_get_enabled (PrielViewPager *self);
PRIEL_API void     priel_view_pager_set_enabled (PrielViewPager *self,
                                                 gboolean        enabled);

PRIEL_API gboolean priel_view_pager_get_allow_mouse_drag (PrielViewPager *self);
PRIEL_API void     priel_view_pager_set_allow_mouse_drag (PrielViewPager *self,
                                                          gboolean        allow_mouse_drag);

G_END_DECLS
