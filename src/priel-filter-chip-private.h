/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-filter-chip.h"

G_BEGIN_DECLS

/* docs/design/filter-chip.md, "Keys": the Delete keys and BackSpace ask for removal. */
gboolean priel_filter_chip_key_removes (guint keyval);

/* The test seam. */
GtkWidget          *priel_filter_chip_get_toggle (PrielFilterChip *self);
GtkWidget          *priel_filter_chip_get_remove_button (PrielFilterChip *self);
GtkWidget          *priel_filter_chip_get_label_widget (PrielFilterChip *self);
GtkEventController *priel_filter_chip_get_key_controller (PrielFilterChip *self);

G_END_DECLS
