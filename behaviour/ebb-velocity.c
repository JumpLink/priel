/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-velocity.h"

#include <math.h>
#include <string.h>

void
ebb_velocity_init (EbbVelocity         *velocity,
                   EbbVelocityEstimator estimator,
                   double               window_ms,
                   double               idle_gap_ms)
{
  velocity->estimator = estimator;
  velocity->window_ms = window_ms;
  velocity->idle_gap_ms = idle_gap_ms;
  velocity->from_release = false;
  ebb_velocity_reset (velocity);
}

void
ebb_velocity_reset (EbbVelocity *velocity)
{
  velocity->position = 0;
  velocity->n = 0;
}

void
ebb_velocity_add (EbbVelocity *velocity,
                  double       time_ms,
                  double       delta)
{
  unsigned drop = 0;

  while (drop < velocity->n && velocity->samples[drop].time_ms < time_ms - velocity->window_ms)
    drop++;
  if (drop == 0 && velocity->n == EBB_VELOCITY_MAX_SAMPLES)
    drop = 1;
  if (drop > 0) {
    memmove (velocity->samples, velocity->samples + drop, (velocity->n - drop) * sizeof (EbbVelocitySample));
    velocity->n -= drop;
  }

  velocity->position += delta;
  velocity->samples[velocity->n].time_ms = time_ms;
  velocity->samples[velocity->n].position = velocity->position;
  velocity->n++;
}

static double
estimate_mean (const EbbVelocitySample *s,
               unsigned                 m)
{
  double span = s[m - 1].time_ms - s[0].time_ms;

  if (span <= 0)
    return 0;
  return (s[m - 1].position - s[0].position) / span * 1000.0;
}

static double
estimate_least_squares (const EbbVelocitySample *s,
                        unsigned                 m)
{
  double   sx = 0, sxy = 0, sy = 0, sx2 = 0, sx3 = 0, sx2y = 0, sx4 = 0;
  double   Sxx, Sxy, Sxx2, Sx2y, Sx2x2, denom;
  double   newest_t = s[m - 1].time_ms;
  double   newest_x = s[m - 1].position;
  unsigned i;

  if (m < 2)
    return 0;

  if (m == 2) {
    double dt = s[1].time_ms - s[0].time_ms;

    return dt > 0 ? (s[1].position - s[0].position) / dt * 1000.0 : 0;
  }

  /* x(t) = a + b t + c t², t in seconds relative to the newest sample: the velocity there is b. */
  for (i = 0; i < m; i++) {
    double t = (s[i].time_ms - newest_t) / 1000.0;
    double x = s[i].position - newest_x;
    double t2 = t * t;

    sx += t;
    sx2 += t2;
    sxy += t * x;
    sx2y += t2 * x;
    sy += x;
    sx3 += t2 * t;
    sx4 += t2 * t2;
  }

  Sxx = sx2 - sx * sx / m;
  Sxy = sxy - sx * sy / m;
  Sxx2 = sx3 - sx * sx2 / m;
  Sx2y = sx2y - sx2 * sy / m;
  Sx2x2 = sx4 - sx2 * sx2 / m;
  denom = Sxx * Sx2x2 - Sxx2 * Sxx2;

  if (fabs (denom) <= 1e-12 * fabs (Sxx * Sx2x2)) {
    double dt = s[m - 1].time_ms - s[0].time_ms;

    return dt > 0 ? (s[m - 1].position - s[0].position) / dt * 1000.0 : 0;
  }

  return (Sxy * Sx2x2 - Sx2y * Sxx2) / denom;
}

double
ebb_velocity_get (const EbbVelocity *velocity,
                  double             now_ms)
{
  const EbbVelocitySample *s;
  double                   newest;
  unsigned                 first = 0;

  if (velocity->n == 0)
    return 0;

  newest = velocity->samples[velocity->n - 1].time_ms;
  if (velocity->idle_gap_ms > 0 && now_ms - newest > velocity->idle_gap_ms)
    return 0;

  /* AdwSwipeTracker: gesture_end () (adw-swipe-tracker.c:500) calls trim_history () (:281) with the
   * release time, which keeps records with time >= release - 150. */
  if (velocity->from_release)
    newest = now_ms;

  while (first < velocity->n && velocity->samples[first].time_ms < newest - velocity->window_ms)
    first++;

  s = velocity->samples + first;
  switch (velocity->estimator) {
  case EBB_VELOCITY_MEAN:
    return estimate_mean (s, velocity->n - first);
  case EBB_VELOCITY_LEAST_SQUARES:
    return estimate_least_squares (s, velocity->n - first);
  }
  return 0;
}
