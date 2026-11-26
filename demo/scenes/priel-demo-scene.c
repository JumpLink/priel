/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-scene.h"

#include <glib/gi18n.h>
#include <math.h>
#include <priel.h>

#include "data/demo-data.h"
#include "demo-message-list.h"

struct _PrielDemoScene
{
  AdwBin parent_instance;

  GtkWidget         *sidebar_button;
  AdwWindowTitle    *window_title;
  GtkScrolledWindow *scroller;
  AdwToolbarView    *toolbar;
  GtkWidget         *header;

  GListStore    *store;
  GtkWidget     *list;
  GtkWidget     *refresh_view;
  guint          refresh_timeout;
  guint          arrived;
  GSimpleAction *refresh_action;
};

G_DEFINE_FINAL_TYPE (PrielDemoScene, priel_demo_scene, ADW_TYPE_BIN)

static void priel_demo_scene_dispose (GObject *object);

static void
priel_demo_scene_class_init (PrielDemoSceneClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = priel_demo_scene_dispose;

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/eu/jumplink/PrielDemo/scenes/priel-demo-scene.ui");
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, sidebar_button);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, window_title);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, scroller);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, toolbar);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, header);
}

static void
priel_demo_scene_dispose (GObject *object)
{
  PrielDemoScene *self = PRIEL_DEMO_SCENE (object);

  g_clear_handle_id (&self->refresh_timeout, g_source_remove);
  g_clear_object (&self->store);

  G_OBJECT_CLASS (priel_demo_scene_parent_class)->dispose (object);
}

static void
priel_demo_scene_init (PrielDemoScene *self)
{
  gtk_widget_init_template (GTK_WIDGET (self));

  self->store = demo_data_new_messages ();
  self->list = demo_message_list_new (G_LIST_MODEL (self->store), FALSE);
  gtk_scrolled_window_set_child (self->scroller, self->list);
}

/* Scene 6: the rows of the list sit in context bins. */
void
priel_demo_scene_add_context_menu (PrielDemoScene *self)
{
  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));

  self->list = demo_message_list_new_with_menu (G_LIST_MODEL (self->store));
  gtk_scrolled_window_set_child (self->scroller, self->list);
}

static GtkWidget *
find_bin (GtkWidget *widget)
{
  if (PRIEL_IS_CONTEXT_BIN (widget))
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_bin (child);

    if (found)
      return found;
  }
  return NULL;
}

static gboolean
open_row_menu_cb (gpointer data)
{
  PrielDemoScene *self = data;
  GtkWidget      *row = gtk_widget_get_first_child (self->list);
  GtkWidget      *bin;

  for (int i = 0; row && i < 3; i++)
    row = gtk_widget_get_next_sibling (row);
  bin = row ? find_bin (row) : NULL;
  if (bin)
    priel_context_bin_popup (PRIEL_CONTEXT_BIN (bin));
  g_object_unref (self);
  return G_SOURCE_REMOVE;
}

/* The state `menu-open` of scene 6: row 4's menu, a moment after the first frame. */
void
priel_demo_scene_open_row_menu (PrielDemoScene *self)
{
  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));

  g_timeout_add (800, open_row_menu_cb, g_object_ref (self));
}

GtkWidget *
priel_demo_scene_new (const char *title)
{
  PrielDemoScene *self = g_object_new (PRIEL_TYPE_DEMO_SCENE, NULL);

  adw_window_title_set_title (self->window_title, title);

  return GTK_WIDGET (self);
}

void
priel_demo_scene_set_sidebar_button_visible (PrielDemoScene *self,
                                             gboolean        visible)
{
  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));

  gtk_widget_set_visible (self->sidebar_button, visible);
}

void
priel_demo_scene_set_subtitle (PrielDemoScene *self,
                               const char     *subtitle)
{
  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));

  adw_window_title_set_subtitle (self->window_title, subtitle);
}

double
priel_demo_scene_get_scroll_value (PrielDemoScene *self)
{
  double value;

  g_return_val_if_fail (PRIEL_IS_DEMO_SCENE (self), NAN);

  value = gtk_adjustment_get_value (gtk_scrolled_window_get_vadjustment (self->scroller));

  /* The pull moves the list down by the gap, which is a negative scroll offset. */
  if (self->refresh_view) {
    graphene_point_t origin;

    if (gtk_widget_compute_point (GTK_WIDGET (self->scroller), self->refresh_view,
                                  &GRAPHENE_POINT_INIT (0, 0), &origin))
      value -= origin.y;
  }

  return value;
}

double
priel_demo_scene_take_release_velocity (PrielDemoScene *self)
{
  double *handed;
  double  value = NAN;

  g_return_val_if_fail (PRIEL_IS_DEMO_SCENE (self), NAN);

  if (!self->refresh_view)
    return NAN;
  handed = g_object_steal_data (G_OBJECT (self->refresh_view), "priel-release-velocity");
  if (handed)
    value = *handed;
  g_free (handed);
  return value;
}

static void
set_refreshing (PrielDemoScene *self,
                gboolean        refreshing)
{
  priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view), refreshing);
}

static gboolean
refresh_done_cb (gpointer data)
{
  PrielDemoScene *self = data;
  GtkWidget      *overlay;

  self->refresh_timeout = 0;

  if (self->arrived < demo_data_n_waiting ()) {
    g_autoptr (DemoMessage) message = demo_data_new_waiting (self->arrived++);
    g_autofree char *text = g_strdup_printf (ngettext ("%d new message", "%d new messages", 1), 1);

    g_list_store_insert (self->store, 0, message);
    gtk_accessible_announce (GTK_ACCESSIBLE (self->list), text, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  } else if ((overlay = gtk_widget_get_ancestor (GTK_WIDGET (self), ADW_TYPE_TOAST_OVERLAY))) {
    adw_toast_overlay_add_toast (ADW_TOAST_OVERLAY (overlay), adw_toast_new (_ ("No new messages")));
  }

  set_refreshing (self, FALSE);
  return G_SOURCE_REMOVE;
}

/* The wait is a time the person waits for, so reduced motion does not shorten it. */
static void
start_refresh (PrielDemoScene *self)
{
  if (self->refresh_timeout)
    return;
  self->refresh_timeout = g_timeout_add (1000, refresh_done_cb, self);
}

static void
refreshing_changed_cb (PrielDemoScene *self)
{
  if (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view)))
    start_refresh (self);
}

static void
refresh_activate_cb (GSimpleAction *action G_GNUC_UNUSED,
                     GVariant *parameter   G_GNUC_UNUSED,
                     gpointer              data)
{
  PrielDemoScene *self = data;

  if (!priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->refresh_view)))
    set_refreshing (self, TRUE);
}

static void
scene_mapped_cb (PrielDemoScene   *self,
                 GParamSpec *pspec G_GNUC_UNUSED)
{
  g_simple_action_set_enabled (self->refresh_action, gtk_widget_get_mapped (GTK_WIDGET (self)));
}

void
priel_demo_scene_add_refresh (PrielDemoScene *self)
{
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();
  g_autoptr (GSimpleAction) action = g_simple_action_new ("refresh", NULL);
  GtkEventController *shortcuts = gtk_shortcut_controller_new ();
  GtkWidget          *button = gtk_button_new_from_icon_name ("view-refresh-symbolic");

  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));
  g_return_if_fail (!self->refresh_view);

  self->refresh_view = priel_refresh_view_new ();
  g_object_ref (self->scroller);
  adw_toolbar_view_set_content (self->toolbar, NULL);
  priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (self->refresh_view), GTK_WIDGET (self->scroller));
  g_object_unref (self->scroller);
  adw_toolbar_view_set_content (self->toolbar, self->refresh_view);
  g_signal_connect_swapped (self->refresh_view, "refresh-requested", G_CALLBACK (start_refresh), self);
  g_signal_connect_swapped (self->refresh_view, "notify::refreshing", G_CALLBACK (refreshing_changed_cb), self);

  g_signal_connect (action, "activate", G_CALLBACK (refresh_activate_cb), self);
  g_simple_action_set_enabled (action, FALSE);
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (action));
  self->refresh_action = action;
  gtk_widget_insert_action_group (GTK_WIDGET (self), "scene", G_ACTION_GROUP (group));
  g_signal_connect (self, "notify::mapped", G_CALLBACK (scene_mapped_cb), NULL);

  gtk_shortcut_controller_set_scope (GTK_SHORTCUT_CONTROLLER (shortcuts), GTK_SHORTCUT_SCOPE_MANAGED);
  gtk_shortcut_controller_add_shortcut (GTK_SHORTCUT_CONTROLLER (shortcuts),
                                        gtk_shortcut_new (gtk_keyval_trigger_new (GDK_KEY_r, GDK_CONTROL_MASK),
                                                          gtk_named_action_new ("scene.refresh")));
  gtk_shortcut_controller_add_shortcut (GTK_SHORTCUT_CONTROLLER (shortcuts),
                                        gtk_shortcut_new (gtk_keyval_trigger_new (GDK_KEY_F5, 0),
                                                          gtk_named_action_new ("scene.refresh")));
  gtk_widget_add_controller (GTK_WIDGET (self), shortcuts);

  gtk_widget_set_tooltip_text (button, _ ("Refresh"));
  gtk_actionable_set_action_name (GTK_ACTIONABLE (button), "scene.refresh");
  adw_header_bar_pack_end (ADW_HEADER_BAR (self->header), button);
}

void
priel_demo_scene_set_refresh_state (PrielDemoScene *self,
                                    const char     *state)
{
  g_return_if_fail (PRIEL_IS_DEMO_SCENE (self));
  g_return_if_fail (self->refresh_view);

  if (g_strcmp0 (state, "refreshing") == 0) {
    set_refreshing (self, TRUE);
    /* Held: the timer never runs out. */
    g_clear_handle_id (&self->refresh_timeout, g_source_remove);
    g_signal_handlers_disconnect_by_func (self->refresh_view, refreshing_changed_cb, self);
  } else if (g_strcmp0 (state, "refreshed") == 0) {
    start_refresh (self);
    g_clear_handle_id (&self->refresh_timeout, g_source_remove);
    refresh_done_cb (self);
  }
}
