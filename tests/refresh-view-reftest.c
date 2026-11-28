/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* refresh-view-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its PrielRefreshView put into the state named by the file, through the seam
 * of src/priel-refresh-view-private.h, and X.ref.ui built from stock widgets. Exits 1 when they
 * differ. The comparison is exact (docs/design/refresh-view.md, "States"). */

#include "render-lib.h"

#include <priel.h>

#include "priel-refresh-view-private.h"

#define WIDTH 360
#define HEIGHT 294

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char       *state = user_data;
  PrielRefreshView *view = PRIEL_REFRESH_VIEW (gtk_builder_get_object (builder, "view"));

  g_assert_nonnull (view);

  if (g_str_has_prefix (state, "refreshing")) {
    priel_refresh_view_set_still_spinner (view, TRUE);
    priel_refresh_view_set_refreshing (view, TRUE);
  } else if (g_str_equal (state, "uncovering")) {
    priel_refresh_view_hold_pull (view, 24);
  } else if (g_str_equal (state, "uncovering-boxed")) {
    priel_refresh_view_hold_pull (view, 24);
  } else if (g_str_equal (state, "pulling")) {
    priel_refresh_view_hold_pull (view, 48);
  } else if (g_str_equal (state, "armed")) {
    priel_refresh_view_hold_pull (view, 200);
  } else if (!g_str_equal (state, "rest")) {
    g_error ("no such state: %s", state);
  }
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
    g_printerr ("refresh-view-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: refresh-view-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  g_type_ensure (PRIEL_TYPE_REFRESH_VIEW);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_prepared (argv[1], WIDTH, HEIGHT, prepare, state, &error);
  if (!a) {
    g_printerr ("refresh-view-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("refresh-view-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
