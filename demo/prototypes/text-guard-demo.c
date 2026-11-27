/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* P62: a scrolling thread of selectable bubbles under EbbTextGuard.
 *
 *   priel-text-guard-demo               the thread, to try by hand
 *   priel-text-guard-demo --self-test   inject touch, mouse and keys and check the outcome
 *                                       (run under dev/headless-run --size 360x740)
 *
 * Each bubble is a PrielContextBin around a selectable label; its menu offers "Select all" and
 * "Copy", which is the touch path to the text under the guard (docs/design/touch-arbitration.md,
 * decision 14 and defect D2). The self-test covers the vectors V43 to V46 and the two rows of the
 * arbitration map where a PrielSwipeBin carries the bubble. */

#include <adwaita.h>
#include <glib/gstdio.h>
#include <priel.h>

#include "ebb-text-guard-private.h"
#include "priel-context-bin-private.h"
#include "priel-test-inject.h"

#define BUBBLES 40

typedef struct
{
  GtkWidget       *window;
  PrielScrollView *view;
  GtkAdjustment   *vadj;
  GtkWidget       *bins[BUBBLES];
  GtkWidget       *labels[BUBBLES];
  EbbTextGuard    *guards[BUBBLES];
  guint            starts, ends;
} Thread;

static Thread T;
static int    failures;

static void
spin (guint ms)
{
  priel_test_inject_spin (ms);
}

static void
select_all_cb (GSimpleAction *a G_GNUC_UNUSED,
               GVariant *p      G_GNUC_UNUSED,
               gpointer         guard)
{
  ebb_text_guard_select_all (guard);
}

static void
copy_cb (GSimpleAction *a G_GNUC_UNUSED,
         GVariant *p      G_GNUC_UNUSED,
         gpointer         guard)
{
  ebb_text_guard_copy (guard);
}

static void
start_cb (GSimpleAction *a G_GNUC_UNUSED,
          GVariant *p      G_GNUC_UNUSED,
          gpointer data    G_GNUC_UNUSED)
{
  T.starts++;
}

static void
end_cb (GSimpleAction *a G_GNUC_UNUSED,
        GVariant *p      G_GNUC_UNUSED,
        gpointer data    G_GNUC_UNUSED)
{
  T.ends++;
}

static GMenuModel *
make_menu (void)
{
  GMenu *menu = g_menu_new ();

  g_menu_append (menu, "Select all", "bubble.select-all");
  g_menu_append (menu, "Copy", "bubble.copy");
  return G_MENU_MODEL (menu);
}

static void
build (gboolean swipe)
{
  GtkWidget          *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GMenuModel         *menu = make_menu ();
  GSimpleActionGroup *rows = g_simple_action_group_new ();
  GSimpleAction      *sa = g_simple_action_new ("start", NULL);
  GSimpleAction      *ea = g_simple_action_new ("end", NULL);

  g_signal_connect (sa, "activate", G_CALLBACK (start_cb), NULL);
  g_signal_connect (ea, "activate", G_CALLBACK (end_cb), NULL);
  g_action_map_add_action (G_ACTION_MAP (rows), G_ACTION (sa));
  g_action_map_add_action (G_ACTION_MAP (rows), G_ACTION (ea));
  g_object_unref (sa);
  g_object_unref (ea);

  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  memset (&T, 0, sizeof T);

  for (int i = 0; i < BUBBLES; i++) {
    g_autofree char          *text = g_strdup_printf ("Bubble %d: some words you may want to copy", i);
    GtkWidget                *label = gtk_label_new (text);
    GtkWidget                *bin = priel_context_bin_new ();
    GSimpleActionGroup       *group = g_simple_action_group_new ();
    static const GActionEntry entries[] = {
      { .name = "select-all", .activate = NULL },
      { .name = "copy", .activate = NULL },
    };
    GtkWidget *row = bin;

    gtk_label_set_selectable (GTK_LABEL (label), TRUE);
    gtk_label_set_xalign (GTK_LABEL (label), 0);
    gtk_widget_set_hexpand (label, TRUE);
    gtk_widget_set_margin_start (label, 18);
    gtk_widget_set_margin_end (label, 18);
    gtk_widget_set_size_request (label, -1, 60);
    T.labels[i] = label;
    T.guards[i] = ebb_text_guard_new (GTK_LABEL (label));

    (void) entries;
    {
      GSimpleAction *all = g_simple_action_new ("select-all", NULL);
      GSimpleAction *copy = g_simple_action_new ("copy", NULL);

      g_signal_connect (all, "activate", G_CALLBACK (select_all_cb), T.guards[i]);
      g_signal_connect (copy, "activate", G_CALLBACK (copy_cb), T.guards[i]);
      g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (all));
      g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (copy));
      g_object_unref (all);
      g_object_unref (copy);
    }
    priel_context_bin_set_child (PRIEL_CONTEXT_BIN (bin), label);
    priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (bin), menu);
    gtk_widget_insert_action_group (bin, "bubble", G_ACTION_GROUP (group));
    g_object_unref (group);
    T.bins[i] = bin;

    if (swipe) {
      PrielSwipeAction *start = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Reply", "icon-name",
                                              "mail-reply-sender-symbolic", "action-name", "rows.start", NULL);
      PrielSwipeAction *end = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Delete", "icon-name",
                                            "user-trash-symbolic", "action-name", "rows.end", NULL);

      row = g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", bin, "start-action", start, "end-action", end, NULL);
      g_object_unref (start);
      g_object_unref (end);
    }
    gtk_box_append (GTK_BOX (box), row);
  }
  g_object_unref (menu);

  T.view = PRIEL_SCROLL_VIEW (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (T.view, GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (T.view, GTK_POLICY_EXTERNAL);
  priel_scroll_view_set_child (T.view, box);
  gtk_widget_set_vexpand (GTK_WIDGET (T.view), TRUE);
  T.vadj = priel_scroll_view_get_vadjustment (T.view);

  T.window = gtk_window_new ();
  gtk_window_set_title (GTK_WINDOW (T.window), "Priel text guard prototype");
  gtk_window_set_default_size (GTK_WINDOW (T.window), 360, 740);
  gtk_widget_insert_action_group (T.window, "rows", G_ACTION_GROUP (rows));
  g_object_unref (rows);
  gtk_window_set_child (GTK_WINDOW (T.window), GTK_WIDGET (T.view));
}

/* ---- self-test ---------------------------------------------------------------------------- */

static void
check (gboolean    ok,
       const char *what)
{
  g_print ("%s %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok)
    failures++;
}

static int
selected_labels (void)
{
  int n = 0;

  for (int i = 0; i < BUBBLES; i++)
    if (gtk_label_get_selection_bounds (GTK_LABEL (T.labels[i]), NULL, NULL))
      n++;
  return n;
}

static void
clear_selection (void)
{
  for (int i = 0; i < BUBBLES; i++)
    gtk_label_select_region (GTK_LABEL (T.labels[i]), 0, 0);
  gtk_widget_grab_focus (GTK_WIDGET (T.view));
  spin (100);
}

static void
rewind_thread (void)
{
  gtk_adjustment_set_value (T.vadj, 0);
  T.starts = T.ends = 0;
  clear_selection ();
  spin (300);
}

static void
run_tool (const char *mode,
          const char *a,
          const char *b,
          const char *c,
          const char *d,
          const char *e)
{
  const char  *argv[] = { "python3", INJECT_PROGRAM, mode, a, b, c, d, e, NULL };
  GError      *error = NULL;
  GSubprocess *proc = g_subprocess_newv (argv, G_SUBPROCESS_FLAGS_NONE, &error);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, (GAsyncReadyCallback) priel_test_inject_flag, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  check (g_subprocess_get_successful (proc), mode);
  spin (500);
  g_object_unref (proc);
}

static void
touch_samples (const char *samples,
               guint       settle)
{
  g_autofree char *path = NULL;
  int              fd = g_file_open_tmp ("priel-text-guard-XXXXXX.trace", &path, NULL);

  g_assert_cmpint (fd, >=, 0);
  close (fd);
  g_assert_true (g_file_set_contents (path, samples, -1, NULL));
  priel_test_inject_trace (path, settle);
  g_unlink (path);
}

static void
touch_trace (const char *name)
{
  g_autofree char *file = g_strdup_printf ("%s.trace", name);
  g_autofree char *path = g_build_filename (TRACE_DIR, file, NULL);

  priel_test_inject_trace (path, 2500);
}

static void
show (gboolean swipe)
{
  build (swipe);
  gtk_window_fullscreen (GTK_WINDOW (T.window));
  gtk_window_present (GTK_WINDOW (T.window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (T.window) && gtk_widget_get_width (T.window) > 0); i++)
    spin (10);
  spin (500);
}

static void
hide (void)
{
  for (int i = 0; i < BUBBLES; i++)
    ebb_text_guard_free (T.guards[i]);
  gtk_window_destroy (GTK_WINDOW (T.window));
  spin (300);
}

static gboolean
menu_offers (GMenuModel *model,
             const char *label)
{
  for (int i = 0; i < g_menu_model_get_n_items (model); i++) {
    g_autofree char *l = NULL;

    if (g_menu_model_get_item_attribute (model, i, G_MENU_ATTRIBUTE_LABEL, "s", &l) && g_str_equal (l, label))
      return TRUE;
  }
  return FALSE;
}

static void
scenario_plain (void)
{
  int         s, e;
  GtkWidget  *popover;
  GMenuModel *model;

  show (FALSE);

  /* V43: a vertical scroll that starts on the text scrolls and selects nothing. */
  rewind_thread ();
  touch_trace ("vertical-scroll");
  check (gtk_adjustment_get_value (T.vadj) > 250, "V43 a vertical drag on the text scrolls the list");
  check (selected_labels () == 0, "V43 and selects nothing");
  check (gtk_label_get_selectable (GTK_LABEL (T.labels[0])), "V43 selectable is back after the lift");

  /* V45: two taps on one word do not select. */
  rewind_thread ();
  touch_samples ("0 120 400 0\n40 120 400 0\n190 120 400 1\n230 120 400 1\n", 800);
  check (selected_labels () == 0, "V45 a double tap selects nothing");

  /* V46: a mouse drag selects, as without a guard. */
  rewind_thread ();
  run_tool ("--drag", "100", "400", "250", "400", NULL);
  check (selected_labels () == 1, "V46 a mouse drag still selects");

  /* Keyboard: Ctrl+A on the focused label selects all. */
  rewind_thread ();
  gtk_widget_grab_focus (T.labels[6]);
  gtk_label_select_region (GTK_LABEL (T.labels[6]), 0, 0);
  spin (200);
  run_tool ("--keys", "0xffe3+0x61", NULL, NULL, NULL, NULL);
  check (gtk_label_get_selection_bounds (GTK_LABEL (T.labels[6]), &s, &e) && s == 0 && e > 10,
         "the keyboard path (Ctrl+A) is unchanged");

  /* V44: a long press opens the menu, and the menu is the touch path to the text. */
  rewind_thread ();
  touch_samples ("0 120 400\n900 120 400\n", 800);
  popover = priel_context_bin_get_popover (PRIEL_CONTEXT_BIN (T.bins[6]));
  model = priel_context_bin_get_menu_model (PRIEL_CONTEXT_BIN (T.bins[6]));
  check (popover && gtk_widget_get_mapped (popover), "V44 a rest on the text opens the context bin's menu");
  check (menu_offers (model, "Select all") && menu_offers (model, "Copy"), "V44 the menu offers Select all and Copy");
  check (selected_labels () == 0, "V44 and the rest selected nothing");
  gtk_widget_activate_action (T.bins[6], "bubble.select-all", NULL);
  check (gtk_label_get_selection_bounds (GTK_LABEL (T.labels[6]), &s, &e) && s == 0 && e > 10,
         "the second path (Select all) selects under the guard");
  gtk_widget_activate_action (T.bins[6], "bubble.copy", NULL);
  priel_context_bin_popdown (PRIEL_CONTEXT_BIN (T.bins[6]));
  spin (300);

  /* Detached, the label is as it was: the touch drag is the label's again. */
  for (int i = 0; i < BUBBLES; i++)
    ebb_text_guard_free (T.guards[i]), T.guards[i] = NULL;
  rewind_thread ();
  touch_trace ("vertical-scroll");
  check (gtk_adjustment_get_value (T.vadj) < 5, "detached: the label claims the touch again, as before");
  hide ();
}

static void
scenario_swipe (void)
{
  show (TRUE);

  rewind_thread ();
  touch_trace ("vertical-scroll");
  check (gtk_adjustment_get_value (T.vadj) > 250 && T.starts == 0 && T.ends == 0,
         "C20 on a swipe bin row, a vertical drag belongs to the scroller");
  check (selected_labels () == 0, "C20 and selects nothing");

  rewind_thread ();
  touch_trace ("slow-drag");
  check (T.starts == 1 && gtk_adjustment_get_value (T.vadj) < 5,
         "C20 on a swipe bin row, a horizontal drag belongs to the row");
  check (selected_labels () == 0, "C20 and selects nothing");
  hide ();
}

static gboolean
self_test (gpointer loop)
{
  scenario_plain ();
  scenario_swipe ();
  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_main_loop_quit (loop);
  return G_SOURCE_REMOVE;
}

int
main (int    argc,
      char **argv)
{
  gboolean   test = FALSE;
  GMainLoop *loop;

  for (int i = 1; i < argc; i++)
    if (g_str_equal (argv[i], "--self-test"))
      test = TRUE;

  adw_init ();
  loop = g_main_loop_new (NULL, FALSE);
  if (test) {
    g_idle_add (self_test, loop);
  } else {
    build (FALSE);
    g_signal_connect_swapped (T.window, "destroy", G_CALLBACK (g_main_loop_quit), loop);
    gtk_window_present (GTK_WINDOW (T.window));
  }
  g_main_loop_run (loop);
  g_main_loop_unref (loop);
  return failures ? 1 : 0;
}
