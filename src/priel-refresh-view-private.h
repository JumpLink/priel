/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-refresh-view.h"

G_BEGIN_DECLS

/*
 * The test seam (docs/design/refresh-view.md, "API"): hold a pull at a distance without a touch,
 * draw the spinner still, and read back what the view does.
 */

typedef enum {
  PRIEL_REFRESH_FORM_NONE,
  PRIEL_REFRESH_FORM_GAP,
  PRIEL_REFRESH_FORM_FLOATING,
} PrielRefreshForm;

/* A claimed pull at this distance, as the finger would hold it. */
void priel_refresh_view_hold_pull (PrielRefreshView *self,
                                   double            pull);
/* The finger lifts at the held pull; velocity is the content's, px/s, downward positive. */
void priel_refresh_view_release_pull (PrielRefreshView *self,
                                      double            velocity);
void priel_refresh_view_cancel_pull (PrielRefreshView *self);

/* Both spinners become a GtkImage with a still AdwSpinnerPaintable. Call before refreshing. */
void priel_refresh_view_set_still_spinner (PrielRefreshView *self,
                                           gboolean          still);

/* Rounded whole pixels. */
int              priel_refresh_view_get_gap (PrielRefreshView *self);
PrielRefreshForm priel_refresh_view_get_form (PrielRefreshView *self);
gboolean         priel_refresh_view_get_animating (PrielRefreshView *self);
gboolean         priel_refresh_view_get_armed (PrielRefreshView *self);
gboolean         priel_refresh_view_get_pulling (PrielRefreshView *self);
double           priel_refresh_view_get_cue_opacity (PrielRefreshView *self);
const char      *priel_refresh_view_get_announcement (PrielRefreshView                  *self,
                                                      GtkAccessibleAnnouncementPriority *priority);
guint            priel_refresh_view_get_announcement_count (PrielRefreshView *self);
guint            priel_refresh_view_get_haptic_count (PrielRefreshView *self,
                                                      int               event);

/* The page names of the indicator's stack that is visible: "cue" or "spinner". */
const char *priel_refresh_view_get_indicator_page (PrielRefreshView *self);
GtkWidget  *priel_refresh_view_get_indicator (PrielRefreshView *self);
GtkWidget  *priel_refresh_view_get_floating (PrielRefreshView *self);

/* The arm distance and the travel curve, for the vectors. */
double priel_refresh_view_travel (PrielRefreshView *self,
                                  double            pull);

G_END_DECLS
