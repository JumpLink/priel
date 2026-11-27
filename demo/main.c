/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-window.h"

#include <adwaita.h>
#include <glib/gi18n.h>
#include <libintl.h>
#include <stdio.h>
#include <priel.h>

typedef struct
{
  int      scene;
  char    *state;
  char    *size;
  char    *probe;
  char    *replay;
  int      quit_after;
  double   text_scale;
  gboolean reduced_motion;
  gboolean no_animations;
  gboolean scroll_view;
} Options;

static Options options = { 0, NULL, NULL, NULL, NULL, 0, 1.0, FALSE, FALSE, FALSE };

static const GOptionEntry entries[] = {
  { "scene", 0, 0, G_OPTION_ARG_INT, &options.scene, N_ ("Start with preset <n> (0 to 6)"), "n" },
  { "state", 0, 0, G_OPTION_ARG_STRING, &options.state, N_ ("Show state <name>"), "name" },
  { "quit-after", 0, 0, G_OPTION_ARG_INT, &options.quit_after, N_ ("Quit after <s> seconds"), "s" },
  { "text-scale", 0, 0, G_OPTION_ARG_DOUBLE, &options.text_scale, N_ ("Scale text by <n>"), "n" },
  { "reduced-motion", 0, 0, G_OPTION_ARG_NONE, &options.reduced_motion, N_ ("Ask for reduced motion"), NULL },
  { "no-animations", 0, 0, G_OPTION_ARG_NONE, &options.no_animations, N_ ("Switch animations off"), NULL },
  { "scroll-view", 0, 0, G_OPTION_ARG_NONE, &options.scroll_view, N_ ("Put the list in a scroll view, whatever the preset"), NULL },
  { "size", 0, 0, G_OPTION_ARG_STRING, &options.size, N_ ("Default window size <w>x<h>"), "w>x<h" },
  { "probe", 0, 0, G_OPTION_ARG_FILENAME, &options.probe, N_ ("Record per-frame measurements to <file>"), "file" },
  { "replay", 0, 0, G_OPTION_ARG_FILENAME, &options.replay, N_ ("Replay touch <trace>, then quit"), "trace" },
  { NULL }
};

static gboolean
quit_cb (gpointer data)
{
  g_application_quit (G_APPLICATION (data));

  return G_SOURCE_REMOVE;
}

static void
inspector_cb (GSimpleAction *action G_GNUC_UNUSED,
              GVariant *parameter   G_GNUC_UNUSED,
              gpointer data         G_GNUC_UNUSED)
{
  gtk_window_set_interactive_debugging (TRUE);
}

static void
shortcuts_cb (GSimpleAction *action G_GNUC_UNUSED,
              GVariant *parameter   G_GNUC_UNUSED,
              gpointer              data)
{
  GtkApplication      *app = GTK_APPLICATION (data);
  AdwDialog           *dialog = adw_shortcuts_dialog_new ();
  AdwShortcutsSection *section;

  struct
  {
    const char *title;
    const char *keys;
  } general[] = {
    { N_ ("Things to Try"), "F1" },
    { N_ ("Main Menu"), "F10" },
    { N_ ("Preferences"), "<Control>comma" },
    { N_ ("Keyboard Shortcuts"), "<Control>question" },
    { N_ ("Close Window"), "<Control>w" },
    { N_ ("Quit"), "<Control>q" },
  },
    messages[] = {
      { N_ ("Open Message"), "Return" },
      { N_ ("Go Back"), "<Alt>Left Escape" },
      { N_ ("Open Row Menu"), "Menu <Shift>F10" },
      { N_ ("Delete Message"), "Delete" },
      { N_ ("Undo"), "<Control>z" },
      { N_ ("Refresh"), "<Control>r F5" },
    };

#define ADD(sec, list)                                                                      \
  G_STMT_START                                                                              \
  {                                                                                         \
    for (guint i = 0; i < G_N_ELEMENTS (list); i++)                                         \
      adw_shortcuts_section_add (section,                                                   \
                                 adw_shortcuts_item_new (_ (list[i].title), list[i].keys)); \
  }                                                                                         \
  G_STMT_END

  section = adw_shortcuts_section_new (_ ("General"));
  ADD (section, general);
  adw_shortcuts_dialog_add (ADW_SHORTCUTS_DIALOG (dialog), section);
  section = adw_shortcuts_section_new (_ ("Messages"));
  ADD (section, messages);
  adw_shortcuts_dialog_add (ADW_SHORTCUTS_DIALOG (dialog), section);
#undef ADD

  adw_dialog_present (dialog, GTK_WIDGET (gtk_application_get_active_window (app)));
}

static void
preferences_cb (GSimpleAction *action G_GNUC_UNUSED,
                GVariant *parameter   G_GNUC_UNUSED,
                gpointer              data)
{
  GtkWindow *window = gtk_application_get_active_window (GTK_APPLICATION (data));

  if (PRIEL_IS_DEMO_WINDOW (window))
    priel_demo_window_show_preferences (PRIEL_DEMO_WINDOW (window));
}

static void
about_cb (GSimpleAction *action G_GNUC_UNUSED,
          GVariant *parameter   G_GNUC_UNUSED,
          gpointer              data)
{
  GtkApplication *app = GTK_APPLICATION (data);
  AdwDialog      *dialog = adw_about_dialog_new_from_appdata ("/eu/jumplink/PrielDemo/eu.jumplink.PrielDemo.metainfo.xml", NULL);

  adw_about_dialog_set_application_icon (ADW_ABOUT_DIALOG (dialog), "eu.jumplink.PrielDemo");
  adw_about_dialog_set_license_type (ADW_ABOUT_DIALOG (dialog), GTK_LICENSE_MIT_X11);
  adw_dialog_present (dialog, GTK_WIDGET (gtk_application_get_active_window (app)));
}

static gint
handle_local_options_cb (GApplication *app  G_GNUC_UNUSED,
                         GVariantDict *dict G_GNUC_UNUSED,
                         gpointer data      G_GNUC_UNUSED)
{
  if (!priel_demo_state_possible (options.scene, options.state)) {
    g_printerr ("priel-demo: unknown scene or state\n");
    return 1;
  }

  return -1;
}

static void
activate_cb (GApplication *app)
{
  GtkSettings *settings = gtk_settings_get_default ();
  GtkWindow   *window = gtk_application_get_active_window (GTK_APPLICATION (app));
  int          width = 0, height = 0;

  if (window) {
    gtk_window_present (window);
    return;
  }

  if (options.text_scale != 1.0)
    g_object_set (settings, "gtk-xft-dpi", (int) (96 * 1024 * options.text_scale), NULL);
  if (options.reduced_motion)
    g_object_set (settings, "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_REDUCE, NULL);
  if (options.no_animations)
    g_object_set (settings, "gtk-enable-animations", FALSE, NULL);

  window = GTK_WINDOW (priel_demo_window_new (ADW_APPLICATION (app), options.scene, options.state));
  if (options.scroll_view) {
    PrielDemoSwitches sw;

    priel_demo_window_get_switches (PRIEL_DEMO_WINDOW (window), &sw);
    sw.scroll_view = TRUE;
    priel_demo_window_set_switches (PRIEL_DEMO_WINDOW (window), &sw);
  }
  if (options.size && sscanf (options.size, "%dx%d", &width, &height) == 2 && width > 0 && height > 0)
    gtk_window_set_default_size (window, width, height);

  gtk_window_present (window);

  if (options.probe) {
    g_autoptr (GError) error = NULL;

    if (!priel_demo_window_start_recording (PRIEL_DEMO_WINDOW (window), options.probe, &error))
      g_printerr ("priel-demo: %s\n", error->message);
  }
  if (options.replay)
    priel_demo_window_replay (PRIEL_DEMO_WINDOW (window), options.replay);

  if (options.quit_after > 0)
    g_timeout_add_seconds (options.quit_after, quit_cb, app);
}

static void
quit_action_cb (GSimpleAction *action G_GNUC_UNUSED,
                GVariant *parameter   G_GNUC_UNUSED,
                gpointer              data)
{
  g_application_quit (G_APPLICATION (data));
}

static void
startup_cb (GApplication *app)
{
  static const GActionEntry actions[] = {
    { .name = "inspector", .activate = inspector_cb },
    { .name = "shortcuts", .activate = shortcuts_cb },
    { .name = "preferences", .activate = preferences_cb },
    { .name = "about", .activate = about_cb },
    { .name = "quit", .activate = quit_action_cb },
  };
  GtkCssProvider *css = gtk_css_provider_new ();

  g_debug ("Priel library %u", priel_get_major_version ());

  g_action_map_add_action_entries (G_ACTION_MAP (app), actions, G_N_ELEMENTS (actions), app);
  gtk_css_provider_load_from_resource (css, "/eu/jumplink/PrielDemo/demo.css");
  gtk_style_context_add_provider_for_display (gdk_display_get_default (), GTK_STYLE_PROVIDER (css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (css);

  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "app.shortcuts", (const char *[]){ "<Control>question", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "app.quit", (const char *[]){ "<Control>q", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "app.preferences", (const char *[]){ "<Control>comma", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "win.things-to-try", (const char *[]){ "F1", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "win.refresh", (const char *[]){ "<Control>r", "F5", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "win.undo", (const char *[]){ "<Control>z", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "win.delete-focused", (const char *[]){ "Delete", NULL });
  gtk_application_set_accels_for_action (GTK_APPLICATION (app), "window.close", (const char *[]){ "<Control>w", NULL });
}

int
main (int    argc,
      char **argv)
{
  g_autoptr (AdwApplication) app = NULL;

  textdomain ("priel");
  app = adw_application_new ("eu.jumplink.PrielDemo", G_APPLICATION_DEFAULT_FLAGS);
  g_application_add_main_option_entries (G_APPLICATION (app), entries);
  g_signal_connect (app, "handle-local-options", G_CALLBACK (handle_local_options_cb), NULL);
  g_signal_connect (app, "startup", G_CALLBACK (startup_cb), NULL);
  g_signal_connect (app, "activate", G_CALLBACK (activate_cb), NULL);

  return g_application_run (G_APPLICATION (app), argc, argv);
}
