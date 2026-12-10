/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-adwaita-preset.h"

#include "ebb-haptics.h"

/* How strong a tick feels is taste, so the map is here and not in behaviour/. The names are
 * feedbackd's; the table in docs/haptics.md says where each one was read and what is unverified. */
static const char *const haptic_names[EBB_HAPTIC_N_EVENTS] = {
  [EBB_HAPTIC_SELECTION] = "button-pressed",
  [EBB_HAPTIC_ARMED] = "button-released",
  [EBB_HAPTIC_COMMIT] = "window-close",
  [EBB_HAPTIC_LONG_PRESS] = "timeout-completed",
  [EBB_HAPTIC_LIMIT] = "bell-terminal",
};

const char *const *
priel_adwaita_haptic_names (void)
{
  return haptic_names;
}

/* AdwSwipeTracker counts velocity in px/ms (docs/results/conformance.md), so its 0.3 and 0.6 are
 * 300 and 600 per second here. The touchpad one is in scroll units, as the tracker reports it. */
void
priel_adwaita_preset (bool       vertical,
                      EbbPreset *preset)
{
  *preset = (EbbPreset){
    .drag_threshold = 16,
    .arm_px = 72,
    .arm_fraction = 0.35,
    .rubber_band_c = 0.55,
    .band_arm_px = 144,
    /* docs/design/media-viewer.md: twice arm_px, and twice that. A quarter of a ratio past a zoom limit. */
    .dismiss_arm_px = 144,
    .dismiss_fade_px = 288,
    .zoom_max = 4,
    .zoom_double_tap = 2.5,
    .zoom_key_step = 1.5,
    .zoom_band = 0.25,
    .flick_velocity = { [EBB_DEVICE_TOUCHSCREEN] = 300, [EBB_DEVICE_TOUCHPAD] = 600 },
    .flick_reverses = true,
    .velocity_from_release = true,
    .estimator = EBB_VELOCITY_MEAN,
    .velocity_window_ms = 150,
    .velocity_idle_gap_ms = 150,
    .touchpad_base_distance = vertical ? 300 : 400,
    .touchpad_orientation_factor = 1.2,
    /* adw-carousel.c SCROLL_TIMEOUT_DURATION: the pause that ends a wheel gesture. */
    .scroll_pause_ms = 150,
    .pointer_focus_window_ms = 500,
    /* Decision 0001, rule 2: what Android and iOS keep for back, measured from the navigation view. */
    .edge_strip_px = 32,
  };
}

void
priel_adwaita_scroll_preset (EbbScrollPreset *preset)
{
  *preset = (EbbScrollPreset){
    .fling_friction = 0.015,
    .fling_ppi = 160,
    .fling_min_velocity = 50,
    .fling_max_velocity = 8000,
    /* libspongy's end-of-list spring: Android's natural frequency 24.657 and damping ratio 0.98; in
     * AdwSpringAnimation's terms a stiffness of 24.657 squared, with mass 1. */
    .edge_spring_ratio = 0.98,
    .edge_spring_stiffness = 608,
    .velocity_estimator = EBB_VELOCITY_LEAST_SQUARES,
    .velocity_window_ms = 100,
    .velocity_idle_gap_ms = 40,
    .velocity_from_release = false,
    .press_delay_ms = 150,
    .press_flash_ms = 64,
    .child_quantise_px = 2,
    /* Adwaita has no large title. Half of a 32 px title line: long enough to read as a fade, short
     * enough that the bar's title is whole before the large one is out of sight. */
    .large_title_fade_px = 16,
  };
}
