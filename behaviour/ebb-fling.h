/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-FileCopyrightText: 2006 The Android Open Source Project
 * SPDX-License-Identifier: MIT AND Apache-2.0
 */

#pragma once

/*
 * A fling: the distance a list coasts after a release and where it is on the way. The curve is the
 * one of Android's OverScroller (SplineOverScroller), written again from its public source, see
 * NOTICE. Velocities are px/s, distances px, times ms. Plain structs, no allocation, no global
 * state beyond a table built once. Every threshold is a parameter.
 */

typedef struct
{
  double friction;
  double coefficient;
  double velocity;
  double distance;
  double duration;
} EbbFling;

void   ebb_fling_init (EbbFling *fling,
                       double    friction,
                       double    ppi);
void   ebb_fling_start (EbbFling *fling,
                        double    velocity);
double ebb_fling_distance (const EbbFling *fling);
double ebb_fling_duration (const EbbFling *fling);
double ebb_fling_value_at (const EbbFling *fling,
                           double          time_ms);
double ebb_fling_velocity_at (const EbbFling *fling,
                              double          time_ms);

/*
 * The flywheel: a flick in the direction of the fling it caught adds the fling's velocity, any
 * other flick stands alone. The sum is clamped to +-max_velocity.
 */
double ebb_fling_accumulate (double velocity,
                             double last,
                             double max_velocity);
