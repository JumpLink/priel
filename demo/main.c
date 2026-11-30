/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "priel-demo-window.h"
#include "demo-clock.h"
#include "demo-settings.h"

#include <adwaita.h>
#include <glib/gi18n.h>
#include <libintl.h>
#include <math.h>
#include <stdio.h>
#include <priel.h>

#include "apps/demo-messages.h"
#include "demo-apps.h"
#include "demo-contacts.h"
#include "apps/demo-photos.h"
#include "priel-probe.h"
#include "priel-scroll-view-private.h"
#include "spongy-gtk.h"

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
  char    *engine;
  gboolean self_test;
  char    *app;
  gboolean no_flywheel;
  gboolean soft_edges;
} Options;

static Options options = { -1, NULL, NULL, NULL, NULL, 0, 1.0, FALSE, FALSE, FALSE, NULL, FALSE, NULL, FALSE, FALSE };

static const GOptionEntry entries[] = {
  { "scene", 0, 0, G_OPTION_ARG_INT, &options.scene, N_ ("Start with catalogue preset <n> (0 to 6) instead of the home page"), "n" },
  { "app", 0, 0, G_OPTION_ARG_STRING, &options.app, N_ ("Open the app <id> straight away (contacts, messages)"), "id" },
  { "state", 0, 0, G_OPTION_ARG_STRING, &options.state, N_ ("Show state <name>"), "name" },
  { "quit-after", 0, 0, G_OPTION_ARG_INT, &options.quit_after, N_ ("Quit after <s> seconds"), "s" },
  { "text-scale", 0, 0, G_OPTION_ARG_DOUBLE, &options.text_scale, N_ ("Scale text by <n>"), "n" },
  { "reduced-motion", 0, 0, G_OPTION_ARG_NONE, &options.reduced_motion, N_ ("Ask for reduced motion"), NULL },
  { "no-animations", 0, 0, G_OPTION_ARG_NONE, &options.no_animations, N_ ("Switch animations off"), NULL },
  { "scroll-view", 0, 0, G_OPTION_ARG_NONE, &options.scroll_view, N_ ("Same as --engine=priel"), NULL },
  { "engine", 0, 0, G_OPTION_ARG_STRING, &options.engine, N_ ("Scroll the list with <name>: priel, spongy or gtk, whatever the preset"), "name" },
  { "self-test", 0, 0, G_OPTION_ARG_NONE, &options.self_test, N_ ("Check the engine, a touch scroll and the switch between engines, then quit"), NULL },
  { "no-flywheel", 0, 0, G_OPTION_ARG_NONE, &options.no_flywheel, N_ ("A flick does not add to a running fling (Priel engine)"), NULL },
  { "soft-edges", 0, 0, G_OPTION_ARG_NONE, &options.soft_edges, N_ ("End lists with libspongy's resistance and spring (Priel engine)"), NULL },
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
  PrielDemoEngine engine;

  if (options.engine && !priel_demo_engine_from_name (options.engine, &engine)) {
    g_printerr ("priel-demo: unknown engine '%s' (priel, spongy or gtk)\n", options.engine);
    return 1;
  }
  if (options.app && !demo_apps_find (options.app)) {
    g_printerr ("priel-demo: unknown app '%s'\n", options.app);
    return 1;
  }
  if (options.scene < 0 && options.state && !options.app && g_str_equal (options.state, "chat"))
    options.app = g_strdup ("messages");
  if (options.scene < 0 && options.state && !options.app && demo_contacts_state_known (options.state))
    options.app = g_strdup ("contacts");
  if (options.scene < 0 && options.state && g_str_equal (options.state, "chat"))
    ;
  else if (options.scene < 0 && options.state && !demo_contacts_state_known (options.state))
    options.scene = 0;
  if (options.scene >= 0 && !priel_demo_state_possible (options.scene, options.state)) {
    g_printerr ("priel-demo: unknown scene or state\n");
    return 1;
  }

  return -1;
}

/* ---- self-test ---- */

static int self_test_failures;

static void
check (gboolean    ok,
       const char *what,
       const char *engine)
{
  g_print ("%s: %s (%s)\n", ok ? "ok" : "FAIL", what, engine);
  if (!ok)
    self_test_failures++;
}

static void
spin (int ms)
{
  gint64 end = g_get_monotonic_time () + (gint64) ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE);
}

static gboolean
scroller_is (GtkWidget      *scroller,
             PrielDemoEngine engine)
{
  switch (engine) {
  case PRIEL_DEMO_ENGINE_PRIEL:
    return PRIEL_IS_SCROLL_VIEW (scroller);
  case PRIEL_DEMO_ENGINE_SPONGY:
    return SPONGY_IS_SCROLL_VIEW (scroller);
  default:
    return GTK_IS_SCROLLED_WINDOW (scroller);
  }
}

static void
replay_done_cb (gpointer data)
{
  *(gboolean *) data = TRUE;
}

static GtkWidget *
find_type (GtkWidget *widget,
           GType      type)
{
  if (G_TYPE_CHECK_INSTANCE_TYPE (widget, type) && gtk_widget_get_mapped (widget))
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_type (child, type);

    if (found)
      return found;
  }
  return NULL;
}

/* Plays a touch written as a bench/inject trace through the demo's private compositor. */
static gboolean
play (GString *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-demo-self-test.trace", NULL);
  g_autoptr (GError) error = NULL;
  gboolean done = FALSE;

  if (!g_file_set_contents (path, trace->str, -1, &error) || !priel_probe_replay (path, replay_done_cb, &done, &error)) {
    g_printerr ("priel-demo: %s\n", error->message);
    return FALSE;
  }
  for (int i = 0; i < 2000 && !done; i++)
    spin (10);

  return done;
}

static GString *
trace_new (void)
{
  return g_string_new ("# surface 360x740\n");
}

/* A straight touch from A to B in MS milliseconds, then HOLD ms still. */
static void
trace_line (GString *trace,
            double   x0,
            double   y0,
            double   x1,
            double   y1,
            int      ms,
            int      hold)
{
  int steps = MAX (ms / 16, 2);

  for (int i = 0; i <= steps; i++)
    g_string_append_printf (trace, "%d %d %d\n", i * ms / steps, (int) (x0 + (x1 - x0) * i / steps),
                            (int) (y0 + (y1 - y0) * i / steps));
  for (int t = 50; t <= hold; t += 50)
    g_string_append_printf (trace, "%d %d %d\n", ms + t, (int) x1, (int) y1);
}

static gboolean
row_point (GtkWidget *window,
           GtkWidget *list,
           double    *x,
           double    *y)
{
  GtkWidget      *row = find_type (list, PRIEL_TYPE_SWIPE_BIN);
  graphene_rect_t bounds;

  if (!row || !gtk_widget_compute_bounds (row, window, &bounds))
    return FALSE;
  *x = bounds.origin.x + bounds.size.width / 2;
  *y = bounds.origin.y + bounds.size.height / 2;

  return TRUE;
}

static void
show_page (DemoContactsParts *parts,
           const char        *name)
{
  adw_view_stack_set_visible_child_name (parts->stack, name);
  spin (500);
}

/* One case per block, on the contacts screen, under an injected finger. */
static void
run_contacts_cases (PrielDemoWindow *window,
                    PrielDemoEngine  engine,
                    const char      *name)
{
  g_autofree char   *scroll_trace = g_build_filename (TRACE_DIR, "vertical-scroll.trace", NULL);
  GtkWidget         *contacts;
  AdwNavigationView *nav;
  DemoContactsParts  parts;
  GtkAdjustment     *adjustment;
  GString           *trace;
  double             x, y;
  guint              n, refreshes;

  priel_demo_window_set_catalogue (window, FALSE);
  spin (500);
  contacts = priel_demo_window_open_app (window, "contacts");
  spin (800);
  nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (contacts, ADW_TYPE_NAVIGATION_VIEW));
  demo_contacts_get_parts (DEMO_CONTACTS (contacts), &parts);
  adjustment = parts.all_vadjustment;
  check (scroller_is (parts.all_scroller, engine), "the lists sit in the engine's scroller", name);
  check (parts.n_contacts == 300 && gtk_adjustment_get_upper (adjustment) > gtk_adjustment_get_page_size (adjustment),
         "300 contacts, taller than the view", name);

  /* Scroll. */
  gtk_adjustment_set_value (adjustment, 0);
  spin (200);
  trace = g_string_new (NULL);
  g_string_assign (trace, "");
  {
    g_autofree char *contents = NULL;

    g_file_get_contents (scroll_trace, &contents, NULL, NULL);
    g_string_assign (trace, contents);
  }
  check (play (trace), "the injected finger finished", name);
  g_string_free (trace, TRUE);
  spin (1500);
  check (gtk_adjustment_get_value (adjustment) > 100, "scroll: a drag scrolls the list", name);

  /* Fling. */
  gtk_adjustment_set_value (adjustment, 0);
  spin (300);
  trace = trace_new ();
  trace_line (trace, 180, 600, 180, 400, 120, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (2000);
  check (gtk_adjustment_get_value (adjustment) > 220, "fling: a flick coasts past the finger", name);

  /* Pull to refresh, at the top. A coasting GtkScrolledWindow needs longer to rest. */
  gtk_adjustment_set_value (adjustment, 0);
  spin (2500);
  gtk_adjustment_set_value (adjustment, 0);
  spin (300);
  refreshes = demo_contacts_get_n_refreshes (DEMO_CONTACTS (contacts));
  trace = trace_new ();
  trace_line (trace, 180, 200, 180, 520, 1000, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (300);
  check (demo_contacts_get_n_refreshes (DEMO_CONTACTS (contacts)) > refreshes, "pull: a pull at the top refreshes", name);
  spin (2000);

  /* Swipe the end action: Delete, with the undo toast. */
  gtk_adjustment_set_value (adjustment, 0);
  spin (300);
  n = g_list_model_get_n_items (parts.all_model);
  if (row_point (GTK_WIDGET (window), parts.all_list, &x, &y)) {
    trace = trace_new ();
    trace_line (trace, 330, y, 20, y, 400, 0);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1200);
  }
  check (g_list_model_get_n_items (parts.all_model) == n - 1, "swipe: a row swiped to its end action is deleted", name);
  gtk_widget_activate_action (contacts, "contacts.undo", NULL);
  spin (500);
  check (g_list_model_get_n_items (parts.all_model) == n, "swipe: undo brings it back", name);

  /* Swipe the start action on the pushed page: Call opens and the page stays (decision 0001, rule 2). */
  demo_contacts_get_parts (DEMO_CONTACTS (contacts), &parts);
  n = parts.n_calls;
  if (row_point (GTK_WIDGET (window), parts.all_list, &x, &y)) {
    trace = trace_new ();
    trace_line (trace, 80, y, 300, y, 400, 0);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1200);
  }
  demo_contacts_get_parts (DEMO_CONTACTS (contacts), &parts);
  check (parts.n_calls == n + 1 && g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "contacts") == 0,
         "swipe: a row swiped to its start action calls, and the page stays", name);
  n = g_list_model_get_n_items (parts.all_model);

  /* Long press: the row's menu (the bin's press wins, P50); its Select item starts selection. */
  if (row_point (GTK_WIDGET (window), parts.all_list, &x, &y)) {
    GtkWidget *bin;

    trace = trace_new ();
    trace_line (trace, x, y, x, y, 32, 1200);
    play (trace);
    g_string_free (trace, TRUE);
    spin (500);
    bin = find_type (parts.all_list, PRIEL_TYPE_CONTEXT_BIN);
    check (bin && find_type (bin, GTK_TYPE_POPOVER), "long press: a press opens the row's menu", name);
    if (bin) {
      priel_context_bin_popdown (PRIEL_CONTEXT_BIN (bin));
      spin (400);
      gtk_widget_activate_action (bin, "row.select", NULL);
      spin (400);
    }
  }
  check (priel_selection_gesture_get_active (parts.gesture) && priel_selection_gesture_get_n_selected (parts.gesture) == 1,
         "long press: Select in the menu enters selection with one row", name);
  priel_selection_gesture_set_active (parts.gesture, FALSE);
  spin (500);

  /* Page swipe, on a page whose rows have no action. */
  show_page (&parts, "favourites");
  trace = trace_new ();
  trace_line (trace, 300, 400, 60, 400, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1000);
  check (g_strcmp0 (adw_view_stack_get_visible_child_name (parts.stack), "recent") == 0,
         "page swipe: a swipe over Favourites turns to Recent", name);
  trace = trace_new ();
  trace_line (trace, 60, 400, 300, 400, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1000);
  check (g_strcmp0 (adw_view_stack_get_visible_child_name (parts.stack), "favourites") == 0,
         "page swipe: and back", name);
  show_page (&parts, "all");

  /* A tap opens the detail page, the back swipe returns. */
  gtk_adjustment_set_value (adjustment, 0);
  spin (300);
  if (row_point (GTK_WIDGET (window), parts.all_list, &x, &y)) {
    trace = trace_new ();
    g_string_append_printf (trace, "0 %d %d\n", (int) x, (int) y);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1000);
  }
  check (g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "detail") == 0,
         "tap: a row opens the detail page", name);
  trace = trace_new ();
  trace_line (trace, 6, 400, 300, 400, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  check (g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "contacts") == 0,
         "back swipe: the page pops", name);
}

/* One case per gesture of the Photos viewer, under an injected finger. */
static void
touch (const char *line_trace)
{
  GString *trace = trace_new ();

  g_string_append (trace, line_trace);
  play (trace);
  g_string_free (trace, TRUE);
}

static void
run_photos_cases (PrielDemoWindow *window,
                  const char      *name)
{
  GtkWidget      *page = priel_demo_window_open_app (window, "photos");
  DemoPhotosParts parts;
  GtkWidget      *tile;
  graphene_rect_t bounds;
  GString        *trace;
  guint           index;

  spin (800);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.n_photos > 30, "photos: the grid holds the photos", name);
  tile = demo_photos_get_tile (DEMO_PHOTOS (page), 1);
  if (!tile || !gtk_widget_compute_bounds (tile, GTK_WIDGET (window), &bounds)) {
    check (FALSE, "photos: a tile is on screen", name);
    return;
  }
  {
    g_autofree char *line = g_strdup_printf ("0 %d %d\n", (int) (bounds.origin.x + bounds.size.width / 2),
                                             (int) (bounds.origin.y + bounds.size.height / 2));

    touch (line);
  }
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_open, "photos tap: a tile opens the viewer", name);
  index = parts.viewer_index;

  trace = trace_new ();
  trace_line (trace, 300, 400, 60, 400, 150, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_index == index + 1, "photos swipe: the next photo", name);

  touch ("0 180 400 0\n120 180 400 1\n");
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_zoom > 1.5, "photos double tap: zooms in", name);

  trace = trace_new ();
  trace_line (trace, 250, 400, 120, 330, 150, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_zoom > 1.5 && parts.viewer_index == index + 1, "photos pan: a zoomed photo pans, it does not page", name);

  touch ("0 180 400 0\n120 180 400 1\n");
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_zoom < 1.05, "photos double tap: zooms out", name);

  demo_photos_pinch (DEMO_PHOTOS (page), 2.0);
  spin (1000);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (parts.viewer_zoom > 1.5, "photos pinch: zooms in", name);
  demo_photos_pinch (DEMO_PHOTOS (page), 0.1);
  spin (1000);

  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  {
    gboolean before = parts.chrome_visible;

    touch ("0 180 400\n");
    spin (900);
    demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
    check (parts.chrome_visible != before, "photos tap: the header bar fades", name);
  }

  trace = trace_new ();
  trace_line (trace, 180, 250, 180, 600, 150, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  demo_photos_get_parts (DEMO_PHOTOS (page), &parts);
  check (!parts.viewer_open, "photos swipe down: closes the viewer", name);
}

/* The shell: a tap on an app of the home page opens it, the back swipe returns home. */
static void
run_shell_cases (PrielDemoWindow *window,
                 const char      *name)
{
  AdwNavigationView *nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (priel_demo_window_get_contacts (window), ADW_TYPE_NAVIGATION_VIEW));
  GtkWidget         *row = NULL;
  graphene_rect_t    bounds;
  GString           *trace;

  trace = trace_new ();
  trace_line (trace, 6, 400, 300, 400, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  check (g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "home") == 0,
         "back swipe: the app returns to the home page", name);

  for (GtkWidget *w = find_type (GTK_WIDGET (window), ADW_TYPE_ACTION_ROW); w; w = NULL)
    row = w;
  if (row && gtk_widget_compute_bounds (row, GTK_WIDGET (window), &bounds)) {
    trace = trace_new ();
    g_string_append_printf (trace, "0 %d %d\n", (int) (bounds.origin.x + bounds.size.width / 2),
                            (int) (bounds.origin.y + bounds.size.height / 2));
    play (trace);
    g_string_free (trace, TRUE);
    spin (1000);
  }
  check (g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "contacts") == 0,
         "tap: an app of the home page opens", name);
}

static void
pop_home (GtkWidget *page)
{
  AdwNavigationView *nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (page, ADW_TYPE_NAVIGATION_VIEW));

  for (int i = 0; nav && i < 4 && g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "home") != 0; i++) {
    adw_navigation_view_pop (nav);
    spin (600);
  }
}

static gboolean
center_of (GtkWidget *window,
           GtkWidget *widget,
           double    *x,
           double    *y)
{
  graphene_rect_t bounds;

  if (!widget || !gtk_widget_compute_bounds (widget, window, &bounds))
    return FALSE;
  *x = bounds.origin.x + bounds.size.width / 2;
  *y = bounds.origin.y + bounds.size.height / 2;

  return TRUE;
}

/* The clock: a swipe deletes an alarm and undo brings it back, the sheet adds one, a swipe turns the page. */
static void
run_clock_cases (PrielDemoWindow *window,
                 const char      *name)
{
  GtkWidget     *clock = priel_demo_window_open_app (window, "clock");
  DemoClockParts parts;
  double         x, y;
  guint          n0;
  GString       *trace;

  spin (1000);
  demo_clock_get_parts (DEMO_CLOCK (clock), &parts);
  adw_view_stack_set_visible_child_name (parts.stack, "alarms");
  spin (600);
  n0 = parts.n_alarms;
  check (n0 >= 3, "clock: the alarms are in", name);

  if (center_of (GTK_WIDGET (window), find_type (parts.alarm_box, PRIEL_TYPE_SWIPE_BIN), &x, &y)) {
    trace = trace_new ();
    trace_line (trace, 230, y, 20, y, 400, 0);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1200);
  }
  demo_clock_get_parts (DEMO_CLOCK (clock), &parts);
  check (parts.n_alarms == n0 - 1, "clock swipe: an alarm swiped to its end action is deleted", name);
  gtk_widget_activate_action (clock, "clock.undo", NULL);
  spin (500);
  demo_clock_get_parts (DEMO_CLOCK (clock), &parts);
  check (parts.n_alarms == n0, "clock swipe: undo brings it back", name);

  gtk_widget_activate_action (clock, "clock.add", NULL);
  spin (800);
  check (adw_bottom_sheet_get_open (parts.sheet), "clock: the add button opens the sheet", name);
  gtk_widget_activate_action (clock, "clock.add-confirm", NULL);
  spin (800);
  demo_clock_get_parts (DEMO_CLOCK (clock), &parts);
  check (parts.n_alarms == n0 + 1 && !adw_bottom_sheet_get_open (parts.sheet), "clock: the sheet adds an alarm and closes", name);

  spin (1000);
  trace = trace_new ();
  trace_line (trace, 300, 640, 60, 640, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1000);
  check (g_strcmp0 (adw_view_stack_get_visible_child_name (parts.stack), "world") == 0,
         "clock page swipe: a swipe turns to the world clocks", name);
  pop_home (clock);
}

/* Settings: a tap opens Wi-Fi, a pull rescans, the style toggle switches the demo's style. */
static void
run_settings_cases (PrielDemoWindow *window,
                    const char      *name)
{
  GtkWidget         *settings = priel_demo_window_open_app (window, "settings");
  AdwNavigationView *nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (settings, ADW_TYPE_NAVIGATION_VIEW));
  DemoSettingsParts  parts;
  double             x, y;
  guint              refreshes;
  GString           *trace;

  spin (1500);
  if (center_of (GTK_WIDGET (window), find_type (settings, ADW_TYPE_ACTION_ROW), &x, &y)) {
    trace = trace_new ();
    g_string_append_printf (trace, "0 %d %d\n", (int) x, (int) y);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1200);
  }
  check (g_strcmp0 (adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav)), "wifi") == 0,
         "settings tap: a section row opens its subpage", name);

  spin (1000);
  demo_settings_get_parts (DEMO_SETTINGS (settings), &parts);
  refreshes = parts.n_refreshes;
  trace = trace_new ();
  trace_line (trace, 180, 200, 180, 520, 1000, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (400);
  demo_settings_get_parts (DEMO_SETTINGS (settings), &parts);
  check (parts.n_refreshes > refreshes, "settings pull: a pull at the top scans for networks", name);
  spin (2000);
  pop_home (settings);

  priel_demo_window_open_app (window, "settings");
  demo_settings_show_section (DEMO_SETTINGS (settings), "display");
  spin (800);
  demo_settings_get_parts (DEMO_SETTINGS (settings), &parts);
  if (parts.style_group)
    adw_toggle_group_set_active_name (ADW_TOGGLE_GROUP (parts.style_group), "dark");
  spin (300);
  check (adw_style_manager_get_dark (adw_style_manager_get_default ()), "settings: the style toggle switches to dark", name);
  if (parts.style_group)
    adw_toggle_group_set_active_name (ADW_TOGGLE_GROUP (parts.style_group), "system");
  spin (300);
  pop_home (settings);
}

static const char *
visible_tag (AdwNavigationView *nav)
{
  return adw_navigation_page_get_tag (adw_navigation_view_get_visible_page (nav));
}

/* One case per gesture of the messaging app. */
static void
run_messages_cases (PrielDemoWindow *window,
                    const char      *name)
{
  AdwNavigationView *nav;
  GtkWidget         *page;
  DemoMessagesParts  parts;
  DemoMessagesChat   chat;
  GString           *trace;
  double             x, y;
  guint              n, refreshes;

  page = priel_demo_window_open_app (window, "messages");
  nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (page, ADW_TYPE_NAVIGATION_VIEW));
  spin (900);
  demo_messages_get_parts (DEMO_MESSAGES (page), &parts);
  n = g_list_model_get_n_items (parts.model);

  /* Swipe to archive, then undo. */
  if (row_point (GTK_WIDGET (window), parts.list, &x, &y)) {
    trace = trace_new ();
    trace_line (trace, 330, y, 20, y, 400, 0);
    play (trace);
    g_string_free (trace, TRUE);
    spin (1200);
  }
  check (g_list_model_get_n_items (parts.model) == n - 1, "messages swipe: a conversation swiped to Archive leaves", name);
  gtk_widget_activate_action (page, "messages.undo", NULL);
  spin (500);
  check (g_list_model_get_n_items (parts.model) == n, "messages swipe: undo brings it back", name);

  /* Long press: the menu. */
  if (row_point (GTK_WIDGET (window), parts.list, &x, &y)) {
    GtkWidget *bin;

    trace = trace_new ();
    trace_line (trace, x, y, x, y, 32, 1200);
    play (trace);
    g_string_free (trace, TRUE);
    spin (500);
    bin = find_type (parts.list, PRIEL_TYPE_CONTEXT_BIN);
    check (bin && find_type (bin, GTK_TYPE_POPOVER), "messages long press: a press opens the conversation's menu", name);
    if (bin) {
      priel_context_bin_popdown (PRIEL_CONTEXT_BIN (bin));
      spin (400);
    }
  }

  /* Pull to refresh: a new conversation arrives. */
  gtk_adjustment_set_value (parts.vadjustment, 0);
  spin (500);
  refreshes = parts.n_refreshes;
  trace = trace_new ();
  trace_line (trace, 180, 200, 180, 520, 1000, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (2500);
  demo_messages_get_parts (DEMO_MESSAGES (page), &parts);
  check (parts.n_refreshes > refreshes && g_list_model_get_n_items (parts.model) == n + 1,
         "messages pull: a pull brings a new conversation", name);

  /* Tap opens a conversation, which shows the newest message. */
  if (row_point (GTK_WIDGET (window), parts.list, &x, &y)) {
    trace = trace_new ();
    g_string_append_printf (trace, "0 %d %d\n", (int) x, (int) y);
    play (trace);
    g_string_free (trace, TRUE);
    spin (2000);
  }
  check (g_strcmp0 (visible_tag (nav), "chat") == 0, "messages tap: a conversation opens", name);
  if (demo_messages_get_chat (DEMO_MESSAGES (page), &chat)) {
    GtkAdjustment *adj = chat.vadjustment;
    guint          m = g_list_model_get_n_items (chat.model);

    check (gtk_adjustment_get_value (adj) + gtk_adjustment_get_page_size (adj) >= gtk_adjustment_get_upper (adj) - 4,
           "messages chat: it opens at the newest message", name);

    /* Send: the new bubble is in and the list sits at the newest. */
    gtk_editable_set_text (GTK_EDITABLE (chat.entry), "Moin");
    g_signal_emit_by_name (chat.entry, "activate");
    spin (1000);
    check (g_list_model_get_n_items (chat.model) == m + 1 && gtk_adjustment_get_value (adj) + gtk_adjustment_get_page_size (adj) >= gtk_adjustment_get_upper (adj) - 4,
           "messages send: the bubble appears and the list scrolls to it", name);

    /* Older messages load when the top is reached. */
    m = g_list_model_get_n_items (chat.model);
    gtk_adjustment_set_value (adj, 0);
    spin (1500);
    check (g_list_model_get_n_items (chat.model) > m, "messages scroll: older messages load at the top", name);
  } else {
    check (FALSE, "messages chat: the conversation is there", name);
  }

  trace = trace_new ();
  trace_line (trace, 6, 400, 300, 400, 250, 0);
  play (trace);
  g_string_free (trace, TRUE);
  spin (1200);
  check (g_strcmp0 (visible_tag (nav), "messages") == 0, "messages back swipe: the conversation pops", name);
  pop_home (page);
}

/* The two experiments on the Priel engine's feel (P77). spongy and gtk ignore the switches, so
 * only the Priel engine is asked. */
static double
flick_release_velocity (GtkWidget *scroller)
{
  GString *trace = trace_new ();
  double  *stolen;
  double   v = 0;

  trace_line (trace, 180, 600, 180, 400, 120, 0);
  play (trace);
  g_string_free (trace, TRUE);
  stolen = g_object_steal_data (G_OBJECT (scroller), "priel-release-velocity");
  if (stolen)
    v = fabs (*stolen);
  g_free (stolen);

  return v;
}

static void
run_feel_cases (PrielDemoWindow *window,
                const char      *name)
{
  PrielDemoSwitches sw;
  GtkAdjustment    *adjustment = priel_demo_window_get_vadjustment (window);
  GtkWidget        *scroller = priel_demo_window_get_scroller (window);
  double            alone = 0, v_on = 0, v_off = 0, rest[2], pulled[2], mid[2][2];

  priel_demo_window_get_switches (window, &sw);

  /* A flick alone, then a flick on a fling that is running (seeded through the test seam, so that
   * the replay's latency cannot let it die first). On, the flick adds to the fling; off, it stands
   * alone and equals the one measured at rest. */
  sw.no_flywheel = FALSE;
  priel_demo_window_set_switches (window, &sw);
  gtk_adjustment_set_value (adjustment, 0);
  spin (2500);
  alone = flick_release_velocity (scroller);
  for (int off = 0; off < 2; off++) {
    sw.no_flywheel = off;
    priel_demo_window_set_switches (window, &sw);
    gtk_adjustment_set_value (adjustment, 0);
    spin (2500);
    priel_scroll_view_start_fling (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL, -4000);
    spin (30);
    if (off)
      v_off = flick_release_velocity (scroller);
    else
      v_on = flick_release_velocity (scroller);
  }
  check (alone > 0 && v_on > 1.3 * alone, "flywheel on: a flick on a running fling adds to it", name);
  check (alone > 0 && v_off < 1.3 * alone && v_off > 0.7 * alone, "flywheel off: a flick on a running fling is its own velocity", name);
  sw.no_flywheel = FALSE;
  priel_demo_window_set_switches (window, &sw);

  /* Soft edges: an over-pull returns to 0, along another curve. */
  for (int soft = 0; soft < 2; soft++) {
    sw.soft_edges = soft;
    priel_demo_window_set_switches (window, &sw);
    gtk_adjustment_set_value (adjustment, 0);
    spin (2500);
    priel_scroll_view_hold_overdrag (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL, -120);
    pulled[soft] = priel_scroll_view_get_displacement (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL);
    priel_scroll_view_release_overdrag (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL, 0);
    for (int k = 0; k < 2; k++) {
      spin (60);
      mid[soft][k] = priel_scroll_view_get_displacement (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL);
    }
    spin (2500);
    rest[soft] = priel_scroll_view_get_displacement (PRIEL_SCROLL_VIEW (scroller), GTK_ORIENTATION_VERTICAL);
  }
  check (pulled[0] != 0 && pulled[1] != 0, "soft edges: an over-pull moves the content", name);
  check (rest[0] == 0 && rest[1] == 0, "soft edges: the over-pull returns to 0", name);
  check (fabs (pulled[0] - pulled[1]) > 0.5 || fabs (mid[0][0] - mid[1][0]) > 0.5 || fabs (mid[0][1] - mid[1][1]) > 0.5,
         "soft edges: the displacement curve differs from the default", name);
  sw.soft_edges = FALSE;
  priel_demo_window_set_switches (window, &sw);
}

/* Every engine builds, holds the list and scrolls it under an injected finger. The engine the
 * options asked for goes first, then the others by the switch the preferences use. */
static void
run_self_test (PrielDemoWindow *window)
{
  g_autofree char  *trace = g_build_filename (TRACE_DIR, "vertical-scroll.trace", NULL);
  PrielDemoSwitches sw;
  PrielDemoEngine   first;

  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (window)) && gtk_widget_get_width (GTK_WIDGET (window)) > 0); i++)
    spin (10);
  spin (500);

  priel_demo_window_get_switches (window, &sw);
  first = priel_demo_switches_get_engine (&sw);
  priel_demo_window_set_catalogue (window, TRUE);
  sw.long_list = TRUE;
  priel_demo_window_set_switches (window, &sw);
  spin (300);

  for (guint k = 0; k < 3; k++) {
    PrielDemoEngine engine = (first + k) % 3;
    const char     *name = priel_demo_engine_name (engine);
    GtkWidget      *scroller;
    GtkAdjustment  *adjustment;
    gboolean        done = FALSE;
    g_autoptr (GError) error = NULL;

    priel_demo_window_get_switches (window, &sw);
    priel_demo_switches_set_engine (&sw, engine);
    priel_demo_window_set_switches (window, &sw);
    spin (500);

    scroller = priel_demo_window_get_scroller (window);
    check (scroller_is (scroller, engine), "the list sits in the engine's scroller", name);
    check (priel_demo_window_get_n_messages (window) == 1000, "the long list is in", name);
    adjustment = priel_demo_window_get_vadjustment (window);
    check (adjustment && gtk_adjustment_get_upper (adjustment) > gtk_adjustment_get_page_size (adjustment),
           "the list is taller than the view", name);
    gtk_adjustment_set_value (adjustment, 0);
    spin (200);

    if (!priel_probe_replay (trace, replay_done_cb, &done, &error)) {
      check (FALSE, error->message, name);
      continue;
    }
    for (int i = 0; i < 2000 && !done; i++)
      spin (10);
    spin (1500);
    check (done, "the injected finger finished", name);
    check (gtk_adjustment_get_value (adjustment) > 100, "a finger drag scrolled the list", name);

    if (engine == PRIEL_DEMO_ENGINE_PRIEL)
      run_feel_cases (window, name);
    run_contacts_cases (window, engine, name);
    run_shell_cases (window, name);
    run_clock_cases (window, name);
    run_settings_cases (window, name);
    run_messages_cases (window, name);
    run_photos_cases (window, name);
    priel_demo_window_set_catalogue (window, TRUE);
    spin (300);
  }

  priel_demo_window_show_preferences (window);
  spin (500);
  check (TRUE, "preferences open", "-");
  gtk_window_destroy (GTK_WINDOW (window));
}

static gboolean
self_test_cb (gpointer data)
{
  run_self_test (data);
  g_print ("%s: %d failure(s)\n", self_test_failures ? "FAIL" : "PASS", self_test_failures);

  return G_SOURCE_REMOVE;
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

  if (options.scene < 0)
    window = GTK_WINDOW (priel_demo_window_new_app (ADW_APPLICATION (app), options.app, options.state));
  else
    window = GTK_WINDOW (priel_demo_window_new (ADW_APPLICATION (app), options.scene, options.state));
  if (options.scroll_view || options.engine) {
    PrielDemoSwitches sw;
    PrielDemoEngine   engine = PRIEL_DEMO_ENGINE_PRIEL;

    if (options.engine)
      priel_demo_engine_from_name (options.engine, &engine);
    priel_demo_window_get_switches (PRIEL_DEMO_WINDOW (window), &sw);
    priel_demo_switches_set_engine (&sw, engine);
    priel_demo_window_set_switches (PRIEL_DEMO_WINDOW (window), &sw);
  }
  if (options.no_flywheel || options.soft_edges) {
    PrielDemoSwitches sw;

    priel_demo_window_get_switches (PRIEL_DEMO_WINDOW (window), &sw);
    sw.no_flywheel = options.no_flywheel;
    sw.soft_edges = options.soft_edges;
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

  if (options.self_test)
    g_idle_add (self_test_cb, window);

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
  int status;

  textdomain ("priel");
  app = adw_application_new ("eu.jumplink.PrielDemo", G_APPLICATION_DEFAULT_FLAGS);
  g_application_add_main_option_entries (G_APPLICATION (app), entries);
  g_signal_connect (app, "handle-local-options", G_CALLBACK (handle_local_options_cb), NULL);
  g_signal_connect (app, "startup", G_CALLBACK (startup_cb), NULL);
  g_signal_connect (app, "activate", G_CALLBACK (activate_cb), NULL);

  status = g_application_run (G_APPLICATION (app), argc, argv);

  return status ? status : (self_test_failures ? 1 : 0);
}
