/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* composer-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with the composer put into the state named by the file, and X.ref.ui built from
 * stock widgets. Exits 1 when they differ. The comparison is exact (docs/design/composer.md,
 * "States"). */

#include "render-lib.h"

#include <priel.h>

#include "priel-composer-bar-private.h"
#include "priel-message-entry-private.h"

#define WIDTH 360
#define HEIGHT 240

#define THREE "Low water is at 14:20.\nWe set off from the old jetty at noon.\nBring boots."
#define EIGHT "Harbour office\nOld jetty\nSluice gate\nLighthouse\nTide gauge\nFerry pier\nSea wall\nSalt marsh"

static GtkWidget *
slot_button (const char *icon)
{
  GtkWidget *button = gtk_button_new_from_icon_name (icon);

  gtk_widget_set_valign (button, GTK_ALIGN_END);
  gtk_widget_add_css_class (button, "circular");
  gtk_widget_add_css_class (button, "flat");
  return button;
}

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char        *state = user_data;
  PrielComposerBar  *bar = PRIEL_COMPOSER_BAR (gtk_builder_get_object (builder, "bar"));
  PrielMessageEntry *entry;

  if (bar)
    entry = priel_composer_bar_get_entry (bar);
  else
    entry = PRIEL_MESSAGE_ENTRY (gtk_builder_get_object (builder, "entry"));
  g_assert_nonnull (entry);

  /* The references hide the cursor: no state has it on screen. */
  gtk_text_view_set_cursor_visible (GTK_TEXT_VIEW (priel_message_entry_get_text_view (entry)), FALSE);

  if (g_str_equal (state, "empty") || g_str_equal (state, "entry-empty"))
    return;
  if (g_str_equal (state, "one-line") || g_str_equal (state, "focused") ||
      g_str_equal (state, "other-action") || g_str_equal (state, "insensitive"))
    priel_message_entry_set_text (entry, "On my way");
  else if (g_str_equal (state, "grown") || g_str_equal (state, "slots") ||
           g_str_equal (state, "entry-grown"))
    priel_message_entry_set_text (entry, THREE);
  else if (g_str_equal (state, "capped"))
    priel_message_entry_set_text (entry, EIGHT);
  else if (!g_str_equal (state, "status"))
    g_error ("no such state: %s", state);

  if (g_str_equal (state, "focused"))
    gtk_widget_add_css_class (GTK_WIDGET (bar), "focused");
  else if (g_str_equal (state, "other-action"))
    priel_composer_bar_set_action (bar, "process-stop-symbolic", "Stop", PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE, TRUE);
  else if (g_str_equal (state, "status"))
    priel_composer_bar_set_status (bar, "Not connected. The message is kept.");
  else if (g_str_equal (state, "slots")) {
    priel_composer_bar_pack_start (bar, slot_button ("list-add-symbolic"));
    priel_composer_bar_pack_end (bar, slot_button ("face-smile-symbolic"));
  } else if (g_str_equal (state, "insensitive"))
    gtk_widget_set_sensitive (GTK_WIDGET (bar), FALSE);
}

/* The window gives the first focusable widget the focus; no state but "focused" shows it, and
 * that one sets its class by hand. */
static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  GtkWidget *root = GTK_WIDGET (gtk_builder_get_object (builder, "root"));

  gtk_window_set_focus (GTK_WINDOW (gtk_widget_get_root (root)), NULL);
  if (g_str_equal (user_data, "focused"))
    gtk_widget_add_css_class (GTK_WIDGET (gtk_builder_get_object (builder, "bar")), "focused");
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
    g_printerr ("composer-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: composer-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  /* shown () takes the window's initial focus away; with animations the focus ring fades out and a
   * frame caught mid-fade differs from the reference. */
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  g_type_ensure (PRIEL_TYPE_COMPOSER_BAR);
  g_type_ensure (PRIEL_TYPE_MESSAGE_ENTRY);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, prepare, shown, state, &error);
  if (!a) {
    g_printerr ("composer-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("composer-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
