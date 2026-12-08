/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-keyboard.h"

#include <glib/gi18n.h>
#include <priel.h>

#define SIMULATED_HEIGHT 300
#define SIMULATED_MS 250

struct _DemoKeyboard
{
  AdwNavigationPage parent_instance;

  GtkWidget          *list;
  GtkWidget          *scroller;
  PrielKeyboardInset *inset;
};

G_DEFINE_FINAL_TYPE (DemoKeyboard, demo_keyboard, ADW_TYPE_NAVIGATION_PAGE)

static void
add_message (DemoKeyboard *self,
             const char   *text,
             gboolean      mine)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_add_css_class (label, "card");
  gtk_widget_set_halign (label, mine ? GTK_ALIGN_END : GTK_ALIGN_START);
  gtk_widget_set_margin_start (label, mine ? 48 : 0);
  gtk_widget_set_margin_end (label, mine ? 0 : 48);
  gtk_box_append (GTK_BOX (self->list), label);
}

static void
submit_cb (PrielMessageEntry *entry,
           const char        *text,
           DemoKeyboard      *self)
{
  add_message (self, text, TRUE);
  priel_message_entry_set_text (entry, "");
}

static void
simulate_cb (GtkToggleButton  *button,
             GParamSpec *pspec G_GNUC_UNUSED,
             DemoKeyboard     *self)
{
  priel_keyboard_inset_simulate (self->inset, gtk_toggle_button_get_active (button) ? SIMULATED_HEIGHT : 0, SIMULATED_MS);
}

void
demo_keyboard_set_mouse_drag (DemoKeyboard *self  G_GNUC_UNUSED,
                              gboolean mouse_drag G_GNUC_UNUSED)
{
}

static void
demo_keyboard_init (DemoKeyboard *self)
{
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *simulate = gtk_toggle_button_new_with_label (_ ("Keyboard"));
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *bin = priel_keyboard_inset_bin_new ();
  GtkWidget *bar = priel_composer_bar_new ();

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Keyboard inset"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "keyboard-inset");

  gtk_widget_set_tooltip_text (simulate, _ ("Plays a keyboard where no shell publishes one"));
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), simulate);

  self->list = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  gtk_widget_set_margin_top (self->list, 12);
  gtk_widget_set_margin_start (self->list, 12);
  gtk_widget_set_margin_end (self->list, 12);
  gtk_widget_set_valign (self->list, GTK_ALIGN_END);
  add_message (self, _ ("The bar rises with the keyboard."), FALSE);
  add_message (self, _ ("The last message stays above it."), FALSE);
  add_message (self, _ ("Without a shell that publishes the keyboard, nothing changes."), FALSE);

  self->scroller = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (self->scroller), self->list);
  gtk_widget_set_vexpand (self->scroller, TRUE);

  gtk_widget_set_margin_top (bar, 6);
  gtk_widget_set_margin_bottom (bar, 12);
  gtk_widget_set_margin_start (bar, 12);
  gtk_widget_set_margin_end (bar, 12);
  g_signal_connect (priel_composer_bar_get_entry (PRIEL_COMPOSER_BAR (bar)), "submit", G_CALLBACK (submit_cb), self);
  priel_keyboard_inset_bin_set_child (PRIEL_KEYBOARD_INSET_BIN (bin), bar);

  gtk_box_append (GTK_BOX (box), self->scroller);
  gtk_box_append (GTK_BOX (box), bin);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), box);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), toolbar);

  self->inset = priel_keyboard_inset_new (NULL);
  priel_keyboard_inset_set_bar (self->inset, PRIEL_KEYBOARD_INSET_BIN (bin));
  priel_keyboard_inset_set_content (self->inset, box);
  priel_keyboard_inset_set_scroll_content (self->inset, self->list);
  priel_keyboard_inset_set_vadjustment (self->inset, gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (self->scroller)));
  g_signal_connect (simulate, "notify::active", G_CALLBACK (simulate_cb), self);
}

static void
demo_keyboard_dispose (GObject *object)
{
  DemoKeyboard *self = DEMO_KEYBOARD (object);

  g_clear_object (&self->inset);

  G_OBJECT_CLASS (demo_keyboard_parent_class)->dispose (object);
}

static void
demo_keyboard_class_init (DemoKeyboardClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = demo_keyboard_dispose;
}

DemoKeyboard *
demo_keyboard_new (void)
{
  return g_object_new (DEMO_TYPE_KEYBOARD, NULL);
}
