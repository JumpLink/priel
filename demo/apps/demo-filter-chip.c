/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-filter-chip.h"

#include <glib/gi18n.h>
#include <priel.h>

struct _DemoFilterChip
{
  AdwNavigationPage parent_instance;

  GtkWidget *wrap;
  GtkWidget *row;
};

G_DEFINE_FINAL_TYPE (DemoFilterChip, demo_filter_chip, ADW_TYPE_NAVIGATION_PAGE)

static void
removed_cb (PrielFilterChip   *chip,
            gpointer user_data G_GNUC_UNUSED)
{
  gtk_widget_set_visible (GTK_WIDGET (chip), FALSE);
}

static void
fill (GtkWidget *container,
      gboolean   wrap)
{
  const char *labels[] = {
    N_ ("Unread"),
    N_ ("Assigned to me"),
    N_ ("Starred"),
    N_ ("With attachments"),
    N_ ("This week"),
    N_ ("Archived"),
  };

  for (guint i = 0; i < G_N_ELEMENTS (labels); i++) {
    GtkWidget *chip = priel_filter_chip_new (_ (labels[i]));

    /* The second and fourth carry a remove button. */
    priel_filter_chip_set_removable (PRIEL_FILTER_CHIP (chip), i == 1 || i == 3);
    priel_filter_chip_set_selected (PRIEL_FILTER_CHIP (chip), i == 0);
    g_signal_connect (chip, "removed", G_CALLBACK (removed_cb), NULL);
    if (wrap)
      adw_wrap_box_append (ADW_WRAP_BOX (container), chip);
    else
      gtk_box_append (GTK_BOX (container), chip);
  }
}

static void
restore_all (GtkWidget *container,
             gboolean   wrap)
{
  for (GtkWidget *child = gtk_widget_get_first_child (container); child; child = gtk_widget_get_next_sibling (child))
    gtk_widget_set_visible (child, TRUE);
  (void) wrap;
}

static void
restore_cb (GtkButton *button G_GNUC_UNUSED,
            DemoFilterChip   *self)
{
  restore_all (self->wrap, TRUE);
  restore_all (self->row, FALSE);
}

void
demo_filter_chip_set_mouse_drag (DemoFilterChip *self G_GNUC_UNUSED,
                                 gboolean mouse_drag  G_GNUC_UNUSED)
{
}

static GtkWidget *
heading (const char *text)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_add_css_class (label, "heading");
  return label;
}

static void
demo_filter_chip_init (DemoFilterChip *self)
{
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *restore = gtk_button_new_with_label (_ ("Restore"));
  GtkWidget *scroller = gtk_scrolled_window_new ();
  GtkWidget *page = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
  GtkWidget *viewport = gtk_viewport_new (NULL, NULL);
  GtkWidget *row_scroller = gtk_scrolled_window_new ();

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Filter chip"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "filter-chip");

  adw_header_bar_pack_end (ADW_HEADER_BAR (header), restore);
  g_signal_connect (restore, "clicked", G_CALLBACK (restore_cb), self);

  /* Wrapping: the chips break into lines. */
  self->wrap = adw_wrap_box_new ();
  adw_wrap_box_set_child_spacing (ADW_WRAP_BOX (self->wrap), 6);
  adw_wrap_box_set_line_spacing (ADW_WRAP_BOX (self->wrap), 6);
  fill (self->wrap, TRUE);

  /* Scrolling: one row, sideways. */
  self->row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
  fill (self->row, FALSE);
  gtk_scrollable_set_hscroll_policy (GTK_SCROLLABLE (viewport), GTK_SCROLL_NATURAL);
  gtk_viewport_set_child (GTK_VIEWPORT (viewport), self->row);
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (row_scroller), GTK_POLICY_EXTERNAL, GTK_POLICY_NEVER);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (row_scroller), viewport);

  gtk_widget_set_margin_top (page, 12);
  gtk_widget_set_margin_bottom (page, 12);
  gtk_widget_set_margin_start (page, 12);
  gtk_widget_set_margin_end (page, 12);
  gtk_box_append (GTK_BOX (page), heading (_ ("Wrapping")));
  gtk_box_append (GTK_BOX (page), self->wrap);
  gtk_box_append (GTK_BOX (page), heading (_ ("Scrolling")));
  gtk_box_append (GTK_BOX (page), row_scroller);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), page);

  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), scroller);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), toolbar);
}

static void
demo_filter_chip_class_init (DemoFilterChipClass *klass G_GNUC_UNUSED)
{
}

DemoFilterChip *
demo_filter_chip_new (void)
{
  return g_object_new (DEMO_TYPE_FILTER_CHIP, NULL);
}
