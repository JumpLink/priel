/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "ebb-haptics.h"
#include "ebb-swipe-tracker.h"
#include "priel-media-viewer.h"

G_BEGIN_DECLS

/*
 * The test seam (docs/design/media-viewer.md, "API"): put a viewer into any row of the state table
 * without a touch, drive a gesture through the same code the trackers and gestures call, and read
 * back what it does.
 */

typedef enum {
  PRIEL_MEDIA_OWNER_NONE,
  PRIEL_MEDIA_OWNER_PAGING,
  PRIEL_MEDIA_OWNER_DISMISS,
  PRIEL_MEDIA_OWNER_PAN,
  PRIEL_MEDIA_OWNER_PINCH,
} PrielMediaOwner;

/* The eight values of the view. page, dx and pan_x are in the logical direction: positive towards
 * the end side, so towards the item before, whatever the direction of text. */
typedef struct
{
  double page;
  double dx;
  double dy;
  double reveal;
  double hero;
  double zoom;
  double pan_x;
  double pan_y;
} PrielMediaView;

typedef struct
{
  gboolean running;
  double   value_from;
  double   value_to;
  double   initial_velocity; /* progress per second */
  double   damping;
  double   mass;
  double   stiffness;
  double   epsilon;
  gboolean clamp;
} PrielMediaMotion;

/* Opens the viewer at its position without a motion if it is closed, then shows VIEW. */
void     priel_media_viewer_set_view (PrielMediaViewer     *self,
                                      const PrielMediaView *view);
void     priel_media_viewer_get_view (PrielMediaViewer *self,
                                      PrielMediaView   *view);
void     priel_media_viewer_set_chrome_visible (PrielMediaViewer *self,
                                                gboolean          visible);
gboolean priel_media_viewer_get_chrome_visible (PrielMediaViewer *self);
/* Forces the tile every item grows out of; NULL forces "no tile". */
void priel_media_viewer_set_tile_rect (PrielMediaViewer      *self,
                                       const graphene_rect_t *rect);

PrielMediaOwner priel_media_viewer_get_owner (PrielMediaViewer *self);
/* What the widget does at touch-down, before a tracker is fed. */
void priel_media_viewer_prepare_touch (PrielMediaViewer *self);
/* Whether a touch now would be claimed by OWNER towards DIRECTION: for PAGING 1 is the item after,
 * for DISMISS 1 is down; PAN and PINCH ignore it. */
gboolean priel_media_viewer_get_claimable (PrielMediaViewer *self,
                                           PrielMediaOwner   owner,
                                           int               direction);

/* A gesture as the finger would hold it. TX and TY are the travel since the claim, in the logical
 * direction. */
void priel_media_viewer_claim (PrielMediaViewer *self,
                               PrielMediaOwner   owner,
                               EbbDevice         device);
void priel_media_viewer_move (PrielMediaViewer *self,
                              double            tx,
                              double            ty);
/* VX and VY are the release velocity, px/s (touch) or scroll units per second (touchpad), in the
 * logical direction. */
void priel_media_viewer_release (PrielMediaViewer *self,
                                 double            vx,
                                 double            vy,
                                 EbbDevice         device);
void priel_media_viewer_cancel (PrielMediaViewer *self);
void priel_media_viewer_pinch_begin (PrielMediaViewer *self,
                                     double            x,
                                     double            y);
void priel_media_viewer_pinch_scale (PrielMediaViewer *self,
                                     double            scale,
                                     double            x,
                                     double            y);
void priel_media_viewer_pinch_end (PrielMediaViewer *self);

guint priel_media_viewer_get_haptic_count (PrielMediaViewer *self,
                                           EbbHapticEvent    event);
void  priel_media_viewer_get_motion (PrielMediaViewer *self,
                                     PrielMediaMotion *motion);
/* The widget that shows the item at SLOT: -1 before, 0 the one at position, 1 after. */
GtkWidget       *priel_media_viewer_get_item_widget (PrielMediaViewer *self,
                                                     int               slot);
EbbSwipeTracker *priel_media_viewer_get_tracker (PrielMediaViewer *self,
                                                 PrielMediaOwner   owner);
const char      *priel_media_viewer_get_description (PrielMediaViewer *self);
/* What the viewer last set as GTK_ACCESSIBLE_PROPERTY_MODAL: GTK has no public reader for it. */
gboolean priel_media_viewer_get_modal (PrielMediaViewer *self);
/* Where the current item is drawn and the window it shows through (the whole viewer when nothing
 * clips it), in the viewer's coordinates: what an app's test compares with its tile. */
void priel_media_viewer_get_item_rects (PrielMediaViewer *self,
                                        graphene_rect_t  *picture,
                                        graphene_rect_t  *clip);
/* What update_actions () last set for the widget action NAME ("viewer.next"): the one place that sets them. */
gboolean priel_media_viewer_get_action_enabled (PrielMediaViewer *self,
                                                const char       *name);

G_END_DECLS
