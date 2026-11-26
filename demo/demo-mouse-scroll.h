/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* Drag with Mouse for the list (docs/design/demo.md, "Drag with Mouse"): with ENABLED, a vertical
 * mouse or touchpad-pointer drag on SCROLLED scrolls it 1:1 and coasts on release. A desktop test
 * aid of the demo, not library behaviour. Calling it again with the same value changes nothing. */
void demo_mouse_scroll_set_enabled (GtkScrolledWindow *scrolled,
                                    gboolean           enabled);

G_END_DECLS
