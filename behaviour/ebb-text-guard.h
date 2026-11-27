/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/*
 * The touch selection guard (docs/design/touch-arbitration.md, C20 and decision 14).
 *
 * A selectable GtkLabel claims a touch on the press, so a finger that lands on a word neither
 * selects nor scrolls. GTK has no way to defer that selection, so the guard PREVENTS it: while a
 * touch is down on the label, `selectable` is off, which removes the label's own gestures, and
 * the sequence goes to whoever the arbitration map names. When the last touch lifts or is
 * cancelled, `selectable` and the selection come back. The guard never claims a sequence.
 *
 * A pointer, a keyboard and a touchpad are not touched: only GDK_TOUCH_BEGIN starts the guard.
 *
 * The second path is the app's: the label's own "Select all" and "Copy", which the app must put
 * in a menu (a PrielContextBin around the bubble, defect D2) and wire to ebb_text_guard_select_all
 * () and ebb_text_guard_copy (). A touch cannot select part of a text under the guard.
 *
 * Detaching (ebb_text_guard_free) leaves the label as it was found, also in mid-touch.
 */

typedef struct _EbbTextGuard EbbTextGuard;

EbbTextGuard *ebb_text_guard_new (GtkLabel *label);
void          ebb_text_guard_free (EbbTextGuard *self);

void ebb_text_guard_select_all (EbbTextGuard *self);
void ebb_text_guard_copy (EbbTextGuard *self);

G_END_DECLS
