/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ebb-velocity.h"

/*
 * Every threshold the behaviour layer reads, and no values. A preset is filled in by the layer
 * above (the Adwaita one lives in src/).
 */

typedef enum {
  EBB_DEVICE_TOUCHSCREEN,
  EBB_DEVICE_TOUCHPAD,
  EBB_N_DEVICES,
} EbbDevice;

typedef struct
{
  /* Movement before a gesture starts, in px. */
  double drag_threshold;

  /* The arm distance is MAX (arm_px, arm_fraction × extent). */
  double arm_px;
  double arm_fraction;
  /* Resistance beyond a range: the rubber band's d is this × the range (libadwaita: 0.1). */
  double overshoot_multiplier;

  /* Speed at or above which the direction of the velocity decides, px/s, per device class. */
  double flick_velocity[EBB_N_DEVICES];

  /* A flick against the offset settles on the opposite side instead of cancelling. */
  bool flick_reverses;

  /* Count velocity like AdwSwipeTracker: only motion updates are samples (no touch-down sample),
   * and the window ends at the release, not at the last sample. */
  bool velocity_from_release;

  EbbVelocityEstimator estimator;
  double               velocity_window_ms;
  double               velocity_idle_gap_ms;

  /* Touchpad scroll deltas are scaled to pixels: base distance, and the factor for an
   * orientation. */
  double touchpad_base_distance;
  double touchpad_orientation_factor;
} EbbPreset;
