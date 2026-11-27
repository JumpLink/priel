/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ebb-long-press.h"

G_BEGIN_DECLS

/* The test seam: what GtkGestureLongPress reports, fed without a widget (a NULL widget needs no
 * display). */
void ebb_long_press_feed_begin (EbbLongPress *self);
void ebb_long_press_feed_pressed (EbbLongPress *self);
void ebb_long_press_feed_cancelled (EbbLongPress *self);

gboolean ebb_long_press_is_pending (EbbLongPress *self);
guint    ebb_long_press_get_haptic_count (EbbLongPress *self);

G_END_DECLS
