/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/* The three-line message row of docs/design/demo.md in a GtkListView, shared
 * by all six scenes. Rows are activatable only when ACTIVATABLE is TRUE. */
GtkWidget *demo_message_list_new (GListModel *model,
                                  gboolean    activatable);

/* Scene 6: the same rows on `rich-list flush-rows`, each row's content in a PrielContextBin with
 * the menu of docs/design/demo.md. MODEL must be a GListStore: Delete removes from it. */
GtkWidget *demo_message_list_new_with_menu (GListModel *model);

/* Scene 2: the same rows on `rich-list flush-rows`, each row's content in a PrielSwipeBin with
 * Mark as Read at the start and Delete, with an Undo toast, at the end. MODEL must be a GListStore. */
GtkWidget *demo_message_list_new_with_swipe (GListModel *model);

G_END_DECLS
