/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* PrielMediaViewer's API (docs/design/media-viewer.md, "API"): properties, signal and the
 * model's changes, without a gesture. */

#include <adwaita.h>
#include <priel.h>

#include "priel-media-viewer-private.h"
#include "priel-test-log.h"

static GtkWidget *
create_item (gpointer item      G_GNUC_UNUSED,
             gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *picture = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_set_size_request (picture, 360, 240);
  return picture;
}

static GListStore *
make_store (guint n)
{
  GListStore *store = g_list_store_new (G_TYPE_OBJECT);

  for (guint i = 0; i < n; i++) {
    GObject *o = g_object_new (G_TYPE_OBJECT, NULL);

    g_list_store_append (store, o);
    g_object_unref (o);
  }
  return store;
}

static void
count_closed (PrielMediaViewer *v G_GNUC_UNUSED,
              gpointer            data)
{
  (*(guint *) data)++;
}

static void
test_defaults (void)
{
  PrielMediaViewer *v = PRIEL_MEDIA_VIEWER (g_object_ref_sink (priel_media_viewer_new ()));

  g_assert_null (priel_media_viewer_get_model (v));
  g_assert_cmpuint (priel_media_viewer_get_position (v), ==, 0);
  g_assert_false (priel_media_viewer_get_open (v));
  g_assert_null (priel_media_viewer_get_chrome (v));
  g_assert_null (priel_media_viewer_get_caption (v));
  g_assert_cmpfloat (priel_media_viewer_get_zoom (v), ==, 1);
  g_assert_false (priel_media_viewer_get_allow_mouse_drag (v));
  g_object_unref (v);
}

static void
test_properties (void)
{
  PrielMediaViewer *v = PRIEL_MEDIA_VIEWER (g_object_ref_sink (priel_media_viewer_new ()));
  GListStore       *store = make_store (4);
  GtkWidget        *chrome = gtk_button_new ();
  char             *caption = NULL;
  gboolean          drag = TRUE;
  guint             position = 99;

  priel_media_viewer_bind_model (v, G_LIST_MODEL (store), create_item, NULL, NULL);
  g_assert_true (priel_media_viewer_get_model (v) == G_LIST_MODEL (store));
  priel_media_viewer_set_position (v, 3);
  priel_media_viewer_set_caption (v, "Beach");
  priel_media_viewer_set_chrome (v, chrome);
  priel_media_viewer_set_allow_mouse_drag (v, TRUE);
  g_object_get (v, "position", &position, "caption", &caption, "allow-mouse-drag", &drag, NULL);
  g_assert_cmpuint (position, ==, 3);
  g_assert_cmpstr (caption, ==, "Beach");
  g_assert_true (drag);
  g_assert_true (priel_media_viewer_get_chrome (v) == chrome);
  g_free (caption);

  /* Out of range is a warning and no change. */
  g_test_expect_message (G_LOG_DOMAIN, G_LOG_LEVEL_WARNING, "*out of range*");
  priel_media_viewer_set_position (v, 4);
  g_test_assert_expected_messages ();
  g_assert_cmpuint (priel_media_viewer_get_position (v), ==, 3);

  g_object_unref (v);
  g_object_unref (store);
}

static void
test_open_close_signal (void)
{
  PrielMediaViewer *v = PRIEL_MEDIA_VIEWER (g_object_ref_sink (priel_media_viewer_new ()));
  GListStore       *store = make_store (3);
  guint             closed = 0;
  PrielMediaView    view = { 0, 0, 0, 1, 1, 1, 0, 0 };

  priel_media_viewer_bind_model (v, G_LIST_MODEL (store), create_item, NULL, NULL);
  g_signal_connect (v, "closed", G_CALLBACK (count_closed), &closed);
  priel_media_viewer_set_position (v, 1);
  priel_media_viewer_set_view (v, &view);
  g_assert_true (priel_media_viewer_get_open (v));
  priel_media_viewer_close (v);
  g_assert_cmpuint (closed, ==, 1);
  g_assert_false (priel_media_viewer_get_open (v));
  priel_media_viewer_close (v);
  g_assert_cmpuint (closed, ==, 1);

  /* A new model closes an open viewer. */
  priel_media_viewer_set_view (v, &view);
  g_assert_true (priel_media_viewer_get_open (v));
  priel_media_viewer_bind_model (v, NULL, NULL, NULL, NULL);
  g_assert_false (priel_media_viewer_get_open (v));

  g_object_unref (v);
  g_object_unref (store);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/media-viewer/defaults", test_defaults);
  g_test_add_func ("/media-viewer/properties", test_properties);
  g_test_add_func ("/media-viewer/open-close-signal", test_open_close_signal);
  return g_test_run ();
}
