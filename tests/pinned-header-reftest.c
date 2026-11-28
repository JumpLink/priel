/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* pinned-header-reftest X.ui X.diff.png [ltr|rtl]
 *
 * Renders X.ui with its PrielPinnedHeader put into the state named by the file, and X.ref.ui built
 * from stock widgets. Exits 1 when they differ. The comparison is exact
 * (docs/design/pinned-header.md, "States"). */

#include "render-lib.h"

#include <adwaita.h>
#include <priel.h>

#include "priel-pinned-header-private.h"
#include "priel-refresh-view-private.h"
#include "priel-scroll-view-private.h"

#define WIDTH 360
#define HEIGHT 294

static const char *const SECTIONS[][8] = {
  { "Anke Petersen", "Arne Jacobs", NULL },
  { "Birte Hansen", "Bosse Lührs", "Brar Nissen", "Britta Claasen", "Broder Ipsen", NULL },
  { "Carsten Thode", "Christine Wulf", "Claas Detlefsen", NULL },
  { "Dirk Paulsen", "Dörte Feddersen", "Dagmar Sievers", "Detlef Ketelsen", "Dora Lorenzen", "Dierk Momsen", NULL },
  { "Eike Carstens", "Elke Thomsen", "Enno Friedrichs", "Erk Bahnsen", NULL },
};

static GtkWidget *
make_label (void)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_set_hexpand (label, TRUE);
  gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
  return label;
}

static void
row_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  gtk_list_item_set_child (item, make_label ());
}

static void
row_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  gtk_label_set_label (GTK_LABEL (gtk_list_item_get_child (item)),
                       gtk_string_object_get_string (gtk_list_item_get_item (item)));
}

static void
header_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d G_GNUC_UNUSED)
{
  gtk_list_header_set_child (header, make_label ());
}

static void
header_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d G_GNUC_UNUSED)
{
  const char      *first = gtk_string_object_get_string (gtk_list_header_get_item (header));
  g_autofree char *letter = g_strndup (first, 1);

  gtk_label_set_label (GTK_LABEL (gtk_list_header_get_child (header)), letter);
}

static void
prepare (GtkBuilder *builder,
         gpointer    user_data)
{
  const char         *state = user_data;
  GtkListView        *list = GTK_LIST_VIEW (gtk_builder_get_object (builder, "list"));
  GListStore         *store = g_list_store_new (GTK_TYPE_STRING_LIST);
  GtkListItemFactory *rows = gtk_signal_list_item_factory_new ();
  GtkListItemFactory *headers = gtk_signal_list_item_factory_new ();
  PrielRefreshView   *refresh = PRIEL_REFRESH_VIEW (gtk_builder_get_object (builder, "view"));

  for (guint i = 0; i < G_N_ELEMENTS (SECTIONS); i++) {
    GtkStringList *section = gtk_string_list_new (SECTIONS[i]);

    g_list_store_append (store, section);
    g_object_unref (section);
  }
  g_signal_connect (rows, "setup", G_CALLBACK (row_setup), NULL);
  g_signal_connect (rows, "bind", G_CALLBACK (row_bind), NULL);
  g_signal_connect (headers, "setup", G_CALLBACK (header_setup), NULL);
  g_signal_connect (headers, "bind", G_CALLBACK (header_bind), NULL);
  gtk_list_view_set_factory (list, rows);
  gtk_list_view_set_header_factory (list, headers);
  gtk_list_view_set_model (list, GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (gtk_flatten_list_model_new (G_LIST_MODEL (store))))));
  g_object_unref (rows);
  g_object_unref (headers);

  if (g_str_equal (state, "sidebar"))
    gtk_widget_remove_css_class (GTK_WIDGET (list), "view");

  if (g_str_equal (state, "refresh-gap")) {
    g_assert_nonnull (refresh);
    priel_refresh_view_set_still_spinner (refresh, TRUE);
    priel_refresh_view_set_refreshing (refresh, TRUE);
  }
}

static void
spin (void)
{
  for (int i = 0; i < 6; i++) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (5000);
  }
}

static GtkAdjustment *
vadjustment (GtkBuilder *builder)
{
  GObject *scrolled = gtk_builder_get_object (builder, "scrolled");

  if (PRIEL_IS_SCROLL_VIEW (scrolled))
    return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scrolled));
  return gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (scrolled));
}

static void
shown (GtkBuilder *builder,
       gpointer    user_data)
{
  const char    *state = user_data;
  GtkAdjustment *adjustment = vadjustment (builder);

  if (g_str_equal (state, "pinned"))
    gtk_adjustment_set_value (adjustment, 202);
  else if (g_str_equal (state, "handover"))
    gtk_adjustment_set_value (adjustment, 400);
  else if (g_str_equal (state, "plain") || g_str_equal (state, "sidebar"))
    gtk_adjustment_set_value (adjustment, 150);
  else if (g_str_equal (state, "displaced-top"))
    priel_scroll_view_hold_overdrag (PRIEL_SCROLL_VIEW (gtk_builder_get_object (builder, "scrolled")),
                                     GTK_ORIENTATION_VERTICAL, -100);
  else if (g_str_equal (state, "displaced-end")) {
    gtk_adjustment_set_value (adjustment, 1e9);
    spin ();
    priel_scroll_view_hold_overdrag (PRIEL_SCROLL_VIEW (gtk_builder_get_object (builder, "scrolled")),
                                     GTK_ORIENTATION_VERTICAL, 100);
  } else if (!g_str_equal (state, "rest") && !g_str_equal (state, "refresh-gap"))
    g_error ("no such state: %s", state);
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
    g_printerr ("pinned-header-reftest: %" G_GSIZE_FORMAT " pixels differ, see %s\n", count, diff_path);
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
    g_printerr ("usage: pinned-header-reftest X.ui X.diff.png [ltr|rtl]\n");
    return 2;
  }

  gtk_init ();
  g_type_ensure (PRIEL_TYPE_PINNED_HEADER);
  g_type_ensure (PRIEL_TYPE_SCROLL_VIEW);
  g_type_ensure (PRIEL_TYPE_REFRESH_VIEW);
  if (argc > 3 && g_str_equal (argv[3], "rtl"))
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);

  base = g_strndup (argv[1], strlen (argv[1]) - 3);
  state = g_path_get_basename (base);
  ref_path = g_strconcat (base, ".ref.ui", NULL);

  a = priel_test_render_ui_staged (argv[1], WIDTH, HEIGHT, prepare, shown, state, &error);
  if (!a) {
    g_printerr ("pinned-header-reftest: %s: %s\n", argv[1], error->message);
    return 2;
  }
  b = priel_test_render_ui (ref_path, WIDTH, HEIGHT, &error);
  if (!b) {
    g_printerr ("pinned-header-reftest: %s: %s\n", ref_path, error->message);
    return 2;
  }

  return differ (a, b, argv[2]) ? 1 : 0;
}
