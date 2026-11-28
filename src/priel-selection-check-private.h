/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-selection-check.h"

G_BEGIN_DECLS

/* The test seam (docs/design/selection-mode.md, "API"): the two stock widgets the check holds. */
GtkWidget *priel_selection_check_get_revealer (PrielSelectionCheck *self);
GtkWidget *priel_selection_check_get_button (PrielSelectionCheck *self);

/* Called by the gesture: every check below LIST looks up its gesture again. */
void priel_selection_check_refresh_in (GtkWidget *list);

G_END_DECLS
