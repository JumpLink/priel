/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

/* A scrolled window, a PrielPinnedHeader and a sectioned GtkListView, the way the spec's
 * references stand: sections A to E of 2, 5, 3, 6 and 4 rows, a window of 360 x 294. */

#include <adwaita.h>
#include <priel.h>

#include "priel-pinned-header-private.h"
#include "priel-scroll-view-private.h"

typedef struct
{
  GtkWidget         *window;
  GtkWidget         *scrolled;
  PrielPinnedHeader *wrapper;
  GtkListView       *list;
  GtkAdjustment     *adj;
  GListStore        *store;
  GtkSelectionModel *model;
  guint              binds;
  guint              sizes[16];
  guint              n_sections;
} PinFixture;

/* TRUE puts a PrielScrollView where the GtkScrolledWindow stands. */
static gboolean pin_use_scroll_view;

static inline void
pin_spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
pin_row_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  gtk_list_item_set_child (item, gtk_label_new (NULL));
  gtk_label_set_xalign (GTK_LABEL (gtk_list_item_get_child (item)), 0);
}

static void
pin_row_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListItem *item, gpointer d G_GNUC_UNUSED)
{
  gtk_label_set_label (GTK_LABEL (gtk_list_item_get_child (item)),
                       gtk_string_object_get_string (GTK_STRING_OBJECT (gtk_list_item_get_item (item))));
}

static void
pin_header_bind (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d)
{
  PinFixture      *fx = d;
  g_autofree char *text = g_strdup_printf ("Section %c", 'A' + (int) g_ascii_strtoull (gtk_string_object_get_string (GTK_STRING_OBJECT (gtk_list_header_get_item (header))) + 1, NULL, 10));

  fx->binds++;
  gtk_label_set_label (GTK_LABEL (gtk_list_header_get_child (header)), text);
}

static void
pin_header_setup (GtkSignalListItemFactory *f G_GNUC_UNUSED, GtkListHeader *header, gpointer d G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_list_header_set_child (header, label);
}

/* Items read "s<section> r<row>", so a header can name its section from the first item. */
static inline GListModel *
pin_make_model (PinFixture *fx, const guint *sizes, guint n)
{
  GListStore *store = g_list_store_new (GTK_TYPE_STRING_LIST);

  for (guint i = 0; i < n; i++) {
    GtkStringList *list = gtk_string_list_new (NULL);

    for (guint j = 0; j < sizes[i]; j++) {
      g_autofree char *s = g_strdup_printf ("s%u r%u", i, j);
      gtk_string_list_append (list, s);
    }
    g_list_store_append (store, list);
    g_object_unref (list);
  }
  fx->store = store;
  return G_LIST_MODEL (gtk_flatten_list_model_new (G_LIST_MODEL (store)));
}

static inline void
pin_fixture_init (PinFixture *fx, const guint *sizes, guint n, const char *classes)
{
  static const guint  abc[] = { 2, 5, 3, 6, 4 };
  GtkListItemFactory *rows = gtk_signal_list_item_factory_new ();
  GtkListItemFactory *headers = gtk_signal_list_item_factory_new ();
  GListModel         *flat;

  memset (fx, 0, sizeof *fx);
  if (!sizes) {
    sizes = abc;
    n = G_N_ELEMENTS (abc);
  }
  fx->n_sections = n;
  memcpy (fx->sizes, sizes, n * sizeof *sizes);
  g_signal_connect (rows, "setup", G_CALLBACK (pin_row_setup), NULL);
  g_signal_connect (rows, "bind", G_CALLBACK (pin_row_bind), NULL);
  g_signal_connect (headers, "setup", G_CALLBACK (pin_header_setup), NULL);
  g_signal_connect (headers, "bind", G_CALLBACK (pin_header_bind), fx);
  flat = pin_make_model (fx, sizes, n);
  fx->model = GTK_SELECTION_MODEL (gtk_no_selection_new (flat));
  fx->list = GTK_LIST_VIEW (gtk_list_view_new (fx->model, rows));
  gtk_list_view_set_header_factory (fx->list, headers);
  g_object_unref (headers);
  if (classes)
    gtk_widget_add_css_class (GTK_WIDGET (fx->list), classes);
  fx->wrapper = PRIEL_PINNED_HEADER (priel_pinned_header_new ());
  priel_pinned_header_set_child (fx->wrapper, fx->list);
  if (pin_use_scroll_view) {
    fx->scrolled = g_object_new (PRIEL_TYPE_SCROLL_VIEW, "hscrollbar-policy", GTK_POLICY_NEVER,
                                 "vscrollbar-policy", GTK_POLICY_EXTERNAL, "child", fx->wrapper, NULL);
    fx->adj = priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (fx->scrolled));
  } else {
    fx->scrolled = gtk_scrolled_window_new ();
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (fx->scrolled), GTK_POLICY_NEVER, GTK_POLICY_EXTERNAL);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (fx->scrolled), GTK_WIDGET (fx->wrapper));
    fx->adj = gtk_scrolled_window_get_vadjustment (GTK_SCROLLED_WINDOW (fx->scrolled));
  }
  gtk_widget_set_size_request (fx->scrolled, 360, 294);
  fx->window = gtk_window_new ();
  gtk_window_set_decorated (GTK_WINDOW (fx->window), FALSE);
  gtk_window_set_default_size (GTK_WINDOW (fx->window), 360, 294);
  gtk_window_set_child (GTK_WINDOW (fx->window), fx->scrolled);
  gtk_window_present (GTK_WINDOW (fx->window));
  pin_spin (400);
}

static inline void
pin_fixture_finish (PinFixture *fx)
{
  gtk_window_destroy (GTK_WINDOW (fx->window));
  pin_spin (50);
}

/* Moves the list to VALUE and lets the frame that shows it be allocated. */
static inline void
pin_scroll_to (PinFixture *fx, double value)
{
  gtk_adjustment_set_value (fx->adj, value);
  pin_spin (60);
}
