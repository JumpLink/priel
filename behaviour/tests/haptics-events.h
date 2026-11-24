/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ebb-haptics.h"

/* Test-side spelling of the events; behaviour/ itself holds no strings. */
static const char *const event_nicks[EBB_HAPTIC_N_EVENTS] = {
  [EBB_HAPTIC_SELECTION] = "selection",
  [EBB_HAPTIC_ARMED] = "armed",
  [EBB_HAPTIC_COMMIT] = "commit",
  [EBB_HAPTIC_LONG_PRESS] = "long-press",
  [EBB_HAPTIC_LIMIT] = "limit",
};
