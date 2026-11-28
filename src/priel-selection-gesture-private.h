/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "ebb-haptics.h"
#include "priel-selection-gesture.h"

G_BEGIN_DECLS

/*
 * The test seam (docs/design/selection-mode.md, "API"): a long press, a drag, the frames of the
 * edge scroll, a lift and a cancel without a touch. Times are in milliseconds on any one clock.
 */

/* The gesture of LIST, or NULL. */
PrielSelectionGesture *priel_selection_gesture_get_for_list (GtkWidget *list);

/* The long press fires on ROW: the same path the gesture's own timer takes, without the claim. */
void priel_selection_gesture_press_row (PrielSelectionGesture *self,
                                        GtkWidget             *row,
                                        gint64                 time_ms);
/* The touch moves to the row at Y of the list's coordinates, or to ROW's centre. */
void priel_selection_gesture_move_to_y (PrielSelectionGesture *self,
                                        double                 y,
                                        gint64                 time_ms);
void priel_selection_gesture_move_to_row (PrielSelectionGesture *self,
                                          GtkWidget             *row,
                                          gint64                 time_ms);
/* One frame of the edge scroll. */
void priel_selection_gesture_frame (PrielSelectionGesture *self,
                                    gint64                 time_ms);
void priel_selection_gesture_lift (PrielSelectionGesture *self);
void priel_selection_gesture_cancel (PrielSelectionGesture *self);

/* The row a range starts at, and the row the touch reached last. */
GtkWidget *priel_selection_gesture_get_anchor (PrielSelectionGesture *self);
GtkWidget *priel_selection_gesture_get_reached (PrielSelectionGesture *self);
/* Whether a touch is owned, whether the edge scroll's tick runs, how far its last frame went. */
gboolean priel_selection_gesture_get_owned (PrielSelectionGesture *self);
gboolean priel_selection_gesture_get_ticking (PrielSelectionGesture *self);
double   priel_selection_gesture_get_last_step (PrielSelectionGesture *self);
/* How often a haptic event of this kind went out. */
guint priel_selection_gesture_get_haptic_count (PrielSelectionGesture *self,
                                                EbbHapticEvent         event);

G_END_DECLS
