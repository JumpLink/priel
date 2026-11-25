/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-decision.h"

#include <math.h>

bool
ebb_is_armed (double           offset,
              double           extent,
              const EbbPreset *preset)
{
  double distance = fmax (preset->arm_px, preset->arm_fraction * extent);

  return fabs (offset) >= distance;
}

EbbDecision
ebb_decide (double           offset,
            double           velocity,
            double           extent,
            EbbDevice        device,
            const EbbPreset *preset)
{
  if (fabs (velocity) >= preset->flick_velocity[device])
    return offset * velocity > 0 ? EBB_DECISION_COMMIT : EBB_DECISION_CANCEL;

  return ebb_is_armed (offset, extent, preset) ? EBB_DECISION_COMMIT : EBB_DECISION_CANCEL;
}

/* AdwSwipeTracker's end position (adw-swipe-tracker.c:441 get_end_progress): at or above the flick
 * velocity the release is projected along the velocity (a parabola past 2, decelerated by 0.998 for
 * touch and 0.997 for touchpad), and find_point_for_projection (:380) answers the point beyond the
 * initial one in the velocity's direction while the projection is still between the initial point
 * and its neighbour, otherwise the closest point. Snap points are -1, 0, 1 with the midpoint on the
 * arm distance, so one unit is 2 * arm. Velocity there is px/ms, the projection in snap units. */
static int
project_settle (double           offset,
                double           velocity,
                double           extent,
                EbbDevice        device,
                const EbbPreset *preset)
{
  double unit = 2 * fmax (preset->arm_px, preset->arm_fraction * extent);
  double decel = device == EBB_DEVICE_TOUCHPAD ? 0.997 : 0.998;
  double slope = decel / (1.0 - decel) / 1000.0;
  double v = fabs (velocity) / 1000;
  double pos, p;

  if (v > 2) {
    double c = slope / 2 / 0.35;
    double x = v - 2 + c;

    pos = 0.35 * x * x - 0.35 * c * c + slope * 2;
  } else {
    pos = v * slope;
  }
  /* AdwSwipeTracker's progress starts at its claim, at least drag_threshold into the touch. */
  offset -= copysign (fmin (fabs (offset), preset->drag_threshold), offset);
  p = offset / unit + (velocity > 0 ? pos : -pos);

  if (velocity > 0 && p >= 0 && p < 1)
    return 1;
  if (velocity < 0 && p > -1 && p <= 0)
    return -1;
  return p > 0.5 ? 1 : (p < -0.5 ? -1 : 0);
}

int
ebb_settle_direction (double           offset,
                      double           velocity,
                      double           extent,
                      EbbDevice        device,
                      const EbbPreset *preset)
{
  if (preset->flick_reverses && fabs (velocity) >= preset->flick_velocity[device] &&
      offset * velocity < 0)
    return project_settle (offset, velocity, extent, device, preset);

  if (ebb_decide (offset, velocity, extent, device, preset) == EBB_DECISION_COMMIT)
    return offset > 0 ? 1 : -1;
  return 0;
}
