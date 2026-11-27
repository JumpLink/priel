/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

#include "ebb-haptics.h"

G_BEGIN_DECLS

#define EBB_TYPE_LONG_PRESS (ebb_long_press_get_type ())

G_DECLARE_FINAL_TYPE (EbbLongPress, ebb_long_press, EBB, LONG_PRESS, GObject)

/*
 * The second action of a control, reached by a finger that rests on it. It wraps a touch-only
 * GtkGestureLongPress, so the time is GtkSettings:gtk-long-press-time, read at every press and
 * never scaled, and the cancellations are GTK's own: movement past the drag threshold, a second
 * touch, and the sequence claimed by another gesture. It adds the unmap, the haptic and the
 * consumed flag.
 *
 * Rules (docs/design/touch-arbitration.md, point 3 and point 8):
 *  - Touch only. A held primary button does nothing (the vector table, "Primary button held still").
 *  - The innermost member of the long-press family wins: on firing, this claims the sequence, so a
 *    PrielContextBin or selection gesture above it is cancelled and opens nothing.
 *  - Only the owner fires the haptic: `long-press` once when it fires, never on a cancel.
 *
 * Signal:
 *   activated ()  the press stood for the whole time. It carries no coordinates on purpose: the
 *                 same handler must be reachable from a menu item and from a key.
 *
 * ACCESSIBILITY (defect D1 of the arbitration map): a long press is never the only path to an
 * action. The app that connects `activated` owes the same action as a menu item or a key
 * (the Menu key, Shift+F10, a shortcut) and connects the same handler to it. This helper cannot
 * add either; it fires nothing that a menu item and a key could not fire too.
 *
 * `haptics` is borrowed and may be NULL (no haptic). The helper follows the widget: it removes its
 * controller and goes quiet when the widget is destroyed.
 */
EbbLongPress *ebb_long_press_new (GtkWidget  *widget,
                                  EbbHaptics *haptics);

/* TRUE from the moment `activated` was emitted until the next press begins. The consumer reads it
 * in its click handler and does nothing when it is set. */
gboolean ebb_long_press_get_consumed (EbbLongPress *self);

G_END_DECLS
