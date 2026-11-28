/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-app-scroller.h"

#include <priel.h>

#include "spongy-gtk.h"

GtkWidget *
demo_app_scroller_new (PrielDemoEngine engine,
                       gboolean        mouse_drag)
{
  GtkWidget *scroller;

  switch (engine) {
  case PRIEL_DEMO_ENGINE_PRIEL:
    scroller = g_object_ref_sink (priel_scroll_view_new ());
    priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_NEVER);
    priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_AUTOMATIC);
    priel_scroll_view_set_allow_mouse_drag (PRIEL_SCROLL_VIEW (scroller), mouse_drag);
    break;
  case PRIEL_DEMO_ENGINE_SPONGY:
    scroller = g_object_ref_sink (spongy_scroll_view_new ());
    break;
  case PRIEL_DEMO_ENGINE_GTK:
  default:
    scroller = g_object_ref_sink (gtk_scrolled_window_new ());
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    break;
  }
  gtk_widget_set_vexpand (scroller, TRUE);

  return scroller;
}

void
demo_app_scroller_set_child (GtkWidget *scroller,
                             GtkWidget *child)
{
  if (PRIEL_IS_SCROLL_VIEW (scroller))
    priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroller), child);
  else if (SPONGY_IS_SCROLL_VIEW (scroller))
    spongy_scroll_view_set_child (SPONGY_SCROLL_VIEW (scroller), child);
  else
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), child);
}

GtkAdjustment *
demo_app_scroller_get_vadjustment (GtkWidget *scroller)
{
  if (PRIEL_IS_SCROLL_VIEW (scroller))
    return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller));
  if (SPONGY_IS_SCROLL_VIEW (scroller))
    return spongy_scroll_view_get_vadjustment (SPONGY_SCROLL_VIEW (scroller));
  return gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (scroller));
}
