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
#include "priel-view-pager.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_VIEW_SWITCHER_BIN (priel_view_switcher_bin_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielViewSwitcherBin, priel_view_switcher_bin, PRIEL, VIEW_SWITCHER_BIN, GtkWidget)

PRIEL_API GtkWidget *priel_view_switcher_bin_new (void);

PRIEL_API GtkWidget *priel_view_switcher_bin_get_child (PrielViewSwitcherBin *self);
PRIEL_API void       priel_view_switcher_bin_set_child (PrielViewSwitcherBin *self,
                                                        GtkWidget            *child);

PRIEL_API PrielViewPager *priel_view_switcher_bin_get_pager (PrielViewSwitcherBin *self);
PRIEL_API void            priel_view_switcher_bin_set_pager (PrielViewSwitcherBin *self,
                                                             PrielViewPager       *pager);

G_END_DECLS
