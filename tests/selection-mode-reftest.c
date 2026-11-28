/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* One state of docs/design/selection-mode.md ("States") against its stock-widget reference. The
 * real list is put into the state through the gesture's seam, the reference is the .ref.ui next
 * to it.
 *
 *   selection-mode-reftest X.ui X.diff.png [ltr|rtl]
 */

#include <adwaita.h>
#include <priel.h>

#include "priel-selection-gesture-private.h"
#include "render-lib.h"

#define WIDTH 360
#define HEIGHT 320

static GtkWidget *
find_list (GtkWidget *w)
{
  if (GTK_IS_LIST_BOX (w) || GTK_IS_LIST_VIEW (w))
    return w;
  for (GtkWidget *c = gtk_widget_get_first_child (w); c; c = gtk_widget_get_next_sibling (c)) {
    GtkWidget *found = find_list (c);

    if (found)
      return found;
  }
  return NULL;
}

static GtkWidget *
nth_row (GtkWidget *list,
         int        n)
{
  GtkWidget *c = gtk_widget_get_first_child (list);

  while (c && n-- > 0)
    c = gtk_widget_get_next_sibling (c);
  return c;
}

static void
spin (void)
{
  for (int i = 0; i < 8; i++) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (5000);
  }
}

static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  const char            *state = user_data;
  GtkWidget             *list = find_list (GTK_WIDGET (gtk_builder_get_object (builder, "root")));
  PrielSelectionGesture *gesture = priel_selection_gesture_new ();

  spin ();
  priel_selection_gesture_set_list (gesture, list);

  if (g_str_equal (state, "empty")) {
    priel_selection_gesture_set_active (gesture, TRUE);
  } else if (g_str_equal (state, "pressed")) {
    gtk_widget_set_state_flags (nth_row (list, 1), GTK_STATE_FLAG_ACTIVE, FALSE);
  } else if (g_str_equal (state, "entered")) {
    priel_selection_gesture_press_row (gesture, nth_row (list, 1), 1000);
    gtk_widget_set_state_flags (nth_row (list, 1), GTK_STATE_FLAG_ACTIVE, FALSE);
  } else if (g_str_equal (state, "range")) {
    priel_selection_gesture_press_row (gesture, nth_row (list, 1), 1000);
    priel_selection_gesture_move_to_row (gesture, nth_row (list, 3), 1300);
    priel_selection_gesture_lift (gesture);
  } else if (g_str_equal (state, "all")) {
    priel_selection_gesture_press_row (gesture, nth_row (list, 0), 1000);
    priel_selection_gesture_move_to_row (gesture, nth_row (list, 3), 1300);
    priel_selection_gesture_lift (gesture);
  } else if (!g_str_equal (state, "rest") && !g_str_equal (state, "boxed-rest") && !g_str_equal (state, "plain-rest")) {
    priel_selection_gesture_press_row (gesture, nth_row (list, 1), 1000);
    priel_selection_gesture_lift (gesture);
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
    g_printerr ("selection-mode-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
  g_autofree char *base = NULL;
  g_autofree char *state = NULL;
  g_autofree char *ref_path = NULL;

  if (argc < 3 || !g_str_has_suffix (argv[1], ".ui")) {
    g_printerr ("usage: selection-mode-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  adw_init ();
  /* The reference has no transitions, so the real one has none either. */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  g_type_ensure (PRIEL_TYPE_SELECTION_CHECK);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, NULL, shown, state, &error);
  if (!a) {
    g_printerr ("selection-mode-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("selection-mode-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
