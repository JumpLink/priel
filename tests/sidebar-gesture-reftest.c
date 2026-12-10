/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* sidebar-gesture-reftest TEST.ui REF.ui X.diff.png [ltr|rtl] [held]
 *
 * Renders TEST.ui, a stock split view, fullscreen on a 360 × 740 surface, and REF.ui, and exits 1
 * when they differ (docs/design/sidebar-gesture.md, "States"). With `held` a finger holds the
 * sidebar at an offset of 140 px (bench/inject --hold, a trace with `keep-down`) and one level per
 * channel is tolerated: the reference of that row is composed by hand. */

#include "render-lib.h"

#include <adwaita.h>

#include "priel-test-inject.h"

#define WIDTH 360
#define HEIGHT 740

static GSubprocess *finger;

static void
hold_finger (gboolean rtl)
{
  GError           *error = NULL;
  GString          *trace = g_string_new ("# surface 360x740\n# keep-down\n# format t_ms x y [touch_id]\n");
  g_autofree char  *path = g_build_filename (g_get_tmp_dir (), "priel-sidebar-held.trace", NULL);
  GDataInputStream *lines;
  gboolean          played = FALSE;

  /* One pixel a sample, the way the spec measured it. From the near edge, 10 px in; the offset
   * counts from where the claim was made, 25 px in, and ends at 140.5. In RTL it is the same drag from the far edge. */
  for (int i = 0; i <= 155; i++)
    g_string_append_printf (trace, "%d %d 400\n", i * 3, rtl ? 350 - i : 10 + i);
  for (int i = 1; i <= 10; i++)
    g_string_append_printf (trace, "%d %s 400\n", 462 + i * 20, rtl ? "194.5" : "165.5");
  g_assert_true (g_file_set_contents (path, trace->str, -1, NULL));
  g_string_free (trace, TRUE);

  finger = g_subprocess_new (G_SUBPROCESS_FLAGS_STDIN_PIPE | G_SUBPROCESS_FLAGS_STDOUT_PIPE, &error,
                             "python3", INJECT_PROGRAM, "--hold", path, NULL);
  g_assert_no_error (error);
  lines = g_data_input_stream_new (g_subprocess_get_stdout_pipe (finger));
  g_data_input_stream_read_line_async (lines, G_PRIORITY_DEFAULT, NULL, priel_test_inject_flag, &played);
  while (!played)
    g_main_context_iteration (NULL, TRUE);
  priel_test_inject_spin (400);
}

static void
release_finger (void)
{
  gboolean done = FALSE;

  if (!finger)
    return;
  g_output_stream_close (g_subprocess_get_stdin_pipe (finger), NULL, NULL);
  g_subprocess_wait_async (finger, NULL, priel_test_inject_flag, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_clear_object (&finger);
}

static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  GtkWidget *root = GTK_WIDGET (gtk_builder_get_object (builder, "root"));
  GtkWindow *window = GTK_WINDOW (gtk_widget_get_root (root));

  gtk_window_set_focus (window, NULL);
  gtk_window_fullscreen (window);
  priel_test_inject_spin (500);
  if (user_data)
    hold_finger (gtk_widget_get_direction (root) == GTK_TEXT_DIR_RTL);
}

static gboolean
differ (GdkTexture *a,
        GdkTexture *b,
        int         tolerance,
        const char *diff_path)
{
  gsize   stride = (gsize) WIDTH * 4, count = 0;
  guchar *da = g_malloc0 (stride * HEIGHT);
  guchar *db = g_malloc0 (stride * HEIGHT);
  guchar *diff = g_malloc0 (stride * HEIGHT);

  gdk_texture_download (a, da, stride);
  gdk_texture_download (b, db, stride);

  for (gsize i = 0; i < stride * HEIGHT; i += 4) {
    gboolean bad = FALSE;

    for (int c = 0; c < 4; c++)
      bad |= abs ((int) da[i + c] - (int) db[i + c]) > tolerance;
    if (bad) {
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
    g_printerr ("sidebar-gesture-reftest: %" G_GSIZE_FORMAT " pixels differ by more than %d, see %s\n",
                count, tolerance, diff_path);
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
main (int    argc,
      char **argv)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (GdkTexture) a = NULL;
  g_autoptr (GdkTexture) b = NULL;
  gboolean held = argc > 5 && g_str_equal (argv[5], "held");
  gboolean differs;

  if (argc < 4) {
    g_printerr ("usage: sidebar-gesture-reftest TEST.ui REF.ui X.diff.png [ltr|rtl] [held]\n");
    return 2;
  }

  gtk_init ();
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, "gtk-dnd-drag-threshold", 16, NULL);
  if (argc > 4 && g_str_equal (argv[4], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  b = priel_test_render_ui (argv[2], WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("sidebar-gesture-reftest: %s: %s\n", argv[2], error->message);
    return 2;
  }
  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, NULL, shown, held ? (gpointer) "held" : NULL, &error);
  release_finger ();
  if (!a) {
    g_printerr ("sidebar-gesture-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }

  differs = differ (a, b, held ? 1 : 0, argv[3]);
  return differs ? 1 : 0;
}
