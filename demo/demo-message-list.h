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

G_END_DECLS
