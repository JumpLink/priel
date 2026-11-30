/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include <stdbool.h>

#include "ebb-preset.h"

/* Private. The Adwaita preset: the taste that behaviour/ takes as parameters. */

/* The feedbackd event name for each semantic haptic event, indexed by EbbHapticEvent
 * (behaviour/ebb-haptics.h). Documented, with sources, in docs/haptics.md. */
const char *const *priel_adwaita_haptic_names (void);

/*
 * The thresholds of libadwaita's adw-swipe-tracker.c, for a tracker on a vertical or horizontal
 * axis. The velocity unit, measured: docs/results/conformance.md.
 */
void priel_adwaita_preset (bool       vertical,
                           EbbPreset *preset);

/* The scroll view's values, from docs/design/scroll-view.md: Android's fling and flywheel, iOS's
 * band constant, and the press times. Borrowed, not Adwaita (docs/design/adwaita-vocabulary.md,
 * "Scrolling"). */
void priel_adwaita_scroll_preset (EbbScrollPreset *preset);

/* Turns the end of a list into libspongy's: its resistance curve and its return spring. */
void priel_adwaita_scroll_soft_edges (EbbScrollPreset *preset);
