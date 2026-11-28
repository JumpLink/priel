/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* `allow-mouse-drag` on PrielSwipeBin and PrielRefreshView (docs/design/swipe-bin.md decision 15,
 * refresh-view.md decision 11): FALSE by default, notifies once per change, and decides whether a
 * drag gesture on the widget takes the mouse. */

#include <adwaita.h>
#include <priel.h>

#include "priel-test-log.h"

static guint
count_mouse_drags (GtkWidget *widget)
{
  GListModel *controllers = gtk_widget_observe_controllers (widget);
  guint       n = 0;

  for (guint i = 0; i < g_list_model_get_n_items (controllers); i++) {
    GObject *controller = g_list_model_get_item (controllers, i);

    if (GTK_IS_GESTURE_DRAG (controller) &&
        !gtk_gesture_single_get_touch_only (GTK_GESTURE_SINGLE (controller)))
      n++;
    g_object_unref (controller);
  }
  g_object_unref (controllers);

  return n;
}

static void
count_notify (GObject *object G_GNUC_UNUSED, GParamSpec *pspec G_GNUC_UNUSED, gpointer data)
{
  (*(guint *) data)++;
}

static void
check (GtkWidget *widget)
{
  gboolean value = TRUE;
  guint    notified = 0;
  gulong   handler;

  handler = g_signal_connect (widget, "notify::allow-mouse-drag", G_CALLBACK (count_notify), &notified);

  g_object_get (widget, "allow-mouse-drag", &value, NULL);
  g_assert_false (value);
  g_assert_cmpuint (count_mouse_drags (widget), ==, 0);

  g_object_set (widget, "allow-mouse-drag", TRUE, NULL);
  g_object_set (widget, "allow-mouse-drag", TRUE, NULL);
  g_object_get (widget, "allow-mouse-drag", &value, NULL);
  g_assert_true (value);
  g_assert_cmpuint (notified, ==, 1);
  g_assert_cmpuint (count_mouse_drags (widget), >, 0);

  g_object_set (widget, "allow-mouse-drag", FALSE, NULL);
  g_assert_cmpuint (notified, ==, 2);
  g_assert_cmpuint (count_mouse_drags (widget), ==, 0);
  g_signal_handler_disconnect (widget, handler);
}

static void
test_mouse_drag (void)
{
  GtkWidget *bin = g_object_ref_sink (g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", gtk_label_new ("Row"), NULL));
  GtkWidget *view = g_object_ref_sink (g_object_new (PRIEL_TYPE_REFRESH_VIEW, "child", gtk_label_new ("List"), NULL));

  g_assert_false (priel_swipe_bin_get_allow_mouse_drag (PRIEL_SWIPE_BIN (bin)));
  g_assert_false (priel_refresh_view_get_allow_mouse_drag (PRIEL_REFRESH_VIEW (view)));
  check (bin);
  check (view);
  priel_swipe_bin_set_allow_mouse_drag (PRIEL_SWIPE_BIN (bin), TRUE);
  priel_refresh_view_set_allow_mouse_drag (PRIEL_REFRESH_VIEW (view), TRUE);
  g_assert_true (priel_swipe_bin_get_allow_mouse_drag (PRIEL_SWIPE_BIN (bin)));
  g_assert_true (priel_refresh_view_get_allow_mouse_drag (PRIEL_REFRESH_VIEW (view)));

  g_object_unref (bin);
  g_object_unref (view);
}

/* ---- injected drags (bench/inject) ---- */

typedef struct
{
  GtkWidget *window;
  GtkWidget *bin;
  GtkWidget *view;
  guint      activated;
  guint      requested;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
on_activate (GSimpleAction *a G_GNUC_UNUSED, GVariant *p G_GNUC_UNUSED, gpointer data)
{
  ((Fixture *) data)->activated++;
}

static void
on_requested (PrielRefreshView *view G_GNUC_UNUSED, Fixture *f)
{
  f->requested++;
}

static void
fixture_init (Fixture *f, gboolean swipe, gboolean allow)
{
  GSimpleActionGroup *group = g_simple_action_group_new ();
  GSimpleAction      *action = g_simple_action_new ("start", NULL);
  GtkWidget          *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  g_signal_connect (action, "activate", G_CALLBACK (on_activate), f);
  g_action_map_add_action (G_ACTION_MAP (group), G_ACTION (action));
  g_object_unref (action);

  gtk_widget_set_halign (box, GTK_ALIGN_START);
  gtk_widget_set_size_request (box, 360, -1);
  if (swipe) {
    PrielSwipeAction *start = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Mark as Read",
                                            "icon-name", "mail-read-symbolic", "action-name", "test.start", NULL);
    GtkWidget        *content = gtk_label_new ("Row");

    gtk_widget_set_size_request (content, -1, 75);
    f->bin = g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", content, "start-action", start,
                           "allow-mouse-drag", allow, "valign", GTK_ALIGN_START, NULL);
    gtk_box_append (GTK_BOX (box), f->bin);
  } else {
    GtkWidget *list = gtk_list_box_new ();
    GtkWidget *scrolled = gtk_scrolled_window_new ();

    for (int i = 0; i < 50; i++)
      gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new ("Row"));
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), list);
    gtk_widget_set_vexpand (scrolled, TRUE);
    f->view = g_object_new (PRIEL_TYPE_REFRESH_VIEW, "child", scrolled, "allow-mouse-drag", allow, NULL);
    g_signal_connect (f->view, "refresh-requested", G_CALLBACK (on_requested), f);
    gtk_widget_set_vexpand (f->view, TRUE);
    gtk_box_append (GTK_BOX (box), f->view);
  }

  f->window = gtk_window_new ();
  gtk_widget_insert_action_group (f->window, "test", G_ACTION_GROUP (group));
  g_object_unref (group);
  gtk_window_set_child (GTK_WINDOW (f->window), box);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  spin (800);
}

static void
on_injected (GObject *source G_GNUC_UNUSED, GAsyncResult *result G_GNUC_UNUSED, gpointer done)
{
  *(gboolean *) done = TRUE;
}

static void
run_inject (const char *const *argv)
{
  g_autoptr (GError) error = NULL;
  GSubprocess *proc = g_subprocess_newv (argv, G_SUBPROCESS_FLAGS_NONE, &error);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  g_object_unref (proc);
  spin (1500);
}

static void
inject (const char *arg, const char *a, const char *b, const char *c, const char *d)
{
  const char *argv[] = { "python3", INJECT_PROGRAM, arg, a, b, c, d, NULL };

  run_inject (argv);
}

static void
inject_touch (const char *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-mouse-drag.trace", NULL);
  g_autoptr (GError) error = NULL;
  const char *argv[] = { "python3", INJECT_PROGRAM, path, NULL };

  g_assert_true (g_file_set_contents (path, trace, -1, &error));
  run_inject (argv);
}

/* A drag right of 200 px, slow, at a bin's height: the arm distance of 360 px is 126. */
static const char *swipe_args[] = { "60", "37", "260", "37" };
static const char *pull_args[] = { "100", "100", "100", "300" };

static void
test_swipe_mouse (gconstpointer data)
{
  gboolean allow = GPOINTER_TO_INT (data);
  Fixture  f;

  fixture_init (&f, TRUE, allow);
  inject ("--drag", swipe_args[0], swipe_args[1], swipe_args[2], swipe_args[3]);
  g_assert_cmpuint (f.activated, ==, (guint) (allow ? 1 : 0));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_mouse (gconstpointer data)
{
  gboolean allow = GPOINTER_TO_INT (data);
  Fixture  f;

  fixture_init (&f, FALSE, allow);
  inject ("--drag", pull_args[0], pull_args[1], pull_args[2], pull_args[3]);
  g_assert_cmpuint (f.requested, ==, (guint) (allow ? 1 : 0));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_swipe_touch (gconstpointer data)
{
  Fixture  f;
  GString *s = g_string_new ("# surface 360x740\n");
  int      t = 0;

  fixture_init (&f, TRUE, GPOINTER_TO_INT (data));
  for (int d = 0; d <= 200; d += 2, t += 20)
    g_string_append_printf (s, "%d %d 37\n", t, 60 + d);
  for (int i = 0; i < 10; i++, t += 20)
    g_string_append_printf (s, "%d 260 37\n", t);
  inject_touch (s->str);
  g_string_free (s, TRUE);
  g_assert_cmpuint (f.activated, ==, 1);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_touch (gconstpointer data)
{
  Fixture  f;
  GString *s = g_string_new ("# surface 360x740\n");
  int      t = 0;

  fixture_init (&f, FALSE, GPOINTER_TO_INT (data));
  for (int d = 0; d <= 200; d += 4, t += 16)
    g_string_append_printf (s, "%d 100 %d\n", t, 100 + d);
  for (int i = 0; i < 10; i++, t += 16)
    g_string_append_printf (s, "%d 100 300\n", t);
  inject_touch (s->str);
  g_string_free (s, TRUE);
  g_assert_cmpuint (f.requested, ==, 1);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/mouse-drag/property", test_mouse_drag);
  g_test_add_data_func ("/mouse-drag/swipe-bin/off-moves-nothing", GINT_TO_POINTER (FALSE), test_swipe_mouse);
  g_test_add_data_func ("/mouse-drag/swipe-bin/on-moves-like-touch", GINT_TO_POINTER (TRUE), test_swipe_mouse);
  g_test_add_data_func ("/mouse-drag/swipe-bin/touch-off", GINT_TO_POINTER (FALSE), test_swipe_touch);
  g_test_add_data_func ("/mouse-drag/swipe-bin/touch-on", GINT_TO_POINTER (TRUE), test_swipe_touch);
  g_test_add_data_func ("/mouse-drag/refresh-view/off-moves-nothing", GINT_TO_POINTER (FALSE), test_pull_mouse);
  g_test_add_data_func ("/mouse-drag/refresh-view/on-pulls-past-144", GINT_TO_POINTER (TRUE), test_pull_mouse);
  g_test_add_data_func ("/mouse-drag/refresh-view/touch-off", GINT_TO_POINTER (FALSE), test_pull_touch);
  g_test_add_data_func ("/mouse-drag/refresh-view/touch-on", GINT_TO_POINTER (TRUE), test_pull_touch);
  return g_test_run ();
}
