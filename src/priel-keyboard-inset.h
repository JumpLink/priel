/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include "priel-keyboard-inset-bin.h"
#include "priel-macros.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_KEYBOARD_INSET (priel_keyboard_inset_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielKeyboardInset, priel_keyboard_inset, PRIEL, KEYBOARD_INSET, GObject)

PRIEL_API PrielKeyboardInset *priel_keyboard_inset_new (GtkWindow *window);

PRIEL_API GtkWindow *priel_keyboard_inset_get_window (PrielKeyboardInset *self);
PRIEL_API void       priel_keyboard_inset_set_window (PrielKeyboardInset *self,
                                                      GtkWindow          *window);

PRIEL_API const char *priel_keyboard_inset_get_app_id (PrielKeyboardInset *self);
PRIEL_API void        priel_keyboard_inset_set_app_id (PrielKeyboardInset *self,
                                                       const char         *app_id);

PRIEL_API PrielKeyboardInsetBin *priel_keyboard_inset_get_bar (PrielKeyboardInset *self);
PRIEL_API void                   priel_keyboard_inset_set_bar (PrielKeyboardInset    *self,
                                                               PrielKeyboardInsetBin *bar);

PRIEL_API GtkWidget *priel_keyboard_inset_get_content (PrielKeyboardInset *self);
PRIEL_API void       priel_keyboard_inset_set_content (PrielKeyboardInset *self,
                                                       GtkWidget          *content);

PRIEL_API GtkWidget *priel_keyboard_inset_get_scroll_content (PrielKeyboardInset *self);
PRIEL_API void       priel_keyboard_inset_set_scroll_content (PrielKeyboardInset *self,
                                                              GtkWidget          *scroll_content);

PRIEL_API GtkAdjustment *priel_keyboard_inset_get_vadjustment (PrielKeyboardInset *self);
PRIEL_API void           priel_keyboard_inset_set_vadjustment (PrielKeyboardInset *self,
                                                               GtkAdjustment      *vadjustment);

PRIEL_API double   priel_keyboard_inset_get_inset (PrielKeyboardInset *self);
PRIEL_API guint    priel_keyboard_inset_get_target_inset (PrielKeyboardInset *self);
PRIEL_API gboolean priel_keyboard_inset_get_animating (PrielKeyboardInset *self);
PRIEL_API gboolean priel_keyboard_inset_get_available (PrielKeyboardInset *self);

PRIEL_API void priel_keyboard_inset_simulate (PrielKeyboardInset *self,
                                              guint               to,
                                              guint               duration_ms);

G_END_DECLS
