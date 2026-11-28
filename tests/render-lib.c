/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "render-lib.h"

#include <adwaita.h>
#include <priel.h>

static char *
sibling_css_path (const char *ui_path)
{
  g_autofree char *base = NULL;

  if (!g_str_has_suffix (ui_path, ".ui"))
    return NULL;

  base = g_strndup (ui_path, strlen (ui_path) - strlen (".ui"));
  return g_strconcat (base, ".css", NULL);
}

GdkTexture *
priel_test_render_ui (const char *ui_path,
                      int         width,
                      int         height,
                      GError    **error)
{
  return priel_test_render_ui_prepared (ui_path, width, height, NULL, NULL, error);
}

GdkTexture *
priel_test_render_ui_prepared (const char          *ui_path,
                               int                  width,
                               int                  height,
                               PrielTestPrepareFunc prepare,
                               gpointer             user_data,
                               GError             **error)
{
  return priel_test_render_ui_staged (ui_path, width, height, prepare, NULL, user_data, error);
}

GdkTexture *
priel_test_render_ui_staged (const char          *ui_path,
                             int                  width,
                             int                  height,
                             PrielTestPrepareFunc prepare,
                             PrielTestPrepareFunc shown,
                             gpointer             user_data,
                             GError             **error)
{
  g_autoptr (GtkBuilder) builder = NULL;
  g_autoptr (GtkCssProvider) provider = NULL;
  g_autofree char *css_path = NULL;
  GtkWidget       *root, *window;
  GdkTexture      *texture = NULL;
  GtkSnapshot     *snapshot;
  GskRenderNode   *node;
  GdkPaintable    *paintable;
  GskRenderer     *renderer;
  gint64           deadline;

  adw_init ();

  builder = gtk_builder_new ();
  if (!gtk_builder_add_from_file (builder, ui_path, error))
    return NULL;

  root = GTK_WIDGET (gtk_builder_get_object (builder, "root"));
  if (!root) {
    g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                 "%s has no object with the id \"root\"", ui_path);
    return NULL;
  }

  css_path = sibling_css_path (ui_path);
  if (css_path && g_file_test (css_path, G_FILE_TEST_EXISTS)) {
    GtkSettings *settings = gtk_settings_get_default ();

    provider = gtk_css_provider_new ();
    /* A provider's media features start at "no preference". GTK binds only its own
     * providers to the settings, so a reference's @media rules need the same. */
    g_object_bind_property (settings, "gtk-interface-color-scheme",
                            provider, "prefers-color-scheme",
                            G_BINDING_SYNC_CREATE);
    g_object_bind_property (settings, "gtk-interface-contrast",
                            provider, "prefers-contrast",
                            G_BINDING_SYNC_CREATE);
    g_object_bind_property (settings, "gtk-interface-reduced-motion",
                            provider, "prefers-reduced-motion",
                            G_BINDING_SYNC_CREATE);
    gtk_css_provider_load_from_path (provider, css_path);
    gtk_style_context_add_provider_for_display (gdk_display_get_default (),
                                                GTK_STYLE_PROVIDER (provider),
                                                GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  }

  if (prepare)
    prepare (builder, user_data);

  window = gtk_window_new ();
  gtk_window_set_decorated (GTK_WINDOW (window), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (window), FALSE);
  gtk_window_set_default_size (GTK_WINDOW (window), width, height);
  gtk_window_set_child (GTK_WINDOW (window), root);
  gtk_window_present (GTK_WINDOW (window));

  deadline = g_get_monotonic_time () + 10 * G_USEC_PER_SEC;
  while (g_get_monotonic_time () < deadline &&
         (!gtk_widget_get_mapped (window) ||
          gtk_widget_get_width (window) != width ||
          gtk_widget_get_height (window) != height))
    g_main_context_iteration (NULL, FALSE);

  /* Let the last layout and style pass settle. */
  for (int i = 0; i < 20; i++) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (5000);
  }

  if (gtk_widget_get_width (window) != width ||
      gtk_widget_get_height (window) != height) {
    g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED,
                 "the window never reached %dx%d (got %dx%d)",
                 width, height,
                 gtk_widget_get_width (window),
                 gtk_widget_get_height (window));
    gtk_window_destroy (GTK_WINDOW (window));
    return NULL;
  }

  if (shown) {
    shown (builder, user_data);
    for (int i = 0; i < 20; i++) {
      g_main_context_iteration (NULL, FALSE);
      g_usleep (5000);
    }
  }

  paintable = gtk_widget_paintable_new (window);
  snapshot = gtk_snapshot_new ();
  gdk_paintable_snapshot (paintable, snapshot, width, height);
  node = gtk_snapshot_free_to_node (snapshot);

  renderer = gtk_native_get_renderer (GTK_NATIVE (window));
  texture = gsk_renderer_render_texture (renderer, node,
                                         &GRAPHENE_RECT_INIT (0, 0, width, height));
  if (!texture)
    g_set_error (error, G_IO_ERROR, G_IO_ERROR_FAILED, "rendering failed");

  gsk_render_node_unref (node);
  g_object_unref (paintable);
  gtk_window_destroy (GTK_WINDOW (window));

  if (provider)
    gtk_style_context_remove_provider_for_display (gdk_display_get_default (),
                                                   GTK_STYLE_PROVIDER (provider));

  return texture;
}
