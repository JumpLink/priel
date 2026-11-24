/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gio/gio.h>

/* Semantic haptic events. Which feedbackd event name each one maps to is taste, so the caller
 * passes the map; nothing here knows a name. */

typedef enum {
  EBB_HAPTIC_SELECTION,
  EBB_HAPTIC_ARMED,
  EBB_HAPTIC_COMMIT,
  EBB_HAPTIC_LONG_PRESS,
  EBB_HAPTIC_LIMIT,
  EBB_HAPTIC_N_EVENTS
} EbbHapticEvent;

typedef struct _EbbHaptics EbbHaptics;

/* names: EBB_HAPTIC_N_EVENTS entries, indexed by EbbHapticEvent; a NULL entry is a silent event.
 * bus: the connection to use, or NULL for the session bus. Never fails: without a bus or without
 * feedbackd, ebb_haptics_fire() does nothing. */
EbbHaptics *ebb_haptics_new (const char        *app_id,
                             const char *const *names,
                             GDBusConnection   *bus);

/* Fire and forget. No auto-start, no retry, no warning, no rate limit. */
void ebb_haptics_fire (EbbHaptics    *self,
                       EbbHapticEvent event);

void ebb_haptics_free (EbbHaptics *self);
