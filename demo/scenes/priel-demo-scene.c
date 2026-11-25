/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-scene.h"

#include <math.h>

#include "data/demo-data.h"
#include "demo-message-list.h"

struct _PrielDemoScene
{
  AdwBin parent_instance;

  GtkWidget         *sidebar_button;
  AdwWindowTitle    *window_title;
  GtkScrolledWindow *scroller;
};

G_DEFINE_FINAL_TYPE (PrielDemoScene, priel_demo_scene, ADW_TYPE_BIN)

static void
priel_demo_scene_class_init (PrielDemoSceneClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  gtk_widget_class_set_template_from_resource (widget_class,
                                               "/eu/jumplink/PrielDemo/scenes/priel-demo-scene.ui");
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, sidebar_button);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, window_title);
  gtk_widget_class_bind_template_child (widget_class, PrielDemoScene, scroller);
}

static void
priel_demo_scene_init (PrielDemoScene *self)
{
  g_autoptr (GListStore) store = NULL;

  gtk_widget_init_template (GTK_WIDGET (self));

  store = demo_data_new_messages ();
  gtk_scrolled_window_set_child (self->scroller,
                                 demo_message_list_new (G_LIST_MODEL (store), FALSE));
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
  g_return_val_if_fail (PRIEL_IS_DEMO_SCENE (self), NAN);

  return gtk_adjustment_get_value (gtk_scrolled_window_get_vadjustment (self->scroller));
}
