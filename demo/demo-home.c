/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-home.h"

#include <glib/gi18n.h>

#include "demo-apps.h"

struct _DemoHome
{
  AdwNavigationPage parent_instance;

  DemoHomeActivate activate;
  gpointer         data;
};

G_DEFINE_FINAL_TYPE (DemoHome, demo_home, ADW_TYPE_NAVIGATION_PAGE)

static void
row_activated_cb (AdwActionRow *row,
                  DemoHome     *self)
{
  const char *id = g_object_get_data (G_OBJECT (row), "demo-app-id");

  if (self->activate)
    self->activate (id, self->data);
}

static GMenuModel *
build_menu (void)
{
  GMenu *menu = g_menu_new ();
  GMenu *section = g_menu_new ();

  g_menu_append (section, _ ("_Preferences"), "app.preferences");
  g_menu_append (section, _ ("_Keyboard Shortcuts"), "app.shortcuts");
  g_menu_append (section, _ ("_About Priel Demo"), "app.about");
  g_menu_append_section (menu, NULL, G_MENU_MODEL (section));
  g_object_unref (section);

  return G_MENU_MODEL (menu);
}

static void
demo_home_init (DemoHome *self)
{
  AdwToolbarView      *toolbar = ADW_TOOLBAR_VIEW (adw_toolbar_view_new ());
  GtkWidget           *header = adw_header_bar_new ();
  GtkWidget           *page = adw_preferences_page_new ();
  AdwPreferencesGroup *group = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  GtkWidget           *button = gtk_menu_button_new ();
  g_autoptr (GMenuModel) menu = build_menu ();

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), "Priel");
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "home");

  gtk_menu_button_set_icon_name (GTK_MENU_BUTTON (button), "open-menu-symbolic");
  gtk_menu_button_set_menu_model (GTK_MENU_BUTTON (button), menu);
  gtk_menu_button_set_primary (GTK_MENU_BUTTON (button), TRUE);
  gtk_widget_set_tooltip_text (button, _ ("Main Menu"));
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), button);

  adw_preferences_group_set_description (group, _ ("Phone apps written with Priel. Tap one to try its gestures."));
  for (guint i = 0; i < demo_apps_get_n (); i++) {
    const DemoApp *app = demo_apps_get (i);
    GtkWidget     *row = adw_action_row_new ();
    GtkWidget     *chevron = gtk_image_new_from_icon_name ("go-next-symbolic");

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), _ (app->name));
    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), _ (app->description));
    adw_action_row_add_prefix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name (app->icon));
    gtk_widget_add_css_class (chevron, "dim-label");
    adw_action_row_add_suffix (ADW_ACTION_ROW (row), chevron);
    adw_action_row_set_activatable_widget (ADW_ACTION_ROW (row), NULL);
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);
    g_object_set_data (G_OBJECT (row), "demo-app-id", (gpointer) app->id);
    g_signal_connect (row, "activated", G_CALLBACK (row_activated_cb), self);
    adw_preferences_group_add (group, row);
  }
  adw_preferences_page_add (ADW_PREFERENCES_PAGE (page), group);

  adw_toolbar_view_add_top_bar (toolbar, header);
  adw_toolbar_view_set_content (toolbar, page);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), GTK_WIDGET (toolbar));
}

static void
demo_home_class_init (DemoHomeClass *klass G_GNUC_UNUSED)
{
}

DemoHome *
demo_home_new (DemoHomeActivate activate,
               gpointer         data)
{
  DemoHome *self = g_object_new (DEMO_TYPE_HOME, NULL);

  self->activate = activate;
  self->data = data;

  return self;
}
