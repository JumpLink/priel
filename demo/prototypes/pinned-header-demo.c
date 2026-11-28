/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P56: PrielPinnedHeader over a sectioned list of 1,000 rows.
 *
 *   priel-pinned-header-demo --self-test    inject a scroll and check the pinned section
 *   priel-pinned-header-demo --probe=<csv> --replay=<trace>
 *                                           record every frame of a replayed touch, then quit
 *
 * The probe's value is the list's scroll position. */

#include <adwaita.h>
#include <math.h>
#include <string.h>
#include <priel.h>

#include "ebb.h"

#include "priel-pinned-header-private.h"
#include "priel-probe.h"
#include "priel-test-inject.h"

#define APP_ID "eu.jumplink.PrielPinnedHeaderDemo"
#define ROWS 1000

static struct
{
  GtkApplication    *app;
  GtkWidget         *window;
  GtkWidget         *scrolled;
  PrielPinnedHeader *wrapper;
  GtkAdjustment     *adj;
  PrielProbe        *probe;
  char              *probe_path;
  char              *replay_trace;
  gboolean           self_test;
} A;

static int failures;

static double
probe_value_cb (gpointer data G_GNUC_UNUSED)
{
  return gtk_adjustment_get_value (A.adj);
}

static void
row_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_list_item_set_child (item, label);
}

static void
row_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  gtk_label_set_label (GTK_LABEL (gtk_list_item_get_child (item)),
                       gtk_string_object_get_string (gtk_list_item_get_item (item)));
}

static void
header_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_add_css_class (label, "heading");
  gtk_list_header_set_child (header, label);
}

static void
header_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d G_GNUC_UNUSED)
{
  const char      *first = gtk_string_object_get_string (gtk_list_header_get_item (header));
  g_autofree char *text = g_strdup_printf ("Section %.*s", (int) strcspn (first, " "), first + 1);

  gtk_label_set_label (GTK_LABEL (gtk_list_header_get_child (header)), text);
}

/* Sections of unequal length: 2, 12, 1, 3 and so on, with two of 400 and 1. */
static GListModel *
make_model (void)
{
  static const guint sizes[] = { 2, 12, 1, 3, 400, 1, 7, 25, 1, 400 };
  GListStore        *store = g_list_store_new (GTK_TYPE_STRING_LIST);
  guint              made = 0, i = 0;

  while (made < ROWS) {
    guint          n = MIN (sizes[i % G_N_ELEMENTS (sizes)], ROWS - made);
    GtkStringList *list = gtk_string_list_new (NULL);

    for (guint j = 0; j < n; j++) {
      g_autofree char *s = g_strdup_printf ("s%u row %u", i, j + 1);

      gtk_string_list_append (list, s);
    }
    g_list_store_append (store, list);
    g_object_unref (list);
    made += n;
    i++;
  }
  return G_LIST_MODEL (gtk_flatten_list_model_new (G_LIST_MODEL (store)));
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
  GtkListItemFactory *rows = gtk_signal_list_item_factory_new ();
  GtkListItemFactory *headers = gtk_signal_list_item_factory_new ();
  GtkWidget          *list;
  GtkWidget          *header = adw_header_bar_new ();
  GtkWidget          *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  g_signal_connect (rows, "setup", G_CALLBACK (row_setup), NULL);
  g_signal_connect (rows, "bind", G_CALLBACK (row_bind), NULL);
  g_signal_connect (headers, "setup", G_CALLBACK (header_setup), NULL);
  g_signal_connect (headers, "bind", G_CALLBACK (header_bind), NULL);
  list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (make_model ())), rows);
  gtk_list_view_set_header_factory (GTK_LIST_VIEW (list), headers);
  gtk_widget_add_css_class (list, "rich-list");
  g_object_unref (headers);

  A.wrapper = PRIEL_PINNED_HEADER (priel_pinned_header_new ());
  priel_pinned_header_set_child (A.wrapper, GTK_LIST_VIEW (list));
  A.scrolled = g_object_new (PRIEL_TYPE_SCROLL_VIEW, "hscrollbar-policy", GTK_POLICY_NEVER,
                             "vscrollbar-policy", GTK_POLICY_EXTERNAL, "child", A.wrapper,
                             "vexpand", TRUE, NULL);
  A.adj = priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (A.scrolled));

  gtk_box_append (GTK_BOX (box), header);
  gtk_box_append (GTK_BOX (box), A.scrolled);
  A.window = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel pinned header prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  gtk_window_set_child (GTK_WINDOW (A.window), box);
  if (A.self_test || A.replay_trace)
    gtk_window_fullscreen (GTK_WINDOW (A.window));
  gtk_window_present (GTK_WINDOW (A.window));

  A.probe = priel_probe_new (A.window, probe_value_cb, NULL);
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
check (const char *name, gboolean ok)
{
  g_print ("%s %s\n", ok ? "ok  " : "FAIL", name);
  if (!ok)
    failures++;
}

static void
jump (double value)
{
  gtk_adjustment_set_value (A.adj, value);
  spin (100);
}

static gboolean
self_test (gpointer d G_GNUC_UNUSED)
{
  g_autofree char *path = g_build_filename (TRACE_DIR, "vertical-scroll.trace", NULL);
  guint            s, e;
  int              o, h;

  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);

  check ("rest: nothing pinned", !priel_pinned_header_get_pinned (A.wrapper, NULL, NULL, NULL, NULL));
  jump (30);
  check ("section 0 pinned", priel_pinned_header_get_pinned (A.wrapper, &s, &e, &o, &h) && s == 0 && e == 2 && o == 0);
  jump (3000);
  check ("a jump into the 400-row section", priel_pinned_header_get_pinned (A.wrapper, &s, &e, &o, &h) && e - s > 12);
  jump (0);
  check ("back at the start: nothing pinned", !priel_pinned_header_get_pinned (A.wrapper, NULL, NULL, NULL, NULL));
  jump (500);
  priel_test_inject_trace (path, 1500);
  check ("a touch scroll moved the list", gtk_adjustment_get_value (A.adj) != 500);
  check ("and a section is held", priel_pinned_header_get_pinned (A.wrapper, NULL, NULL, NULL, NULL));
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
      g_print ("priel-pinned-header-demo %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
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
