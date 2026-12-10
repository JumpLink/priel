/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P58: PrielMediaViewer over five pictures.
 *
 *   priel-media-viewer-demo --self-test       inject the traces and check the viewer (dev/headless-run)
 *   priel-media-viewer-demo --probe=<csv> --replay=<trace>
 *                                             record every frame of a replayed touch, then quit
 *
 * The probe's value is the paging offset, which moves against the finger as a scroll value does,
 * and the release velocity is the one the viewer hands to its spring. */

#include <adwaita.h>
#include <math.h>
#include <string.h>
#include <priel.h>

#include "ebb.h"

#include "priel-media-viewer-private.h"
#include "priel-probe.h"
#include "priel-test-inject.h"

#define APP_ID "eu.jumplink.PrielMediaViewerDemo"
#define ITEMS 5
#define START 2

static struct
{
  GtkApplication   *app;
  GtkWidget        *window;
  PrielMediaViewer *viewer;
  GListStore       *store;
  PrielProbe       *probe;
  char             *probe_path;
  char             *replay_trace;
  gboolean          self_test;
  guint             closed;
} A;

static int failures;

static double
probe_value_cb (gpointer data G_GNUC_UNUSED)
{
  PrielMediaView v;

  priel_media_viewer_get_view (A.viewer, &v);
  return -v.page;
}

static double
probe_release_cb (gpointer data G_GNUC_UNUSED)
{
  double *v = g_object_steal_data (G_OBJECT (A.viewer), "priel-release-velocity");
  double  value = v ? *v : NAN;

  g_free (v);
  return value;
}

static GtkWidget *
create_item (gpointer item G_GNUC_UNUSED,
             gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);
  guint      n = 0;

  /* Each picture is a numbered tile, so a page turn can be seen. */
  for (guint i = 0; i < ITEMS; i++)
    if (g_list_model_get_item (G_LIST_MODEL (A.store), i) == item)
      n = i + 1, g_object_unref (item);
  {
    char *text = g_strdup_printf ("%u", n);

    gtk_label_set_label (GTK_LABEL (label), text);
    g_free (text);
  }
  gtk_widget_add_css_class (label, "title-1");
  gtk_widget_set_size_request (label, 360, 240);
  return label;
}

static void
on_closed (PrielMediaViewer *v G_GNUC_UNUSED,
           gpointer          data G_GNUC_UNUSED)
{
  A.closed++;
}

static void
reopen (void)
{
  PrielMediaView v = { 0, 0, 0, 1, 1, 1, 0, 0 };

  priel_media_viewer_set_position (A.viewer, START);
  priel_media_viewer_set_view (A.viewer, &v);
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
activate (GApplication *app,
          gpointer      d G_GNUC_UNUSED)
{
  A.store = g_list_store_new (G_TYPE_OBJECT);
  for (int i = 0; i < ITEMS; i++) {
    GObject *o = g_object_new (G_TYPE_OBJECT, NULL);

    g_list_store_append (A.store, o);
    g_object_unref (o);
  }
  A.viewer = PRIEL_MEDIA_VIEWER (priel_media_viewer_new ());
  priel_media_viewer_bind_model (A.viewer, G_LIST_MODEL (A.store), create_item, NULL, NULL);
  g_signal_connect (A.viewer, "closed", G_CALLBACK (on_closed), NULL);
  gtk_widget_set_halign (GTK_WIDGET (A.viewer), GTK_ALIGN_START);
  gtk_widget_set_valign (GTK_WIDGET (A.viewer), GTK_ALIGN_START);
  gtk_widget_set_size_request (GTK_WIDGET (A.viewer), 360, 740);

  A.window = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel media viewer prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  gtk_window_set_child (GTK_WINDOW (A.window), GTK_WIDGET (A.viewer));
  if (A.self_test || A.replay_trace)
    gtk_window_fullscreen (GTK_WINDOW (A.window));
  gtk_window_present (GTK_WINDOW (A.window));
  reopen ();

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
settle (void)
{
  PrielMediaMotion m;

  for (int i = 0; i < 300; i++) {
    priel_media_viewer_get_motion (A.viewer, &m);
    if (!m.running && priel_media_viewer_get_owner (A.viewer) == PRIEL_MEDIA_OWNER_NONE)
      break;
    spin (10);
  }
  spin (100);
}

static void
report (const char *name,
        gboolean    ok,
        const char *what)
{
  g_print ("%s %-32s %s\n", ok ? "ok  " : "FAIL", name, what);
  if (!ok)
    failures++;
}

static void
run_trace (const char *name,
           const char *what,
           gboolean  (*check) (void))
{
  char *path = g_build_filename (TRACE_DIR, name, NULL);

  A.closed = 0;
  reopen ();
  spin (500);
  priel_test_inject_trace (path, 1500);
  g_free (path);
  settle ();
  report (name, check (), what);
}

static gboolean
paged_next (void)
{
  return priel_media_viewer_get_open (A.viewer) && priel_media_viewer_get_position (A.viewer) == START + 1;
}

static gboolean
paged_either (void)
{
  return priel_media_viewer_get_open (A.viewer) && priel_media_viewer_get_position (A.viewer) != START;
}

static gboolean
dismissed (void)
{
  return A.closed == 1 && !priel_media_viewer_get_open (A.viewer);
}

static gboolean
unchanged (void)
{
  return A.closed == 0 && priel_media_viewer_get_open (A.viewer) && priel_media_viewer_get_position (A.viewer) == START;
}

static gboolean
zoomed (void)
{
  return A.closed == 0 && priel_media_viewer_get_position (A.viewer) == START && priel_media_viewer_get_zoom (A.viewer) > 1;
}

static gboolean
self_test (gpointer d G_GNUC_UNUSED)
{
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);
  run_trace ("media-viewer/slow-drag-left.trace", "a slow drag left pages", paged_next);
  run_trace ("flick.trace", "a flick pages", paged_either);
  run_trace ("media-viewer/slow-drag-down.trace", "a slow drag down dismisses", dismissed);
  run_trace ("media-viewer/diagonal-tie.trace", "an exact tie dismisses", dismissed);
  run_trace ("vertical-scroll.trace", "a scroll at fit size does nothing", unchanged);
  run_trace ("media-viewer/pinch-apart.trace", "two fingers apart zoom", zoomed);
  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_application_quit (G_APPLICATION (A.app));
  return G_SOURCE_REMOVE;
}

static void
activate_test (GApplication *app,
               gpointer      d)
{
  activate (app, d);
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
      g_print ("priel-media-viewer-demo %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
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
