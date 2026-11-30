/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-app-scroller.h"

#include <priel.h>

GtkWidget *
demo_app_scroller_new (gboolean mouse_drag)
{
  GtkWidget *scroller = g_object_ref_sink (priel_scroll_view_new ());

  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_AUTOMATIC);
  priel_scroll_view_set_allow_mouse_drag (PRIEL_SCROLL_VIEW (scroller), mouse_drag);
  gtk_widget_set_vexpand (scroller, TRUE);

  return scroller;
}

void
demo_app_scroller_set_child (GtkWidget *scroller,
                             GtkWidget *child)
{
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroller), child);
}

GtkAdjustment *
demo_app_scroller_get_vadjustment (GtkWidget *scroller)
{
  return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller));
}
