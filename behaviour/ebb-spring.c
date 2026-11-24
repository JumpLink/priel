/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-spring.h"

#include <float.h>
#include <math.h>
#include <stddef.h>

#define EBB_SPRING_MAX_MS 20000

static double
oscillate (const EbbSpring *s,
           double           time_ms,
           double          *velocity)
{
  double b = s->damping;
  double m = s->mass;
  double k = s->stiffness;
  double v0 = s->velocity;
  double t = time_ms / 1000.0;
  double beta = b / (2 * m);
  double omega0 = sqrt (k / m);
  double x0 = s->from - s->to;
  double envelope = exp (-beta * t);

  /* Critically damped. FLT_EPSILON, as in libadwaita: DBL_EPSILON is too tight here. */
  if (fabs (beta - omega0) < FLT_EPSILON) {
    if (velocity)
      *velocity = envelope * (-beta * t * v0 - beta * beta * t * x0 + v0);
    return s->to + envelope * (x0 + (beta * x0 + v0) * t);
  }

  if (beta < omega0) {
    double omega1 = sqrt ((omega0 * omega0) - (beta * beta));

    if (velocity)
      *velocity = envelope * (v0 * cos (omega1 * t) - (x0 * omega1 + (beta * beta * x0 + beta * v0) / omega1) * sin (omega1 * t));
    return s->to + envelope * (x0 * cos (omega1 * t) + ((beta * x0 + v0) / omega1) * sin (omega1 * t));
  }

  {
    double omega2 = sqrt ((beta * beta) - (omega0 * omega0));

    if (velocity)
      *velocity = envelope * (v0 * cosh (omega2 * t) + (omega2 * x0 - (beta * beta * x0 + beta * v0) / omega2) * sinh (omega2 * t));
    return s->to + envelope * (x0 * cosh (omega2 * t) + ((beta * x0 + v0) / omega2) * sinh (omega2 * t));
  }
}

/* The first whole millisecond at which the value is within epsilon of the target, seen from
 * the side it started on; the same search libadwaita runs for a clamped animation. */
static double
first_arrival (const EbbSpring *s)
{
  int    i;
  double y;

  if (fabs (s->to - s->from) <= DBL_EPSILON)
    return 0;

  i = 1;
  y = oscillate (s, i, NULL);

  while ((s->to - s->from > DBL_EPSILON && s->to - y > s->epsilon) ||
         (s->from - s->to > DBL_EPSILON && y - s->to > s->epsilon)) {
    if (i > EBB_SPRING_MAX_MS)
      return INFINITY;
    y = oscillate (s, ++i, NULL);
  }

  return i;
}

void
ebb_spring_init (EbbSpring *spring,
                 double     damping_ratio,
                 double     mass,
                 double     stiffness,
                 double     epsilon)
{
  spring->damping_ratio = damping_ratio;
  spring->mass = mass;
  spring->stiffness = stiffness;
  spring->damping = 2 * damping_ratio * sqrt (mass * stiffness);
  spring->epsilon = epsilon;
  spring->clamp = false;
  spring->from = 0;
  spring->to = 0;
  spring->velocity = 0;
  spring->clamp_ms = INFINITY;
}

void
ebb_spring_start (EbbSpring *spring,
                  double     from,
                  double     to,
                  double     initial_velocity,
                  bool       clamp)
{
  spring->from = from;
  spring->to = to;
  spring->velocity = initial_velocity;
  spring->clamp = clamp;
  spring->clamp_ms = clamp ? first_arrival (spring) : INFINITY;
}

double
ebb_spring_value_at (const EbbSpring *spring,
                     double           time_ms)
{
  if (spring->clamp && time_ms >= spring->clamp_ms)
    return spring->to;
  return oscillate (spring, time_ms, NULL);
}

double
ebb_spring_velocity_at (const EbbSpring *spring,
                        double           time_ms)
{
  double velocity;

  if (spring->clamp && time_ms >= spring->clamp_ms)
    return 0;
  oscillate (spring, time_ms, &velocity);
  return velocity;
}

void
ebb_spring_retarget (EbbSpring *spring,
                     double     time_ms,
                     double     to)
{
  double velocity = ebb_spring_velocity_at (spring, time_ms);
  double value = ebb_spring_value_at (spring, time_ms);

  ebb_spring_start (spring, value, to, velocity, spring->clamp);
}

double
ebb_spring_duration (const EbbSpring *spring)
{
  int i;
  int last_moving = -1;

  if (spring->clamp)
    return spring->clamp_ms;

  if (spring->damping <= DBL_EPSILON)
    return INFINITY;

  for (i = 0; i <= EBB_SPRING_MAX_MS; i++) {
    double velocity;
    double y = oscillate (spring, i, &velocity);

    if (fabs (y - spring->to) > spring->epsilon || fabs (velocity) > spring->epsilon)
      last_moving = i;
  }

  if (last_moving >= EBB_SPRING_MAX_MS)
    return INFINITY;
  return last_moving + 1;
}
