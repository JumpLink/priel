/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* context-bin-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its second row put into the state named by the file, and X.ref.ui built from
 * stock widgets. Exits 1 when they
 * differ. The comparison is exact (docs/design/context-bin.md, "States"). */

#include "render-lib.h"

#include <priel.h>

#include "priel-context-bin-private.h"

#define WIDTH 360
#define HEIGHT 320

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char *state = user_data;
  GtkWidget  *row;

  /* Form 2 at rest changes nothing: the file is the swipe bin's rest with a bin added. */
  if (g_str_equal (state, "form2-rest"))
    return;

  row = GTK_WIDGET (gtk_builder_get_object (builder, "row2"));
  g_assert_nonnull (row);
  g_assert_nonnull (gtk_builder_get_object (builder, "bin2"));

  if (g_str_equal (state, "pressed"))
    gtk_widget_set_state_flags (row, GTK_STATE_FLAG_ACTIVE, FALSE);
  else if (g_str_equal (state, "menu-open"))
    gtk_widget_add_css_class (row, "has-open-popup");
  else if (!g_str_equal (state, "rest"))
    g_error ("no such state: %s", state);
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
    g_printerr ("context-bin-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: context-bin-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  g_type_ensure (PRIEL_TYPE_CONTEXT_BIN);
  g_type_ensure (PRIEL_TYPE_SWIPE_BIN);
  g_type_ensure (PRIEL_TYPE_SWIPE_ACTION);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_prepared (argv[1], WIDTH, HEIGHT, prepare, state, &error);
  if (!a) {
    g_printerr ("context-bin-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("context-bin-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
