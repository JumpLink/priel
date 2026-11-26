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
#include "priel-swipe-action.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_SWIPE_BIN (priel_swipe_bin_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielSwipeBin, priel_swipe_bin, PRIEL, SWIPE_BIN, GtkWidget)

PRIEL_API GtkWidget *priel_swipe_bin_new (void);

PRIEL_API GtkWidget *priel_swipe_bin_get_child (PrielSwipeBin *self);
PRIEL_API void       priel_swipe_bin_set_child (PrielSwipeBin *self,
                                                GtkWidget     *child);

PRIEL_API PrielSwipeAction *priel_swipe_bin_get_start_action (PrielSwipeBin *self);
PRIEL_API void              priel_swipe_bin_set_start_action (PrielSwipeBin    *self,
                                                              PrielSwipeAction *action);

PRIEL_API PrielSwipeAction *priel_swipe_bin_get_end_action (PrielSwipeBin *self);
PRIEL_API void              priel_swipe_bin_set_end_action (PrielSwipeBin    *self,
                                                            PrielSwipeAction *action);

PRIEL_API GMenuModel *priel_swipe_bin_get_menu_model (PrielSwipeBin *self);

PRIEL_API gboolean priel_swipe_bin_get_allow_mouse_drag (PrielSwipeBin *self);
PRIEL_API void     priel_swipe_bin_set_allow_mouse_drag (PrielSwipeBin *self,
                                                         gboolean       allow_mouse_drag);

G_END_DECLS
