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

#define PRIEL_TYPE_KEYBOARD_INSET (priel_keyboard_inset_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielKeyboardInset, priel_keyboard_inset, PRIEL, KEYBOARD_INSET, GObject)

PRIEL_API PrielKeyboardInset *priel_keyboard_inset_new (GtkWindow *window);

PRIEL_API GtkWindow *priel_keyboard_inset_get_window (PrielKeyboardInset *self);

PRIEL_API GtkWidget *priel_keyboard_inset_get_bottom_widget (PrielKeyboardInset *self);
PRIEL_API void       priel_keyboard_inset_set_bottom_widget (PrielKeyboardInset *self,
                                                             GtkWidget          *widget);

PRIEL_API GtkScrolledWindow *priel_keyboard_inset_get_scroller (PrielKeyboardInset *self);
PRIEL_API void               priel_keyboard_inset_set_scroller (PrielKeyboardInset *self,
                                                                GtkScrolledWindow  *scroller);

PRIEL_API int      priel_keyboard_inset_get_inset (PrielKeyboardInset *self);
PRIEL_API gboolean priel_keyboard_inset_get_available (PrielKeyboardInset *self);

G_END_DECLS
