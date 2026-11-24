/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* reftest X.ui X.diff.png [WIDTHxHEIGHT]
 *
 * Renders X.ui and X.ref.ui and exits 1 when they differ, writing the
 * differing pixels to the PNG. The comparison is exact; it is never loosened. */

#include "render-lib.h"

int
main (int argc, char **argv)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (GdkTexture) a = NULL;
  g_autoptr (GdkTexture) b = NULL;
  g_autofree char   *ref_path = NULL;
  g_autofree guchar *da = NULL;
  g_autofree guchar *db = NULL;
  g_autofree guchar *diff = NULL;
  int                width = 320, height = 120;
  gsize              stride, differing = 0;

  if (argc < 3 || !g_str_has_suffix (argv[1], ".ui")) {
    g_printerr ("usage: reftest X.ui X.diff.png [WIDTHxHEIGHT]\n");
    return 2;
  }

  if (argc > 3 && sscanf (argv[3], "%dx%d", &width, &height) != 2) {
    g_printerr ("reftest: bad size '%s'\n", argv[3]);
    return 2;
  }

  gtk_init ();

  {
    g_autofree char *base = g_strndup (argv[1], strlen (argv[1]) - 3);
    ref_path = g_strconcat (base, ".ref.ui", NULL);
  }

  a = priel_test_render_ui (argv[1], width, height, &error);
  if (!a) {
    g_printerr ("reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }

  b = priel_test_render_ui (ref_path, width, height, &error);
  if (!b) {
    g_printerr ("reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  stride = (gsize) width * 4;
  da = g_malloc0 (stride * height);
  db = g_malloc0 (stride * height);
  diff = g_malloc0 (stride * height);
  gdk_texture_download (a, da, stride);
  gdk_texture_download (b, db, stride);

  for (gsize i = 0; i < stride * height; i += 4) {
    if (memcmp (da + i, db + i, 4) != 0) {
      differing++;
      /* opaque red where the two renderings differ */
      diff[i + 2] = 0xff;
      diff[i + 3] = 0xff;
    } else {
      diff[i] = diff[i + 1] = diff[i + 2] = da[i + 1] / 4 + 0xc0;
      diff[i + 3] = 0xff;
    }
  }

  if (differing) {
    g_autoptr (GBytes) bytes = g_bytes_new (diff, stride * height);
    g_autoptr (GdkTexture) out = gdk_memory_texture_new (width, height,
                                                         GDK_MEMORY_DEFAULT,
                                                         bytes, stride);
    gdk_texture_save_to_png (out, argv[2]);
    g_printerr ("reftest: %s differs from its reference in %" G_GSIZE_FORMAT
                " pixels, see %s\n",
                argv[1], differing, argv[2]);
    return 1;
  }

  return 0;
}
