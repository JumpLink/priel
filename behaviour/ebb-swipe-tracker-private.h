/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ebb-swipe-tracker.h"

G_BEGIN_DECLS

/*
 * The test seam: what the controllers feed, with explicit timestamps in ms. A tracker made with
 * a NULL widget has no controllers and needs no display. A touch offset is the cumulative
 * movement since the touch began.
 */

typedef enum {
  EBB_SWIPE_STATE_IDLE,
  EBB_SWIPE_STATE_PENDING,  /* a touch is down, the threshold is not reached */
  EBB_SWIPE_STATE_ACTIVE,   /* claimed */
  EBB_SWIPE_STATE_REJECTED, /* not ours; ignored until the sequence ends */
} EbbSwipeState;

EbbSwipeState ebb_swipe_tracker_get_state (EbbSwipeTracker *self);

void          ebb_swipe_tracker_feed_begin (EbbSwipeTracker *self,
                                            EbbDevice        device,
                                            double           time_ms);
EbbSwipeState ebb_swipe_tracker_feed_update (EbbSwipeTracker *self,
                                             double           dx,
                                             double           dy,
                                             double           time_ms);
void          ebb_swipe_tracker_feed_end (EbbSwipeTracker *self,
                                          double           time_ms);
void          ebb_swipe_tracker_feed_cancel (EbbSwipeTracker *self);

/* One touchpad scroll event (smooth deltas). The end of the scroll is feed_end. */
EbbSwipeState ebb_swipe_tracker_feed_scroll (EbbSwipeTracker *self,
                                             double           dx,
                                             double           dy,
                                             double           time_ms);

G_END_DECLS
