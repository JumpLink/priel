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

  /* One end of content (docs/design/end-of-content.md): the band's coefficient, read by every widget
   * that gives way at an end, and the finger travel that arms a pull through that band, px. */
  double rubber_band_c;
  double band_arm_px;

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

  /* The strip along the leading edge of a navigation view that a row inside it leaves to the
   * navigation's back swipe, px (decision 0001, rule 2). Whoever owns the navigation measures it. */
  double edge_strip_px;

  /* A scroll run with no end event is over after this much quiet, ms (EbbOverscroll). */
  double scroll_pause_ms;
} EbbPreset;

/* The curve of the resistance beyond the end of a list. */
typedef enum {
  EBB_EDGE_RUBBER_BAND,
  EBB_EDGE_SPONGY,
} EbbEdgeCurve;

/* The thresholds of a scroll view: a fling, its flywheel, the velocity estimate and the press
 * delay. No values here either; the Adwaita preset lives in src/. */
typedef struct
{
  double fling_friction;
  double fling_ppi;
  double fling_min_velocity;
  double fling_max_velocity;
  /* A flick on a running fling adds its velocity to it (the flywheel); off, every flick stands
   * alone and the touch only catches the fling. */
  bool                 fling_accumulates;
  double               flywheel_check_ms;
  EbbVelocityEstimator velocity_estimator;
  double               velocity_window_ms;
  double               velocity_idle_gap_ms;
  bool                 velocity_from_release;
  /* The end of a list: the curve of the resistance, and the spring that returns the content. */
  EbbEdgeCurve edge_curve;
  double       edge_spring_ratio;
  double       edge_spring_stiffness;
  double       press_delay_ms;
  double       press_flash_ms;

  /* How far off the written value a scrollable child's own layout may land and still count as its
   * rounding rather than a position of its own, px. Up to this much is carried by whatever moves
   * the content, so the content keeps the position it was given. */
  double child_quantise_px;
} EbbScrollPreset;
