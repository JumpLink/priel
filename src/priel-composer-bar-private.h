/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-composer-bar.h"

G_BEGIN_DECLS

/* The test seam. */
GtkWidget  *priel_composer_bar_get_button (PrielComposerBar *self);
GtkWidget  *priel_composer_bar_get_row (PrielComposerBar *self);
GtkWidget  *priel_composer_bar_get_start_box (PrielComposerBar *self);
GtkWidget  *priel_composer_bar_get_end_box (PrielComposerBar *self);
GtkWidget  *priel_composer_bar_get_status_label (PrielComposerBar *self);
const char *priel_composer_bar_get_icon_name (PrielComposerBar *self);

/* What the hold gesture calls: `holds` is its test before it claims a press. */
gboolean priel_composer_bar_holds (PrielComposerBar *self);
void     priel_composer_bar_hold_press (PrielComposerBar *self);
void     priel_composer_bar_hold_release (PrielComposerBar *self);
void     priel_composer_bar_hold_cancel (PrielComposerBar *self);

G_END_DECLS
