/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "ebb-preset.h"

/* The outcome of a released gesture, as pure functions: no display, no GTK. */

typedef enum {
  EBB_DECISION_CANCEL,
  EBB_DECISION_COMMIT,
} EbbDecision;

/* Distance only: what the eye sees while the finger is down. */
bool ebb_is_armed (double           offset,
                   double           extent,
                   const EbbPreset *preset);

/*
 * Which way a released gesture settles: +1 or -1 along the axis, 0 for back to the start. Equal to
 * ebb_decide () except for a flick against the offset, which settles on the velocity's side when
 * the preset's flick_reverses is set.
 */
int ebb_settle_direction (double           offset,
                          double           velocity,
                          double           extent,
                          EbbDevice        device,
                          const EbbPreset *preset);

/*
 * At or above the flick velocity the direction of the velocity decides (along the offset commits,
 * against it cancels). Below it, ebb_is_armed () decides.
 */
EbbDecision ebb_decide (double           offset,
                        double           velocity,
                        double           extent,
                        EbbDevice        device,
                        const EbbPreset *preset);
