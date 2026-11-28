/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include <graphene.h>

#include "priel-view-switcher-bin.h"

G_BEGIN_DECLS

/* What the pager tells a bin (docs/design/view-pager.md, "The indicator"). */
void priel_view_switcher_bin_slide_begin (PrielViewSwitcherBin *self);
void priel_view_switcher_bin_slide_update (PrielViewSwitcherBin *self);
void priel_view_switcher_bin_slide_end (PrielViewSwitcherBin *self);

/* The test seam: whether the bin is sliding or has just landed, the fraction it read from the
 * pager, and the indicator's bounds in the bin. */
gboolean priel_view_switcher_bin_is_sliding (PrielViewSwitcherBin *self);
gboolean priel_view_switcher_bin_is_landed (PrielViewSwitcherBin *self);
double   priel_view_switcher_bin_get_fraction (PrielViewSwitcherBin *self);
gboolean priel_view_switcher_bin_get_indicator_bounds (PrielViewSwitcherBin *self,
                                                       graphene_rect_t      *bounds);

G_END_DECLS
