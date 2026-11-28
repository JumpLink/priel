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

#define PRIEL_TYPE_SELECTION_GESTURE (priel_selection_gesture_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielSelectionGesture, priel_selection_gesture, PRIEL, SELECTION_GESTURE, GObject)

PRIEL_API PrielSelectionGesture *priel_selection_gesture_new (void);

PRIEL_API GtkWidget *priel_selection_gesture_get_list (PrielSelectionGesture *self);
PRIEL_API void       priel_selection_gesture_set_list (PrielSelectionGesture *self,
                                                       GtkWidget             *list);

PRIEL_API gboolean priel_selection_gesture_get_active (PrielSelectionGesture *self);
PRIEL_API void     priel_selection_gesture_set_active (PrielSelectionGesture *self,
                                                       gboolean               active);

PRIEL_API guint priel_selection_gesture_get_n_selected (PrielSelectionGesture *self);

PRIEL_API GtkWidget *priel_selection_gesture_get_key_capture_widget (PrielSelectionGesture *self);
PRIEL_API void       priel_selection_gesture_set_key_capture_widget (PrielSelectionGesture *self,
                                                                     GtkWidget             *widget);

G_END_DECLS
