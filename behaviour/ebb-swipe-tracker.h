/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

#include "ebb-preset.h"

G_BEGIN_DECLS

#define EBB_TYPE_SWIPE_TRACKER (ebb_swipe_tracker_get_type ())

G_DECLARE_FINAL_TYPE (EbbSwipeTracker, ebb_swipe_tracker, EBB, SWIPE_TRACKER, GObject)

/* The sign of the reported offset: along the axis (x to the right, y down), or against it. */
typedef enum {
  EBB_SWIPE_NEGATIVE,
  EBB_SWIPE_POSITIVE,
} EbbSwipeDirection;

/*
 * Asked when a touch lands while a settle runs: the current value and velocity of whatever
 * animation the owner is running.
 */
typedef void (*EbbSettleQuery) (double  *value,
                                double  *velocity,
                                gpointer user_data);

/*
 * Owns a drag and a scroll controller on a widget and reports one axis of movement. It claims a
 * touch sequence only after the drag threshold and only when that axis dominates and its
 * direction is enabled, so an ancestor's gesture keeps every sequence this one does not take.
 *
 * Signals (offsets in px along the axis, velocities per second, device an EbbDevice):
 *   begin (device)
 *   update (offset, device)
 *   end (offset, velocity, device)  velocity: touch in px/s, touchpad in scroll units per second
 *   cancel (device)
 *   interrupt (value, velocity)     a new touch while a settle runs
 * A mouse drag is judged like a finger and reported as EBB_DEVICE_TOUCHSCREEN.
 */
EbbSwipeTracker *ebb_swipe_tracker_new (GtkWidget       *widget,
                                        GtkOrientation   orientation,
                                        const EbbPreset *preset);

void ebb_swipe_tracker_set_direction_enabled (EbbSwipeTracker  *self,
                                              EbbSwipeDirection direction,
                                              gboolean          enabled);
void ebb_swipe_tracker_set_reversed (EbbSwipeTracker *self,
                                     gboolean         reversed);
void ebb_swipe_tracker_set_mouse_enabled (EbbSwipeTracker *self,
                                          gboolean         enabled);

/* The size of the thing that moves, which turns touchpad scroll units into px. 0: the widget. */
void ebb_swipe_tracker_set_extent (EbbSwipeTracker *self,
                                   double           extent);

void ebb_swipe_tracker_set_settle_query (EbbSwipeTracker *self,
                                         EbbSettleQuery   query,
                                         gpointer         user_data);
void ebb_swipe_tracker_set_settling (EbbSwipeTracker *self,
                                     gboolean         settling);

G_END_DECLS
