/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "ebb-swipe-tracker.h"
#include "priel-swipe-bin.h"

G_BEGIN_DECLS

/*
 * The test seam (docs/design/swipe-bin.md, "API"): put a bin into any state of the table without
 * a touch, release it, and read back what it does.
 */

typedef enum {
  PRIEL_SWIPE_SIDE_NONE,
  PRIEL_SWIPE_SIDE_START,
  PRIEL_SWIPE_SIDE_END,
} PrielSwipeSide;

typedef enum {
  PRIEL_SWIPE_PHASE_REST,
  PRIEL_SWIPE_PHASE_DRAG,        /* a swipe, held by a finger or by the seam */
  PRIEL_SWIPE_PHASE_CANCEL,      /* M4, M12 */
  PRIEL_SWIPE_PHASE_COMMIT_BACK, /* M5 */
  PRIEL_SWIPE_PHASE_EXIT,        /* M7 */
  PRIEL_SWIPE_PHASE_COLLAPSE,    /* M8 */
} PrielSwipePhase;

typedef struct
{
  gboolean running;
  gboolean timed; /* AdwTimedAnimation, otherwise AdwSpringAnimation */
  double   value_from;
  double   value_to;
  double   initial_velocity; /* progress per second */
  double   damping;
  double   mass;
  double   stiffness;
  gboolean clamp;
  guint    duration; /* ms, timed only */
} PrielSwipeMotion;

/* The bin as the finger would hold it. side NONE is rest. exited puts the content out of the row,
 * collapse (0 to 1) shrinks the row. No haptic, no announcement. */
void priel_swipe_bin_hold (PrielSwipeBin *self,
                           PrielSwipeSide side,
                           double         offset,
                           gboolean       exited,
                           double         collapse);
/* The finger lifts. velocity is the content's towards the open side, px/s. */
void priel_swipe_bin_release (PrielSwipeBin *self,
                              double         velocity);
/* A touch cancel, M12 without a cause. */
void priel_swipe_bin_cancel (PrielSwipeBin *self);

PrielSwipeSide  priel_swipe_bin_get_side (PrielSwipeBin *self);
PrielSwipePhase priel_swipe_bin_get_phase (PrielSwipeBin *self);
int             priel_swipe_bin_get_offset (PrielSwipeBin *self);
double          priel_swipe_bin_get_collapse (PrielSwipeBin *self);
gboolean        priel_swipe_bin_get_armed (PrielSwipeBin *self);
/* Whether a touch now would open this side, the back swipe rule included. */
gboolean priel_swipe_bin_get_openable (PrielSwipeBin *self,
                                       PrielSwipeSide side);
/* The running animation, or what ran last. */
void priel_swipe_bin_get_motion (PrielSwipeBin    *self,
                                 PrielSwipeMotion *motion);

/* The tracker, so a test can feed it the touch a second finger would. */
EbbSwipeTracker *priel_swipe_bin_get_tracker (PrielSwipeBin *self);

/* What the widget does at touch-down, before the tracker is fed: answer which directions may claim. */
void priel_swipe_bin_prepare_touch (PrielSwipeBin *self);
/* The same for a touch that lands at X, Y in the bin's coordinates; a negative X is a scroll. */
void priel_swipe_bin_prepare_touch_at (PrielSwipeBin *self,
                                       double         x,
                                       double         y);

GtkWidget *priel_swipe_bin_get_strip (PrielSwipeBin *self);
GtkWidget *priel_swipe_bin_get_strip_image (PrielSwipeBin *self);
GtkWidget *priel_swipe_bin_get_content (PrielSwipeBin *self);

const char *priel_swipe_bin_get_announcement (PrielSwipeBin                     *self,
                                              GtkAccessibleAnnouncementPriority *priority);
guint       priel_swipe_bin_get_announcement_count (PrielSwipeBin *self);
guint       priel_swipe_bin_get_haptic_count (PrielSwipeBin *self,
                                              int            event);

G_END_DECLS
