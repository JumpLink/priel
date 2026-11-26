/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-message-list.h"

#include "demo-message.h"

#include <adwaita.h>
#include <glib/gi18n.h>
#include <priel.h>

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

/* The message box of a list item, whether or not a context bin wraps it. */
static GtkWidget *
message_widget (GtkListItem *item)
{
  GtkWidget *child = gtk_list_item_get_child (item);

  if (PRIEL_IS_SWIPE_BIN (child))
    return priel_swipe_bin_get_child (PRIEL_SWIPE_BIN (child));
  return PRIEL_IS_CONTEXT_BIN (child) ? priel_context_bin_get_child (PRIEL_CONTEXT_BIN (child)) : child;
}

/* Bold type alone is state only a sighted person can read, so an unread row
 * also says so in its accessible description. */
static void
update_unread (DemoMessage      *message,
               GParamSpec *pspec G_GNUC_UNUSED,
               GtkListItem      *item)
{
  GtkWidget *row = message_widget (item);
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

  /* Scene 2: the start action says what it will do. */
  if (PRIEL_IS_SWIPE_BIN (gtk_list_item_get_child (item))) {
    PrielSwipeAction *start = priel_swipe_bin_get_start_action (PRIEL_SWIPE_BIN (gtk_list_item_get_child (item)));

    if (start) {
      priel_swipe_action_set_title (start, unread ? _ ("Mark as _Read") : _ ("Mark as _Unread"));
      priel_swipe_action_set_icon_name (start, unread ? "mail-read-symbolic" : "mail-unread-symbolic");
    }
  }
}

static void
bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
         GtkListItem                      *item,
         gpointer user_data                G_GNUC_UNUSED)
{
  DemoMessage     *message = DEMO_MESSAGE (gtk_list_item_get_item (item));
  GtkWidget       *row = message_widget (item);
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

  if (row != gtk_list_item_get_child (item))
    g_object_set_data (G_OBJECT (gtk_list_item_get_child (item)), "demo-message", message);

  update_unread (message, NULL, item);
  g_signal_connect (message, "notify::unread", G_CALLBACK (update_unread), item);
}

static void
unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
           GtkListItem                      *item,
           gpointer user_data                G_GNUC_UNUSED)
{
  g_signal_handlers_disconnect_by_func (gtk_list_item_get_item (item), update_unread, item);
  g_object_set_data (G_OBJECT (gtk_list_item_get_child (item)), "demo-message", NULL);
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

/* ---- scene 6: every row's content in a context bin ---- */

static AdwToastOverlay *
overlay_of (GtkWidget *widget)
{
  return ADW_TOAST_OVERLAY (gtk_widget_get_ancestor (widget, ADW_TYPE_TOAST_OVERLAY));
}

static GMenu *
build_menu (gboolean unread)
{
  GMenu *menu = g_menu_new ();
  GMenu *first = g_menu_new ();
  GMenu *second = g_menu_new ();

  g_menu_append (first, unread ? _ ("Mark as _Read") : _ ("Mark as _Unread"), "msg.toggle-read");
  g_menu_append (first, _ ("_Copy Subject"), "msg.copy-subject");
  g_menu_append (second, _ ("_Delete"), "msg.delete");
  g_menu_append_section (menu, NULL, G_MENU_MODEL (first));
  g_menu_append_section (menu, NULL, G_MENU_MODEL (second));
  g_object_unref (first);
  g_object_unref (second);

  return menu;
}

/* The label of the first item says what it will do, so the menu is made when it is about to open. */
static void
setup_menu_cb (PrielContextBin *bin)
{
  DemoMessage *message = g_object_get_data (G_OBJECT (bin), "demo-message");
  g_autoptr (GMenu) menu = NULL;

  if (!message)
    return;
  menu = build_menu (demo_message_get_unread (message));
  priel_context_bin_set_menu_model (bin, G_MENU_MODEL (menu));
}

static void
toggle_read_cb (GSimpleAction *action G_GNUC_UNUSED,
                GVariant *parameter   G_GNUC_UNUSED,
                gpointer              bin)
{
  DemoMessage *message = g_object_get_data (bin, "demo-message");

  if (message)
    demo_message_set_unread (message, !demo_message_get_unread (message));
}

static void
copy_subject_cb (GSimpleAction *action G_GNUC_UNUSED,
                 GVariant *parameter   G_GNUC_UNUSED,
                 gpointer              bin)
{
  DemoMessage     *message = g_object_get_data (bin, "demo-message");
  AdwToastOverlay *overlay = overlay_of (bin);

  if (!message)
    return;
  gdk_clipboard_set_text (gtk_widget_get_clipboard (bin), demo_message_get_subject (message));
  if (overlay)
    adw_toast_overlay_add_toast (overlay, adw_toast_new (_ ("Subject copied")));
}

typedef struct
{
  GListStore  *store;
  DemoMessage *message;
  guint        position;
} Undo;

static void
undo_free (Undo *undo)
{
  g_object_unref (undo->store);
  g_object_unref (undo->message);
  g_free (undo);
}

static void
undo_closure_notify (gpointer          data,
                     GClosure *closure G_GNUC_UNUSED)
{
  undo_free (data);
}

static void
undo_cb (AdwToast *toast G_GNUC_UNUSED,
         Undo           *undo)
{
  g_list_store_insert (undo->store, MIN (undo->position, g_list_model_get_n_items (G_LIST_MODEL (undo->store))), undo->message);
}

static void
delete_cb (GSimpleAction *action G_GNUC_UNUSED,
           GVariant *parameter   G_GNUC_UNUSED,
           gpointer              bin)
{
  DemoMessage     *message = g_object_get_data (bin, "demo-message");
  GtkWidget       *list = gtk_widget_get_ancestor (bin, GTK_TYPE_LIST_VIEW);
  AdwToastOverlay *overlay = overlay_of (bin);
  GListModel      *store;
  g_autofree char *title = NULL, *escaped = NULL;
  AdwToast        *toast;
  Undo            *undo;

  if (!message || !list)
    return;
  store = gtk_no_selection_get_model (GTK_NO_SELECTION (gtk_list_view_get_model (GTK_LIST_VIEW (list))));
  undo = g_new0 (Undo, 1);
  undo->store = g_object_ref (G_LIST_STORE (store));
  undo->message = g_object_ref (message);
  if (!g_list_store_find (undo->store, message, &undo->position)) {
    undo_free (undo);
    return;
  }

  escaped = g_markup_escape_text (demo_message_get_subject (message), -1);
  /* Translators: %s is the subject of a deleted message. */
  title = g_strdup_printf (_ ("‘%s’ deleted"), escaped);
  g_list_store_remove (undo->store, undo->position);

  toast = adw_toast_new (title);
  adw_toast_set_button_label (toast, _ ("_Undo"));
  adw_toast_set_priority (toast, ADW_TOAST_PRIORITY_HIGH);
  g_signal_connect_data (toast, "button-clicked", G_CALLBACK (undo_cb), undo, undo_closure_notify, 0);
  if (overlay)
    adw_toast_overlay_add_toast (overlay, toast);
  else
    g_object_unref (g_object_ref_sink (toast));
}

static void
menu_setup_cb (GtkSignalListItemFactory *factory,
               GtkListItem              *item,
               gpointer                  activatable)
{
  static const GActionEntry entries[] = {
    { .name = "toggle-read", .activate = toggle_read_cb },
    { .name = "copy-subject", .activate = copy_subject_cb },
    { .name = "delete", .activate = delete_cb },
  };
  GtkWidget *message, *bin;
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();
  g_autoptr (GMenu) menu = build_menu (TRUE);

  setup_cb (factory, item, activatable);
  message = g_object_ref (gtk_list_item_get_child (item));
  gtk_list_item_set_child (item, NULL);

  bin = priel_context_bin_new ();
  priel_context_bin_set_child (PRIEL_CONTEXT_BIN (bin), message);
  g_object_unref (message);
  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (bin), G_MENU_MODEL (menu));
  g_signal_connect (bin, "setup-menu", G_CALLBACK (setup_menu_cb), NULL);
  g_action_map_add_action_entries (G_ACTION_MAP (group), entries, G_N_ELEMENTS (entries), bin);
  gtk_widget_insert_action_group (bin, "msg", G_ACTION_GROUP (group));
  gtk_list_item_set_child (item, bin);
}

GtkWidget *
demo_message_list_new_with_menu (GListModel *model)
{
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *list;

  g_signal_connect (factory, "setup", G_CALLBACK (menu_setup_cb), GINT_TO_POINTER (TRUE));
  g_signal_connect (factory, "bind", G_CALLBACK (bind_cb), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_cb), NULL);

  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (g_object_ref (model))),
                            factory);
  gtk_widget_add_css_class (list, "rich-list");
  gtk_widget_add_css_class (list, "flush-rows");

  return list;
}

/* ---- scene 2: every row's content in a swipe bin ---- */

static void
swipe_setup_cb (GtkSignalListItemFactory *factory,
                GtkListItem              *item,
                gpointer                  activatable)
{
  static const GActionEntry entries[] = {
    { .name = "toggle-read", .activate = toggle_read_cb },
    { .name = "delete", .activate = delete_cb },
  };
  GtkWidget *message, *bin;
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();
  g_autoptr (PrielSwipeAction) start = g_object_new (PRIEL_TYPE_SWIPE_ACTION,
                                                     "title", _ ("Mark as _Read"),
                                                     "icon-name", "mail-read-symbolic",
                                                     "action-name", "msg.toggle-read", NULL);
  g_autoptr (PrielSwipeAction) end = g_object_new (PRIEL_TYPE_SWIPE_ACTION,
                                                   "title", _ ("_Delete"),
                                                   "icon-name", "user-trash-symbolic",
                                                   "action-name", "msg.delete",
                                                   "role", PRIEL_SWIPE_ROLE_DESTRUCTIVE,
                                                   "dismisses", TRUE, NULL);

  setup_cb (factory, item, activatable);
  message = g_object_ref (gtk_list_item_get_child (item));
  gtk_list_item_set_child (item, NULL);

  bin = g_object_new (PRIEL_TYPE_SWIPE_BIN, "start-action", start, "end-action", end, NULL);
  priel_swipe_bin_set_child (PRIEL_SWIPE_BIN (bin), message);
  g_object_unref (message);
  g_action_map_add_action_entries (G_ACTION_MAP (group), entries, G_N_ELEMENTS (entries), bin);
  gtk_widget_insert_action_group (bin, "msg", G_ACTION_GROUP (group));
  gtk_list_item_set_child (item, bin);
}

GtkWidget *
demo_message_list_new_with_swipe (GListModel *model)
{
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *list;

  g_signal_connect (factory, "setup", G_CALLBACK (swipe_setup_cb), GINT_TO_POINTER (FALSE));
  g_signal_connect (factory, "bind", G_CALLBACK (bind_cb), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_cb), NULL);

  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (g_object_ref (model))),
                            factory);
  gtk_widget_add_css_class (list, "message-list");
  gtk_widget_add_css_class (list, "rich-list");
  gtk_widget_add_css_class (list, "flush-rows");

  return list;
}
