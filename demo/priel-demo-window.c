/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-window.h"

#include "data/demo-data.h"
#include "apps/demo-messages.h"
#include "demo-apps.h"
#include "demo-contacts.h"
#include "demo-home.h"
#include "demo-message-list.h"
#include "priel-probe.h"
#include "priel-demo-states.h"

#include <glib/gi18n.h>
#include <math.h>
#include <priel.h>

#include "priel-scroll-view-private.h"
#include "spongy-gtk.h"

typedef struct
{
  DemoMessage *message;
  guint        position;
} Deleted;

struct _PrielDemoWindow
{
  AdwApplicationWindow parent_instance;

  AdwNavigationView   *nav;
  AdwNavigationPage   *root_page;
  AdwBottomSheet      *sheet;
  AdwToastOverlay     *toast_overlay;
  AdwBin              *body;
  AdwWindowTitle      *window_title;
  GtkWidget           *refresh_button;
  AdwPreferencesGroup *priel_group;
  GtkWidget           *try_swipe;
  GtkWidget           *try_pull;
  GtkWidget           *try_press;

  PrielDemoSwitches switches;

  DemoHome   *home;
  GHashTable *apps;
  gboolean    catalogue;

  GListStore *store;
  GtkWidget  *list;
  GtkWidget  *scroller;
  GtkWidget  *empty_page;
  GtkWidget  *refresh_view;
  guint       refresh_timeout;
  guint       arrived;

  GSimpleAction *refresh_action;
  GSimpleAction *undo_action;
  AdwToast      *undo_toast;
  GArray        *deleted;

  AdwWindowTitle *message_title;

  PrielProbe *probe;
  char       *recording_path;
  gboolean    quit_after_replay;
};

G_DEFINE_FINAL_TYPE (PrielDemoWindow, priel_demo_window, ADW_TYPE_APPLICATION_WINDOW)

/* ---- presets and states ---- */

static const struct
{
  gboolean swipe, pull, context, long_list, scroll;
} presets[] = {
  { TRUE, TRUE, TRUE, TRUE, TRUE },      /* 0 home */
  { FALSE, FALSE, FALSE, TRUE, FALSE },  /* 1 long-list */
  { TRUE, FALSE, TRUE, FALSE, FALSE },   /* 2 swipe-actions */
  { FALSE, TRUE, FALSE, FALSE, FALSE },  /* 3 pull-to-refresh */
  { FALSE, FALSE, FALSE, FALSE, FALSE }, /* 4 back-swipe */
  { FALSE, FALSE, FALSE, FALSE, FALSE }, /* 5 bottom-sheet */
  { FALSE, FALSE, TRUE, FALSE, FALSE },  /* 6 context-menu */
};

typedef enum {
  NEEDS_NOTHING,
  NEEDS_LONG_LIST,
  NEEDS_PULL,
  NEEDS_CONTEXT,
  NEEDS_SWIPE,
} Needs;

/* The states of docs/design/demo.md. The ones that hold a widget at a distance are set by
 * priel-demo-states.c through the library's private seam. */
static const struct
{
  const char *name;
  Needs       needs;
} states[] = {
  { "rest", NEEDS_NOTHING },
  { "scrolled", NEEDS_LONG_LIST },
  { "end-below", NEEDS_SWIPE },
  { "end-armed", NEEDS_SWIPE },
  { "start-armed", NEEDS_SWIPE },
  { "pulling", NEEDS_PULL },
  { "armed", NEEDS_PULL },
  { "deleted", NEEDS_NOTHING },
  { "empty", NEEDS_NOTHING },
  { "refreshing", NEEDS_PULL },
  { "refreshed", NEEDS_PULL },
  { "pushed", NEEDS_NOTHING },
  { "open", NEEDS_NOTHING },
  { "menu-open", NEEDS_CONTEXT },
  { "preferences", NEEDS_NOTHING },
};

gboolean
priel_demo_preset (int                n,
                   PrielDemoSwitches *switches)
{
  if (n < 0 || n >= (int) G_N_ELEMENTS (presets))
    return FALSE;

  *switches = (PrielDemoSwitches){ presets[n].swipe, presets[n].pull, presets[n].context,
                                   presets[n].long_list, FALSE, presets[n].scroll, FALSE, FALSE, FALSE };

  return TRUE;
}

gboolean
priel_demo_state_known (const char *state)
{
  for (guint i = 0; i < G_N_ELEMENTS (states); i++) {
    if (g_strcmp0 (states[i].name, state) == 0)
      return TRUE;
  }

  return FALSE;
}

gboolean
priel_demo_state_possible (int         preset,
                           const char *state)
{
  PrielDemoSwitches sw;

  if (!priel_demo_preset (preset, &sw))
    return FALSE;
  if (!state)
    return TRUE;

  for (guint i = 0; i < G_N_ELEMENTS (states); i++) {
    if (g_strcmp0 (states[i].name, state) != 0)
      continue;
    switch (states[i].needs) {
    case NEEDS_LONG_LIST:
      return sw.long_list;
    case NEEDS_PULL:
      return sw.pull;
    case NEEDS_CONTEXT:
      return sw.context;
    case NEEDS_SWIPE:
      return sw.swipe;
    default:
      return TRUE;
    }
  }

  return FALSE;
}

/* ---- scrolling ---- */

typedef struct
{
  GtkAdjustment *adjustment;
  GtkWidget     *list;
  double         value;
  int            row;
  guint          frames;
} Scroll;

/* A list that was just built has no height yet, so the position is set once it has. */
static gboolean
scroll_tick (GtkWidget *widget    G_GNUC_UNUSED,
             GdkFrameClock *clock G_GNUC_UNUSED,
             gpointer             data)
{
  Scroll *scroll = data;
  double  value = scroll->value;

  if (scroll->row >= 0) {
    GtkWidget *first = gtk_widget_get_first_child (scroll->list);
    int        height = first ? gtk_widget_get_height (first) : 0;

    if (height == 0)
      return ++scroll->frames < 120 ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;
    value = scroll->row * height;
  }

  gtk_adjustment_set_value (scroll->adjustment, value);
  if (gtk_adjustment_get_value (scroll->adjustment) + 1 >= value || ++scroll->frames >= 120)
    return G_SOURCE_REMOVE;

  return G_SOURCE_CONTINUE;
}

static void
scroll_free (gpointer data)
{
  Scroll *scroll = data;

  g_object_unref (scroll->adjustment);
  g_free (scroll);
}

PrielDemoEngine
priel_demo_switches_get_engine (const PrielDemoSwitches *switches)
{
  if (switches->scroll_view)
    return PRIEL_DEMO_ENGINE_PRIEL;

  return switches->spongy ? PRIEL_DEMO_ENGINE_SPONGY : PRIEL_DEMO_ENGINE_GTK;
}

void
priel_demo_switches_set_engine (PrielDemoSwitches *switches,
                                PrielDemoEngine    engine)
{
  switches->scroll_view = engine == PRIEL_DEMO_ENGINE_PRIEL;
  switches->spongy = engine == PRIEL_DEMO_ENGINE_SPONGY;
}

static const char *const engine_names[] = { "priel", "spongy", "gtk" };

gboolean
priel_demo_engine_from_name (const char      *name,
                             PrielDemoEngine *engine)
{
  for (guint i = 0; name && i < G_N_ELEMENTS (engine_names); i++) {
    if (g_str_equal (name, engine_names[i])) {
      *engine = i;
      return TRUE;
    }
  }

  return FALSE;
}

const char *
priel_demo_engine_name (PrielDemoEngine engine)
{
  return engine_names[engine];
}

static GtkAdjustment *
vadjustment_of (GtkWidget *scroller)
{
  if (PRIEL_IS_SCROLL_VIEW (scroller))
    return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller));
  if (SPONGY_IS_SCROLL_VIEW (scroller))
    return spongy_scroll_view_get_vadjustment (SPONGY_SCROLL_VIEW (scroller));
  if (GTK_IS_SCROLLED_WINDOW (scroller))
    return gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (scroller));

  return NULL;
}

static GtkAdjustment *
scroller_vadjustment (PrielDemoWindow *self)
{
  return vadjustment_of (self->scroller);
}

static void
scroller_set_child (GtkWidget *scroller,
                    GtkWidget *child)
{
  if (PRIEL_IS_SCROLL_VIEW (scroller))
    priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroller), child);
  else if (SPONGY_IS_SCROLL_VIEW (scroller))
    spongy_scroll_view_set_child (SPONGY_SCROLL_VIEW (scroller), child);
  else
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scroller), child);
}

/* The list's scroller from the switches: a PrielScrollView, libspongy's SpongyScrollView, or the
 * stock window P31 compares. */
static void
make_scroller (PrielDemoWindow *self)
{
  if (self->scroller) {
    scroller_set_child (self->scroller, NULL);
    g_clear_object (&self->scroller);
  }

  switch (priel_demo_switches_get_engine (&self->switches)) {
  case PRIEL_DEMO_ENGINE_PRIEL:
    self->scroller = g_object_ref_sink (priel_scroll_view_new ());
    priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (self->scroller), GTK_POLICY_NEVER);
    priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (self->scroller), GTK_POLICY_AUTOMATIC);
    priel_scroll_view_set_allow_mouse_drag (PRIEL_SCROLL_VIEW (self->scroller), self->switches.mouse_drag);
    break;
  case PRIEL_DEMO_ENGINE_SPONGY:
    self->scroller = g_object_ref_sink (spongy_scroll_view_new ());
    break;
  case PRIEL_DEMO_ENGINE_GTK:
  default:
    self->scroller = g_object_ref_sink (gtk_scrolled_window_new ());
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (self->scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    break;
  }
  gtk_widget_set_vexpand (self->scroller, TRUE);
  if (self->probe)
    priel_probe_set_label (self->probe, priel_demo_engine_name (priel_demo_switches_get_engine (&self->switches)));
}

static void
scroll_later (PrielDemoWindow *self,
              double           value,
              int              row)
{
  Scroll *scroll = g_new0 (Scroll, 1);

  scroll->adjustment = g_object_ref (scroller_vadjustment (self));
  scroll->list = self->list;
  scroll->value = value;
  scroll->row = row;
  gtk_widget_add_tick_callback (self->scroller, scroll_tick, scroll, scroll_free);
}

/* ---- the list ---- */

static void
set_body (PrielDemoWindow *self)
{
  gboolean   empty = g_list_model_get_n_items (G_LIST_MODEL (self->store)) == 0;
  GtkWidget *want = empty ? self->empty_page : self->scroller;

  if (self->refresh_view) {
    if (priel_refresh_view_get_child (PRIEL_REFRESH_VIEW (self->refresh_view)) != want)
      priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (self->refresh_view), want);
  } else if (adw_bin_get_child (self->body) != want) {
    adw_bin_set_child (self->body, want);
  }
}

static void
restore_cb (PrielDemoWindow *self)
{
  g_autoptr (GListStore) fresh = demo_data_new_messages ();
  guint n = g_list_model_get_n_items (G_LIST_MODEL (fresh));

  for (guint i = 0; i < n; i++) {
    g_autoptr (GObject) item = g_list_model_get_item (G_LIST_MODEL (fresh), i);

    g_list_store_append (self->store, item);
  }
}

static void
store_changed_cb (PrielDemoWindow *self)
{
  set_body (self);
}

static void
list_activate_cb (GtkListView *list G_GNUC_UNUSED,
                  guint             position,
                  PrielDemoWindow  *self);

static void
refresh_started_cb (PrielDemoWindow *self);
static void
refreshing_changed_cb (PrielDemoWindow *self);

static void
update_sheet (PrielDemoWindow *self)
{
  gtk_widget_set_visible (self->try_swipe, self->switches.swipe);
  gtk_widget_set_visible (self->try_pull, self->switches.pull);
  gtk_widget_set_visible (self->try_press, self->switches.context);
  gtk_widget_set_visible (GTK_WIDGET (self->priel_group),
                          self->switches.swipe || self->switches.pull || self->switches.context);
  gtk_widget_set_visible (self->refresh_button, self->switches.pull);
  g_simple_action_set_enabled (self->refresh_action, self->switches.pull);
}

/* Builds the list from the switches. The store, its messages and the scroll position stay. */
static void
rebuild (PrielDemoWindow *self)
{
  GtkAdjustment *adjustment = scroller_vadjustment (self);
  double         value = gtk_adjustment_get_value (adjustment);
  GtkWidget     *clamp;

  if (!self->switches.pull)
    g_clear_handle_id (&self->refresh_timeout, g_source_remove);

  /* Take the scroller out of whatever holds it before anything new does. */
  if (self->refresh_view)
    priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (self->refresh_view), NULL);
  adw_bin_set_child (self->body, NULL);
  self->refresh_view = NULL;
  make_scroller (self);

  self->list = demo_message_list_new (G_LIST_MODEL (self->store), self->switches.swipe,
                                      self->switches.context, self->switches.mouse_drag);
  g_signal_connect (self->list, "activate", G_CALLBACK (list_activate_cb), self);
  clamp = adw_clamp_scrollable_new ();
  adw_clamp_scrollable_set_child (ADW_CLAMP_SCROLLABLE (clamp), self->list);
  scroller_set_child (self->scroller, clamp);

  if (self->switches.pull) {
    self->refresh_view = priel_refresh_view_new ();
    priel_refresh_view_set_allow_mouse_drag (PRIEL_REFRESH_VIEW (self->refresh_view),
                                             self->switches.mouse_drag);
    g_signal_connect_swapped (self->refresh_view, "refresh-requested",
                              G_CALLBACK (refresh_started_cb), self);
    g_signal_connect_swapped (self->refresh_view, "notify::refreshing",
                              G_CALLBACK (refreshing_changed_cb), self);
    adw_bin_set_child (self->body, self->refresh_view);
  }

  set_body (self);
  update_sheet (self);
  if (value > 0)
    scroll_later (self, value, -1);
}

/* ---- refresh ---- */

static void
set_refreshing (PrielDemoWindow *self,
                gboolean         refreshing)
{
  if (self->refresh_view)
    priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view), refreshing);
}

static gboolean
refresh_done_cb (gpointer data)
{
  PrielDemoWindow *self = data;

  self->refresh_timeout = 0;

  if (self->arrived < demo_data_n_waiting ()) {
    g_autoptr (DemoMessage) message = demo_data_new_waiting (self->arrived++);
    g_autofree char *text = g_strdup_printf (ngettext ("%d new message", "%d new messages", 1), 1);

    g_list_store_insert (self->store, 0, message);
    gtk_accessible_announce (GTK_ACCESSIBLE (self->list), text, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  } else {
    adw_toast_overlay_add_toast (self->toast_overlay, adw_toast_new (_ ("No new messages")));
  }

  set_refreshing (self, FALSE);

  return G_SOURCE_REMOVE;
}

/* The wait is a time the person waits for, so reduced motion does not shorten it. */
static void
refresh_started_cb (PrielDemoWindow *self)
{
  if (self->refresh_timeout)
    return;
  self->refresh_timeout = g_timeout_add (1000, refresh_done_cb, self);
}

static void
refreshing_changed_cb (PrielDemoWindow *self)
{
  if (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view)))
    refresh_started_cb (self);
}

static void
refresh_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                     GVariant *parameter   G_GNUC_UNUSED,
                     gpointer              data)
{
  PrielDemoWindow *self = data;

  if (self->refresh_view &&
      !priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view)))
    set_refreshing (self, TRUE);
}

/* ---- delete and undo ---- */

static void
deleted_clear (gpointer data)
{
  Deleted *deleted = data;

  g_clear_object (&deleted->message);
}

static void
toast_dismissed_cb (AdwToast *toast  G_GNUC_UNUSED,
                    PrielDemoWindow *self)
{
  self->undo_toast = NULL;
  g_array_set_size (self->deleted, 0);
  g_simple_action_set_enabled (self->undo_action, FALSE);
}

static void
update_undo_toast (PrielDemoWindow *self)
{
  guint            n = self->deleted->len;
  g_autofree char *title = NULL;

  if (n == 1) {
    Deleted *deleted = &g_array_index (self->deleted, Deleted, 0);

    title = g_markup_printf_escaped (_ ("‘%s’ deleted"), demo_message_get_subject (deleted->message));
  } else {
    title = g_strdup_printf (ngettext ("%d message deleted", "%d messages deleted", n), n);
  }

  if (!self->undo_toast) {
    self->undo_toast = adw_toast_new (title);
    adw_toast_set_use_markup (self->undo_toast, TRUE);
    adw_toast_set_button_label (self->undo_toast, _ ("_Undo"));
    adw_toast_set_action_name (self->undo_toast, "win.undo");
    adw_toast_set_priority (self->undo_toast, ADW_TOAST_PRIORITY_HIGH);
    g_signal_connect (self->undo_toast, "dismissed", G_CALLBACK (toast_dismissed_cb), self);
    g_simple_action_set_enabled (self->undo_action, TRUE);
    adw_toast_overlay_add_toast (self->toast_overlay, self->undo_toast);
  } else {
    adw_toast_set_title (self->undo_toast, title);
  }
}

static void
delete_at (PrielDemoWindow *self,
           guint            position)
{
  g_autoptr (DemoMessage) message = g_list_model_get_item (G_LIST_MODEL (self->store), position);
  Deleted deleted;

  if (!message)
    return;

  deleted.message = g_object_ref (message);
  deleted.position = position;
  g_array_append_val (self->deleted, deleted);
  g_list_store_remove (self->store, position);
  update_undo_toast (self);
}

static void
delete_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                    GVariant             *parameter,
                    gpointer              data)
{
  delete_at (data, g_variant_get_uint32 (parameter));
}

static void
delete_focused_cb (GSimpleAction *action G_GNUC_UNUSED,
                   GVariant *parameter   G_GNUC_UNUSED,
                   gpointer              data)
{
  PrielDemoWindow *self = data;
  DemoMessage     *message = demo_message_list_get_focused (self->list);
  guint            position;

  if (message && g_list_store_find (self->store, message, &position))
    delete_at (self, position);
}

static void
undo_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                  GVariant *parameter   G_GNUC_UNUSED,
                  gpointer              data)
{
  PrielDemoWindow *self = data;
  AdwToast        *toast = self->undo_toast;

  if (!toast)
    return;
  for (guint i = self->deleted->len; i > 0; i--) {
    Deleted *deleted = &g_array_index (self->deleted, Deleted, i - 1);

    g_list_store_insert (self->store, MIN (deleted->position, g_list_model_get_n_items (G_LIST_MODEL (self->store))),
                         deleted->message);
  }
  g_array_set_size (self->deleted, 0);
  adw_toast_dismiss (toast);
}

static void
toast_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                   GVariant             *parameter,
                   gpointer              data)
{
  PrielDemoWindow *self = data;

  adw_toast_overlay_add_toast (self->toast_overlay, adw_toast_new (g_variant_get_string (parameter, NULL)));
}

/* ---- the message page ---- */

static void
message_title_gone (gpointer       data,
                    GObject *where G_GNUC_UNUSED)
{
  PrielDemoWindow *self = data;

  self->message_title = NULL;
}

static GtkWidget *
new_message_page (PrielDemoWindow *self,
                  DemoMessage     *message)
{
  GtkWidget *page, *toolbar, *header, *scrolled, *clamp, *box, *subject, *row, *avatar, *column, *sender,
      *time, *body;
  GtkWidget *title = GTK_WIDGET (adw_window_title_new (demo_message_get_sender (message), ""));

  toolbar = adw_toolbar_view_new ();
  gtk_widget_add_css_class (toolbar, "view");
  header = adw_header_bar_new ();
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), title);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 12);
  gtk_widget_set_margin_top (box, 24);
  gtk_widget_set_margin_bottom (box, 24);
  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);

  subject = gtk_label_new (demo_message_get_subject (message));
  gtk_widget_add_css_class (subject, "title-2");
  gtk_label_set_xalign (GTK_LABEL (subject), 0);
  gtk_label_set_wrap (GTK_LABEL (subject), TRUE);

  row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  avatar = adw_avatar_new (32, demo_message_get_sender (message), TRUE);
  column = gtk_box_new (GTK_ORIENTATION_VERTICAL, 3);
  gtk_widget_set_valign (column, GTK_ALIGN_CENTER);
  sender = gtk_label_new (demo_message_get_sender (message));
  gtk_widget_add_css_class (sender, "heading");
  gtk_label_set_xalign (GTK_LABEL (sender), 0);
  time = gtk_label_new (demo_message_get_time (message));
  gtk_widget_add_css_class (time, "caption");
  gtk_widget_add_css_class (time, "dimmed");
  gtk_widget_add_css_class (time, "numeric");
  gtk_label_set_xalign (GTK_LABEL (time), 0);
  gtk_box_append (GTK_BOX (column), sender);
  gtk_box_append (GTK_BOX (column), time);
  gtk_box_append (GTK_BOX (row), avatar);
  gtk_box_append (GTK_BOX (row), column);

  body = gtk_label_new (demo_message_get_preview (message));
  gtk_widget_add_css_class (body, "body");
  gtk_label_set_xalign (GTK_LABEL (body), 0);
  gtk_label_set_wrap (GTK_LABEL (body), TRUE);

  gtk_box_append (GTK_BOX (box), subject);
  gtk_box_append (GTK_BOX (box), row);
  gtk_box_append (GTK_BOX (box), body);

  clamp = adw_clamp_new ();
  adw_clamp_set_child (ADW_CLAMP (clamp), box);
  scrolled = priel_scroll_view_new ();
  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scrolled), GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (scrolled), GTK_POLICY_AUTOMATIC);
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scrolled), clamp);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), scrolled);

  page = GTK_WIDGET (adw_navigation_page_new (toolbar, demo_message_get_sender (message)));

  self->message_title = ADW_WINDOW_TITLE (title);
  g_object_weak_ref (G_OBJECT (title), message_title_gone, self);
  if (priel_probe_is_recording (self->probe))
    adw_window_title_set_subtitle (self->message_title, _ ("Recording"));

  return page;
}

static void
open_message (PrielDemoWindow *self,
              guint            position)
{
  g_autoptr (DemoMessage) message = g_list_model_get_item (G_LIST_MODEL (self->store), position);

  if (!message)
    return;
  demo_message_set_unread (message, FALSE);
  adw_navigation_view_push (self->nav, ADW_NAVIGATION_PAGE (new_message_page (self, message)));
}

static void
list_activate_cb (GtkListView *list G_GNUC_UNUSED,
                  guint             position,
                  PrielDemoWindow  *self)
{
  open_message (self, position);
}

/* ---- probe ---- */

static void
swipe_content_x (GtkWidget *widget,
                 double    *best)
{
  if (PRIEL_IS_SWIPE_BIN (widget)) {
    GtkWidget       *content = priel_swipe_bin_get_child (PRIEL_SWIPE_BIN (widget));
    graphene_point_t origin;

    if (content && gtk_widget_compute_point (content, widget, &GRAPHENE_POINT_INIT (0, 0), &origin) &&
        fabs (origin.x) > fabs (*best))
      *best = origin.x;
    return;
  }
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child))
    swipe_content_x (child, best);
}

static GtkWidget *
swipe_find_data (GtkWidget  *widget,
                 const char *key)
{
  if (PRIEL_IS_SWIPE_BIN (widget))
    return g_object_get_data (G_OBJECT (widget), key) ? widget : NULL;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = swipe_find_data (child, key);

    if (found)
      return found;
  }
  return NULL;
}

static double
steal_double (GObject    *object,
              const char *key)
{
  double *handed = object ? g_object_steal_data (object, key) : NULL;
  double  value = handed ? *handed : NAN;

  g_free (handed);

  return value;
}

static gboolean
is_engine_scroller (GtkWidget      *widget,
                    PrielDemoEngine engine)
{
  switch (engine) {
  case PRIEL_DEMO_ENGINE_PRIEL:
    return PRIEL_IS_SCROLL_VIEW (widget);
  case PRIEL_DEMO_ENGINE_SPONGY:
    return SPONGY_IS_SCROLL_VIEW (widget);
  case PRIEL_DEMO_ENGINE_GTK:
  default:
    return GTK_IS_SCROLLED_WINDOW (widget);
  }
}

/* The outermost mapped scroller of a subtree: the engine's own, or any scroller at all. */
static GtkWidget *
find_scroller (GtkWidget      *widget,
               PrielDemoEngine engine,
               gboolean        engine_only)
{
  if (!gtk_widget_get_mapped (widget))
    return NULL;
  if (engine_only ? is_engine_scroller (widget, engine) : vadjustment_of (widget) != NULL)
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_scroller (child, engine, engine_only);

    if (found)
      return found;
  }

  return NULL;
}

/* What the probe measures sits under the page the navigation view shows, which is an app of the
 * suite as often as the catalogue. */
static GtkWidget *
probe_page (PrielDemoWindow *self)
{
  AdwNavigationPage *page = self->nav ? adw_navigation_view_get_visible_page (self->nav) : NULL;

  return page ? GTK_WIDGET (page) : NULL;
}

/* The scroller the probe measures: the one on screen. The catalogue's scroller is unmapped and
 * resting at 0 while an app is up, so reading it recorded `value = 0` for every frame of every
 * recording made in an app (P75). */
static GtkWidget *
probe_scroller (PrielDemoWindow *self)
{
  PrielDemoEngine engine = priel_demo_switches_get_engine (&self->switches);
  GtkWidget      *page = probe_page (self);
  GtkWidget      *scroller = NULL;

  if (page) {
    scroller = find_scroller (page, engine, TRUE);
    if (!scroller)
      scroller = find_scroller (page, engine, FALSE);
  }

  return scroller ? scroller : self->scroller;
}

/* Where the content of the row that moves furthest sits, against the finger as a scroll value does,
 * else the scroll offset. The pull moves the list down by the gap, a negative scroll offset. */
static double
probe_value_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  GtkWidget       *page = probe_page (self);
  GtkWidget       *scroller = probe_scroller (self);
  GtkAdjustment   *adjustment = vadjustment_of (scroller);
  GtkWidget       *refresh;
  double           value, x = 0;

  if (self->switches.swipe) {
    swipe_content_x (page ? page : self->list, &x);
    if (x != 0)
      return -x;
  }
  if (!adjustment)
    return NAN;

  value = gtk_adjustment_get_value (adjustment);
  refresh = gtk_widget_get_ancestor (scroller, PRIEL_TYPE_REFRESH_VIEW);
  if (refresh) {
    graphene_point_t origin;

    if (gtk_widget_compute_point (scroller, refresh, &GRAPHENE_POINT_INIT (0, 0), &origin))
      value -= origin.y;
  }
  if (PRIEL_IS_SCROLL_VIEW (scroller)) {
    graphene_point_t origin;

    /* The pane's translation counts as movement, so a band or a bounce shows in the trace. */
    if (gtk_widget_compute_point (priel_scroll_view_get_window (PRIEL_SCROLL_VIEW (scroller)),
                                  scroller, &GRAPHENE_POINT_INIT (0, 0), &origin))
      value -= origin.y;
  }

  return value;
}

static double
probe_release_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  GtkWidget       *page = probe_page (self);
  GtkWidget       *scroller = probe_scroller (self);
  GtkWidget       *refresh = scroller ? gtk_widget_get_ancestor (scroller, PRIEL_TYPE_REFRESH_VIEW) : NULL;
  double           value = NAN;

  if (refresh)
    value = steal_double (G_OBJECT (refresh), "priel-release-velocity");
  if (isnan (value) && PRIEL_IS_SCROLL_VIEW (scroller))
    value = steal_double (G_OBJECT (scroller), "priel-release-velocity");
  if (isnan (value)) {
    GtkWidget *bin = swipe_find_data (page ? page : self->list, "priel-release-velocity");

    value = steal_double (G_OBJECT (bin), "priel-release-velocity");
  }

  return value;
}

static double
probe_claim_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  GtkWidget       *page = probe_page (self);
  GtkWidget       *bin = swipe_find_data (page ? page : self->list, "priel-claim-jump");

  return steal_double (G_OBJECT (bin), "priel-claim-jump");
}

static void
set_recording_subtitle (PrielDemoWindow *self,
                        gboolean         on)
{
  const char *text = on ? _ ("Recording") : "";

  adw_window_title_set_subtitle (self->window_title, text);
  if (self->message_title)
    adw_window_title_set_subtitle (self->message_title, text);
}

gboolean
priel_demo_window_start_recording (PrielDemoWindow *self,
                                   const char      *path,
                                   GError         **error)
{
  if (!priel_probe_start (self->probe, path, error))
    return FALSE;
  g_free (self->recording_path);
  self->recording_path = g_strdup (path);
  g_simple_action_set_state (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "probe")),
                             g_variant_new_boolean (TRUE));
  set_recording_subtitle (self, TRUE);

  return TRUE;
}

gboolean
priel_demo_window_stop_recording (PrielDemoWindow *self,
                                  GError         **error)
{
  gboolean ok = priel_probe_stop (self->probe, error);

  g_simple_action_set_state (G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "probe")),
                             g_variant_new_boolean (FALSE));
  set_recording_subtitle (self, FALSE);

  return ok;
}

static void
show_recording_cb (GSimpleAction *action G_GNUC_UNUSED,
                   GVariant *parameter   G_GNUC_UNUSED,
                   gpointer              data)
{
  PrielDemoWindow *self = data;
  g_autoptr (GFile) file = NULL;
  g_autoptr (GtkFileLauncher) launcher = NULL;

  if (!self->recording_path)
    return;
  file = g_file_new_for_path (self->recording_path);
  launcher = gtk_file_launcher_new (file);
  gtk_file_launcher_open_containing_folder (launcher, GTK_WINDOW (self), NULL, NULL, NULL);
}

static void
probe_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                   GVariant *parameter   G_GNUC_UNUSED,
                   gpointer              data)
{
  PrielDemoWindow *self = data;
  g_autoptr (GError) error = NULL;

  if (!priel_probe_is_recording (self->probe)) {
    g_autoptr (GDateTime) now = g_date_time_new_now_local ();
    g_autofree char *stamp = g_date_time_format (now, "%Y%m%d-%H%M%S");
    g_autofree char *name = g_strdup_printf ("probe-%s-%s.csv", priel_demo_engine_name (priel_demo_switches_get_engine (&self->switches)), stamp);
    g_autofree char *path = g_build_filename (g_get_user_data_dir (), "recordings", name, NULL);

    if (!priel_demo_window_start_recording (self, path, &error))
      g_warning ("probe: %s", error->message);
  } else {
    if (!priel_demo_window_stop_recording (self, &error)) {
      g_warning ("probe: %s", error->message);
    } else {
      AdwToast *toast = adw_toast_new (_ ("Recording saved"));

      adw_toast_set_button_label (toast, _ ("Show in _Files"));
      adw_toast_set_action_name (toast, "win.show-recording");
      adw_toast_overlay_add_toast (self->toast_overlay, toast);
    }
  }
}

static void
replay_finish (PrielDemoWindow *self)
{
  g_autoptr (GError) error = NULL;

  if (priel_probe_is_recording (self->probe) && !priel_demo_window_stop_recording (self, &error))
    g_warning ("probe: %s", error->message);
  if (self->quit_after_replay)
    gtk_window_destroy (GTK_WINDOW (self));
  g_object_unref (self);
}

static gboolean
replay_tail_cb (gpointer data)
{
  replay_finish (data);

  return G_SOURCE_REMOVE;
}

/* A recording runs on for a tail after the last touch: a fling is measured up to two seconds after
 * its release (docs/design/scroll-view.md, "The device criterion"). */
static void
replay_done_cb (gpointer data)
{
  PrielDemoWindow *self = data;

  if (priel_probe_is_recording (self->probe))
    g_timeout_add (2500, replay_tail_cb, self);
  else
    replay_finish (self);
}

static gboolean
replay_start_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  g_autofree char *trace = g_object_steal_data (G_OBJECT (self), "replay-trace");
  g_autoptr (GError) error = NULL;

  if (!priel_probe_replay (trace, replay_done_cb, g_object_ref (self), &error)) {
    g_warning ("replay: %s", error->message);
    g_object_unref (self);
  }

  return G_SOURCE_REMOVE;
}

/* The injector needs the window mapped, so the replay starts a moment after
 * the first frame. Recording stops and the window closes when it is done. */
void
priel_demo_window_replay (PrielDemoWindow *self,
                          const char      *trace)
{
  g_object_set_data_full (G_OBJECT (self), "replay-trace", g_strdup (trace), g_free);
  self->quit_after_replay = TRUE;
  g_timeout_add (1000, replay_start_cb, self);
}

/* ---- preferences ---- */

typedef struct
{
  PrielDemoWindow *window;
  AdwSwitchRow    *swipe, *pull, *context, *long_list, *mouse_drag, *catalogue;
  AdwComboRow     *engine;
  AdwSwitchRow    *flywheel, *soft_edges;
  gboolean         loading;
} Preferences;

static void
preferences_changed_cb (GObject *row      G_GNUC_UNUSED,
                        GParamSpec *pspec G_GNUC_UNUSED,
                        Preferences      *prefs)
{
  PrielDemoSwitches sw;

  if (prefs->loading)
    return;
  sw.swipe = adw_switch_row_get_active (prefs->swipe);
  sw.pull = adw_switch_row_get_active (prefs->pull);
  sw.context = adw_switch_row_get_active (prefs->context);
  priel_demo_switches_set_engine (&sw, adw_combo_row_get_selected (prefs->engine));
  sw.no_flywheel = !adw_switch_row_get_active (prefs->flywheel);
  sw.soft_edges = adw_switch_row_get_active (prefs->soft_edges);
  sw.long_list = adw_switch_row_get_active (prefs->long_list);
  sw.mouse_drag = adw_switch_row_get_active (prefs->mouse_drag);
  priel_demo_window_set_switches (prefs->window, &sw);
}

static void
catalogue_changed_cb (AdwSwitchRow     *row,
                      GParamSpec *pspec G_GNUC_UNUSED,
                      Preferences      *prefs)
{
  if (!prefs->loading)
    priel_demo_window_set_catalogue (prefs->window, adw_switch_row_get_active (row));
}

static void
reduced_motion_cb (AdwSwitchRow     *row,
                   GParamSpec *pspec G_GNUC_UNUSED,
                   gpointer data     G_GNUC_UNUSED)
{
  g_object_set (gtk_settings_get_default (), "gtk-interface-reduced-motion",
                adw_switch_row_get_active (row) ? GTK_REDUCED_MOTION_REDUCE : GTK_REDUCED_MOTION_NO_PREFERENCE,
                NULL);
}

static AdwSwitchRow *
add_switch (AdwPreferencesGroup *group,
            const char          *title,
            const char          *subtitle,
            gboolean             active)
{
  GtkWidget *row = adw_switch_row_new ();

  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  if (subtitle)
    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), subtitle);
  adw_switch_row_set_active (ADW_SWITCH_ROW (row), active);
  adw_preferences_group_add (group, row);

  return ADW_SWITCH_ROW (row);
}

void
priel_demo_window_show_preferences (PrielDemoWindow *self)
{
  Preferences         *prefs = g_new0 (Preferences, 1);
  AdwDialog           *dialog = adw_preferences_dialog_new ();
  GtkWidget           *page = adw_preferences_page_new ();
  AdwPreferencesGroup *priel = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  AdwPreferencesGroup *conditions = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  AdwPreferencesGroup *catalogue = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  AdwSwitchRow        *reduced;
  GtkReducedMotion     motion;

  g_object_get (gtk_settings_get_default (), "gtk-interface-reduced-motion", &motion, NULL);

  adw_dialog_set_title (dialog, _ ("Preferences"));
  adw_preferences_group_set_description (priel, _ ("Switched off, a widget is taken out of the list. With all three off and the scroll engine on GTK, the list is GNOME’s widgets alone."));
  adw_preferences_group_set_title (conditions, _ ("Conditions"));

  prefs->window = self;
  prefs->loading = TRUE;
  prefs->swipe = add_switch (priel, _ ("Swipe Actions"), NULL, self->switches.swipe);
  prefs->pull = add_switch (priel, _ ("Pull to Refresh"), NULL, self->switches.pull);
  prefs->context = add_switch (priel, _ ("Context Menu"),
                               _ ("Also the pointer and keyboard path to the swipe actions"),
                               self->switches.context);
  prefs->engine = ADW_COMBO_ROW (adw_combo_row_new ());
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (prefs->engine), _ ("Scroll Engine"));
  adw_action_row_set_subtitle (ADW_ACTION_ROW (prefs->engine),
                               _ ("What scrolls the list: fling, wind-up and rubber band under a finger"));
  adw_combo_row_set_model (prefs->engine,
                           G_LIST_MODEL (gtk_string_list_new ((const char *const[]){
                               _ ("Priel"), _ ("Spongy (VibeOS)"), _ ("GTK"), NULL })));
  adw_combo_row_set_selected (prefs->engine, priel_demo_switches_get_engine (&self->switches));
  adw_preferences_group_add (priel, GTK_WIDGET (prefs->engine));
  prefs->flywheel = add_switch (priel, _ ("Add flings together"),
                                _ ("A flick on a list that is still coasting adds its speed to it (Priel engine)"),
                                !self->switches.no_flywheel);
  prefs->soft_edges = add_switch (priel, _ ("Softer list ends (libspongy)"),
                                  _ ("The resistance and the spring back at the end of a list as libspongy has them (Priel engine)"),
                                  self->switches.soft_edges);
  prefs->catalogue = add_switch (catalogue, _ ("Show the Block Catalogue"),
                                 _ ("The first demo: one list of messages with every block switchable"),
                                 self->catalogue);
  prefs->long_list = add_switch (conditions, _ ("Long List"), _ ("1,000 messages instead of twelve"),
                                 self->switches.long_list);
  prefs->mouse_drag = add_switch (conditions, _ ("Drag with Mouse"),
                                  _ ("Swipe rows, pull to refresh and drag the list with the mouse. Scrolling coasts in a simplified way; a touchscreen shows the real feel"),
                                  self->switches.mouse_drag);
  reduced = add_switch (conditions, _ ("Reduced Motion"), _ ("Follows the system until changed here"),
                        motion == GTK_REDUCED_MOTION_REDUCE);
  prefs->loading = FALSE;

  g_signal_connect (prefs->swipe, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->pull, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->context, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->engine, "notify::selected", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->flywheel, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->soft_edges, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->long_list, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->mouse_drag, "notify::active", G_CALLBACK (preferences_changed_cb), prefs);
  g_signal_connect (prefs->catalogue, "notify::active", G_CALLBACK (catalogue_changed_cb), prefs);
  g_signal_connect (reduced, "notify::active", G_CALLBACK (reduced_motion_cb), NULL);

  adw_preferences_page_add (ADW_PREFERENCES_PAGE (page), priel);
  adw_preferences_page_add (ADW_PREFERENCES_PAGE (page), conditions);
  adw_preferences_page_add (ADW_PREFERENCES_PAGE (page), catalogue);
  adw_preferences_dialog_add (ADW_PREFERENCES_DIALOG (dialog), ADW_PREFERENCES_PAGE (page));
  g_object_set_data_full (G_OBJECT (dialog), "prefs", prefs, g_free);
  adw_dialog_present (dialog, GTK_WIDGET (self));
}

/* ---- switches ---- */

GtkWidget *
priel_demo_window_get_scroller (PrielDemoWindow *self)
{
  return self->scroller;
}

GtkAdjustment *
priel_demo_window_get_vadjustment (PrielDemoWindow *self)
{
  return scroller_vadjustment (self);
}

guint
priel_demo_window_get_n_messages (PrielDemoWindow *self)
{
  return g_list_model_get_n_items (G_LIST_MODEL (self->store));
}

void
priel_demo_window_get_switches (PrielDemoWindow   *self,
                                PrielDemoSwitches *switches)
{
  *switches = self->switches;
}

void
priel_demo_window_set_switches (PrielDemoWindow         *self,
                                const PrielDemoSwitches *switches)
{
  gboolean          reload = self->switches.long_list != switches->long_list;
  PrielDemoSwitches rest = self->switches;

  if (!memcmp (&self->switches, switches, sizeof *switches))
    return;

  rest.no_flywheel = switches->no_flywheel;
  rest.soft_edges = switches->soft_edges;
  self->switches = *switches;
  priel_scroll_view_set_feel_defaults (!switches->no_flywheel, switches->soft_edges);
  if (!memcmp (&rest, switches, sizeof *switches))
    return;

  if (reload) {
    g_signal_handlers_disconnect_by_func (self->store, store_changed_cb, self);
    g_clear_object (&self->store);
    self->store = switches->long_list ? demo_data_new_long_messages () : demo_data_new_messages ();
    g_signal_connect_swapped (self->store, "items-changed", G_CALLBACK (store_changed_cb), self);
    if (self->undo_toast)
      adw_toast_dismiss (self->undo_toast);
    g_array_set_size (self->deleted, 0);
    self->arrived = 0;
    gtk_adjustment_set_value (scroller_vadjustment (self), 0);
  }

  rebuild (self);
  if (self->apps) {
    GHashTableIter iter;
    gpointer       id, page;

    g_hash_table_iter_init (&iter, self->apps);
    while (g_hash_table_iter_next (&iter, &id, &page))
      demo_apps_find (id)->set_engine (page, priel_demo_switches_get_engine (&self->switches),
                                       self->switches.mouse_drag);
  }
}

/* ---- states ---- */

static GtkWidget *
find_context_bin (GtkWidget *widget)
{
  if (PRIEL_IS_CONTEXT_BIN (widget))
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_context_bin (child);

    if (found)
      return found;
  }
  return NULL;
}

static gboolean
open_row_menu_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  GtkWidget       *row = gtk_widget_get_first_child (self->list);
  GtkWidget       *bin;

  for (int i = 0; row && i < 3; i++)
    row = gtk_widget_get_next_sibling (row);
  bin = row ? find_context_bin (row) : NULL;
  if (bin)
    priel_context_bin_popup (PRIEL_CONTEXT_BIN (bin));
  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static gboolean
preferences_idle_cb (gpointer data)
{
  PrielDemoWindow *self = data;

  priel_demo_window_show_preferences (self);
  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static void
apply_state (PrielDemoWindow *self,
             const char      *state)
{
  if (!state || g_strcmp0 (state, "rest") == 0)
    return;

  if (priel_demo_states_apply (GTK_WIDGET (self), state)) {
    /* held at a distance by the private seam */
  } else if (g_strcmp0 (state, "scrolled") == 0) {
    scroll_later (self, 0, 499);
  } else if (g_strcmp0 (state, "deleted") == 0) {
    delete_at (self, 3);
  } else if (g_strcmp0 (state, "empty") == 0) {
    g_list_store_remove_all (self->store);
  } else if (g_strcmp0 (state, "refreshing") == 0) {
    set_refreshing (self, TRUE);
    /* Held: the timer never runs out. */
    g_clear_handle_id (&self->refresh_timeout, g_source_remove);
    g_signal_handlers_disconnect_by_func (self->refresh_view, refreshing_changed_cb, self);
    g_signal_handlers_disconnect_by_func (self->refresh_view, refresh_started_cb, self);
  } else if (g_strcmp0 (state, "refreshed") == 0) {
    g_clear_handle_id (&self->refresh_timeout, g_source_remove);
    refresh_done_cb (self);
  } else if (g_strcmp0 (state, "pushed") == 0) {
    open_message (self, 3);
  } else if (g_strcmp0 (state, "open") == 0) {
    adw_bottom_sheet_set_open (self->sheet, TRUE);
  } else if (g_strcmp0 (state, "menu-open") == 0) {
    g_timeout_add (800, open_row_menu_cb, g_object_ref (self));
  } else if (g_strcmp0 (state, "preferences") == 0) {
    g_idle_add (preferences_idle_cb, g_object_ref (self));
  }
}

/* ---- the window ---- */

static void
priel_demo_window_dispose (GObject *object)
{
  PrielDemoWindow *self = PRIEL_DEMO_WINDOW (object);

  g_clear_handle_id (&self->refresh_timeout, g_source_remove);
  if (self->message_title)
    g_object_weak_unref (G_OBJECT (self->message_title), message_title_gone, self);
  self->message_title = NULL;
  if (self->store)
    g_signal_handlers_disconnect_by_func (self->store, store_changed_cb, self);
  if (self->undo_toast)
    g_signal_handlers_disconnect_by_func (self->undo_toast, toast_dismissed_cb, self);
  self->undo_toast = NULL;
  g_clear_object (&self->store);
  g_clear_object (&self->empty_page);
  g_clear_object (&self->home);
  g_clear_pointer (&self->apps, g_hash_table_unref);
  g_clear_object (&self->scroller);
  g_clear_pointer (&self->deleted, g_array_unref);
  g_clear_pointer (&self->probe, priel_probe_free);
  g_clear_pointer (&self->recording_path, g_free);

  G_OBJECT_CLASS (priel_demo_window_parent_class)->dispose (object);
}

static void
priel_demo_window_class_init (PrielDemoWindowClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = priel_demo_window_dispose;

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/eu/jumplink/PrielDemo/priel-demo-window.ui");
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, nav);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, root_page);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, sheet);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, toast_overlay);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, body);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, window_title);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, refresh_button);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, priel_group);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, try_swipe);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, try_pull);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, try_press);
}

static void
priel_demo_window_init (PrielDemoWindow *self)
{
  static const GActionEntry entries[] = {
    { .name = "probe", .state = "false", .activate = probe_activate_cb },
    { .name = "show-recording", .activate = show_recording_cb },
    { .name = "refresh", .activate = refresh_activate_cb },
    { .name = "delete", .parameter_type = "u", .activate = delete_activate_cb },
    { .name = "delete-focused", .activate = delete_focused_cb },
    { .name = "undo", .activate = undo_activate_cb },
    { .name = "toast", .parameter_type = "s", .activate = toast_activate_cb },
  };
  g_autoptr (GSimpleAction) things = NULL;
  g_autoptr (GtkWidget) button = NULL;

  gtk_widget_init_template (GTK_WIDGET (self));

  self->switches = (PrielDemoSwitches){ TRUE, TRUE, TRUE, TRUE, FALSE, TRUE, FALSE, FALSE, FALSE };
  self->apps = g_hash_table_new_full (g_str_hash, g_str_equal, NULL, g_object_unref);
  self->deleted = g_array_new (FALSE, TRUE, sizeof (Deleted));
  g_array_set_clear_func (self->deleted, deleted_clear);

  g_action_map_add_action_entries (G_ACTION_MAP (self), entries, G_N_ELEMENTS (entries), self);
  self->refresh_action = G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "refresh"));
  self->undo_action = G_SIMPLE_ACTION (g_action_map_lookup_action (G_ACTION_MAP (self), "undo"));
  g_simple_action_set_enabled (self->undo_action, FALSE);

  things = g_object_ref_sink (G_SIMPLE_ACTION (g_property_action_new ("things-to-try", self->sheet, "open")));
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (things));

  self->store = self->switches.long_list ? demo_data_new_long_messages () : demo_data_new_messages ();
  g_signal_connect_swapped (self->store, "items-changed", G_CALLBACK (store_changed_cb), self);

  make_scroller (self);

  button = g_object_ref_sink (gtk_button_new_with_label (_ ("Restore Messages")));
  gtk_widget_add_css_class (button, "pill");
  gtk_widget_set_halign (button, GTK_ALIGN_CENTER);
  g_signal_connect_swapped (button, "clicked", G_CALLBACK (restore_cb), self);
  self->empty_page = g_object_ref_sink (adw_status_page_new ());
  adw_status_page_set_icon_name (ADW_STATUS_PAGE (self->empty_page), "mail-read-symbolic");
  adw_status_page_set_title (ADW_STATUS_PAGE (self->empty_page), _ ("No Messages"));
  adw_status_page_set_child (ADW_STATUS_PAGE (self->empty_page), button);

  self->probe = priel_probe_new (GTK_WIDGET (self), probe_value_cb, self);
  priel_probe_set_release_func (self->probe, probe_release_cb, self);
  priel_probe_set_claim_func (self->probe, probe_claim_cb, self);
  priel_probe_set_label (self->probe, priel_demo_engine_name (priel_demo_switches_get_engine (&self->switches)));

  rebuild (self);
}

static void
home_activate_cb (const char *id,
                  gpointer    data)
{
  priel_demo_window_open_app (data, id);
}

/* The home page of the apps is the demo; the catalogue is the first version, all of its switches
 * and states, kept behind a preference. */
void
priel_demo_window_set_catalogue (PrielDemoWindow *self,
                                 gboolean         catalogue)
{
  AdwNavigationPage *page;

  if (self->catalogue == catalogue && (self->home || catalogue))
    return;
  self->catalogue = catalogue;

  if (!catalogue && !self->home)
    self->home = g_object_ref_sink (demo_home_new (home_activate_cb, self));
  page = catalogue ? self->root_page : ADW_NAVIGATION_PAGE (self->home);
  adw_navigation_view_replace (self->nav, &page, 1);
}

gboolean
priel_demo_window_get_catalogue (PrielDemoWindow *self)
{
  return self->catalogue;
}

GtkWidget *
priel_demo_window_open_app (PrielDemoWindow *self,
                            const char      *id)
{
  const DemoApp     *app = demo_apps_find (id);
  AdwNavigationPage *page;

  if (!app)
    return NULL;
  if (self->catalogue)
    priel_demo_window_set_catalogue (self, FALSE);
  page = g_hash_table_lookup (self->apps, app->id);
  if (!page) {
    page = g_object_ref_sink (app->create ());
    g_hash_table_insert (self->apps, (gpointer) app->id, page);
    app->set_engine (page, priel_demo_switches_get_engine (&self->switches), self->switches.mouse_drag);
  }
  if (!gtk_widget_get_parent (GTK_WIDGET (page)))
    adw_navigation_view_push (self->nav, page);

  return GTK_WIDGET (page);
}

PrielDemoWindow *
priel_demo_window_new_app (AdwApplication *app,
                           const char     *id,
                           const char     *state)
{
  PrielDemoWindow  *self = g_object_new (PRIEL_TYPE_DEMO_WINDOW, "application", app, NULL);
  PrielDemoSwitches sw;

  if (priel_demo_preset (0, &sw))
    priel_demo_window_set_switches (self, &sw);
  priel_demo_window_set_catalogue (self, FALSE);
  if (id) {
    GtkWidget *page = priel_demo_window_open_app (self, id);

    if (DEMO_IS_CONTACTS (page))
      demo_contacts_apply_state (DEMO_CONTACTS (page), state);
    else if (DEMO_IS_MESSAGES (page))
      demo_messages_apply_state (DEMO_MESSAGES (page), state);
  }

  return self;
}

GtkWidget *
priel_demo_window_get_contacts (PrielDemoWindow *self)
{
  return priel_demo_window_get_app (self, "contacts");
}

GtkWidget *
priel_demo_window_get_app (PrielDemoWindow *self,
                           const char      *id)
{
  return g_hash_table_lookup (self->apps, id);
}

PrielDemoWindow *
priel_demo_window_new (AdwApplication *app,
                       int             scene,
                       const char     *state)
{
  PrielDemoWindow  *self = g_object_new (PRIEL_TYPE_DEMO_WINDOW, "application", app, NULL);
  PrielDemoSwitches sw;

  self->catalogue = TRUE;
  if (priel_demo_preset (scene, &sw))
    priel_demo_window_set_switches (self, &sw);
  apply_state (self, state);

  return self;
}
