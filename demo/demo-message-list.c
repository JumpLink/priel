/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-message-list.h"

#include "demo-message.h"

#include <adwaita.h>
#include <glib/gi18n.h>

static GtkWidget *
new_label (const char *classes[],
           gboolean    end)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), end ? 1 : 0);
  gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
  if (classes)
    gtk_widget_set_css_classes (label, classes);

  return label;
}

static void
setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
          GtkListItem                      *item,
          gpointer                          activatable)
{
  static const char *dimmed[] = { "caption", "dimmed", "numeric", NULL };
  static const char *dimmed_text[] = { "caption", "dimmed", NULL };
  GtkWidget         *message, *avatar, *column, *top, *sender, *time, *subject, *preview;

  message = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (message, "message");

  avatar = adw_avatar_new (32, NULL, TRUE);
  gtk_widget_set_valign (avatar, GTK_ALIGN_CENTER);

  column = gtk_box_new (GTK_ORIENTATION_VERTICAL, 3);
  gtk_widget_set_hexpand (column, TRUE);
  gtk_widget_set_valign (column, GTK_ALIGN_CENTER);

  top = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
  sender = new_label (NULL, FALSE);
  gtk_widget_set_hexpand (sender, TRUE);
  time = new_label (dimmed, TRUE);
  subject = new_label (NULL, FALSE);
  preview = new_label (dimmed_text, FALSE);

  gtk_box_append (GTK_BOX (top), sender);
  gtk_box_append (GTK_BOX (top), time);
  gtk_box_append (GTK_BOX (column), top);
  gtk_box_append (GTK_BOX (column), subject);
  gtk_box_append (GTK_BOX (column), preview);
  gtk_box_append (GTK_BOX (message), avatar);
  gtk_box_append (GTK_BOX (message), column);

  g_object_set_data (G_OBJECT (message), "avatar", avatar);
  g_object_set_data (G_OBJECT (message), "sender", sender);
  g_object_set_data (G_OBJECT (message), "time", time);
  g_object_set_data (G_OBJECT (message), "subject", subject);
  g_object_set_data (G_OBJECT (message), "preview", preview);

  gtk_list_item_set_child (item, message);
  gtk_list_item_set_activatable (item, GPOINTER_TO_INT (activatable));
  gtk_list_item_set_selectable (item, FALSE);
}

/* Bold type alone is state only a sighted person can read, so an unread row
 * also says so in its accessible description. */
static void
update_unread (DemoMessage      *message,
               GParamSpec *pspec G_GNUC_UNUSED,
               GtkListItem      *item)
{
  GtkWidget *row = gtk_list_item_get_child (item);
  GtkWidget *sender = g_object_get_data (G_OBJECT (row), "sender");
  GtkWidget *subject = g_object_get_data (G_OBJECT (row), "subject");
  gboolean   unread = demo_message_get_unread (message);

  if (unread) {
    gtk_widget_add_css_class (sender, "heading");
    gtk_widget_add_css_class (subject, "heading");
  } else {
    gtk_widget_remove_css_class (sender, "heading");
    gtk_widget_remove_css_class (subject, "heading");
  }

  gtk_list_item_set_accessible_description (item, unread ? _ ("Unread") : "");
}

static void
bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
         GtkListItem                      *item,
         gpointer user_data                G_GNUC_UNUSED)
{
  DemoMessage     *message = DEMO_MESSAGE (gtk_list_item_get_item (item));
  GtkWidget       *row = gtk_list_item_get_child (item);
  g_autofree char *label = NULL;

  adw_avatar_set_text (ADW_AVATAR (g_object_get_data (G_OBJECT (row), "avatar")),
                       demo_message_get_sender (message));
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (row), "sender")),
                      demo_message_get_sender (message));
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (row), "time")),
                      demo_message_get_time (message));
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (row), "subject")),
                      demo_message_get_subject (message));
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (row), "preview")),
                      demo_message_get_preview (message));

  label = g_strdup_printf ("%s, %s", demo_message_get_sender (message),
                           demo_message_get_subject (message));
  gtk_list_item_set_accessible_label (item, label);

  update_unread (message, NULL, item);
  g_signal_connect (message, "notify::unread", G_CALLBACK (update_unread), item);
}

static void
unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
           GtkListItem                      *item,
           gpointer user_data                G_GNUC_UNUSED)
{
  g_signal_handlers_disconnect_by_func (gtk_list_item_get_item (item), update_unread, item);
}

GtkWidget *
demo_message_list_new (GListModel *model,
                       gboolean    activatable)
{
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *list;

  g_signal_connect (factory, "setup", G_CALLBACK (setup_cb), GINT_TO_POINTER (activatable));
  g_signal_connect (factory, "bind", G_CALLBACK (bind_cb), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_cb), NULL);

  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (g_object_ref (model))),
                            factory);
  gtk_widget_add_css_class (list, "message-list");

  return list;
}
