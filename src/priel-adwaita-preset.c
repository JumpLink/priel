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
