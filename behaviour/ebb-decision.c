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
