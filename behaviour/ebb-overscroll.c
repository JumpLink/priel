/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-overscroll.h"

#include <math.h>

void
ebb_overscroll_init (EbbOverscroll *self,
                     double         pause_ms)
{
  *self = (EbbOverscroll){ .pause_ms = pause_ms };
}

double
ebb_overscroll_wheel_step (double page_size)
{
  /* gtkscrolledwindow.c get_wheel_detent_scroll_step: pow (page_size, 2 / 3). */
  return page_size > 0 ? pow (page_size, 2.0 / 3.0) : 0;
}

void
ebb_overscroll_begin (EbbOverscroll *self,
                      bool           can_arm)
{
  self->kind = EBB_OVERSCROLL_SMOOTH;
  self->eligible = can_arm;
  self->pull = 0;
}

bool
ebb_overscroll_feed (EbbOverscroll    *self,
                     EbbOverscrollKind kind,
                     double            px,
                     double            time_ms,
                     bool              can_arm)
{
  if (kind == EBB_OVERSCROLL_WHEEL) {
    if (self->kind == EBB_OVERSCROLL_SMOOTH)
      return false;
    if (self->kind == EBB_OVERSCROLL_WHEEL && ebb_overscroll_expired (self, time_ms))
      ebb_overscroll_end (self);
    if (self->kind == EBB_OVERSCROLL_IDLE) {
      self->kind = EBB_OVERSCROLL_WHEEL;
      self->eligible = can_arm;
      self->pull = 0;
    }
  } else if (self->kind != EBB_OVERSCROLL_SMOOTH) {
    /* A smooth event with no run open is the kinetic tail. */
    return false;
  }

  self->last_ms = time_ms;

  /* A run that began at the top and then scrolled the list down is not at its top any more. */
  if (!can_arm && self->pull <= 0)
    self->eligible = false;
  if (!self->eligible)
    return false;

  if (px <= 0 && self->pull <= 0)
    return false;

  self->pull = fmax (0, self->pull + px);
  return true;
}

bool
ebb_overscroll_expired (const EbbOverscroll *self,
                        double               now_ms)
{
  return self->kind == EBB_OVERSCROLL_WHEEL && now_ms - self->last_ms >= self->pause_ms;
}

double
ebb_overscroll_end (EbbOverscroll *self)
{
  double pull = self->eligible ? self->pull : 0;

  self->kind = EBB_OVERSCROLL_IDLE;
  self->eligible = false;
  self->pull = 0;
  return pull;
}

double
ebb_overscroll_get_pull (const EbbOverscroll *self)
{
  return self->pull;
}

bool
ebb_overscroll_is_open (const EbbOverscroll *self)
{
  return self->kind != EBB_OVERSCROLL_IDLE;
}
