/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

/*
 * Scroll deltas at a boundary, accumulated into a pull in px: the number a drag past the boundary
 * would give, so a widget can feed it to the same gap, spinner and arm distance (docs/design/
 * touch-arbitration.md point 6, "Pointer, wheel and touchpad"). A plain struct, no allocation.
 *
 * A run is one gesture. A smooth run (touchpad) begins at scroll-begin and ends at scroll-end. A
 * wheel has neither, so a run begins with the first step while none is open and ends at the first
 * pause of `pause_ms`. A run arms only if the list was at its top when it began; a smooth event
 * with no run open is the kinetic tail and never arms.
 */

typedef enum {
  EBB_OVERSCROLL_IDLE,
  EBB_OVERSCROLL_WHEEL,
  EBB_OVERSCROLL_SMOOTH,
} EbbOverscrollKind;

typedef struct
{
  double            pause_ms;
  EbbOverscrollKind kind;
  bool              eligible;
  double            pull;
  double            last_ms;
} EbbOverscroll;

void ebb_overscroll_init (EbbOverscroll *self,
                          double         pause_ms);

/* GTK's own distance for one wheel notch of a scrolled window with this page size. */
double ebb_overscroll_wheel_step (double page_size);

/* A smooth run begins (GDK_SCROLL_BEGIN). `can_arm`: the list is at its top, and the view is eligible. */
void ebb_overscroll_begin (EbbOverscroll *self,
                           bool           can_arm);

/*
 * One scroll event. `px` is the distance the list would have moved, positive towards the pull
 * (scrolling up). Returns whether the event is taken: the pull is open, or this step opened it.
 * A wheel event with no run open begins a wheel run, and one after a pause of `pause_ms` ends the
 * old run first without a release: the caller polls ebb_overscroll_poll for that.
 */
bool ebb_overscroll_feed (EbbOverscroll    *self,
                          EbbOverscrollKind kind,
                          double            px,
                          double            time_ms,
                          bool              can_arm);

/* TRUE once an open wheel run has been quiet for `pause_ms`. The run is still open: call end. */
bool ebb_overscroll_expired (const EbbOverscroll *self,
                             double               now_ms);

/* The run is over (GDK_SCROLL_END, or the pause). Returns the pull it reached and resets. */
double ebb_overscroll_end (EbbOverscroll *self);

double ebb_overscroll_get_pull (const EbbOverscroll *self);
bool   ebb_overscroll_is_open (const EbbOverscroll *self);
