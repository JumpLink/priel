/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P07, a throwaway: back swipe versus row swipe.
 *
 * THIS IS A BEHAVIOUR PROTOTYPE, NOT A DESIGN. The flat accent strip, the missing icon and the
 * stock rows are placeholders so a thumb can compare arbitration rules. Nothing here is a
 * precedent for how a Priel widget looks; the only values that matter are the ones that come from
 * the Adwaita preset and the navigation spring.
 *
 * An AdwNavigationView pops on a one-finger swipe towards the trailing side (the right in LTR). A
 * row's leading action is the same movement. The header-bar menu picks who wins:
 *
 *   1 automatic  navigation outranks rows: a row on a page that can pop does not claim that side;
 *                the row finds its page and asks the navigation view
 *   1 explicit   the same outcome, but the app built the pushed page's rows without that action
 *   2 edge       the row claims inside its bounds, except for a strip along the leading edge
 *   3 first      both trackers run; the row is the descendant, so it claims first at 16 px
 *
 * and the text direction (LTR or RTL), at runtime.
 *
 *   priel-arbitration               the prototype
 *   priel-arbitration --version     print the version and exit (needs no display)
 *   priel-arbitration --self-test   inject touch traces and check the outcome (dev/headless-run)
 */

#include <adwaita.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ebb.h"
#include "ebb-decision.h"
#include "ebb-haptics.h"
#include "ebb-swipe-tracker.h"
#include "priel-adwaita-preset.h"
#include "priel.h"

#define APP_ID "eu.jumplink.PrielArbitration"

/* A prototype parameter of rule 2, not a preset value: the strip along the leading edge. */
#define EDGE_STRIP_PX 32

typedef enum {
  RULE_AUTOMATIC,
  RULE_EXPLICIT,
  RULE_EDGE,
  RULE_FIRST,
  N_RULES
} Rule;

static const char *const rule_ids[N_RULES] = { "automatic", "explicit", "edge", "first" };

typedef struct
{
  AdwNavigationView *nav;
  AdwNavigationPage *root, *pushed;
  GtkWidget         *window;
  GtkApplication    *app;
  EbbHaptics        *haptics;
  EbbPreset          preset;
  Rule               rule;
  guint              row_begins, row_commits, row_cancels, ticks, pops;
} App;

static App A;

typedef struct
{
  GtkWidget       *host, *strip, *content;
  AdwActionRow    *row;
  EbbSwipeTracker *tracker;
  AdwAnimation    *anim;
  gboolean         on_pushed, armed, commit;
  double           offset;
  int              width, height;
  guint            archived;
} Row;

static void
place (Row *r)
{
  /* The start margin is the trailing movement in both text directions. */
  gtk_widget_set_margin_start (r->content, (int) round (r->offset));
}

static gboolean
size_tick (GtkWidget           *host,
           GdkFrameClock *clock G_GNUC_UNUSED,
           gpointer             data)
{
  Row *r = data;
  int  w = gtk_widget_get_width (host);

  if (w > 0 && w != r->width) {
    int h;

    r->width = w;
    gtk_widget_set_size_request (r->content, w, -1);
    gtk_widget_measure (r->content, GTK_ORIENTATION_VERTICAL, w, &h, NULL, NULL, NULL);
    r->height = h;
    gtk_widget_set_size_request (r->strip, w, h);
  }
  return G_SOURCE_CONTINUE;
}

static gboolean
page_can_pop (Row *r)
{
  GtkWidget *page = gtk_widget_get_ancestor (r->host, ADW_TYPE_NAVIGATION_PAGE);

  return page && adw_navigation_page_get_can_pop (ADW_NAVIGATION_PAGE (page)) &&
         adw_navigation_view_get_previous_page (A.nav, ADW_NAVIGATION_PAGE (page)) != NULL;
}

/* Rule decisions happen when the finger lands, before the tracker can claim. */
static void
probe_begin_cb (GtkGestureDrag *gesture G_GNUC_UNUSED,
                double                  x,
                double y                G_GNUC_UNUSED,
                Row                    *r)
{
  gboolean rtl = gtk_widget_get_direction (r->host) == GTK_TEXT_DIR_RTL;
  gboolean enabled = TRUE;

  ebb_swipe_tracker_set_reversed (r->tracker, rtl);

  switch (A.rule) {
  case RULE_AUTOMATIC:
    enabled = !page_can_pop (r);
    break;
  case RULE_EXPLICIT:
    enabled = !r->on_pushed;
    break;
  case RULE_EDGE:
    enabled = rtl ? x <= gtk_widget_get_width (r->host) - EDGE_STRIP_PX : x >= EDGE_STRIP_PX;
    break;
  default:
    break;
  }
  ebb_swipe_tracker_set_direction_enabled (r->tracker, EBB_SWIPE_POSITIVE, enabled);
}

static void
anim_value_cb (double   value,
               gpointer data)
{
  Row *r = data;

  r->offset = value;
  place (r);
}

static void
anim_done_cb (AdwAnimation *anim G_GNUC_UNUSED,
              Row               *r)
{
  ebb_swipe_tracker_set_settling (r->tracker, FALSE);
  if (r->commit) {
    char *s = g_strdup_printf ("Archived %u time(s)", ++r->archived);

    adw_action_row_set_subtitle (r->row, s);
    g_free (s);
    r->commit = FALSE;
    r->offset = 0;
    place (r);
  }
}

static void
settle (Row     *r,
        double   to,
        double   velocity,
        gboolean commit)
{
  AdwSpringParams    *spring = adw_spring_params_new (1.0, 1.0, 1000.0);
  AdwAnimationTarget *target = adw_callback_animation_target_new (anim_value_cb, r, NULL);

  if (r->anim) {
    adw_animation_pause (r->anim);
    g_object_unref (r->anim);
  }
  r->commit = commit;
  r->anim = g_object_ref (adw_spring_animation_new (r->host, r->offset, to, spring, target));
  adw_spring_animation_set_initial_velocity (ADW_SPRING_ANIMATION (r->anim), velocity);
  g_signal_connect (r->anim, "done", G_CALLBACK (anim_done_cb), r);
  ebb_swipe_tracker_set_settling (r->tracker, TRUE);
  adw_animation_play (r->anim);
}

static void
on_begin (EbbSwipeTracker *t G_GNUC_UNUSED,
          int device         G_GNUC_UNUSED,
          Row               *r)
{
  A.row_begins++;
  r->armed = FALSE;
}

static void
on_update (EbbSwipeTracker *t G_GNUC_UNUSED,
           double             offset,
           int device         G_GNUC_UNUSED,
           Row               *r)
{
  gboolean armed;

  r->offset = MAX (offset, 0);
  place (r);

  armed = ebb_is_armed (offset, r->width, &A.preset);
  if (armed && !r->armed) {
    A.ticks++;
    ebb_haptics_fire (A.haptics, EBB_HAPTIC_ARMED);
  }
  r->armed = armed;
}

static void
on_end (EbbSwipeTracker *t G_GNUC_UNUSED,
        double             offset,
        double             velocity,
        int                device,
        Row               *r)
{
  if (ebb_decide (offset, velocity, r->width, (EbbDevice) device, &A.preset) == EBB_DECISION_COMMIT) {
    A.row_commits++;
    ebb_haptics_fire (A.haptics, EBB_HAPTIC_COMMIT);
    settle (r, r->width, velocity, TRUE);
  } else {
    A.row_cancels++;
    settle (r, 0, velocity, FALSE);
  }
}

static void
on_cancel (EbbSwipeTracker *t G_GNUC_UNUSED,
           int device         G_GNUC_UNUSED,
           Row               *r)
{
  A.row_cancels++;
  settle (r, 0, 0, FALSE);
}

static void
on_interrupt (EbbSwipeTracker *t G_GNUC_UNUSED,
              double             value,
              double velocity    G_GNUC_UNUSED,
              Row               *r)
{
  if (r->anim)
    adw_animation_pause (r->anim);
  r->commit = FALSE;
  r->offset = value;
  place (r);
}

static void
settle_query (double  *value,
              double  *velocity,
              gpointer data)
{
  Row *r = data;

  *value = r->offset;
  *velocity = r->anim ? adw_spring_animation_get_velocity (ADW_SPRING_ANIMATION (r->anim)) : 0;
}

static void
row_free (gpointer data)
{
  Row *r = data;

  if (r->anim) {
    adw_animation_pause (r->anim);
    g_object_unref (r->anim);
  }
  g_free (r);
}

static GtkWidget *
make_row (const char *title,
          gboolean    on_pushed)
{
  Row        *r = g_new0 (Row, 1);
  GtkGesture *probe = gtk_gesture_drag_new ();
  GtkWidget  *row = adw_action_row_new ();

  r->on_pushed = on_pushed;
  r->row = ADW_ACTION_ROW (row);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  adw_action_row_set_subtitle (r->row, "Swipe towards the trailing side");
  gtk_widget_set_size_request (row, -1, 200);
  r->content = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (r->content), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (r->content, "boxed-list");
  gtk_list_box_append (GTK_LIST_BOX (r->content), row);

  r->host = gtk_overlay_new ();
  gtk_widget_set_overflow (r->host, GTK_OVERFLOW_HIDDEN);
  gtk_widget_set_hexpand (r->host, TRUE);
  gtk_widget_set_margin_top (r->host, 6);
  gtk_widget_set_margin_start (r->host, 0);

  r->strip = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (r->strip, "arb-strip");
  gtk_overlay_set_child (GTK_OVERLAY (r->host), r->strip);
  gtk_widget_set_halign (r->content, GTK_ALIGN_START);
  gtk_overlay_add_overlay (GTK_OVERLAY (r->host), r->content);

  r->tracker = ebb_swipe_tracker_new (r->host, GTK_ORIENTATION_HORIZONTAL, &A.preset);
  ebb_swipe_tracker_set_direction_enabled (r->tracker, EBB_SWIPE_NEGATIVE, FALSE);
  ebb_swipe_tracker_set_settle_query (r->tracker, settle_query, r);
  g_signal_connect (r->tracker, "begin", G_CALLBACK (on_begin), r);
  g_signal_connect (r->tracker, "update", G_CALLBACK (on_update), r);
  g_signal_connect (r->tracker, "end", G_CALLBACK (on_end), r);
  g_signal_connect (r->tracker, "cancel", G_CALLBACK (on_cancel), r);
  g_signal_connect (r->tracker, "interrupt", G_CALLBACK (on_interrupt), r);

  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (probe), TRUE);
  g_signal_connect (probe, "drag-begin", G_CALLBACK (probe_begin_cb), r);
  gtk_widget_add_controller (r->host, GTK_EVENT_CONTROLLER (probe));

  gtk_widget_add_tick_callback (r->host, size_tick, r, NULL);
  g_object_set_data_full (G_OBJECT (r->host), "arb-row", r, row_free);
  return r->host;
}

static void
push_cb (GtkButton *button G_GNUC_UNUSED,
         gpointer data     G_GNUC_UNUSED)
{
  if (adw_navigation_view_get_visible_page (A.nav) == A.root)
    adw_navigation_view_push (A.nav, A.pushed);
}

static GMenuModel *
make_menu (void)
{
  static const char *const rule_labels[N_RULES] = {
    "1 Navigation first, automatic", "1 Navigation first, explicit", "2 Row inside, edge strip",
    "3 First mover"
  };
  GMenu *menu = g_menu_new ();
  GMenu *rules = g_menu_new ();
  GMenu *dirs = g_menu_new ();

  for (int i = 0; i < N_RULES; i++) {
    GMenuItem *item = g_menu_item_new (rule_labels[i], NULL);

    g_menu_item_set_action_and_target (item, "app.rule", "s", rule_ids[i]);
    g_menu_append_item (rules, item);
    g_object_unref (item);
  }
  for (int i = 0; i < 2; i++) {
    GMenuItem *item = g_menu_item_new (i ? "Right to left" : "Left to right", NULL);

    g_menu_item_set_action_and_target (item, "app.direction", "s", i ? "rtl" : "ltr");
    g_menu_append_item (dirs, item);
    g_object_unref (item);
  }
  g_menu_append_section (menu, "Rule", G_MENU_MODEL (rules));
  g_menu_append_section (menu, "Direction", G_MENU_MODEL (dirs));
  g_object_unref (rules);
  g_object_unref (dirs);
  return G_MENU_MODEL (menu);
}

static AdwNavigationPage *
make_page (const char *title,
           const char *tag,
           gboolean    on_pushed,
           GMenuModel *menu)
{
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);
  GtkWidget *menu_button = gtk_menu_button_new ();

  gtk_menu_button_set_icon_name (GTK_MENU_BUTTON (menu_button), "open-menu-symbolic");
  gtk_menu_button_set_menu_model (GTK_MENU_BUTTON (menu_button), menu);
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), menu_button);
  if (!on_pushed) {
    GtkWidget *push = gtk_button_new_with_label ("Push");

    g_signal_connect (push, "clicked", G_CALLBACK (push_cb), NULL);
    adw_header_bar_pack_start (ADW_HEADER_BAR (header), push);
  }

  gtk_widget_set_margin_start (box, 12);
  gtk_widget_set_margin_end (box, 12);
  for (int i = 1; i <= 3; i++) {
    char *row_title = g_strdup_printf ("Row %d", i);

    gtk_box_append (GTK_BOX (box), make_row (row_title, on_pushed));
    g_free (row_title);
  }
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), box);
  return adw_navigation_page_new_with_tag (toolbar, title, tag);
}

static void
set_rule (const char *id)
{
  for (int i = 0; i < N_RULES; i++)
    if (g_str_equal (id, rule_ids[i]))
      A.rule = (Rule) i;
}

static void
set_direction (gboolean rtl)
{
  gtk_widget_set_default_direction (rtl ? GTK_TEXT_DIR_RTL : GTK_TEXT_DIR_LTR);
}

static void
rule_cb (GSimpleAction *action,
         GVariant      *value,
         gpointer data  G_GNUC_UNUSED)
{
  set_rule (g_variant_get_string (value, NULL));
  g_simple_action_set_state (action, value);
}

static void
direction_cb (GSimpleAction *action,
              GVariant      *value,
              gpointer data  G_GNUC_UNUSED)
{
  set_direction (g_str_equal (g_variant_get_string (value, NULL), "rtl"));
  g_simple_action_set_state (action, value);
}

static void
popped_cb (AdwNavigationView *nav  G_GNUC_UNUSED,
           AdwNavigationPage *page G_GNUC_UNUSED,
           gpointer data           G_GNUC_UNUSED)
{
  A.pops++;
}

/* ---- self-test ---------------------------------------------------------------------------- */

static int   failures;
static char *trace_dir;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

/* A fast flick of 187 px in 112 ms at y = 400, rightwards or leftwards. Same shape as
 * bench/traces/flick.trace. */
static char *
write_trace (double   start_x,
             gboolean leftwards)
{
  GString *s = g_string_new ("# surface 360x740\n# format t_ms x y\n");
  char    *path = g_build_filename (trace_dir, "flick.trace", NULL);

  for (int i = 0; i < 15; i++) {
    double x = start_x + (leftwards ? -1 : 1) * 13.333 * i;

    char xb[G_ASCII_DTOSTR_BUF_SIZE];

    g_ascii_formatd (xb, sizeof xb, "%.3f", x);
    g_string_append_printf (s, "%d %s 400\n", i * 8, xb);
  }
  g_file_set_contents (path, s->str, -1, NULL);
  g_string_free (s, TRUE);
  return path;
}

static void
inject (const char *path)
{
  GError      *error = NULL;
  GSubprocess *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM,
                                        path, NULL);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  if (!g_subprocess_get_successful (proc)) {
    g_printerr ("FAIL: the injector failed\n");
    failures++;
  }
  spin (900);
  g_object_unref (proc);
}

typedef struct
{
  const char *name;
  const char *rule;
  gboolean    pushed;
  double      start_x; /* LTR; mirrored in RTL */
  guint       begins, pops;
} Case;

static void
run_case (const Case *c,
          gboolean    rtl)
{
  double   start = rtl ? 360 - c->start_x : c->start_x;
  char    *path;
  gboolean expect_row = c->begins > 0;
  gboolean ok;

  set_rule (c->rule);
  set_direction (rtl);
  adw_navigation_view_pop_to_page (A.nav, A.root);
  spin (700);
  if (c->pushed) {
    adw_navigation_view_push (A.nav, A.pushed);
    spin (700);
  }
  A.row_begins = A.row_commits = A.row_cancels = A.ticks = A.pops = 0;

  path = write_trace (start, rtl);
  inject (path);
  g_free (path);

  ok = A.row_begins == c->begins && A.pops == c->pops &&
       (!expect_row || (A.row_commits == 1 && A.ticks == 1)) &&
       adw_navigation_view_get_visible_page (A.nav) == (c->pops ? A.root : (c->pushed ? A.pushed : A.root));
  g_print ("%s %-34s %s: row begins %u, commits %u, armed ticks %u, pops %u\n", ok ? "ok  " : "FAIL",
           c->name, rtl ? "rtl" : "ltr", A.row_begins, A.row_commits, A.ticks, A.pops);
  if (!ok)
    failures++;
}

static gboolean
self_test (gpointer data G_GNUC_UNUSED)
{
  static const Case cases[] = {
    { "rule 1 automatic, pushed page", "automatic", TRUE, 80, 0, 1 },
    { "rule 1 automatic, root page", "automatic", FALSE, 80, 1, 0 },
    { "rule 1 explicit, pushed page", "explicit", TRUE, 80, 0, 1 },
    { "rule 1 explicit, root page", "explicit", FALSE, 80, 1, 0 },
    { "rule 2 edge, inside, pushed page", "edge", TRUE, 80, 1, 0 },
    { "rule 2 edge, from the strip", "edge", TRUE, 10, 0, 1 },
    { "rule 3 first mover, pushed page", "first", TRUE, 80, 1, 0 },
    { "rule 3 first mover, root page", "first", FALSE, 80, 1, 0 },
  };
  GError *error = NULL;

  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);

  trace_dir = g_dir_make_tmp ("priel-arbitration-XXXXXX", &error);
  g_assert_no_error (error);

  for (int rtl = 0; rtl < 2; rtl++)
    for (guint i = 0; i < G_N_ELEMENTS (cases); i++)
      run_case (&cases[i], rtl);

  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_free (trace_dir);
  g_application_quit (G_APPLICATION (A.app));
  return G_SOURCE_REMOVE;
}

/* ---- application -------------------------------------------------------------------------- */

static gboolean run_self_test;

static void
activate (GApplication *app,
          gpointer data G_GNUC_UNUSED)
{
  static const GActionEntry entries[] = {
    { .name = "rule", .parameter_type = "s", .state = "'automatic'", .change_state = rule_cb },
    { .name = "direction", .parameter_type = "s", .state = "'ltr'", .change_state = direction_cb },
  };
  GtkCssProvider *css = gtk_css_provider_new ();
  GMenuModel     *menu;

  priel_adwaita_preset (FALSE, &A.preset);
  A.haptics = ebb_haptics_new (APP_ID, priel_adwaita_haptic_names (), NULL);

  gtk_css_provider_load_from_string (css, ".arb-strip { background-color: var(--accent-bg-color); }");
  gtk_style_context_add_provider_for_display (gdk_display_get_default (), GTK_STYLE_PROVIDER (css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  g_object_unref (css);

  g_action_map_add_action_entries (G_ACTION_MAP (app), entries, G_N_ELEMENTS (entries), NULL);

  menu = make_menu ();
  A.app = GTK_APPLICATION (app);
  A.nav = ADW_NAVIGATION_VIEW (adw_navigation_view_new ());
  A.root = make_page ("Root page", "root", FALSE, menu);
  A.pushed = g_object_ref_sink (make_page ("Pushed page", "pushed", TRUE, menu));
  g_signal_connect (A.nav, "popped", G_CALLBACK (popped_cb), NULL);
  adw_navigation_view_push (A.nav, A.root);

  A.window = adw_application_window_new (A.app);
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel arbitration prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  adw_application_window_set_content (ADW_APPLICATION_WINDOW (A.window), GTK_WIDGET (A.nav));
  if (run_self_test)
    gtk_window_fullscreen (GTK_WINDOW (A.window));
  gtk_window_present (GTK_WINDOW (A.window));

  if (run_self_test)
    g_idle_add (self_test, NULL);
}

int
main (int    argc,
      char **argv)
{
  AdwApplication *app;
  int             status, out = 0;

  for (int i = 1; i < argc; i++) {
    if (g_str_equal (argv[i], "--version")) {
      g_print ("priel-arbitration %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
      return 0;
    }
    if (g_str_equal (argv[i], "--self-test"))
      run_self_test = TRUE;
    else
      argv[++out] = argv[i];
  }
  argc = out + 1;

  app = adw_application_new (APP_ID, G_APPLICATION_NON_UNIQUE);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return failures ? 1 : status;
}
