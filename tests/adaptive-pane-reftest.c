/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* adaptive-pane-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with the widget put into the state named by the file, and X.ref.ui built from
 * stock widgets. Exits 1 when they differ. The comparison is exact (docs/design/adaptive-pane.md, "States"). */

#include "render-lib.h"

#include <priel.h>

#include "priel-adaptive-pane-private.h"

#define WIDTH 1024
#define HEIGHT 600

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  PrielAdaptivePane *pane = PRIEL_ADAPTIVE_PANE (gtk_builder_get_object (builder, "pane"));

  if (g_str_equal (user_data, "closed"))
    return;

  priel_adaptive_pane_set_title (pane, "Berth 12");
  priel_adaptive_pane_set_presentation (pane, PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE);
  priel_adaptive_pane_set_open (pane, TRUE);
}

static void
shown (GtkBuilder        *builder,
       gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *root = GTK_WIDGET (gtk_builder_get_object (builder, "root"));

  gtk_window_set_focus (GTK_WINDOW (gtk_widget_get_root (root)), NULL);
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
    g_printerr ("adaptive-pane-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: adaptive-pane-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  /* The focus ring and the colours fade; a frame caught mid-transition differs from the reference. */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  g_type_ensure (PRIEL_TYPE_ADAPTIVE_PANE);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, prepare, shown, state, &error);
  if (!a) {
    g_printerr ("adaptive-pane-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("adaptive-pane-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
