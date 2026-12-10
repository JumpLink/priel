/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-messages.h"

#include <glib/gi18n.h>
#include <priel.h>

#include "demo-large-title.h"
#include "demo-swipe-registry.h"
#include "priel-pinned-header-private.h"
#include "priel-scroll-view-private.h"

/* ---- the data: conversations and bubbles, generated, German and Frisian names ---- */

#define DEMO_TYPE_BUBBLE (demo_bubble_get_type ())
G_DECLARE_FINAL_TYPE (DemoBubble, demo_bubble, DEMO, BUBBLE, GObject)

struct _DemoBubble
{
  GObject parent_instance;

  char    *text;
  gboolean outgoing;
};

G_DEFINE_FINAL_TYPE (DemoBubble, demo_bubble, G_TYPE_OBJECT)

static void
demo_bubble_finalize (GObject *object)
{
  g_free (DEMO_BUBBLE (object)->text);
  G_OBJECT_CLASS (demo_bubble_parent_class)->finalize (object);
}

static void
demo_bubble_class_init (DemoBubbleClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = demo_bubble_finalize;
}

static void
demo_bubble_init (DemoBubble *self G_GNUC_UNUSED)
{
}

#define DEMO_TYPE_CHAT (demo_chat_get_type ())
G_DECLARE_FINAL_TYPE (DemoChat, demo_chat, DEMO, CHAT, GObject)

struct _DemoChat
{
  GObject parent_instance;

  char       *name;
  char       *time;
  char       *preview;
  int         bucket; /* 0 today, 1 yesterday, 2 earlier */
  int         rank;
  gboolean    unread;
  gboolean    archived; /* out of Inbox and Unread, in Archived, until the app ends */
  guint       seed;
  guint       first; /* the index of the oldest message loaded */
  guint       replies;
  GListStore *messages;
};

G_DEFINE_FINAL_TYPE (DemoChat, demo_chat, G_TYPE_OBJECT)

static void
demo_chat_finalize (GObject *object)
{
  DemoChat *self = DEMO_CHAT (object);

  g_free (self->name);
  g_free (self->time);
  g_free (self->preview);
  g_clear_object (&self->messages);
  G_OBJECT_CLASS (demo_chat_parent_class)->finalize (object);
}

static void
demo_chat_class_init (DemoChatClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = demo_chat_finalize;
}

static void
demo_chat_init (DemoChat *self G_GNUC_UNUSED)
{
}

static const char *const incoming[] = {
  N_ ("Are you coming to the harbour later?"),
  N_ ("The tide is out until six."),
  N_ ("I saved you a seat."),
  N_ ("Did you see the photos?"),
  N_ ("Bring the blue rope, please."),
  N_ ("Thanks, that helps a lot!"),
};

static const char *const outgoing[] = {
  N_ ("Yes, I’ll be there at five."),
  N_ ("Great, then I’ll walk."),
  N_ ("Not yet, send them over."),
  N_ ("Will do."),
  N_ ("Sounds good, see you soon."),
  N_ ("Haha, of course."),
};

static const struct
{
  const char *name;
  const char *time;
  int         bucket;
  gboolean    unread;
  guint       seed;
} chat_rows[] = {
  { "Tjark Janssen", NC_ ("conversation time", "10:42"), 0, TRUE, 1 },
  { "Fenna Bruns", NC_ ("conversation time", "09:15"), 0, FALSE, 2 },
  { "Okko de Vries", NC_ ("conversation time", "Yesterday"), 1, TRUE, 3 },
  { "Heike Onnen", NC_ ("conversation time", "Yesterday"), 1, FALSE, 4 },
  { "Marlies Hinrichs", NC_ ("conversation time", "Mon"), 2, FALSE, 5 },
  { "Hauke Gerdes", NC_ ("conversation time", "Sun"), 2, FALSE, 6 },
  { "Wiebke Ukena", NC_ ("conversation time", "5 Nov"), 2, FALSE, 7 },
};

#define HISTORY 60
#define FIRST_LOADED 24
#define PAGE 12

static DemoBubble *
bubble_new (const char *text,
            gboolean    is_outgoing)
{
  DemoBubble *bubble = g_object_new (DEMO_TYPE_BUBBLE, NULL);

  bubble->text = g_strdup (text);
  bubble->outgoing = is_outgoing;

  return bubble;
}

static DemoBubble *
bubble_generate (guint seed,
                 guint i)
{
  gboolean           is_outgoing = ((i * 3 + seed) % 5) < 2;
  const char *const *pool = is_outgoing ? outgoing : incoming;

  return bubble_new (_ (pool[(i + seed) % 6]), is_outgoing);
}

static DemoChat *
chat_new (guint index)
{
  DemoChat   *chat = g_object_new (DEMO_TYPE_CHAT, NULL);
  guint       seed = chat_rows[index].seed;
  DemoBubble *last = NULL;

  chat->name = g_strdup (chat_rows[index].name);
  chat->time = g_strdup (g_dpgettext2 (GETTEXT_PACKAGE, "conversation time", chat_rows[index].time));
  chat->bucket = chat_rows[index].bucket;
  chat->rank = (int) index;
  chat->unread = chat_rows[index].unread;
  chat->seed = seed;
  chat->first = HISTORY - FIRST_LOADED;
  chat->messages = g_list_store_new (DEMO_TYPE_BUBBLE);
  for (guint i = chat->first; i < HISTORY; i++) {
    g_autoptr (DemoBubble) bubble = bubble_generate (seed, i);

    g_list_store_append (chat->messages, bubble);
  }
  last = g_list_model_get_item (G_LIST_MODEL (chat->messages), FIRST_LOADED - 1);
  chat->preview = g_strdup (last->text);
  g_object_unref (last);

  return chat;
}

/* A conversation that arrives when the list is pulled down. */
static DemoChat *
chat_new_arrived (void)
{
  DemoChat *chat = chat_new (0);

  g_free (chat->name);
  g_free (chat->time);
  chat->name = g_strdup ("Nora Lübbers");
  chat->time = g_strdup (g_dpgettext2 (GETTEXT_PACKAGE, "conversation time", "Now"));
  chat->rank = -1;
  chat->unread = TRUE;
  chat->seed = 8;

  return chat;
}

static guint
chat_load_older (DemoChat *chat)
{
  guint n = MIN (PAGE, chat->first);
  g_autoptr (GPtrArray) older = g_ptr_array_new_with_free_func (g_object_unref);

  for (guint i = chat->first - n; i < chat->first; i++)
    g_ptr_array_add (older, bubble_generate (chat->seed, i));
  if (n)
    g_list_store_splice (chat->messages, 0, 0, older->pdata, n);
  chat->first -= n;

  return n;
}

static int
compare_rank (gconstpointer a,
              gconstpointer b,
              gpointer data G_GNUC_UNUSED)
{
  int x = ((DemoChat *) a)->rank, y = ((DemoChat *) b)->rank;

  return x < y ? -1 : x > y;
}

static int
compare_bucket (gconstpointer a,
                gconstpointer b,
                gpointer data G_GNUC_UNUSED)
{
  int x = ((DemoChat *) a)->bucket, y = ((DemoChat *) b)->bucket;

  return x < y ? -1 : x > y;
}

/* ---- the page ---- */

typedef struct
{
  DemoChat      *chat;
  GListStore    *chats;
  GtkWidget     *entry;
  GtkAdjustment *adjustment;
  guint          ticks;
  gboolean       settled;
  gboolean       loading;
  gboolean       ticking;
  double         old_upper;
  double         old_value;
  guint          fix_ticks;
} Chat;

struct _DemoMessages
{
  AdwNavigationPage parent_instance;

  gboolean mouse_drag;

  GListStore        *store;
  GtkMultiSelection *selection;

  AdwToastOverlay *overlay;
  GtkWidget       *title_stack;
  GtkWidget       *count;
  GtkWidget       *cancel_button;
  GtkWidget       *archive_button;

  GtkWidget      *list;
  GtkWidget      *pinned;
  GtkWidget      *scroller;
  GtkWidget      *refresh_view;
  GtkWidget      *header;
  GtkWidget      *window_title;
  DemoLargeTitle *large_title;

  GtkWidget *split;
  GtkWidget *toggle;
  GtkWidget *sidebar_list;
  GtkFilter *filter;
  guint      folder; /* the sidebar's row: 0 Inbox, 1 Unread, 2 Archived */

  guint refresh_timeout;
  guint n_refreshes;
  guint arrived;

  PrielSelectionGesture *gesture;

  GSimpleActionGroup *actions;
  GPtrArray          *archived;
  AdwToast           *undo_toast;

  GtkWidget *chat_list;
};

G_DEFINE_FINAL_TYPE (DemoMessages, demo_messages, ADW_TYPE_NAVIGATION_PAGE)

/* ---- the scroller ---- */

static GtkWidget *
scroller_new (gboolean mouse_drag)
{
  GtkWidget *scroller;

  scroller = g_object_ref_sink (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_AUTOMATIC);
  priel_scroll_view_set_allow_mouse_drag (PRIEL_SCROLL_VIEW (scroller), mouse_drag);
  gtk_widget_set_vexpand (scroller, TRUE);

  return scroller;
}

static void
scroller_set_child (GtkWidget *scroller,
                    GtkWidget *child)
{
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroller), child);
}

static GtkAdjustment *
scroller_vadjustment (GtkWidget *scroller)
{
  return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller));
}

/* ---- a call later, safe against a page that is gone ---- */

typedef struct
{
  GWeakRef ref;
  void (*fn) (GtkWidget *widget);
} Later;

static gboolean
later_cb (gpointer data)
{
  Later     *later = data;
  GtkWidget *widget = g_weak_ref_get (&later->ref);

  if (widget) {
    later->fn (widget);
    g_object_unref (widget);
  }

  return G_SOURCE_REMOVE;
}

static void
later_free (gpointer data)
{
  Later *later = data;

  g_weak_ref_clear (&later->ref);
  g_free (later);
}

static void
call_later (GtkWidget *widget,
            guint      ms,
            void (*fn) (GtkWidget *))
{
  Later *later = g_new0 (Later, 1);

  g_weak_ref_init (&later->ref, widget);
  later->fn = fn;
  g_timeout_add_full (G_PRIORITY_DEFAULT, ms, later_cb, later, later_free);
}

/* ---- the conversation ---- */

static Chat *
list_chat (GtkWidget *list)
{
  return g_object_get_data (G_OBJECT (list), "chat");
}

static void
chat_free (gpointer data)
{
  Chat *chat = data;

  g_clear_object (&chat->chat);
  g_clear_object (&chat->chats);
  g_free (chat);
}

static G_GNUC_UNUSED gboolean
at_newest (GtkAdjustment *adjustment)
{
  return gtk_adjustment_get_upper (adjustment) > 0 &&
         gtk_adjustment_get_value (adjustment) + gtk_adjustment_get_page_size (adjustment) >=
             gtk_adjustment_get_upper (adjustment) - 2;
}

static gboolean
stick_tick_cb (GtkWidget           *list,
               GdkFrameClock *clock G_GNUC_UNUSED,
               gpointer data        G_GNUC_UNUSED)
{
  Chat *chat = list_chat (list);
  guint n = g_list_model_get_n_items (G_LIST_MODEL (chat->chat->messages));

  chat->ticks++;
  if (n && gtk_widget_get_mapped (list) && gtk_widget_get_width (list) > 0) {
    gtk_list_view_scroll_to (GTK_LIST_VIEW (list), n - 1, GTK_LIST_SCROLL_NONE, NULL);
    /* Row heights are estimates until measured, so keep pinning to the end for a while. */
    gtk_adjustment_set_value (chat->adjustment, gtk_adjustment_get_upper (chat->adjustment) - gtk_adjustment_get_page_size (chat->adjustment));
  }
  if (chat->ticks > 30) {
    chat->settled = TRUE;
    chat->ticking = FALSE;
    return G_SOURCE_REMOVE;
  }

  return G_SOURCE_CONTINUE;
}

/* Scrolls to the newest message once the list has laid itself out. */
static void
stick_to_newest (GtkWidget *list)
{
  Chat *chat = list_chat (list);

  chat->ticks = 0;
  if (!chat->ticking) {
    chat->ticking = TRUE;
    gtk_widget_add_tick_callback (list, stick_tick_cb, NULL, NULL);
  }
}

static void
loading_done_cb (GtkWidget *list)
{
  list_chat (list)->loading = FALSE;
}

/* Older messages arrive above the view: once the list has grown, move the value by the growth so
 * the message under the finger stays where it was. */
static gboolean
keep_tick_cb (GtkWidget           *list,
              GdkFrameClock *clock G_GNUC_UNUSED,
              gpointer data        G_GNUC_UNUSED)
{
  Chat  *chat = list_chat (list);
  double upper = gtk_adjustment_get_upper (chat->adjustment);

  if (upper != chat->old_upper) {
    gtk_adjustment_set_value (chat->adjustment, chat->old_value + upper - chat->old_upper);
    return G_SOURCE_REMOVE;
  }

  return ++chat->fix_ticks > 30 ? G_SOURCE_REMOVE : G_SOURCE_CONTINUE;
}

static void
value_changed_cb (GtkAdjustment    *adjustment,
                  GParamSpec *pspec G_GNUC_UNUSED,
                  GtkWidget        *list)
{
  Chat *chat = list_chat (list);

  if (!chat->settled || chat->loading || chat->chat->first == 0 || gtk_adjustment_get_value (adjustment) > 80)
    return;
  chat->loading = TRUE;
  chat->old_upper = gtk_adjustment_get_upper (adjustment);
  chat->old_value = gtk_adjustment_get_value (adjustment);
  chat->fix_ticks = 0;
  chat_load_older (chat->chat);
  gtk_widget_add_tick_callback (list, keep_tick_cb, NULL, NULL);
  call_later (list, 700, loading_done_cb);
}

static void
chat_changed (Chat *chat)
{
  guint position;

  if (g_list_store_find (chat->chats, chat->chat, &position))
    g_list_model_items_changed (G_LIST_MODEL (chat->chats), position, 1, 1);
}

static void
chat_set_preview (Chat       *chat,
                  const char *text)
{
  g_free (chat->chat->preview);
  chat->chat->preview = g_strdup (text);
  g_free (chat->chat->time);
  chat->chat->time = g_strdup (g_dpgettext2 (GETTEXT_PACKAGE, "conversation time", "Now"));
  chat_changed (chat);
}

static void
reply_cb (GtkWidget *list)
{
  Chat *chat = list_chat (list);
  g_autoptr (DemoBubble) bubble = bubble_new (_ (incoming[chat->chat->replies++ % 6]), FALSE);

  g_list_store_append (chat->chat->messages, bubble);
  chat_set_preview (chat, bubble->text);
  stick_to_newest (list);
}

static void
send_cb (GtkWidget *list)
{
  Chat            *chat = list_chat (list);
  g_autofree char *text = g_strstrip (g_strdup (gtk_editable_get_text (GTK_EDITABLE (chat->entry))));
  g_autoptr (DemoBubble) bubble = NULL;

  if (!*text)
    return;
  bubble = bubble_new (text, TRUE);
  g_list_store_append (chat->chat->messages, bubble);
  gtk_editable_set_text (GTK_EDITABLE (chat->entry), "");
  chat_set_preview (chat, text);
  stick_to_newest (list);
  call_later (list, 1500, reply_cb);
}

static void
entry_changed_cb (GtkEditable *entry,
                  GtkWidget   *button)
{
  const char *text = gtk_editable_get_text (entry);

  gtk_widget_set_sensitive (button, text && *text);
}

static void
bubble_copy_cb (GSimpleAction *action G_GNUC_UNUSED,
                GVariant *parameter   G_GNUC_UNUSED,
                gpointer              row)
{
  DemoBubble *bubble = g_object_get_data (G_OBJECT (row), "bubble");

  if (bubble)
    gdk_clipboard_set_text (gtk_widget_get_clipboard (GTK_WIDGET (row)), bubble->text);
}

static void
bubble_delete_cb (GSimpleAction *action G_GNUC_UNUSED,
                  GVariant *parameter   G_GNUC_UNUSED,
                  gpointer              row)
{
  DemoBubble *bubble = g_object_get_data (G_OBJECT (row), "bubble");
  GtkWidget  *list = gtk_widget_get_ancestor (GTK_WIDGET (row), GTK_TYPE_LIST_VIEW);
  guint       position;

  if (bubble && list && g_list_store_find (list_chat (list)->chat->messages, bubble, &position))
    g_list_store_remove (list_chat (list)->chat->messages, position);
}

static void
bubble_setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                 GtkListItem                      *item,
                 gpointer user_data                G_GNUC_UNUSED)
{
  static const GActionEntry entries[] = {
    { .name = "copy", .activate = bubble_copy_cb },
    { .name = "delete", .activate = bubble_delete_cb },
  };
  g_autoptr (GMenu) menu = g_menu_new ();
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();
  GtkWidget *label = gtk_label_new (NULL);
  GtkWidget *outer = priel_context_bin_new ();

  g_menu_append (menu, _ ("_Copy"), "row.copy");
  g_menu_append (menu, _ ("_Delete"), "row.delete");
  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_label_set_wrap_mode (GTK_LABEL (label), PANGO_WRAP_WORD_CHAR);
  gtk_label_set_max_width_chars (GTK_LABEL (label), 26);
  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_label_set_selectable (GTK_LABEL (label), FALSE);
  gtk_widget_add_css_class (label, "bubble");
  priel_context_bin_set_child (PRIEL_CONTEXT_BIN (outer), label);
  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (outer), G_MENU_MODEL (menu));
  g_action_map_add_action_entries (G_ACTION_MAP (group), entries, G_N_ELEMENTS (entries), outer);
  gtk_widget_insert_action_group (outer, "row", G_ACTION_GROUP (group));
  gtk_widget_set_margin_start (outer, 12);
  gtk_widget_set_margin_end (outer, 12);
  gtk_widget_set_margin_top (outer, 3);
  gtk_widget_set_margin_bottom (outer, 3);
  gtk_list_item_set_child (item, outer);
  gtk_list_item_set_activatable (item, FALSE);
  gtk_list_item_set_selectable (item, FALSE);
}

static void
bubble_bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                GtkListItem                      *item,
                gpointer user_data                G_GNUC_UNUSED)
{
  DemoBubble *bubble = DEMO_BUBBLE (gtk_list_item_get_item (item));
  GtkWidget  *outer = gtk_list_item_get_child (item);
  GtkWidget  *label = priel_context_bin_get_child (PRIEL_CONTEXT_BIN (outer));

  gtk_label_set_text (GTK_LABEL (label), bubble->text);
  gtk_widget_remove_css_class (label, bubble->outgoing ? "incoming" : "outgoing");
  gtk_widget_add_css_class (label, bubble->outgoing ? "outgoing" : "incoming");
  gtk_widget_set_halign (outer, bubble->outgoing ? GTK_ALIGN_END : GTK_ALIGN_START);
  gtk_list_item_set_accessible_label (item, bubble->text);
  g_object_set_data (G_OBJECT (outer), "bubble", bubble);
}

static void
bubble_unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                  GtkListItem                      *item,
                  gpointer user_data                G_GNUC_UNUSED)
{
  g_object_set_data (G_OBJECT (gtk_list_item_get_child (item)), "bubble", NULL);
}

static GtkWidget *
chat_page_new (DemoMessages *self,
               DemoChat     *demo_chat,
               GtkWidget   **list_out)
{
  Chat               *chat = g_new0 (Chat, 1);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *toolbar, *header, *scroller, *list, *bar, *entry, *send, *page;

  chat->chat = g_object_ref (demo_chat);
  chat->chats = g_object_ref (self->store);

  g_signal_connect (factory, "setup", G_CALLBACK (bubble_setup_cb), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bubble_bind_cb), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (bubble_unbind_cb), NULL);
  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (g_object_ref (G_LIST_MODEL (demo_chat->messages)))), factory);
  gtk_widget_add_css_class (list, "chat-list");
  g_object_set_data_full (G_OBJECT (list), "chat", chat, chat_free);

  scroller = scroller_new (self->mouse_drag);
  scroller_set_child (scroller, list);
  chat->adjustment = scroller_vadjustment (scroller);
  g_signal_connect_object (chat->adjustment, "notify::value", G_CALLBACK (value_changed_cb), list, 0);

  entry = gtk_entry_new ();
  gtk_entry_set_placeholder_text (GTK_ENTRY (entry), _ ("Message"));
  gtk_widget_set_hexpand (entry, TRUE);
  gtk_accessible_update_property (GTK_ACCESSIBLE (entry), GTK_ACCESSIBLE_PROPERTY_LABEL, _ ("Message"), -1);
  chat->entry = entry;
  send = gtk_button_new_from_icon_name ("mail-send-symbolic");
  gtk_widget_add_css_class (send, "suggested-action");
  gtk_widget_add_css_class (send, "circular");
  gtk_widget_set_tooltip_text (send, _ ("Send"));
  gtk_widget_set_sensitive (send, FALSE);
  /* Android and iOS keep the keyboard up after Send so the user can go on typing: a tap on the
   * button must not take the focus, or the keyboard closes with the entry. */
  gtk_widget_set_focus_on_click (send, FALSE);
  g_signal_connect (entry, "changed", G_CALLBACK (entry_changed_cb), send);
  g_signal_connect_swapped (entry, "activate", G_CALLBACK (send_cb), list);
  g_signal_connect_swapped (send, "clicked", G_CALLBACK (send_cb), list);
  bar = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_add_css_class (bar, "toolbar");
  gtk_box_append (GTK_BOX (bar), entry);
  gtk_box_append (GTK_BOX (bar), send);

  toolbar = adw_toolbar_view_new ();
  header = adw_header_bar_new ();
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), adw_window_title_new (demo_chat->name, ""));
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_add_bottom_bar (ADW_TOOLBAR_VIEW (toolbar), bar);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), scroller);
  g_object_unref (scroller);

  page = GTK_WIDGET (adw_navigation_page_new (toolbar, demo_chat->name));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (page), "chat");
  *list_out = list;

  return page;
}

static void
open_chat (DemoMessages *self,
           DemoChat     *demo_chat)
{
  AdwNavigationView *nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (GTK_WIDGET (self), ADW_TYPE_NAVIGATION_VIEW));
  GtkWidget         *list, *page;

  if (!nav || !demo_chat)
    return;
  page = chat_page_new (self, demo_chat, &list);
  if (self->chat_list)
    g_object_remove_weak_pointer (G_OBJECT (self->chat_list), (gpointer *) &self->chat_list);
  self->chat_list = list;
  g_object_add_weak_pointer (G_OBJECT (list), (gpointer *) &self->chat_list);
  adw_navigation_view_push (nav, ADW_NAVIGATION_PAGE (page));
  stick_to_newest (list);
  call_later (list, 1200, loading_done_cb);
  if (demo_chat->unread) {
    guint position;

    demo_chat->unread = FALSE;
    if (g_list_store_find (self->store, demo_chat, &position))
      g_list_model_items_changed (G_LIST_MODEL (self->store), position, 1, 1);
  }
}

/* ---- archive and undo ---- */

static void
toast_dismissed_cb (AdwToast *toast G_GNUC_UNUSED,
                    DemoMessages   *self)
{
  self->undo_toast = NULL;
  g_ptr_array_set_size (self->archived, 0);
  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self->actions), "undo")), FALSE);
}

static void
update_undo_toast (DemoMessages *self)
{
  guint            n = self->archived->len;
  g_autofree char *title = NULL;

  if (n == 1)
    title = g_markup_printf_escaped (_ ("‘%s’ archived"), ((DemoChat *) g_ptr_array_index (self->archived, 0))->name);
  else
    title = g_strdup_printf (ngettext ("%d conversation archived", "%d conversations archived", n), n);

  if (!self->undo_toast) {
    self->undo_toast = adw_toast_new (title);
    adw_toast_set_use_markup (self->undo_toast, TRUE);
    adw_toast_set_button_label (self->undo_toast, _ ("_Undo"));
    adw_toast_set_action_name (self->undo_toast, "messages.undo");
    adw_toast_set_priority (self->undo_toast, ADW_TOAST_PRIORITY_HIGH);
    g_signal_connect (self->undo_toast, "dismissed", G_CALLBACK (toast_dismissed_cb), self);
    g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self->actions), "undo")), TRUE);
    adw_toast_overlay_add_toast (self->overlay, self->undo_toast);
  } else {
    adw_toast_set_use_markup (self->undo_toast, n == 1);
    adw_toast_set_title (self->undo_toast, title);
  }
}

static void
archive_chat (DemoMessages *self,
              DemoChat     *chat)
{
  guint position;

  if (chat->archived || !g_list_store_find (self->store, chat, &position))
    return;
  chat->archived = TRUE;
  g_ptr_array_add (self->archived, g_object_ref (chat));
  g_list_model_items_changed (G_LIST_MODEL (self->store), position, 1, 1);
  update_undo_toast (self);
}

static void
undo_cb (GSimpleAction *action G_GNUC_UNUSED,
         GVariant *parameter   G_GNUC_UNUSED,
         gpointer              data)
{
  DemoMessages *self = data;
  AdwToast     *undo_toast = self->undo_toast;

  if (!undo_toast)
    return;
  for (guint i = 0; i < self->archived->len; i++) {
    DemoChat *chat = g_ptr_array_index (self->archived, i);
    guint     position;

    chat->archived = FALSE;
    if (g_list_store_find (self->store, chat, &position))
      g_list_model_items_changed (G_LIST_MODEL (self->store), position, 1, 1);
  }
  g_ptr_array_set_size (self->archived, 0);
  adw_toast_dismiss (undo_toast);
}

/* ---- selection mode ---- */

static void
update_selection (DemoMessages *self)
{
  gboolean         active = priel_selection_gesture_get_active (self->gesture);
  guint            n = priel_selection_gesture_get_n_selected (self->gesture);
  g_autofree char *text = g_strdup_printf (ngettext ("%d selected", "%d selected", n), n);

  gtk_stack_set_visible_child_name (GTK_STACK (self->title_stack), active ? "count" : "title");
  gtk_label_set_label (GTK_LABEL (self->count), n ? text : _ ("Select Conversations"));
  gtk_widget_set_visible (self->cancel_button, active);
  gtk_widget_set_visible (self->toggle, !active);
  gtk_widget_set_visible (self->archive_button, active);
  gtk_widget_set_sensitive (self->archive_button, n > 0);
}

static void
cancel_selection_cb (GtkButton *button G_GNUC_UNUSED,
                     DemoMessages     *self)
{
  priel_selection_gesture_set_active (self->gesture, FALSE);
}

static void
archive_selection_cb (GtkButton *button G_GNUC_UNUSED,
                      DemoMessages     *self)
{
  GtkSelectionModel *model = GTK_SELECTION_MODEL (self->selection);
  g_autoptr (GtkBitset) selected = gtk_selection_model_get_selection (model);
  g_autoptr (GPtrArray) picked = g_ptr_array_new_with_free_func (g_object_unref);
  GtkBitsetIter iter;
  guint         position;

  for (gboolean ok = gtk_bitset_iter_init_first (&iter, selected, &position); ok;
       ok = gtk_bitset_iter_next (&iter, &position))
    g_ptr_array_add (picked, g_list_model_get_item (G_LIST_MODEL (model), position));
  priel_selection_gesture_set_active (self->gesture, FALSE);
  for (guint i = 0; i < picked->len; i++)
    archive_chat (self, g_ptr_array_index (picked, i));
}

/* ---- the rows ---- */

static DemoChat *
row_chat (GtkWidget *row)
{
  return g_object_get_data (G_OBJECT (row), "chat");
}

static DemoMessages *
row_page (GtkWidget *row)
{
  return DEMO_MESSAGES (gtk_widget_get_ancestor (row, DEMO_TYPE_MESSAGES));
}

static void
chat_row_changed (DemoMessages *self,
                  DemoChat     *chat)
{
  guint position;

  if (g_list_store_find (self->store, chat, &position))
    g_list_model_items_changed (G_LIST_MODEL (self->store), position, 1, 1);
}

static void
read_cb (GSimpleAction *action G_GNUC_UNUSED,
         GVariant *parameter   G_GNUC_UNUSED,
         gpointer              row)
{
  DemoChat *chat = row_chat (row);

  if (chat) {
    chat->unread = !chat->unread;
    chat_row_changed (row_page (row), chat);
  }
}

static void
archive_row_cb (GSimpleAction *action G_GNUC_UNUSED,
                GVariant *parameter   G_GNUC_UNUSED,
                gpointer              row)
{
  DemoChat *chat = row_chat (row);

  if (chat)
    archive_chat (row_page (row), chat);
}

static void
select_cb (GSimpleAction *action G_GNUC_UNUSED,
           GVariant *parameter   G_GNUC_UNUSED,
           gpointer              row)
{
  DemoChat     *chat = row_chat (row);
  DemoMessages *self = row_page (row);
  GListModel   *model = G_LIST_MODEL (self->selection);

  for (guint i = 0; chat && i < g_list_model_get_n_items (model); i++) {
    g_autoptr (DemoChat) item = g_list_model_get_item (model, i);

    if (item == chat) {
      priel_selection_gesture_set_active (self->gesture, TRUE);
      gtk_selection_model_select_item (GTK_SELECTION_MODEL (self->selection), i, FALSE);
      return;
    }
  }
}

static GMenu *
build_menu (gboolean unread)
{
  GMenu *menu = g_menu_new ();
  GMenu *first = g_menu_new ();
  GMenu *second = g_menu_new ();

  g_menu_append (first, unread ? _ ("Mark as _Read") : _ ("Mark as _Unread"), "row.read");
  g_menu_append (second, _ ("_Select"), "row.select");
  g_menu_append (second, _ ("_Archive"), "row.archive");
  g_menu_append_section (menu, NULL, G_MENU_MODEL (first));
  g_menu_append_section (menu, NULL, G_MENU_MODEL (second));
  g_object_unref (first);
  g_object_unref (second);

  return menu;
}

static void
setup_menu_cb (PrielContextBin *bin)
{
  DemoChat *chat = row_chat (GTK_WIDGET (bin));
  g_autoptr (GMenu) menu = NULL;

  if (!chat)
    return;
  menu = build_menu (chat->unread);
  priel_context_bin_set_menu_model (bin, G_MENU_MODEL (menu));
}

static GtkWidget *
row_box (GtkWidget *outer)
{
  GtkWidget *content = priel_swipe_bin_get_child (PRIEL_SWIPE_BIN (priel_context_bin_get_child (PRIEL_CONTEXT_BIN (outer))));

  return gtk_grid_get_child_at (GTK_GRID (content), 1, 0);
}

static GtkWidget *
new_label (const char *classes[])
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
  if (classes)
    gtk_widget_set_css_classes (label, classes);

  return label;
}

static void
setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
          GtkListItem                      *item,
          gpointer user_data                G_GNUC_UNUSED)
{
  static const GActionEntry entries[] = {
    { .name = "read", .activate = read_cb },
    { .name = "select", .activate = select_cb },
    { .name = "archive", .activate = archive_row_cb },
  };
  static const char *dimmed[] = { "dimmed", NULL };
  static const char *stamp[] = { "caption", "dimmed", "numeric", NULL };
  g_autoptr (PrielSwipeAction) start = g_object_new (PRIEL_TYPE_SWIPE_ACTION,
                                                     "title", _ ("_Read"),
                                                     "icon-name", "mail-read-symbolic",
                                                     "action-name", "row.read",
                                                     "role", PRIEL_SWIPE_ROLE_SUCCESS, NULL);
  g_autoptr (PrielSwipeAction) end = g_object_new (PRIEL_TYPE_SWIPE_ACTION,
                                                   "title", _ ("_Archive"),
                                                   "icon-name", "folder-symbolic",
                                                   "action-name", "row.archive",
                                                   "role", PRIEL_SWIPE_ROLE_ACCENT,
                                                   "dismisses", TRUE, NULL);
  g_autoptr (GMenu) menu = build_menu (FALSE);
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();
  GtkWidget *box, *avatar, *column, *name, *preview, *time, *content, *swipe, *outer;

  box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  avatar = adw_avatar_new (48, NULL, TRUE);
  gtk_widget_set_valign (avatar, GTK_ALIGN_CENTER);
  column = gtk_box_new (GTK_ORIENTATION_VERTICAL, 3);
  gtk_widget_set_hexpand (column, TRUE);
  gtk_widget_set_valign (column, GTK_ALIGN_CENTER);
  name = new_label (NULL);
  preview = new_label (dimmed);
  time = new_label (stamp);
  gtk_label_set_xalign (GTK_LABEL (time), 1);
  gtk_widget_set_valign (time, GTK_ALIGN_START);
  gtk_box_append (GTK_BOX (column), name);
  gtk_box_append (GTK_BOX (column), preview);
  gtk_box_append (GTK_BOX (box), avatar);
  gtk_box_append (GTK_BOX (box), column);
  gtk_box_append (GTK_BOX (box), time);
  g_object_set_data (G_OBJECT (box), "avatar", avatar);
  g_object_set_data (G_OBJECT (box), "name", name);
  g_object_set_data (G_OBJECT (box), "preview", preview);
  g_object_set_data (G_OBJECT (box), "time", time);
  gtk_widget_set_margin_top (box, 8);
  gtk_widget_set_margin_bottom (box, 8);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);

  content = gtk_grid_new ();
  gtk_grid_attach (GTK_GRID (content), priel_selection_check_new (), 0, 0, 1, 1);
  gtk_widget_set_hexpand (box, TRUE);
  gtk_grid_attach (GTK_GRID (content), box, 1, 0, 1, 1);

  swipe = g_object_new (PRIEL_TYPE_SWIPE_BIN, "start-action", start, "end-action", end, NULL);
  demo_swipe_registry_add (swipe);
  priel_swipe_bin_set_child (PRIEL_SWIPE_BIN (swipe), content);
  outer = priel_context_bin_new ();
  priel_context_bin_set_child (PRIEL_CONTEXT_BIN (outer), swipe);
  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (outer), G_MENU_MODEL (menu));
  g_signal_connect (outer, "setup-menu", G_CALLBACK (setup_menu_cb), NULL);
  g_action_map_add_action_entries (G_ACTION_MAP (group), entries, G_N_ELEMENTS (entries), outer);
  gtk_widget_insert_action_group (outer, "row", G_ACTION_GROUP (group));

  gtk_list_item_set_child (item, outer);
  gtk_list_item_set_activatable (item, TRUE);
  gtk_list_item_set_selectable (item, TRUE);
}

static void
bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
         GtkListItem                      *item,
         gpointer user_data                G_GNUC_UNUSED)
{
  DemoChat        *chat = DEMO_CHAT (gtk_list_item_get_item (item));
  GtkWidget       *outer = gtk_list_item_get_child (item);
  GtkWidget       *box = row_box (outer);
  GtkWidget       *name = g_object_get_data (G_OBJECT (box), "name");
  GtkWidget       *time = g_object_get_data (G_OBJECT (box), "time");
  g_autofree char *label = g_strdup_printf ("%s, %s", chat->name, chat->preview);

  adw_avatar_set_text (ADW_AVATAR (g_object_get_data (G_OBJECT (box), "avatar")), chat->name);
  gtk_label_set_text (GTK_LABEL (name), chat->name);
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (box), "preview")), chat->preview);
  gtk_label_set_text (GTK_LABEL (time), chat->time);
  if (chat->unread) {
    gtk_widget_add_css_class (name, "heading");
    gtk_widget_add_css_class (time, "accent");
    gtk_widget_remove_css_class (time, "dimmed");
  } else {
    gtk_widget_remove_css_class (name, "heading");
    gtk_widget_remove_css_class (time, "accent");
    gtk_widget_add_css_class (time, "dimmed");
  }
  gtk_list_item_set_accessible_label (item, label);
  g_object_set_data (G_OBJECT (outer), "chat", chat);
}

static void
unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
           GtkListItem                      *item,
           gpointer user_data                G_GNUC_UNUSED)
{
  g_object_set_data (G_OBJECT (gtk_list_item_get_child (item)), "chat", NULL);
}

static void
header_setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                 GtkListHeader                    *header,
                 gpointer user_data                G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_add_css_class (label, "heading");
  gtk_widget_add_css_class (label, "section");
  gtk_widget_set_margin_start (label, 12);
  gtk_widget_set_margin_top (label, 6);
  gtk_list_header_set_child (header, demo_large_title_header_new (_ ("Messages"), label));
}

static void
header_bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                GtkListHeader                    *header,
                DemoMessages                     *self)
{
  DemoChat   *chat = DEMO_CHAT (gtk_list_header_get_item (header));
  const char *text;

  switch (chat->bucket) {
  case 0:
    text = C_ ("conversation section", "Today");
    break;
  case 1:
    text = C_ ("conversation section", "Yesterday");
    break;
  default:
    text = C_ ("conversation section", "Earlier");
    break;
  }
  gtk_label_set_text (GTK_LABEL (g_object_get_data (G_OBJECT (gtk_list_header_get_child (header)), "heading")), text);
  demo_large_title_header_bind (self->large_title, header);
}

static void
header_unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                  GtkListHeader                    *header,
                  DemoMessages                     *self)
{
  demo_large_title_header_unbind (self->large_title, header);
}

static void
list_activate_cb (GtkListView  *list,
                  guint         position,
                  DemoMessages *self)
{
  g_autoptr (DemoChat) chat = g_list_model_get_item (G_LIST_MODEL (gtk_list_view_get_model (list)), position);

  open_chat (self, chat);
}

/* ---- pull to refresh ---- */

static gboolean
refresh_done_cb (gpointer data)
{
  DemoMessages *self = data;

  self->refresh_timeout = 0;
  if (self->arrived < 8) {
    g_autoptr (DemoChat) arrived = chat_new_arrived ();

    arrived->rank = -(int) ++self->arrived;
    g_list_store_append (self->store, arrived);
  }
  priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view), FALSE);

  return G_SOURCE_REMOVE;
}

static void
refresh_requested_cb (DemoMessages *self)
{
  if (self->refresh_timeout)
    return;
  self->n_refreshes++;
  self->refresh_timeout = g_timeout_add (1200, refresh_done_cb, self);
}

static void
refreshing_changed_cb (DemoMessages *self)
{
  if (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view)))
    refresh_requested_cb (self);
}

/* ---- the page ---- */

/* ---- the sidebar: folders ---- */

static gboolean
folder_filter_cb (gpointer item,
                  gpointer data)
{
  DemoChat     *chat = item;
  DemoMessages *self = data;

  switch (self->folder) {
  case 1:
    return chat->unread && !chat->archived;
  case 2:
    return chat->archived;
  default:
    return !chat->archived;
  }
}

static void
folder_selected_cb (GtkListBox *list G_GNUC_UNUSED,
                    GtkListBoxRow   *row,
                    DemoMessages    *self)
{
  if (!row)
    return;
  self->folder = gtk_list_box_row_get_index (row);
  gtk_filter_changed (self->filter, GTK_FILTER_CHANGE_DIFFERENT);
}

static void
folder_activated_cb (GtkListBox *list   G_GNUC_UNUSED,
                     GtkListBoxRow *row G_GNUC_UNUSED,
                     DemoMessages      *self)
{
  if (adw_overlay_split_view_get_collapsed (ADW_OVERLAY_SPLIT_VIEW (self->split)))
    adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (self->split), FALSE);
}

static GtkWidget *
sidebar_new (DemoMessages *self)
{
  const char *const folders[] = { N_ ("Inbox"), N_ ("Unread"), N_ ("Archived") };
  GtkWidget        *toolbar = adw_toolbar_view_new ();
  GtkWidget        *header = adw_header_bar_new ();
  GtkWidget        *scroller = gtk_scrolled_window_new ();

  adw_header_bar_set_show_start_title_buttons (ADW_HEADER_BAR (header), FALSE);
  adw_header_bar_set_show_end_title_buttons (ADW_HEADER_BAR (header), FALSE);
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), adw_window_title_new (_ ("Messages"), ""));

  self->sidebar_list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->sidebar_list), GTK_SELECTION_SINGLE);
  gtk_widget_add_css_class (self->sidebar_list, "navigation-sidebar");
  for (guint i = 0; i < G_N_ELEMENTS (folders); i++) {
    GtkWidget *label = gtk_label_new (_ (folders[i]));

    gtk_label_set_xalign (GTK_LABEL (label), 0);
    gtk_list_box_append (GTK_LIST_BOX (self->sidebar_list), label);
  }
  gtk_list_box_select_row (GTK_LIST_BOX (self->sidebar_list),
                           gtk_list_box_get_row_at_index (GTK_LIST_BOX (self->sidebar_list), 0));
  g_signal_connect (self->sidebar_list, "row-selected", G_CALLBACK (folder_selected_cb), self);
  g_signal_connect (self->sidebar_list, "row-activated", G_CALLBACK (folder_activated_cb), self);

  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), self->sidebar_list);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), scroller);
  return toolbar;
}

static gboolean
toggle_sidebar_cb (GtkWidget     *widget,
                   GVariant *args G_GNUC_UNUSED,
                   gpointer data  G_GNUC_UNUSED)
{
  DemoMessages *self = DEMO_MESSAGES (widget);

  if (gtk_widget_get_mapped (widget))
    adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (self->split),
                                             !adw_overlay_split_view_get_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (self->split)));
  return TRUE;
}

static void
build_pages (DemoMessages *self)
{
  if (self->scroller) {
    scroller_set_child (self->scroller, NULL);
    priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (self->refresh_view), NULL);
    g_clear_object (&self->scroller);
  }
  self->scroller = scroller_new (self->mouse_drag);
  scroller_set_child (self->scroller, self->pinned);
  priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (self->refresh_view), self->scroller);
  demo_large_title_set_scroller (self->large_title, self->scroller);
}

void
demo_messages_set_mouse_drag (DemoMessages *self,
                              gboolean      mouse_drag)
{
  if (self->scroller && self->mouse_drag == mouse_drag)
    return;
  self->mouse_drag = mouse_drag;
  priel_refresh_view_set_allow_mouse_drag (PRIEL_REFRESH_VIEW (self->refresh_view), mouse_drag);
  build_pages (self);
}

static void
demo_messages_init (DemoMessages *self)
{
  static const GActionEntry entries[] = {
    { .name = "undo", .activate = undo_cb },
  };
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkListItemFactory *headers = gtk_signal_list_item_factory_new ();
  GtkSorter          *sorter = GTK_SORTER (gtk_custom_sorter_new (compare_rank, NULL, NULL));
  GtkSorter          *section_sorter = GTK_SORTER (gtk_custom_sorter_new (compare_bucket, NULL, NULL));
  GtkSortListModel   *sorted;
  GtkFilterListModel *filtered;
  GtkWidget          *toolbar, *header, *window_title, *bin;
  AdwBreakpoint      *breakpoint;
  GtkEventController *keys;
  GValue              value = G_VALUE_INIT;

  self->archived = g_ptr_array_new_with_free_func (g_object_unref);
  self->actions = g_simple_action_group_new ();
  g_action_map_add_action_entries (G_ACTION_MAP (self->actions), entries, G_N_ELEMENTS (entries), self);
  g_simple_action_set_enabled (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self->actions), "undo")), FALSE);
  gtk_widget_insert_action_group (GTK_WIDGET (self), "messages", G_ACTION_GROUP (self->actions));

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Messages"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "messages");

  self->store = g_list_store_new (DEMO_TYPE_CHAT);
  for (guint i = 0; i < G_N_ELEMENTS (chat_rows); i++) {
    g_autoptr (DemoChat) chat = chat_new (i);

    g_list_store_append (self->store, chat);
  }
  self->filter = GTK_FILTER (gtk_custom_filter_new (folder_filter_cb, self, NULL));
  filtered = gtk_filter_list_model_new (g_object_ref (G_LIST_MODEL (self->store)), g_object_ref (self->filter));
  sorted = gtk_sort_list_model_new (G_LIST_MODEL (filtered), sorter);
  gtk_sort_list_model_set_section_sorter (sorted, section_sorter);
  g_object_unref (section_sorter);
  self->selection = gtk_multi_selection_new (G_LIST_MODEL (sorted));

  g_signal_connect (factory, "setup", G_CALLBACK (setup_cb), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_cb), NULL);
  g_signal_connect (factory, "unbind", G_CALLBACK (unbind_cb), NULL);
  g_signal_connect (headers, "setup", G_CALLBACK (header_setup_cb), NULL);
  g_signal_connect (headers, "bind", G_CALLBACK (header_bind_cb), self);
  g_signal_connect (headers, "unbind", G_CALLBACK (header_unbind_cb), self);
  self->list = g_object_ref_sink (gtk_list_view_new (GTK_SELECTION_MODEL (g_object_ref (self->selection)), factory));
  gtk_list_view_set_single_click_activate (GTK_LIST_VIEW (self->list), TRUE);
  gtk_list_view_set_header_factory (GTK_LIST_VIEW (self->list), headers);
  g_object_unref (headers);
  gtk_widget_add_css_class (self->list, "chat-list");
  g_signal_connect (self->list, "activate", G_CALLBACK (list_activate_cb), self);
  self->pinned = g_object_ref_sink (priel_pinned_header_new ());
  priel_pinned_header_set_child (PRIEL_PINNED_HEADER (self->pinned), GTK_LIST_VIEW (self->list));

  self->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (self->gesture, self->list);
  priel_selection_gesture_set_key_capture_widget (self->gesture, GTK_WIDGET (self));
  g_signal_connect_swapped (self->gesture, "notify::active", G_CALLBACK (update_selection), self);
  g_signal_connect_swapped (self->gesture, "notify::n-selected", G_CALLBACK (update_selection), self);

  self->refresh_view = g_object_ref_sink (priel_refresh_view_new ());
  g_signal_connect_swapped (self->refresh_view, "refresh-requested", G_CALLBACK (refresh_requested_cb), self);
  g_signal_connect_swapped (self->refresh_view, "notify::refreshing", G_CALLBACK (refreshing_changed_cb), self);

  window_title = adw_window_title_new (_ ("Messages"), "");
  self->count = gtk_label_new (NULL);
  gtk_widget_add_css_class (self->count, "heading");
  self->title_stack = gtk_stack_new ();
  gtk_stack_set_transition_type (GTK_STACK (self->title_stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
  gtk_stack_add_named (GTK_STACK (self->title_stack), window_title, "title");
  gtk_stack_add_named (GTK_STACK (self->title_stack), self->count, "count");
  header = adw_header_bar_new ();
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), self->title_stack);
  self->cancel_button = gtk_button_new_with_mnemonic (_ ("_Cancel"));
  gtk_widget_set_visible (self->cancel_button, FALSE);
  g_signal_connect (self->cancel_button, "clicked", G_CALLBACK (cancel_selection_cb), self);
  adw_header_bar_pack_start (ADW_HEADER_BAR (header), self->cancel_button);
  self->toggle = gtk_toggle_button_new ();
  gtk_button_set_icon_name (GTK_BUTTON (self->toggle), "sidebar-show-symbolic");
  gtk_widget_set_tooltip_text (self->toggle, _ ("Toggle Sidebar"));
  gtk_accessible_update_property (GTK_ACCESSIBLE (self->toggle), GTK_ACCESSIBLE_PROPERTY_LABEL, _ ("Toggle Sidebar"), -1);
  adw_header_bar_pack_start (ADW_HEADER_BAR (header), self->toggle);
  self->archive_button = gtk_button_new_from_icon_name ("folder-symbolic");
  gtk_widget_set_tooltip_text (self->archive_button, _ ("Archive"));
  gtk_widget_set_visible (self->archive_button, FALSE);
  g_signal_connect (self->archive_button, "clicked", G_CALLBACK (archive_selection_cb), self);
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), self->archive_button);
  self->header = header;
  self->window_title = window_title;
  self->large_title = demo_large_title_new (window_title);
  demo_large_title_attach_header (self->large_title, header);
  demo_large_title_attach_list (self->large_title, self->list);

  self->overlay = ADW_TOAST_OVERLAY (adw_toast_overlay_new ());
  adw_toast_overlay_set_child (self->overlay, self->refresh_view);
  toolbar = adw_toolbar_view_new ();
  gtk_widget_add_css_class (toolbar, "view");
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), GTK_WIDGET (self->overlay));

  self->split = adw_overlay_split_view_new ();
  adw_overlay_split_view_set_collapsed (ADW_OVERLAY_SPLIT_VIEW (self->split), TRUE);
  adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (self->split), FALSE);
  adw_overlay_split_view_set_content (ADW_OVERLAY_SPLIT_VIEW (self->split), toolbar);
  adw_overlay_split_view_set_sidebar (ADW_OVERLAY_SPLIT_VIEW (self->split), sidebar_new (self));
  g_object_bind_property (self->split, "show-sidebar", self->toggle, "active",
                          G_BINDING_BIDIRECTIONAL | G_BINDING_SYNC_CREATE);

  bin = adw_breakpoint_bin_new ();
  /* The window's smallest size is 360 × 294; the bin sits in a page, so it asks for less. */
  gtk_widget_set_size_request (bin, 360, 200);
  adw_breakpoint_bin_set_child (ADW_BREAKPOINT_BIN (bin), self->split);
  breakpoint = adw_breakpoint_new (adw_breakpoint_condition_parse ("min-width: 600sp"));
  g_value_init (&value, G_TYPE_BOOLEAN);
  g_value_set_boolean (&value, FALSE);
  adw_breakpoint_add_setter (breakpoint, G_OBJECT (self->split), "collapsed", &value);
  g_value_unset (&value);
  adw_breakpoint_bin_add_breakpoint (ADW_BREAKPOINT_BIN (bin), breakpoint);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), bin);

  keys = gtk_shortcut_controller_new ();
  gtk_shortcut_controller_set_scope (GTK_SHORTCUT_CONTROLLER (keys), GTK_SHORTCUT_SCOPE_MANAGED);
  gtk_shortcut_controller_add_shortcut (GTK_SHORTCUT_CONTROLLER (keys),
                                        gtk_shortcut_new (gtk_keyval_trigger_new (GDK_KEY_F9, 0),
                                                          gtk_callback_action_new (toggle_sidebar_cb, NULL, NULL)));
  gtk_widget_add_controller (GTK_WIDGET (self), keys);

  update_selection (self);
  demo_messages_set_mouse_drag (self, FALSE);
}

static void
demo_messages_dispose (GObject *object)
{
  DemoMessages *self = DEMO_MESSAGES (object);

  /* The tracker belongs to the bar title and goes with it; a list header that unbinds later has none. */
  self->large_title = NULL;
  g_clear_handle_id (&self->refresh_timeout, g_source_remove);
  if (self->undo_toast)
    g_signal_handlers_disconnect_by_func (self->undo_toast, toast_dismissed_cb, self);
  self->undo_toast = NULL;
  if (self->chat_list)
    g_object_remove_weak_pointer (G_OBJECT (self->chat_list), (gpointer *) &self->chat_list);
  self->chat_list = NULL;
  if (self->gesture)
    g_signal_handlers_disconnect_by_data (self->gesture, self);
  g_clear_object (&self->gesture);
  if (self->scroller)
    scroller_set_child (self->scroller, NULL);
  g_clear_object (&self->scroller);
  g_clear_object (&self->pinned);
  g_clear_object (&self->list);
  g_clear_object (&self->refresh_view);
  g_clear_object (&self->selection);
  if (self->filter)
    gtk_custom_filter_set_filter_func (GTK_CUSTOM_FILTER (self->filter), NULL, NULL, NULL);
  g_clear_object (&self->filter);
  g_clear_object (&self->store);
  g_clear_object (&self->actions);
  g_clear_pointer (&self->archived, g_ptr_array_unref);

  G_OBJECT_CLASS (demo_messages_parent_class)->dispose (object);
}

static void
demo_messages_class_init (DemoMessagesClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = demo_messages_dispose;
}

DemoMessages *
demo_messages_new (void)
{
  return g_object_new (DEMO_TYPE_MESSAGES, NULL);
}

/* ---- states and the self-test ---- */

gboolean
demo_messages_state_known (const char *state)
{
  return g_strcmp0 (state, "rest") == 0 || g_strcmp0 (state, "chat") == 0;
}

void
demo_messages_apply_state (DemoMessages *self,
                           const char   *state)
{
  if (g_strcmp0 (state, "chat") == 0) {
    g_autoptr (DemoChat) chat = g_list_model_get_item (G_LIST_MODEL (self->selection), 0);

    open_chat (self, chat);
  }
}

void
demo_messages_get_parts (DemoMessages      *self,
                         DemoMessagesParts *parts)
{
  parts->scroller = self->scroller;
  parts->list = self->list;
  parts->vadjustment = scroller_vadjustment (self->scroller);
  parts->model = G_LIST_MODEL (self->selection);
  parts->gesture = self->gesture;
  parts->n_refreshes = self->n_refreshes;
  parts->header = self->header;
  parts->title_widget = self->window_title;
  parts->large_title = self->large_title;
  parts->split = self->split;
  parts->toggle = self->toggle;
  parts->sidebar_list = self->sidebar_list;
}

gboolean
demo_messages_get_chat (DemoMessages     *self,
                        DemoMessagesChat *out)
{
  Chat *chat;

  if (!self->chat_list)
    return FALSE;
  chat = list_chat (self->chat_list);
  out->list = self->chat_list;
  out->vadjustment = chat->adjustment;
  out->entry = chat->entry;
  out->model = G_LIST_MODEL (chat->chat->messages);
  out->ready = chat->settled;

  return TRUE;
}
