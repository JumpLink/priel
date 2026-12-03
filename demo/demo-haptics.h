/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

#include "ebb-haptics.h"

G_BEGIN_DECLS

/* The demo's one path to the five haptic events (docs/haptics.md, "Where each event fires"): the
 * Adwaita map, one sink for the whole process, and a count per event for the tests. The caller has
 * decided that a finger caused the moment. */
void  demo_haptics_fire (EbbHapticEvent event);
guint demo_haptics_get_count (EbbHapticEvent event);

/* Whether the touch this gesture follows came from a touchscreen. A pointer has no haptic. */
gboolean demo_haptics_is_touch (GtkGesture *gesture);

/* A switch row ticks `selection` when a finger flips it. Not a click, a key or a program. */
void demo_haptics_watch_switch (AdwSwitchRow *row);

G_END_DECLS
