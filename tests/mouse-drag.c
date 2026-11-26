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

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/mouse-drag/property", test_mouse_drag);
  return g_test_run ();
}
