/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-composer.h"

#include <glib/gi18n.h>
#include <priel.h>

struct _DemoComposer
{
  AdwNavigationPage parent_instance;

  GtkWidget *list;
  GtkWidget *bar;
};

G_DEFINE_FINAL_TYPE (DemoComposer, demo_composer, ADW_TYPE_NAVIGATION_PAGE)

static void
submit_cb (PrielMessageEntry *entry,
           const char        *text,
           DemoComposer      *self)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_add_css_class (label, "card");
  gtk_widget_set_halign (label, GTK_ALIGN_END);
  gtk_widget_set_margin_start (label, 48);
  gtk_box_append (GTK_BOX (self->list), label);
  priel_message_entry_set_text (entry, "");
}

static void
offline_cb (GtkToggleButton  *button,
            GParamSpec *pspec G_GNUC_UNUSED,
            DemoComposer     *self)
{
  priel_composer_bar_set_status (PRIEL_COMPOSER_BAR (self->bar),
                                 gtk_toggle_button_get_active (button) ? _ ("Not connected. The message is kept.") : NULL);
}

static GtkWidget *
slot_button (const char *icon,
             const char *label)
{
  GtkWidget *button = gtk_button_new_from_icon_name (icon);

  gtk_widget_add_css_class (button, "circular");
  gtk_widget_add_css_class (button, "flat");
  gtk_widget_set_tooltip_text (button, label);
  gtk_accessible_update_property (GTK_ACCESSIBLE (button), GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
  return button;
}

void
demo_composer_set_mouse_drag (DemoComposer *self  G_GNUC_UNUSED,
                              gboolean mouse_drag G_GNUC_UNUSED)
{
}

static void
demo_composer_init (DemoComposer *self)
{
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *offline = gtk_toggle_button_new_with_label (_ ("Offline"));
  GtkWidget *scroller = gtk_scrolled_window_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Composer"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "composer");

  adw_header_bar_pack_end (ADW_HEADER_BAR (header), offline);
  g_signal_connect (offline, "notify::active", G_CALLBACK (offline_cb), self);

  self->list = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_margin_top (self->list, 12);
  gtk_widget_set_margin_start (self->list, 12);
  gtk_widget_set_margin_end (self->list, 12);
  gtk_widget_set_valign (self->list, GTK_ALIGN_END);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), self->list);
  gtk_widget_set_vexpand (scroller, TRUE);

  self->bar = priel_composer_bar_new ();
  gtk_widget_set_margin_top (self->bar, 6);
  gtk_widget_set_margin_bottom (self->bar, 12);
  gtk_widget_set_margin_start (self->bar, 12);
  gtk_widget_set_margin_end (self->bar, 12);
  priel_composer_bar_append_start (PRIEL_COMPOSER_BAR (self->bar), slot_button ("list-add-symbolic", _ ("Attach")));
  priel_composer_bar_append_end (PRIEL_COMPOSER_BAR (self->bar), slot_button ("face-smile-symbolic", _ ("Emoji")));
  g_signal_connect (priel_composer_bar_get_entry (PRIEL_COMPOSER_BAR (self->bar)), "submit", G_CALLBACK (submit_cb), self);

  gtk_box_append (GTK_BOX (box), scroller);
  gtk_box_append (GTK_BOX (box), self->bar);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), box);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), toolbar);
}

static void
demo_composer_class_init (DemoComposerClass *klass G_GNUC_UNUSED)
{
}

DemoComposer *
demo_composer_new (void)
{
  return g_object_new (DEMO_TYPE_COMPOSER, NULL);
}
