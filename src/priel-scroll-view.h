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

#define PRIEL_TYPE_SCROLL_VIEW (priel_scroll_view_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielScrollView, priel_scroll_view, PRIEL, SCROLL_VIEW, GtkWidget)

PRIEL_API GtkWidget *priel_scroll_view_new (void);

PRIEL_API GtkWidget *priel_scroll_view_get_child (PrielScrollView *self);
PRIEL_API void       priel_scroll_view_set_child (PrielScrollView *self,
                                                  GtkWidget       *child);

PRIEL_API GtkAdjustment *priel_scroll_view_get_hadjustment (PrielScrollView *self);
PRIEL_API GtkAdjustment *priel_scroll_view_get_vadjustment (PrielScrollView *self);

PRIEL_API GtkPolicyType priel_scroll_view_get_hscrollbar_policy (PrielScrollView *self);
PRIEL_API void          priel_scroll_view_set_hscrollbar_policy (PrielScrollView *self,
                                                                 GtkPolicyType    policy);
PRIEL_API GtkPolicyType priel_scroll_view_get_vscrollbar_policy (PrielScrollView *self);
PRIEL_API void          priel_scroll_view_set_vscrollbar_policy (PrielScrollView *self,
                                                                 GtkPolicyType    policy);

PRIEL_API gboolean priel_scroll_view_get_propagate_natural_width (PrielScrollView *self);
PRIEL_API void     priel_scroll_view_set_propagate_natural_width (PrielScrollView *self,
                                                                  gboolean         propagate);
PRIEL_API gboolean priel_scroll_view_get_propagate_natural_height (PrielScrollView *self);
PRIEL_API void     priel_scroll_view_set_propagate_natural_height (PrielScrollView *self,
                                                                   gboolean         propagate);

PRIEL_API gboolean priel_scroll_view_get_overlay_scrolling (PrielScrollView *self);
PRIEL_API void     priel_scroll_view_set_overlay_scrolling (PrielScrollView *self,
                                                            gboolean         overlay_scrolling);

PRIEL_API gboolean priel_scroll_view_get_allow_mouse_drag (PrielScrollView *self);
PRIEL_API void     priel_scroll_view_set_allow_mouse_drag (PrielScrollView *self,
                                                           gboolean         allow_mouse_drag);

G_END_DECLS
