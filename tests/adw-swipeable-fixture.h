/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

#define SWIPEABLE_TYPE_FIXTURE (swipeable_fixture_get_type ())

G_DECLARE_FINAL_TYPE (SwipeableFixture, swipeable_fixture, SWIPEABLE, FIXTURE, GtkBox)

/* The smallest AdwSwipeable a real AdwSwipeTracker will drive: integer snap points first..last,
 * progress and cancel progress 0, the whole allocation as swipe area. */
GtkWidget *swipeable_fixture_new (double distance,
                                  int    first,
                                  int    last);

G_END_DECLS
