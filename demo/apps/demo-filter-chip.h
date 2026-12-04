/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The filter chip of docs/design/filter-chip.md on a page: the same chips in a wrapping box and in
 * a scrolling row. Space toggles a chip, Delete removes a removable one, and "Restore" in the
 * header brings the removed ones back. */
#define DEMO_TYPE_FILTER_CHIP (demo_filter_chip_get_type ())
G_DECLARE_FINAL_TYPE (DemoFilterChip, demo_filter_chip, DEMO, FILTER_CHIP, AdwNavigationPage)

DemoFilterChip *demo_filter_chip_new (void);

void demo_filter_chip_set_mouse_drag (DemoFilterChip *self,
                                      gboolean        mouse_drag);

G_END_DECLS
