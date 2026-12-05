/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-adaptive-pane.h"

#include <glib/gi18n.h>
#include <priel.h>

struct _DemoAdaptivePane
{
  AdwNavigationPage parent_instance;

  GtkWidget *pane;
};

G_DEFINE_FINAL_TYPE (DemoAdaptivePane, demo_adaptive_pane, ADW_TYPE_NAVIGATION_PAGE)

void
demo_adaptive_pane_set_mouse_drag (DemoAdaptivePane *self G_GNUC_UNUSED,
                                   gboolean mouse_drag    G_GNUC_UNUSED)
{
}

static void
row_activated_cb (GtkListBox *list  G_GNUC_UNUSED,
                  GtkListBoxRow    *row,
                  DemoAdaptivePane *self)
{
  PrielAdaptivePane *pane = PRIEL_ADAPTIVE_PANE (self->pane);
  GtkWidget         *content = gtk_label_new (adw_preferences_row_get_title (ADW_PREFERENCES_ROW (row)));

  gtk_widget_set_margin_top (content, 24);
  gtk_widget_set_margin_bottom (content, 24);
  gtk_widget_set_margin_start (content, 24);
  gtk_widget_set_margin_end (content, 24);
  gtk_widget_set_valign (content, GTK_ALIGN_START);
  priel_adaptive_pane_set_content (pane, content);
  priel_adaptive_pane_set_title (pane, adw_preferences_row_get_title (ADW_PREFERENCES_ROW (row)));
  priel_adaptive_pane_set_open (pane, TRUE);
}

static void
add_breakpoint (GtkWidget                    *bin,
                GObject                      *pane,
                const char                   *condition,
                PrielAdaptivePanePresentation presentation)
{
  AdwBreakpoint *breakpoint = adw_breakpoint_new (adw_breakpoint_condition_parse (condition));
  GValue         value = G_VALUE_INIT;

  g_value_init (&value, PRIEL_TYPE_ADAPTIVE_PANE_PRESENTATION);
  g_value_set_enum (&value, presentation);
  adw_breakpoint_add_setter (breakpoint, pane, "presentation", &value);
  g_value_unset (&value);
  adw_breakpoint_bin_add_breakpoint (ADW_BREAKPOINT_BIN (bin), breakpoint);
}

static void
demo_adaptive_pane_init (DemoAdaptivePane *self)
{
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *bin = adw_breakpoint_bin_new ();
  GtkWidget *scroller = gtk_scrolled_window_new ();
  GtkWidget *list = gtk_list_box_new ();

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Adaptive pane"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "adaptive-pane");

  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (list, "boxed-list");
  gtk_widget_set_valign (list, GTK_ALIGN_START);
  gtk_widget_set_margin_top (list, 12);
  gtk_widget_set_margin_bottom (list, 12);
  gtk_widget_set_margin_start (list, 12);
  gtk_widget_set_margin_end (list, 12);
  for (int i = 1; i <= 8; i++) {
    g_autofree char *title = g_strdup_printf (_ ("Berth %d"), i);
    GtkWidget       *row = adw_action_row_new ();

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);
    gtk_list_box_append (GTK_LIST_BOX (list), row);
  }
  g_signal_connect (list, "row-activated", G_CALLBACK (row_activated_cb), self);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), list);

  self->pane = priel_adaptive_pane_new ();
  priel_adaptive_pane_set_child (PRIEL_ADAPTIVE_PANE (self->pane), scroller);
  /* The window's smallest size is 360 × 294; the bin sits under a header bar, so it asks for less. */
  gtk_widget_set_size_request (bin, 360, 200);
  adw_breakpoint_bin_set_child (ADW_BREAKPOINT_BIN (bin), self->pane);
  add_breakpoint (bin, G_OBJECT (self->pane), "min-width: 600sp", PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG);
  add_breakpoint (bin, G_OBJECT (self->pane), "min-width: 1024sp", PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE);

  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), bin);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), toolbar);
}

static void
demo_adaptive_pane_class_init (DemoAdaptivePaneClass *klass G_GNUC_UNUSED)
{
}

DemoAdaptivePane *
demo_adaptive_pane_new (void)
{
  return g_object_new (DEMO_TYPE_ADAPTIVE_PANE, NULL);
}
