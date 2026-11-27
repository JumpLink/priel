/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P61: EbbLongPress on a button inside a PrielContextBin.
 *
 *   priel-long-press-demo               the prototype: hold the button, or press Alt+Return on it
 *   priel-long-press-demo --version     print the version and exit (needs no display)
 *   priel-long-press-demo --self-test   inject touch traces and check the outcome (dev/headless-run)
 *
 * The key path sits beside the gesture on purpose: a long press is never the only way to an action.
 */

#include <adwaita.h>
#include <stdio.h>
#include <string.h>

#include "ebb.h"
#include "ebb-long-press-private.h"
#include "priel-adwaita-preset.h"
#include "priel-context-bin-private.h"
#include "priel.h"

#define APP_ID "eu.jumplink.PrielLongPressDemo"

static struct
{
  GtkApplication *app;
  GtkWidget      *window, *bin, *button, *label, *status;
  EbbLongPress   *press;
  EbbHaptics     *haptics;
  guint           activated, clicks;
  gboolean        steal, hide_on_touch;
} A;

static int   failures;
static char *trace_dir;

static void
second_action (void)
{
  A.activated++;
  gtk_label_set_text (GTK_LABEL (A.status), "Second action");
}

static void
activated_cb (EbbLongPress *p G_GNUC_UNUSED)
{
  second_action ();
}

static void
clicked_cb (GtkButton *b G_GNUC_UNUSED)
{
  A.clicks++;
  gtk_label_set_text (GTK_LABEL (A.status), "Click");
}

static gboolean
key_cb (GtkWidget *w G_GNUC_UNUSED, GVariant *a G_GNUC_UNUSED, gpointer d G_GNUC_UNUSED)
{
  second_action ();
  return TRUE;
}

/* An ancestor that claims every touch in the capture phase: the "claimed by another gesture" case. */
static void
steal_begin_cb (GtkGesture *g, GdkEventSequence *s G_GNUC_UNUSED, gpointer d G_GNUC_UNUSED)
{
  if (A.steal)
    gtk_gesture_set_state (g, GTK_EVENT_SEQUENCE_CLAIMED);
}

static gboolean
hide_cb (gpointer d G_GNUC_UNUSED)
{
  gtk_widget_set_visible (A.button, FALSE);
  return G_SOURCE_REMOVE;
}

static gboolean
touch_cb (GtkEventControllerLegacy *c G_GNUC_UNUSED, GdkEvent *e, gpointer d G_GNUC_UNUSED)
{
  if (A.hide_on_touch && gdk_event_get_event_type (e) == GDK_TOUCH_BEGIN) {
    A.hide_on_touch = FALSE;
    g_timeout_add (250, hide_cb, NULL);
  }
  return GDK_EVENT_PROPAGATE;
}

static void
activate (GApplication *app, gpointer d G_GNUC_UNUSED)
{
  GtkWidget          *row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 24);
  GtkWidget          *page = gtk_box_new (GTK_ORIENTATION_VERTICAL, 24);
  GMenu              *menu = g_menu_new ();
  GtkGesture         *steal = gtk_gesture_drag_new ();
  GtkEventController *legacy = gtk_event_controller_legacy_new ();
  GtkEventController *keys = gtk_shortcut_controller_new ();

  g_menu_append (menu, "Menu item", NULL);
  A.haptics = ebb_haptics_new (APP_ID, priel_adwaita_haptic_names (), NULL);

  A.button = gtk_button_new_with_label ("Hold me");
  gtk_widget_set_size_request (A.button, 120, 64);
  g_signal_connect (A.button, "clicked", G_CALLBACK (clicked_cb), NULL);
  A.press = ebb_long_press_new (A.button, A.haptics);
  g_signal_connect (A.press, "activated", G_CALLBACK (activated_cb), NULL);
  gtk_shortcut_controller_add_shortcut (GTK_SHORTCUT_CONTROLLER (keys),
                                        gtk_shortcut_new (gtk_keyval_trigger_new (GDK_KEY_Return, GDK_ALT_MASK),
                                                          gtk_callback_action_new (key_cb, NULL, NULL)));
  gtk_widget_add_controller (A.button, keys);

  A.label = gtk_label_new ("Row beside the control");
  gtk_widget_set_hexpand (A.label, TRUE);
  gtk_box_append (GTK_BOX (row), A.button);
  gtk_box_append (GTK_BOX (row), A.label);

  A.bin = priel_context_bin_new ();
  priel_context_bin_set_menu_model (PRIEL_CONTEXT_BIN (A.bin), G_MENU_MODEL (menu));
  priel_context_bin_set_child (PRIEL_CONTEXT_BIN (A.bin), row);
  g_object_unref (menu);

  A.status = gtk_label_new ("Hold the button, or press Alt+Return on it");
  gtk_box_append (GTK_BOX (page), A.bin);
  gtk_box_append (GTK_BOX (page), A.status);
  gtk_widget_set_margin_top (page, 120);
  gtk_widget_set_margin_start (page, 24);
  gtk_widget_set_margin_end (page, 24);

  gtk_event_controller_set_propagation_phase (GTK_EVENT_CONTROLLER (steal), GTK_PHASE_CAPTURE);
  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (steal), TRUE);
  g_signal_connect (steal, "begin", G_CALLBACK (steal_begin_cb), NULL);
  gtk_event_controller_set_propagation_phase (legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (legacy, "event", G_CALLBACK (touch_cb), NULL);

  A.window = gtk_application_window_new (GTK_APPLICATION (app));
  gtk_window_set_title (GTK_WINDOW (A.window), "Priel long press prototype");
  gtk_window_set_default_size (GTK_WINDOW (A.window), 360, 740);
  gtk_window_set_child (GTK_WINDOW (A.window), page);
  gtk_widget_add_controller (page, GTK_EVENT_CONTROLLER (steal));
  gtk_widget_add_controller (A.window, legacy);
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
inject (const char *text)
{
  GError      *error = NULL;
  char        *path = g_build_filename (trace_dir, "press.trace", NULL);
  GSubprocess *proc;
  gboolean     done = FALSE;

  /* printf follows the locale and a trace wants a dot; a trace has no other comma. */
  char *clean = g_strdelimit (g_strdup (text), ",", '.');

  g_file_set_contents (path, clean, -1, NULL);
  g_free (clean);
  proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM, path, NULL);
  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  if (!g_subprocess_get_successful (proc)) {
    g_printerr ("FAIL: the injector failed\n");
    failures++;
  }
  spin (400);
  g_object_unref (proc);
  g_free (path);
}

static void
centre (GtkWidget *w, double *x, double *y)
{
  graphene_rect_t r;

  g_assert_true (gtk_widget_compute_bounds (w, A.window, &r));
  *x = r.origin.x + r.size.width / 2;
  *y = r.origin.y + r.size.height / 2;
}

typedef struct
{
  const char *name;
  const char *shape; /* rest | tap | move | second | steal | unmap | row */
  guint       rest_ms;
  guint       long_press_ms; /* 0: leave the setting */
  guint       activated, clicks, haptics, bin_haptics;
  gboolean    consumed;
} Case;

static void
run_case (const Case *c)
{
  GtkSettings *settings = gtk_settings_get_default ();
  double       bx, by, lx, ly;
  GString     *t = g_string_new ("# surface 360x740\n");
  guint        lp0 = ebb_long_press_get_haptic_count (A.press);
  guint        bin0 = priel_context_bin_get_haptic_count (PRIEL_CONTEXT_BIN (A.bin));
  guint        lp, bin;
  gboolean     ok;

  centre (A.button, &bx, &by);
  centre (A.label, &lx, &ly);
  A.activated = A.clicks = 0;
  A.steal = !strcmp (c->shape, "steal");
  A.hide_on_touch = !strcmp (c->shape, "unmap");
  g_object_set (settings, "gtk-long-press-time", c->long_press_ms ? c->long_press_ms : 500, NULL);

  if (!strcmp (c->shape, "tap")) {
    g_string_append_printf (t, "0 %.1f %.1f\n80 %.1f %.1f\n", bx, by, bx, by);
  } else if (!strcmp (c->shape, "move")) {
    g_string_append_printf (t, "0 %.1f %.1f\n100 %.1f %.1f\n200 %.1f %.1f\n%u %.1f %.1f\n", bx, by, bx, by,
                            bx + 40, by, c->rest_ms, bx + 40, by);
  } else if (!strcmp (c->shape, "second")) {
    g_string_append_printf (t, "0 %.1f %.1f 0\n100 %.1f %.1f 1\n%u %.1f %.1f 0\n%u %.1f %.1f 1\n", bx, by,
                            bx + 12, by, c->rest_ms, bx, by, c->rest_ms, bx + 12, by);
  } else if (!strcmp (c->shape, "row")) {
    g_string_append_printf (t, "0 %.1f %.1f\n%u %.1f %.1f\n", lx, ly, c->rest_ms, lx, ly);
  } else {
    g_string_append_printf (t, "0 %.1f %.1f\n%u %.1f %.1f\n", bx, by, c->rest_ms, bx, by);
  }
  inject (t->str);
  g_string_free (t, TRUE);
  spin (300);

  lp = ebb_long_press_get_haptic_count (A.press) - lp0;
  bin = priel_context_bin_get_haptic_count (PRIEL_CONTEXT_BIN (A.bin)) - bin0;
  ok = A.activated == c->activated && lp == c->haptics && bin == c->bin_haptics &&
       (!strcmp (c->shape, "row") || ebb_long_press_get_consumed (A.press) == c->consumed) && (c->clicks == G_MAXUINT || A.clicks == c->clicks);
  g_print ("%s %-34s activated %u, clicks %u, long-press haptics %u, bin haptics %u, consumed %d\n",
           ok ? "ok  " : "FAIL", c->name, A.activated, A.clicks, lp, bin, ebb_long_press_get_consumed (A.press));
  if (!ok)
    failures++;

  priel_context_bin_popdown (PRIEL_CONTEXT_BIN (A.bin));
  gtk_widget_set_visible (A.button, TRUE);
  spin (300);
}

static gboolean
self_test (gpointer d G_GNUC_UNUSED)
{
  /* clicks G_MAXUINT: not asserted (a moved finger's click is GTK's business) */
  static const Case cases[] = {
    { "rests 700 ms on the control", "rest", 700, 0, 1, 0, 1, 0, TRUE },
    { "short tap clicks, no second action", "tap", 80, 0, 0, 1, 0, 0, FALSE },
    { "rests 400 ms: before the time", "rest", 400, 0, 0, G_MAXUINT, 0, 0, FALSE },
    { "setting 300 ms: 400 ms fires", "rest", 400, 300, 1, 0, 1, 0, TRUE },
    { "setting 900 ms: 700 ms does not", "rest", 700, 900, 0, G_MAXUINT, 0, 0, FALSE },
    { "moves past the drag threshold", "move", 700, 0, 0, G_MAXUINT, 0, 0, FALSE },
    { "second touch cancels ours", "second", 700, 0, 0, G_MAXUINT, 0, 1, FALSE },
    { "claimed by another gesture", "steal", 700, 0, 0, G_MAXUINT, 0, 0, FALSE },
    { "unmapped: the bin takes it, not us", "unmap", 700, 0, 0, G_MAXUINT, 0, 1, FALSE },
    { "V37 control wins over the bin", "rest", 700, 0, 1, 0, 1, 0, TRUE },
    { "V38 row beside: the bin, not the control", "row", 700, 0, 0, 0, 0, 1, FALSE },
  };
  GError *error = NULL;

  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (A.window) && gtk_widget_get_width (A.window) > 0); i++)
    spin (10);
  spin (500);
  trace_dir = g_dir_make_tmp ("priel-long-press-XXXXXX", &error);
  g_assert_no_error (error);

  for (guint i = 0; i < G_N_ELEMENTS (cases); i++)
    run_case (&cases[i]);

  g_print ("%s: %d failure(s)\n", failures ? "FAIL" : "PASS", failures);
  g_free (trace_dir);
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
      g_print ("priel-long-press-demo %s (behaviour layer %d)\n", PRIEL_VERSION_S, ebb_layer_version ());
      return 0;
    }
    if (g_str_equal (argv[i], "--self-test"))
      run_self_test = TRUE;
    else
      argv[++out] = argv[i];
  }
  argc = out + 1;

  app = adw_application_new (APP_ID, G_APPLICATION_NON_UNIQUE);
  A.app = GTK_APPLICATION (app);
  g_signal_connect (app, "activate", G_CALLBACK (run_self_test ? activate_test : activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  ebb_haptics_free (A.haptics);
  g_object_unref (app);
  return failures ? 1 : status;
}
