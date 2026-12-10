/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* The swipe bins the demo has made, so the measurement probe asks them directly instead of walking
 * the widget tree every frame (a Contacts list holds ~1200 widgets; the walk cost 5-10 ms a frame
 * on a OnePlus 6T and skewed what it measured). A bin leaves the set when it is finalised. */
void demo_swipe_registry_add (GtkWidget *bin);

/* Calls FUNC for each registered bin that is a descendant of ROOT (all of them when ROOT is NULL). */
void demo_swipe_registry_foreach (GtkWidget *root,
                                  GFunc      func,
                                  gpointer   user_data);

G_END_DECLS
