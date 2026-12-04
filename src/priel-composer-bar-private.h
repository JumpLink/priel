/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-composer-bar.h"

G_BEGIN_DECLS

/* The test seam. */
GtkWidget *priel_composer_bar_get_button (PrielComposerBar *self);
GtkWidget *priel_composer_bar_get_row (PrielComposerBar *self);
GtkWidget *priel_composer_bar_get_start_box (PrielComposerBar *self);
GtkWidget *priel_composer_bar_get_end_box (PrielComposerBar *self);
GtkWidget *priel_composer_bar_get_status_label (PrielComposerBar *self);

G_END_DECLS
