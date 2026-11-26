/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The states of docs/design/demo.md that hold a widget at a distance: `end-below`, `end-armed`,
 * `start-armed`, `pulling`, `armed` and `swiping-back`. They reach the widgets through the
 * library's private seam, which makes this the one demo file that includes a *-private.h.
 * Returns FALSE when STATE is none of them. The hold is set once the window has its size. */
gboolean priel_demo_states_apply (GtkWidget  *window,
                                  const char *state);

G_END_DECLS
