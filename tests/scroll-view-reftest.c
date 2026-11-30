/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* scroll-view-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its PrielScrollView put into the state named by the file, through the seam
 * of src/priel-scroll-view-private.h, and X.ref.ui built from stock widgets. Exits 1 when they
 * differ. The comparison is exact (docs/design/scroll-view.md, "States"). */

#include "render-lib.h"

#include <priel.h>

#include "priel-scroll-view-private.h"

#define WIDTH 360
#define HEIGHT 294

typedef struct
{
  GtkAdjustment *adjustment;
  double         value;
} Target;

static void
set_target (gpointer data)
{
  Target *target = data;

  gtk_adjustment_set_value (target->adjustment, target->value);
  g_object_unref (target->adjustment);
  g_free (target);
}

/* A value set while the viewport allocates is not drawn, so it is set from an idle. */
static void
changed_cb (GtkAdjustment *adjustment,
            gpointer       value)
{
  Target *target;

  if (gtk_adjustment_get_value (adjustment) == *(double *) value)
    return;
  target = g_new (Target, 1);
  target->adjustment = g_object_ref (adjustment);
  target->value = *(double *) value;
  g_idle_add_once (set_target, target);
}

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char      *state = user_data;
  PrielScrollView *view = PRIEL_SCROLL_VIEW (gtk_builder_get_object (builder, "view"));
  static double    scrolled = 100, end = 1e9;

  g_assert_nonnull (view);

  /* The adjustment gets its bounds at the first allocation, so the value is set when they come. */
  if (g_str_equal (state, "scrolled"))
    g_signal_connect (priel_scroll_view_get_vadjustment (view), "changed", G_CALLBACK (changed_cb), &scrolled);
  else if (g_str_equal (state, "end") || g_str_equal (state, "displaced-bottom"))
    g_signal_connect (priel_scroll_view_get_vadjustment (view), "changed", G_CALLBACK (changed_cb), &end);

  if (g_str_equal (state, "displaced-top"))
    priel_scroll_view_hold_overdrag (view, GTK_ORIENTATION_VERTICAL, -400);
  else if (g_str_equal (state, "displaced-bottom"))
    priel_scroll_view_hold_overdrag (view, GTK_ORIENTATION_VERTICAL, 400);
  else if (!g_str_equal (state, "rest") && !g_str_equal (state, "scrolled") &&
           !g_str_equal (state, "end") && !g_str_equal (state, "fits"))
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
    g_printerr ("scroll-view-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: scroll-view-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  g_type_ensure (PRIEL_TYPE_SCROLL_VIEW);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_prepared (argv[1], WIDTH, HEIGHT, prepare, state, &error);
  if (!a) {
    g_printerr ("scroll-view-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("scroll-view-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
