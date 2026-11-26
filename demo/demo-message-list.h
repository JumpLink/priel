/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

#include "demo-message.h"

G_BEGIN_DECLS

/* The message list of docs/design/demo.md: a GtkListView with the three-line row. A widget that is
 * not asked for is not built: with all three FALSE a row is stock widgets only. Nested as row,
 * context bin, swipe bin, content. MODEL must be a GListStore. Delete goes through the window's
 * `win.delete` (position), a copied subject through `win.toast` (text). */
GtkWidget *demo_message_list_new (GListModel *model,
                                  gboolean    swipe,
                                  gboolean    context,
                                  gboolean    mouse_drag);

/* The message of the focused row, or NULL. */
DemoMessage *demo_message_list_get_focused (GtkWidget *list);

/* The item widget (the row's child) that shows MESSAGE, or NULL when it is not realized. */
GtkWidget *demo_message_list_find_item (GtkWidget   *list,
                                        DemoMessage *message);

G_END_DECLS
