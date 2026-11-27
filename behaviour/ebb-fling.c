/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-FileCopyrightText: 2006 The Android Open Source Project
 * SPDX-License-Identifier: MIT AND Apache-2.0
 */

#include "ebb-fling.h"

#include <math.h>

/*
 * Written from the public source of android.widget.OverScroller (SplineOverScroller), tag
 * android-14.0.0_r1: constants at :584-591, the table at :592-629, the physical coefficient at
 * :639, deceleration, distance and duration at :778-789, the position at :916-931, and the
 * flywheel at :425-431. Apache-2.0, see NOTICE.
 */

#define N_SAMPLES 100
#define INFLEXION 0.35
#define START_TENSION 0.5
#define END_TENSION 1.0

static double spline_position[N_SAMPLES + 1];
static double deceleration_rate;
static int    table_ready;

static void
build_table (void)
{
  const double p1 = START_TENSION * INFLEXION;
  const double p2 = 1.0 - END_TENSION * (1.0 - INFLEXION);
  double       x_min = 0;
  int          i;

  if (table_ready)
    return;

  deceleration_rate = log (0.78) / log (0.9);
  for (i = 0; i < N_SAMPLES; i++) {
    double alpha = (double) i / N_SAMPLES;
    double x_max = 1, x, coef, tx;

    for (;;) {
      x = x_min + (x_max - x_min) / 2;
      coef = 3 * x * (1 - x);
      tx = coef * ((1 - x) * p1 + x * p2) + x * x * x;
      if (fabs (tx - alpha) < 1E-5)
        break;
      if (tx > alpha)
        x_max = x;
      else
        x_min = x;
    }
    spline_position[i] = coef * ((1 - x) * START_TENSION + x) + x * x * x;
  }
  spline_position[N_SAMPLES] = 1.0;
  table_ready = 1;
}

void
ebb_fling_init (EbbFling *fling,
                double    friction,
                double    ppi)
{
  build_table ();
  fling->friction = friction;
  fling->coefficient = 9.80665 * 39.37 * ppi * 0.84;
  fling->velocity = 0;
  fling->distance = 0;
  fling->duration = 0;
}

void
ebb_fling_start (EbbFling *fling,
                 double    velocity)
{
  double speed = fabs (velocity);
  double l;

  fling->velocity = velocity;
  if (speed <= 0) {
    fling->distance = 0;
    fling->duration = 0;
    return;
  }

  l = log (INFLEXION * speed / (fling->friction * fling->coefficient));
  fling->distance = fling->friction * fling->coefficient *
                    exp (deceleration_rate / (deceleration_rate - 1.0) * l);
  fling->duration = 1000.0 * exp (l / (deceleration_rate - 1.0));
  if (velocity < 0)
    fling->distance = -fling->distance;
}

double
ebb_fling_distance (const EbbFling *fling)
{
  return fling->distance;
}

double
ebb_fling_duration (const EbbFling *fling)
{
  return fling->duration;
}

double
ebb_fling_value_at (const EbbFling *fling,
                    double          time_ms)
{
  double q, coef;
  int    i;

  if (fling->duration <= 0 || time_ms >= fling->duration)
    return fling->distance;
  if (time_ms <= 0)
    return 0;

  q = time_ms / fling->duration;
  i = (int) floor (N_SAMPLES * q);
  coef = (spline_position[i + 1] - spline_position[i]) * N_SAMPLES;
  return (spline_position[i] + (q - (double) i / N_SAMPLES) * coef) * fling->distance;
}

double
ebb_fling_velocity_at (const EbbFling *fling,
                       double          time_ms)
{
  double q, coef;
  int    i;

  if (fling->duration <= 0 || time_ms >= fling->duration)
    return 0;
  if (time_ms < 0)
    time_ms = 0;

  q = time_ms / fling->duration;
  i = (int) floor (N_SAMPLES * q);
  coef = (spline_position[i + 1] - spline_position[i]) * N_SAMPLES;
  return coef * fling->distance / fling->duration * 1000.0;
}

double
ebb_fling_accumulate (double velocity,
                      double last,
                      double max_velocity)
{
  if (last != 0 && ((velocity > 0) == (last > 0)) && velocity != 0)
    velocity += last;
  if (velocity > max_velocity)
    return max_velocity;
  if (velocity < -max_velocity)
    return -max_velocity;
  return velocity;
}
