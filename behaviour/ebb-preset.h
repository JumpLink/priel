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

  /* The gap a refresh view opens (docs/design/end-of-content.md): the coefficient of its band, and
   * the finger travel that arms the pull through that band, px. */
  double rubber_band_c;
  double band_arm_px;

  /* The full-screen media viewer (docs/design/media-viewer.md). Downward travel that commits a
   * dismiss, px, and the travel over which its backdrop fades, px. */
  double dismiss_arm_px;
  double dismiss_fade_px;

  /* Its zoom: the largest, the target of a double tap, the factor of a key or button step, and the
   * extent of the band past either limit, all as ratios of the fit size. */
  double zoom_max;
  double zoom_double_tap;
  double zoom_key_step;
  double zoom_band;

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

  /* A change of page this soon after a pointer or touch event counts as that event's doing, ms
   * (PrielViewPager: the focus it moves on its own then never lands on a text input). */
  double pointer_focus_window_ms;
} EbbPreset;

/* The thresholds of a scroll view: a fling, the velocity estimate, the spring at the end of a list
 * and the press delay. No values here either; the Adwaita preset lives in src/. */
typedef struct
{
  double               fling_friction;
  double               fling_ppi;
  double               fling_min_velocity;
  double               fling_max_velocity;
  EbbVelocityEstimator velocity_estimator;
  double               velocity_window_ms;
  double               velocity_idle_gap_ms;
  bool                 velocity_from_release;
  /* The spring that returns the content from the end of a list. */
  double edge_spring_ratio;
  double edge_spring_stiffness;
  double press_delay_ms;
  double press_flash_ms;

  /* How far off the written value a scrollable child's own layout may land and still count as its
   * rounding rather than a position of its own, px. Up to this much is carried by whatever moves
   * the content, so the content keeps the position it was given. */
  double child_quantise_px;

  /* The distance over which a page's own title fades in as its large title leaves under the header
   * bar, px: the title follows the scroll position, and this is how much of it makes the fade. */
  double large_title_fade_px;
} EbbScrollPreset;
