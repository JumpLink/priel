/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

/*
 * A damped spring in closed form: underdamped, critically damped and overdamped, with an optional
 * clamp. Same parameterisation and the same solution as libadwaita's AdwSpringAnimation, so the
 * two can be compared sample by sample. Time is in milliseconds, values in units, velocity in units
 * per second. No allocation, no global state.
 */

typedef struct
{
  double damping_ratio;
  double mass;
  double stiffness;
  double damping; /* derived: 2 * ratio * sqrt (mass * stiffness) */
  double epsilon; /* rest threshold for value and velocity */
  bool   clamp;   /* end at the first arrival at the target instead of overshooting */
  double from;
  double to;
  double velocity;
  double clamp_ms; /* time of the first arrival, when clamped; infinity when it never arrives */
} EbbSpring;

void   ebb_spring_init (EbbSpring *spring,
                        double     damping_ratio,
                        double     mass,
                        double     stiffness,
                        double     epsilon);
void   ebb_spring_start (EbbSpring *spring,
                         double     from,
                         double     to,
                         double     initial_velocity,
                         bool       clamp);
double ebb_spring_value_at (const EbbSpring *spring,
                            double           time_ms);
double ebb_spring_velocity_at (const EbbSpring *spring,
                               double           time_ms);

/* Restarts from the current value and velocity towards a new target; both stay continuous. */
void ebb_spring_retarget (EbbSpring *spring,
                          double     time_ms,
                          double     to);

/* Milliseconds until value and velocity are within epsilon for good; infinity if never (within 20 s). */
double ebb_spring_duration (const EbbSpring *spring);
