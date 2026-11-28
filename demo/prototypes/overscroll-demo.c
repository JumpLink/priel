/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P63: EbbOverscroll behind PrielRefreshView's pointer path.
 *
 *   priel-overscroll-demo               the prototype: scroll the wheel or two fingers up at the top
 *   priel-overscroll-demo --version     print the version and exit (needs no display)
 *   priel-overscroll-demo --self-test   inject wheel, two-finger scroll and drags (dev/headless-run)
 */

#include <adwaita.h>
#include <stdio.h>
#include <string.h>

#include "ebb.h"
#include "priel.h"

#define APP_ID "eu.jumplink.PrielOverscrollDemo"

static struct
{
  GtkApplication *app;
  GtkWidget      *window, *view, *status;
  GtkAdjustment  *vadj;
  guint           requests;
} A;

static int failures;

static void
requested_cb (PrielRefreshView *v G_GNUC_UNUSED, gpointer d G_GNUC_UNUSED)
{
  A.requests++;
  gtk_label_set_text (GTK_LABEL (A.status), "Refresh requested");
  /* The prototype's "network": done after a second. */
}

static gboolean
finish_cb (gpointer d G_GNUC_UNUSED)
{
  if (A.view && priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (A.view)))
    priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (A.view), FALSE);
  return G_SOURCE_CONTINUE;
}

static void
activate (GApplication *app, gpointer d G_GNUC_UNUSED)
{
  GtkWidget *list = gtk_list_box_new ();
  GtkWidget *sw = priel_scroll_view_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  for (int i = 0; i < 100; i++) {
    char *t = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (t));
    g_free (t);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (sw), GTK_POLICY_NEVER);
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (sw), list);
  gtk_widget_set_vexpand (sw, TRUE);
  A.vadj = priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (sw));

  A.view = g_object_new (PRIEL_TYPE_REFRESH_VIEW, "child", sw, NULL);
  gtk_widget_set_vexpand (A.view, TRUE);
  g_signal_connect (A.view, "refresh-requested", G_CALLBACK (requested_cb), NULL);
  A.status = gtk_label_new ("Scroll up at the top of the list");
  gtk_box_append (GTK_BOX (box), A.view);
  gtk_box_append (GTK_BOX (box), A.status);
  g_timeout_add (1500, finish_cb, NULL);

  A.window = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel overscroll prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  gtk_window_set_child (GTK_WINDOW (A.window), box);
  if (g_object_get_data (G_OBJECT (app), "self-test"))
    gtk_window_fullscreen (GTK_WINDOW (A.window));
  gtk_window_present (GTK_WINDOW (A.window));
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
on_injected (GObject *s G_GNUC_UNUSED, GAsyncResult *r G_GNUC_UNUSED, gpointer done)
{
  *(gboolean *) done = TRUE;
}

static void
inject (const char *a, const char *b, const char *c, const char *d, const char *e, const char *f)
{
  const char  *argv[] = { "python3", INJECT_PROGRAM, a, b, c, d, e, f, NULL };
  GError      *error = NULL;
  GSubprocess *proc = g_subprocess_newv (argv, G_SUBPROCESS_FLAGS_NONE, &error);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  if (!g_subprocess_get_successful (proc)) {
    g_printerr ("FAIL: the injector failed\n");
    failures++;
  }
  g_object_unref (proc);
  spin (1500);
}

typedef struct
{
  const char *name;
  double      scrolled;
  const char *args[6];
  guint       requests;
} Case;

static void
run_case (const Case *c)
{
  gboolean ok;

  priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (A.view), FALSE);
  spin (800);
  gtk_adjustment_set_value (A.vadj, c->scrolled);
  spin (300);
  A.requests = 0;
  inject (c->args[0], c->args[1], c->args[2], c->args[3], c->args[4], c->args[5]);
  ok = A.requests == c->requests;
  g_print ("%s %-44s requests %u (want %u)\n", ok ? "ok  " : "FAIL", c->name, A.requests, c->requests);
  if (!ok)
    failures++;
}

static gboolean
self_test (gpointer d G_GNUC_UNUSED)
{
  static const Case cases[] = {
    { "wheel up, 3 notches, at the top", 0, { "--scroll", "180", "300", "up", "3", NULL }, 1 },
    { "wheel down is the list's", 0, { "--scroll", "180", "300", "down", "3", NULL }, 0 },
    { "wheel up to the top and stop", 400, { "--scroll", "180", "300", "up", "8", NULL }, 0 },
    { "two-finger up, 10 events, at the top", 0, { "--smooth", "180", "300", "up", "10", NULL }, 1 },
    { "two-finger up, 2 events, short of 144", 0, { "--smooth", "180", "300", "up", "2", NULL }, 0 },
    { "two-finger up that began scrolled", 120, { "--smooth", "180", "300", "up", "40", NULL }, 0 },
  };

  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);
  for (guint i = 0; i < G_N_ELEMENTS (cases); i++)
    run_case (&cases[i]);
  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_application_quit (G_APPLICATION (A.app));
  return G_SOURCE_REMOVE;
}

static gboolean run_self_test;

static void
activate_test (GApplication *app, gpointer d)
{
  g_object_set_data (G_OBJECT (app), "self-test", GINT_TO_POINTER (1));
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
      g_print ("priel-overscroll-demo %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
      return 0;
    }
    if (g_str_equal (argv[i], "--self-test"))
      run_self_test = TRUE;
    else
      argv[++out] = argv[i];
  }
  argc = out + 1;

  adw_init ();
  app = adw_application_new (APP_ID, G_APPLICATION_NON_UNIQUE);
  A.app = GTK_APPLICATION (app);
  g_signal_connect (app, "activate", G_CALLBACK (run_self_test ? activate_test : activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return failures ? 1 : status;
}
