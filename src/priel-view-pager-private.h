/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "ebb-swipe-tracker.h"
#include "priel-view-pager.h"
#include "priel-view-switcher-bin.h"

G_BEGIN_DECLS

/*
 * The test seam (docs/design/view-pager.md, "API"): put a pager at any offset between two pages
 * without a touch, release it, and read back what it does. The same header carries the three
 * calls the view switcher bin makes.
 */

typedef enum {
  PRIEL_VIEW_PHASE_REST,
  PRIEL_VIEW_PHASE_DRAG,    /* a swipe, held by a finger or by the seam */
  PRIEL_VIEW_PHASE_FORWARD, /* M4 */
  PRIEL_VIEW_PHASE_BACK,    /* M5, M10 */
  PRIEL_VIEW_PHASE_THROUGH, /* M6 */
} PrielViewPhase;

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
} PrielViewMotion;

/* The pager as the finger would hold it: offset in px from the visible page, positive towards the
 * page after. No haptic, no announcement. */
void priel_view_pager_hold (PrielViewPager *self,
                            int             offset);
/* The finger lifts. velocity is positive towards the page after, px/s (touch) or scroll units
 * per second (touchpad). */
void priel_view_pager_release (PrielViewPager *self,
                               double          velocity,
                               EbbDevice       device);
/* A touch cancel while the pager owns the touch: M10. */
void priel_view_pager_cancel (PrielViewPager *self);

PrielViewPhase priel_view_pager_get_phase (PrielViewPager *self);
int            priel_view_pager_get_offset (PrielViewPager *self);
double         priel_view_pager_get_fraction (PrielViewPager *self);
/* The page the touch began with, and the page that shows beside it, or NULL. */
GtkWidget *priel_view_pager_get_start_page (PrielViewPager *self);
GtkWidget *priel_view_pager_get_neighbour (PrielViewPager *self);
/* Whether a touch now would be claimed towards that page: direction -1 or 1. */
gboolean priel_view_pager_get_openable (PrielViewPager *self,
                                        int             direction);
void     priel_view_pager_get_motion (PrielViewPager  *self,
                                      PrielViewMotion *motion);

EbbSwipeTracker *priel_view_pager_get_tracker (PrielViewPager *self);
/* What the widget does at touch-down, before the tracker is fed. */
void priel_view_pager_prepare_touch (PrielViewPager *self);

/* The bins, which are not the pager's children. */
void priel_view_pager_add_bin (PrielViewPager       *self,
                               PrielViewSwitcherBin *bin);
void priel_view_pager_remove_bin (PrielViewPager       *self,
                                  PrielViewSwitcherBin *bin);
/* The slide the bins draw: the two pages and the fraction between them. FALSE at rest. */
gboolean priel_view_pager_get_slide (PrielViewPager *self,
                                     GtkWidget     **start,
                                     GtkWidget     **neighbour,
                                     double         *fraction);
/* The place of a page among the counting pages, or -1. */
int priel_view_pager_get_page_index (PrielViewPager *self,
                                     GtkWidget      *child);

G_END_DECLS
