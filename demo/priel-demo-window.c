/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-window.h"

#include "scenes/priel-demo-scene.h"

#include <glib/gi18n.h>

typedef struct
{
  int         number;
  const char *name;
  const char *title;
  gboolean    starts_section;
} SceneInfo;

/* The sidebar's order, with the concept's scene numbers (docs/design/demo.md). */
static const SceneInfo scene_infos[] = {
  { 2, "swipe-actions", N_ ("Swipe Actions"), FALSE },
  { 3, "pull-to-refresh", N_ ("Pull to Refresh"), FALSE },
  { 6, "context-menu", N_ ("Context Menu"), FALSE },
  { 1, "long-list", N_ ("Long List"), TRUE },
  { 4, "back-swipe", N_ ("Back Swipe"), FALSE },
  { 5, "bottom-sheet", N_ ("Bottom Sheet"), FALSE },
};

struct _PrielDemoWindow
{
  AdwApplicationWindow parent_instance;

  AdwOverlaySplitView *split_view;
  AdwViewStack        *stack;

  GSimpleAction *toggle_sidebar;
  gboolean       show_sidebar_when_collapsed;
};

G_DEFINE_FINAL_TYPE (PrielDemoWindow, priel_demo_window, ADW_TYPE_APPLICATION_WINDOW)

static void
update_collapsed (PrielDemoWindow *self)
{
  gboolean    collapsed = adw_overlay_split_view_get_collapsed (self->split_view);
  GActionMap *map = G_ACTION_MAP (self);

  /* A navigation sidebar is not a utility pane: the toggle exists only while
   * the sidebar is an overlay. */
  if (collapsed)
    g_action_map_add_action (map, G_ACTION (self->toggle_sidebar));
  else
    g_action_map_remove_action (map, "toggle-sidebar");

  for (guint i = 0; i < G_N_ELEMENTS (scene_infos); i++) {
    GtkWidget *scene = adw_view_stack_get_child_by_name (self->stack, scene_infos[i].name);

    priel_demo_scene_set_sidebar_button_visible (PRIEL_DEMO_SCENE (scene), collapsed);
  }
}

static gboolean
show_sidebar_idle (gpointer data)
{
  PrielDemoWindow *self = data;

  adw_overlay_split_view_set_show_sidebar (self->split_view, TRUE);
  g_object_unref (self);

  return G_SOURCE_REMOVE;
}

static void
collapsed_changed_cb (PrielDemoWindow *self)
{
  update_collapsed (self);

  if (self->show_sidebar_when_collapsed && adw_overlay_split_view_get_collapsed (self->split_view)) {
    self->show_sidebar_when_collapsed = FALSE;
    g_idle_add (show_sidebar_idle, g_object_ref (self));
  }
}

static void
sidebar_activated_cb (PrielDemoWindow *self)
{
  if (adw_overlay_split_view_get_collapsed (self->split_view))
    adw_overlay_split_view_set_show_sidebar (self->split_view, FALSE);
}

static void
probe_activate_cb (GSimpleAction      *action,
                   GVariant *parameter G_GNUC_UNUSED,
                   gpointer user_data  G_GNUC_UNUSED)
{
  GVariant *state = g_action_get_state (G_ACTION (action));
  gboolean  on = !g_variant_get_boolean (state);

  g_variant_unref (state);
  g_simple_action_set_state (action, g_variant_new_boolean (on));
}

static void
priel_demo_window_class_init (PrielDemoWindowClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/eu/jumplink/PrielDemo/priel-demo-window.ui");
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, split_view);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, stack);
  gtk_widget_class_bind_template_callback (widget_class, sidebar_activated_cb);
}

static void
priel_demo_window_init (PrielDemoWindow *self)
{
  g_autoptr (GSimpleAction) probe = g_simple_action_new_stateful ("probe", NULL,
                                                                  g_variant_new_boolean (FALSE));

  gtk_widget_init_template (GTK_WIDGET (self));

  for (guint i = 0; i < G_N_ELEMENTS (scene_infos); i++) {
    const SceneInfo  *info = &scene_infos[i];
    GtkWidget        *scene = priel_demo_scene_new (_ (info->title));
    AdwViewStackPage *page = adw_view_stack_add_titled (self->stack, scene, info->name,
                                                        _ (info->title));

    if (info->starts_section) {
      adw_view_stack_page_set_starts_section (page, TRUE);
      adw_view_stack_page_set_section_title (page, _ ("Platform"));
    }
  }

  g_signal_connect (probe, "activate", G_CALLBACK (probe_activate_cb), NULL);
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (probe));

  self->toggle_sidebar = g_object_ref_sink (G_SIMPLE_ACTION (g_property_action_new ("toggle-sidebar", self->split_view, "show-sidebar")));
  g_signal_connect_swapped (self->split_view, "notify::collapsed", G_CALLBACK (collapsed_changed_cb), self);
  update_collapsed (self);
}

PrielDemoWindow *
priel_demo_window_new (AdwApplication *app,
                       int             scene,
                       const char     *state)
{
  PrielDemoWindow *self = g_object_new (PRIEL_TYPE_DEMO_WINDOW, "application", app, NULL);

  for (guint i = 0; i < G_N_ELEMENTS (scene_infos); i++) {
    if (scene_infos[i].number == scene)
      adw_view_stack_set_visible_child_name (self->stack, scene_infos[i].name);
  }

  if (g_strcmp0 (state, "sidebar") == 0)
    self->show_sidebar_when_collapsed = TRUE;

  return self;
}
