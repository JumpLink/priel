/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* A page title shown large at the top of the scrolled content, and the header bar's own title
 * that takes over as the large one scrolls out under the bar. The bar title's opacity follows the
 * scroll position: the large title's lower edge against the top of the scroller, so it follows the
 * finger and reverses exactly. Under reduced motion it switches at the edge, without a fade. */
typedef struct _DemoLargeTitle DemoLargeTitle;

/* The large title as a label (Adwaita's .title-1), for a row, a header or a box of the page. */
GtkWidget *demo_large_title_label_new (const char *text);

/* BAR_TITLE is the widget the header bar shows. The tracker lives as long as it does. */
DemoLargeTitle *demo_large_title_new (GtkWidget *bar_title);

/* The label that stands for the large title while it exists, NULL when its row is gone: a bar title
 * with no large title to wait for shows at once. */
void       demo_large_title_set_label (DemoLargeTitle *self,
                                       GtkWidget      *label);
GtkWidget *demo_large_title_get_label (DemoLargeTitle *self);
void       demo_large_title_set_scroller (DemoLargeTitle *self,
                                          GtkWidget      *scroller);
/* FALSE on a page that has no large title: the bar title shows. */
void demo_large_title_set_enabled (DemoLargeTitle *self,
                                   gboolean        enabled);

/* A tap on the header bar that no button took scrolls SCROLLER (the one set last) to the top. A finger
 * only: the mouse and the keyboard have the scrollbar and the list's own Home. */
void demo_large_title_attach_header (DemoLargeTitle *self,
                                     GtkWidget      *header);
/* Home in LIST: the list moves its focus to the first row, which scrolls to the row and leaves the
 * large title above it out of sight; this takes the rest of the way to the top. */
void demo_large_title_attach_list (DemoLargeTitle *self,
                                   GtkWidget      *list);
void demo_large_title_scroll_to_top (DemoLargeTitle *self);

/* How much of the bar title shows, 0 to 1: its opacity. */
double demo_large_title_get_progress (DemoLargeTitle *self);

G_END_DECLS
