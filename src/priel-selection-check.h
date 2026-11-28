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

#define PRIEL_TYPE_SELECTION_CHECK (priel_selection_check_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielSelectionCheck, priel_selection_check, PRIEL, SELECTION_CHECK, GtkWidget)

PRIEL_API GtkWidget *priel_selection_check_new (void);

G_END_DECLS
