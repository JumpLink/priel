/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P52: PrielViewPager with a PrielViewSwitcherBin over three pages.
 *
 *   priel-view-pager-demo --self-test       inject the traces and check the pages (dev/headless-run)
 *   priel-view-pager-demo --probe=<csv> --replay=<trace>
 *                                           record every frame of a replayed touch, then quit
 *
 * The probe's value is the pager's offset, which moves against the finger as a scroll value does,
 * and the release velocity is the one the pager hands to its spring. */

#include <adwaita.h>
#include <math.h>
#include <string.h>
#include <priel.h>

#include "ebb.h"

#include "priel-probe.h"
#include "priel-test-inject.h"
#include "priel-view-pager-private.h"

#define APP_ID "eu.jumplink.PrielViewPagerDemo"

static struct
{
  GtkApplication *app;
  GtkWidget      *window;
  PrielViewPager *pager;
  AdwViewStack   *stack;
  GtkWidget      *pages[3];
  PrielProbe     *probe;
  char           *probe_path;
  char           *replay_trace;
  gboolean        self_test;
} A;

static int failures;

static double
probe_value_cb (gpointer data G_GNUC_UNUSED)
{
  return priel_view_pager_get_phase (A.pager) == PRIEL_VIEW_PHASE_REST ? 0 : priel_view_pager_get_offset (A.pager);
}

static double
probe_release_cb (gpointer data G_GNUC_UNUSED)
{
  double *v = g_object_steal_data (G_OBJECT (A.pager), "priel-release-velocity");
  double  value = v ? *v : NAN;

  g_free (v);
  return value;
}

static GtkWidget *
make_page (int index)
{
  GtkWidget *list = gtk_list_box_new ();
  GtkWidget *scrolled = priel_scroll_view_new ();

  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  for (int i = 0; i < 40; i++) {
    char *t = g_strdup_printf ("Page %d, row %d", index + 1, i + 1);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (t));
    g_free (t);
  }
  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scrolled), GTK_POLICY_NEVER);
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scrolled), list);
  gtk_widget_set_vexpand (scrolled, TRUE);
  return scrolled;
}

static void
replay_tail (gpointer data G_GNUC_UNUSED)
{
  GError *error = NULL;

  if (A.probe && priel_probe_is_recording (A.probe) && !priel_probe_stop (A.probe, &error)) {
    g_printerr ("probe: %s\n", error->message);
    g_clear_error (&error);
  }
  g_application_quit (G_APPLICATION (A.app));
}

static gboolean
replay_tail_cb (gpointer data)
{
  replay_tail (data);
  return G_SOURCE_REMOVE;
}

static void
replay_done_cb (gpointer data G_GNUC_UNUSED)
{
  g_timeout_add (2500, replay_tail_cb, NULL);
}

static gboolean
replay_start_cb (gpointer data G_GNUC_UNUSED)
{
  GError *error = NULL;

  if (A.probe_path && !priel_probe_start (A.probe, A.probe_path, &error)) {
    g_printerr ("probe: %s\n", error->message);
    g_clear_error (&error);
  }
  if (!priel_probe_replay (A.replay_trace, replay_done_cb, NULL, &error)) {
    g_printerr ("replay: %s\n", error->message);
    g_clear_error (&error);
    g_application_quit (G_APPLICATION (A.app));
  }
  return G_SOURCE_REMOVE;
}

static void
activate (GApplication *app, gpointer d G_GNUC_UNUSED)
{
  static const char *const titles[] = { "Inbox", "Contacts", "Calendar" };
  GtkWidget               *switcher = adw_view_switcher_new ();
  GtkWidget               *header = adw_header_bar_new ();
  GtkWidget               *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget               *bin;

  A.stack = ADW_VIEW_STACK (adw_view_stack_new ());
  for (int i = 0; i < 3; i++) {
    A.pages[i] = make_page (i);
    adw_view_stack_add_titled_with_icon (A.stack, A.pages[i], titles[i], titles[i],
                                         i == 0 ? "mail-unread-symbolic" : i == 1 ? "avatar-default-symbolic"
                                                                                  : "x-office-calendar-symbolic");
  }
  adw_view_stack_set_visible_child (A.stack, A.pages[1]);
  adw_view_switcher_set_stack (ADW_VIEW_SWITCHER (switcher), A.stack);
  adw_view_switcher_set_policy (ADW_VIEW_SWITCHER (switcher), ADW_VIEW_SWITCHER_POLICY_WIDE);

  A.pager = PRIEL_VIEW_PAGER (priel_view_pager_new ());
  priel_view_pager_set_stack (A.pager, A.stack);
  gtk_widget_set_vexpand (GTK_WIDGET (A.pager), TRUE);

  bin = g_object_new (PRIEL_TYPE_VIEW_SWITCHER_BIN, "child", switcher, "pager", A.pager, NULL);
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), bin);
  gtk_box_append (GTK_BOX (box), header);
  gtk_box_append (GTK_BOX (box), GTK_WIDGET (A.pager));

  A.window = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel view pager prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  gtk_window_set_child (GTK_WINDOW (A.window), box);
  if (A.self_test || A.replay_trace)
    gtk_window_fullscreen (GTK_WINDOW (A.window));
  gtk_window_present (GTK_WINDOW (A.window));

  A.probe = priel_probe_new (A.window, probe_value_cb, NULL);
  priel_probe_set_release_func (A.probe, probe_release_cb, NULL);
  if (A.replay_trace)
    g_timeout_add (1000, replay_start_cb, NULL);
}

/* ---- self-test ---------------------------------------------------------------------------- */

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
check (const char *name, GtkWidget *want, int first)
{
  gboolean ok;

  for (int i = 0; i < 300 && priel_view_pager_get_phase (A.pager) != PRIEL_VIEW_PHASE_REST; i++)
    spin (10);
  spin (100);
  ok = adw_view_stack_get_visible_child (A.stack) == want;
  g_print ("%s %-44s page %d (want %d)\n", ok ? "ok  " : "FAIL", name,
           priel_view_pager_get_page_index (A.pager, adw_view_stack_get_visible_child (A.stack)) + 1, first);
  if (!ok)
    failures++;
}

static void
run_trace (const char *name, int start, int want)
{
  char *path = g_build_filename (TRACE_DIR, name, NULL);

  adw_view_stack_set_visible_child (A.stack, A.pages[start]);
  spin (500);
  priel_test_inject_trace (path, 1500);
  g_free (path);
  check (name, A.pages[want], want + 1);
}

static gboolean
self_test (gpointer d G_GNUC_UNUSED)
{
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);
  run_trace ("slow-drag.trace", 1, 0);
  run_trace ("flick.trace", 1, 0);
  run_trace ("slow-drag.trace", 0, 0);
  run_trace ("vertical-scroll.trace", 1, 1);
  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_application_quit (G_APPLICATION (A.app));
  return G_SOURCE_REMOVE;
}

static void
activate_test (GApplication *app, gpointer d)
{
  activate (app, d);
  g_idle_add (self_test, NULL);
}

int
main (int argc, char **argv)
{
  AdwApplication *app;
  int             status, out = 0;

  for (int i = 1; i < argc; i++) {
    if (g_str_equal (argv[i], "--version")) {
      g_print ("priel-view-pager-demo %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
      return 0;
    }
    if (g_str_equal (argv[i], "--self-test"))
      A.self_test = TRUE;
    else if (g_str_has_prefix (argv[i], "--probe="))
      A.probe_path = g_strdup (argv[i] + strlen ("--probe="));
    else if (g_str_has_prefix (argv[i], "--replay="))
      A.replay_trace = g_strdup (argv[i] + strlen ("--replay="));
    else
      argv[++out] = argv[i];
  }
  argc = out + 1;

  adw_init ();
  app = adw_application_new (APP_ID, G_APPLICATION_NON_UNIQUE);
  A.app = GTK_APPLICATION (app);
  g_signal_connect (app, "activate", G_CALLBACK (A.self_test ? activate_test : activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return failures ? 1 : status;
}
