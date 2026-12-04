/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include "priel-macros.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_FILTER_CHIP (priel_filter_chip_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielFilterChip, priel_filter_chip, PRIEL, FILTER_CHIP, GtkWidget)

PRIEL_API GtkWidget *priel_filter_chip_new (const char *label);

PRIEL_API const char *priel_filter_chip_get_label (PrielFilterChip *self);
PRIEL_API void        priel_filter_chip_set_label (PrielFilterChip *self,
                                                   const char      *label);

PRIEL_API gboolean priel_filter_chip_get_selected (PrielFilterChip *self);
PRIEL_API void     priel_filter_chip_set_selected (PrielFilterChip *self,
                                                   gboolean         selected);

PRIEL_API gboolean priel_filter_chip_get_removable (PrielFilterChip *self);
PRIEL_API void     priel_filter_chip_set_removable (PrielFilterChip *self,
                                                    gboolean         removable);

G_END_DECLS
