/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ebb-text-guard.h"

G_BEGIN_DECLS

/* The test seam: what the capture controller feeds. */
gboolean ebb_text_guard_is_touching (EbbTextGuard *self);
void     ebb_text_guard_feed_begin (EbbTextGuard *self);
void     ebb_text_guard_feed_end (EbbTextGuard *self);

G_END_DECLS
