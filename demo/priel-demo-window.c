/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-window.h"

#include "priel-probe.h"
#include "scenes/priel-demo-scene.h"

#include <glib/gi18n.h>
#include <math.h>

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

  AdwToastOverlay *toast_overlay;

  GSimpleAction *toggle_sidebar;
  gboolean       show_sidebar_when_collapsed;

  PrielProbe *probe;
  char       *recording_path;
  gboolean    quit_after_replay;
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

static GtkWidget *
visible_scene (PrielDemoWindow *self)
{
  return adw_view_stack_get_visible_child (self->stack);
}

static double
probe_value_cb (gpointer data)
{
  GtkWidget *scene = visible_scene (data);

  return scene ? priel_demo_scene_get_scroll_value (PRIEL_DEMO_SCENE (scene)) : NAN;
}

static double
probe_release_cb (gpointer data)
{
  GtkWidget *scene = visible_scene (data);

  return scene ? priel_demo_scene_take_release_velocity (PRIEL_DEMO_SCENE (scene)) : NAN;
}

static double
probe_claim_cb (gpointer data)
{
  GtkWidget *scene = visible_scene (data);

  return scene ? priel_demo_scene_take_claim_jump (PRIEL_DEMO_SCENE (scene)) : NAN;
}

static void
set_recording_subtitle (PrielDemoWindow *self,
                        gboolean         on)
{
  for (guint i = 0; i < G_N_ELEMENTS (scene_infos); i++) {
    GtkWidget *scene = adw_view_stack_get_child_by_name (self->stack, scene_infos[i].name);

    priel_demo_scene_set_subtitle (PRIEL_DEMO_SCENE (scene), on ? _ ("Recording") : "");
  }
}

gboolean
priel_demo_window_start_recording (PrielDemoWindow *self,
                                   const char      *path,
                                   GError         **error)
{
  GVariant *state = g_action_group_get_action_state (G_ACTION_GROUP (self), "probe");

  if (!priel_probe_start (self->probe, path, error)) {
    g_variant_unref (state);
    return FALSE;
  }
  g_variant_unref (state);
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
    g_autofree char *name = g_strdup_printf ("probe-%s.csv", stamp);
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
replay_done_cb (gpointer data)
{
  PrielDemoWindow *self = data;
  g_autoptr (GError) error = NULL;

  if (priel_probe_is_recording (self->probe) && !priel_demo_window_stop_recording (self, &error))
    g_warning ("probe: %s", error->message);
  if (self->quit_after_replay)
    gtk_window_destroy (GTK_WINDOW (self));
  g_object_unref (self);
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

static void
priel_demo_window_dispose (GObject *object)
{
  PrielDemoWindow *self = PRIEL_DEMO_WINDOW (object);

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
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, split_view);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, stack);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoWindow, toast_overlay);
  gtk_widget_class_bind_template_callback (widget_class, sidebar_activated_cb);
}

static void
priel_demo_window_init (PrielDemoWindow *self)
{
  g_autoptr (GSimpleAction) probe = g_simple_action_new_stateful ("probe", NULL,
                                                                  g_variant_new_boolean (FALSE));
  g_autoptr (GSimpleAction) show_recording = g_simple_action_new ("show-recording", NULL);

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
    if (info->number == 2)
      priel_demo_scene_add_swipe_actions (PRIEL_DEMO_SCENE (scene));
    if (info->number == 3)
      priel_demo_scene_add_refresh (PRIEL_DEMO_SCENE (scene));
    if (info->number == 6)
      priel_demo_scene_add_context_menu (PRIEL_DEMO_SCENE (scene));
  }

  self->probe = priel_probe_new (GTK_WIDGET (self), probe_value_cb, self);
  priel_probe_set_release_func (self->probe, probe_release_cb, self);
  priel_probe_set_claim_func (self->probe, probe_claim_cb, self);
  g_signal_connect (probe, "activate", G_CALLBACK (probe_activate_cb), self);
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (probe));
  g_signal_connect (show_recording, "activate", G_CALLBACK (show_recording_cb), self);
  g_action_map_add_action (G_ACTION_MAP (self), G_ACTION (show_recording));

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

  if (scene == 3 && (g_strcmp0 (state, "refreshing") == 0 || g_strcmp0 (state, "refreshed") == 0))
    priel_demo_scene_set_refresh_state (PRIEL_DEMO_SCENE (adw_view_stack_get_child_by_name (self->stack, "pull-to-refresh")), state);

  if (scene == 6 && g_strcmp0 (state, "menu-open") == 0)
    priel_demo_scene_open_row_menu (PRIEL_DEMO_SCENE (adw_view_stack_get_child_by_name (self->stack, "context-menu")));

  return self;
}
