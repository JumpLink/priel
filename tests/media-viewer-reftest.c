/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* media-viewer-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its PrielMediaViewer put into the state named by the file, through the seam of
 * src/priel-media-viewer-private.h, and X.ref.ui built from stock widgets. Exits 1 when they
 * differ. The comparison is exact (docs/design/media-viewer.md, "States"). */

#include "render-lib.h"

#include <adwaita.h>
#include <priel.h>

#include "priel-media-viewer-private.h"

#define WIDTH 360
#define HEIGHT 740
#define ITEMS 24

static GtkWidget *
create_item (gpointer item      G_GNUC_UNUSED,
             gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *picture = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_widget_add_css_class (picture, "picture");
  gtk_widget_set_size_request (picture, 360, 240);
  return picture;
}

/* Before the window shows: the items, and the caption of the captioned state. */
static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char       *state = user_data;
  PrielMediaViewer *viewer = PRIEL_MEDIA_VIEWER (gtk_builder_get_object (builder, "viewer"));
  GListStore       *store = g_list_store_new (G_TYPE_OBJECT);

  for (int i = 0; i < ITEMS; i++) {
    GObject *item = g_object_new (G_TYPE_OBJECT, NULL);

    g_list_store_append (store, item);
    g_object_unref (item);
  }
  priel_media_viewer_bind_model (viewer, G_LIST_MODEL (store), create_item, NULL, NULL);
  g_object_unref (store);

  if (g_str_equal (state, "captioned"))
    priel_media_viewer_set_caption (viewer, "Dune path, 14 July 2026");
}

static void
spin (void)
{
  for (int i = 0; i < 20; i++) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (5000);
  }
}

/* After it maps: the viewer into the row of the state table, which needs its size. */
static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  const char       *state = user_data;
  PrielMediaViewer *viewer = PRIEL_MEDIA_VIEWER (gtk_builder_get_object (builder, "viewer"));
  PrielMediaView    v = { 0, 0, 0, 1, 1, 1, 0, 0 };
  graphene_rect_t   tile = GRAPHENE_RECT_INIT (12, 100, 108, 108);
  gboolean          chrome = g_str_equal (state, "rest") || g_str_equal (state, "captioned");

  priel_media_viewer_set_position (viewer, g_str_equal (state, "paging-at-end") ? 0 : 2);
  /* The first tile of the gallery is at the start side. */
  if (gtk_widget_get_direction (GTK_WIDGET (viewer)) == GTK_TEXT_DIR_RTL)
    tile.origin.x = WIDTH - tile.origin.x - tile.size.width;
  priel_media_viewer_set_tile_rect (viewer, &tile);

  if (g_str_equal (state, "paging"))
    v.page = -120;
  else if (g_str_equal (state, "paging-at-end"))
    v.page = 56;
  else if (g_str_equal (state, "dragging-away"))
    v.dy = 144, v.reveal = 0.5;
  else if (g_str_equal (state, "zoomed"))
    v.zoom = 2.5;
  else if (g_str_equal (state, "zoomed-panned"))
    v.zoom = 2.5, v.pan_x = 270;
  else if (g_str_equal (state, "zoom-band-min"))
    v.zoom = 0.8;
  else if (g_str_equal (state, "zoom-band-max"))
    v.zoom = 5;
  else if (g_str_equal (state, "hero"))
    v.hero = 0.5, v.reveal = 0.5;

  priel_media_viewer_set_view (viewer, &v);
  priel_media_viewer_set_chrome_visible (viewer, chrome);
  spin ();
}

static gboolean
differ (GdkTexture *a,
        GdkTexture *b,
        const char *diff_path)
{
  gsize   stride = (gsize) WIDTH * 4, count = 0;
  guchar *da = g_malloc0 (stride * HEIGHT);
  guchar *db = g_malloc0 (stride * HEIGHT);
  guchar *diff = g_malloc0 (stride * HEIGHT);

  gdk_texture_download (a, da, stride);
  gdk_texture_download (b, db, stride);

  for (gsize i = 0; i < stride * HEIGHT; i += 4) {
    if (memcmp (da + i, db + i, 4) != 0) {
      count++;
      diff[i + 2] = 0xff;
      diff[i + 3] = 0xff;
    } else {
      diff[i] = diff[i + 1] = diff[i + 2] = da[i + 1] / 4 + 0xc0;
      diff[i + 3] = 0xff;
    }
  }

  if (count) {
    GBytes     *bytes = g_bytes_new_take (diff, stride * HEIGHT);
    GdkTexture *out = gdk_memory_texture_new (WIDTH, HEIGHT, GDK_MEMORY_DEFAULT, bytes, stride);

    gdk_texture_save_to_png (out, diff_path);
    g_printerr ("media-viewer-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
    g_object_unref (out);
    g_bytes_unref (bytes);
  } else {
    g_free (diff);
  }
  g_free (da);
  g_free (db);
  return count > 0;
}

int
main (int argc, char **argv)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (GdkTexture) a = NULL;
  g_autoptr (GdkTexture) b = NULL;
  g_autofree char *base = NULL;
  g_autofree char *state = NULL;
  g_autofree char *ref_path = NULL;

  if (argc < 3 || !g_str_has_suffix (argv[1], ".ui")) {
    g_printerr ("usage: media-viewer-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  /* The reference has no transitions: the chrome's fade has to be over when the frame is taken. */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  g_type_ensure (PRIEL_TYPE_MEDIA_VIEWER);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, prepare, shown, state, &error);
  if (!a) {
    g_printerr ("media-viewer-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("media-viewer-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
