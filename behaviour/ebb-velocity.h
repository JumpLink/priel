/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

/*
 * Pointer velocity over a sliding time window, in units per second. Two estimators, chosen by
 * a parameter. The window length and the idle gap are parameters too: no default lives here.
 * No allocation, no global state.
 */

#include <stdbool.h>

#define EBB_VELOCITY_MAX_SAMPLES 64

typedef enum {
  /* AdwSwipeTracker's: the sum of the deltas after the first sample over the time span. */
  EBB_VELOCITY_MEAN,
  /* libspongy's: the slope at the newest sample of a least-squares quadratic. */
  EBB_VELOCITY_LEAST_SQUARES,
} EbbVelocityEstimator;

typedef struct
{
  double time_ms;
  double position;
} EbbVelocitySample;

typedef struct
{
  EbbVelocityEstimator estimator;
  double               window_ms;    /* samples older than the newest by more than this are ignored */
  double               idle_gap_ms;  /* no sample for this long reports zero; <= 0 turns it off */
  double               position;     /* running sum of the deltas */
  bool                 from_release; /* window measured back from the query time, not the newest sample */
  unsigned             n;
  EbbVelocitySample    samples[EBB_VELOCITY_MAX_SAMPLES];
} EbbVelocity;

void   ebb_velocity_init (EbbVelocity         *velocity,
                          EbbVelocityEstimator estimator,
                          double               window_ms,
                          double               idle_gap_ms);
void   ebb_velocity_reset (EbbVelocity *velocity);
void   ebb_velocity_add (EbbVelocity *velocity,
                         double       time_ms,
                         double       delta);
double ebb_velocity_get (const EbbVelocity *velocity,
                         double             now_ms);
