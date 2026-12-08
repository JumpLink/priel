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

#define PRIEL_TYPE_KEYBOARD_INSET_BIN (priel_keyboard_inset_bin_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielKeyboardInsetBin, priel_keyboard_inset_bin, PRIEL, KEYBOARD_INSET_BIN, GtkWidget)

PRIEL_API GtkWidget *priel_keyboard_inset_bin_new (void);

PRIEL_API GtkWidget *priel_keyboard_inset_bin_get_child (PrielKeyboardInsetBin *self);
PRIEL_API void       priel_keyboard_inset_bin_set_child (PrielKeyboardInsetBin *self,
                                                         GtkWidget             *child);

PRIEL_API double priel_keyboard_inset_bin_get_translation (PrielKeyboardInsetBin *self);
PRIEL_API void   priel_keyboard_inset_bin_set_translation (PrielKeyboardInsetBin *self,
                                                           double                 translation);

G_END_DECLS
