/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* view-pager-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its PrielViewPager put into the state named by the file, through the seam of
 * src/priel-view-pager-private.h, and X.ref.ui built from stock widgets. Exits 1 when they
 * differ. The comparison is exact (docs/design/view-pager.md, "Every state"). */

#include "render-lib.h"

#include <adwaita.h>
#include <priel.h>

#include "priel-view-pager-private.h"
#include "priel-view-switcher-bin-private.h"

#define WIDTH 360
#define HEIGHT 240

/* Before the window shows: the stack the state needs. */
static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char   *state = user_data;
  AdwViewStack *stack = ADW_VIEW_STACK (gtk_builder_get_object (builder, "stack"));

  if (g_str_equal (state, "dragging-previous"))
    adw_view_stack_set_visible_child_name (stack, "b");
  else if (g_str_equal (state, "skipping"))
    adw_view_stack_page_set_visible (adw_view_stack_get_page (stack,
                                                              GTK_WIDGET (gtk_builder_get_object (builder, "child-b"))),
                                     FALSE);
}

static void
spin (void)
{
  for (int i = 0; i < 4; i++) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (5000);
  }
}

/* After it maps: the pager into the offset of the state, which needs its width. */
static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  const char     *state = user_data;
  PrielViewPager *pager = PRIEL_VIEW_PAGER (gtk_builder_get_object (builder, "pager"));
  gint64          deadline;

  if (g_str_equal (state, "rest"))
    return;

  if (g_str_equal (state, "dragging-previous")) {
    priel_view_pager_hold (pager, -120);
  } else if (g_str_equal (state, "landed")) {
    /* The settle runs to its end, and the frame that M7 leaves is the one that is compared. */
    priel_view_pager_hold (pager, 120);
    priel_view_pager_release (pager, 1000, EBB_DEVICE_TOUCHSCREEN);
    deadline = g_get_monotonic_time () + 5 * G_USEC_PER_SEC;
    while (priel_view_pager_get_phase (pager) != PRIEL_VIEW_PHASE_REST && g_get_monotonic_time () < deadline)
      g_main_context_iteration (NULL, TRUE);
  } else {
    priel_view_pager_hold (pager, 120);
  }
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
    g_printerr ("view-pager-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: view-pager-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  /* The reference has no transitions: a bin that has landed shows the stock selection at once. */
  g_type_ensure (PRIEL_TYPE_VIEW_PAGER);
  g_type_ensure (PRIEL_TYPE_VIEW_SWITCHER_BIN);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, prepare, shown, state, &error);
  if (!a) {
    g_printerr ("view-pager-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("view-pager-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
