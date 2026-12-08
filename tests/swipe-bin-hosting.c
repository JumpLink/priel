/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The "navigation sidebar" row of docs/design/swipe-bin.md "Hosting a bin in a row" and of
 * docs/design/context-bin.md "Hosting in a row", measured: with `navigation-sidebar flush-rows`
 * the row keeps its margin and loses its padding, the bin fills the row, the padding returns on
 * the content node (or on the holder's child), and a held strip reaches the row's edge. */

#include <adwaita.h>
#include <priel.h>

#include "priel-swipe-bin-private.h"
#include "priel-test-log.h"

#define LIST_WIDTH 360
/* .navigation-sidebar > row { margin: 0 6px 2px; padding: 0 8px; min-height: 36px }
 * (libadwaita 1.10.0, _sidebars.scss:189). */
#define ROW_MARGIN 6
#define ROW_PADDING 8
#define ROW_MIN 36
#define OFFSET 48

typedef enum {
  FORM_SWIPE,         /* row, swipe bin, child */
  FORM_CONTEXT_SWIPE, /* row, context bin, swipe bin, child */
  FORM_CONTEXT,       /* row, context bin, child */
} Form;

typedef struct
{
  GtkWidget     *window;
  GtkWidget     *list;
  GtkWidget     *row;
  GtkWidget     *host; /* the row's child */
  PrielSwipeBin *bin;
  GtkWidget     *label; /* inside the row's padding, wherever the stylesheet put it */
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end) {
    g_main_context_iteration (NULL, FALSE);
    g_usleep (1000);
  }
}

static void
fixture_init (Fixture *f,
              Form     form,
              gboolean flush)
{
  memset (f, 0, sizeof *f);
  f->list = gtk_list_box_new ();
  gtk_widget_add_css_class (f->list, "navigation-sidebar");
  if (flush)
    gtk_widget_add_css_class (f->list, "flush-rows");
  gtk_widget_set_halign (f->list, GTK_ALIGN_START);
  gtk_widget_set_valign (f->list, GTK_ALIGN_START);
  gtk_widget_set_size_request (f->list, LIST_WIDTH, -1);

  for (int i = 0; i < 2; i++) {
    GtkWidget *row = gtk_list_box_row_new ();
    GtkWidget *label = gtk_label_new ("Session");
    GtkWidget *child = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    GtkWidget *host = child;

    gtk_label_set_xalign (GTK_LABEL (label), 0);
    gtk_widget_set_hexpand (label, TRUE);
    gtk_box_append (GTK_BOX (child), label);
    if (i == 0) {
      if (form != FORM_CONTEXT) {
        PrielSwipeAction *start = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Pin", "icon-name",
                                                "view-pin-symbolic", NULL);
        PrielSwipeAction *end = g_object_new (PRIEL_TYPE_SWIPE_ACTION, "title", "Delete", "icon-name",
                                              "user-trash-symbolic", "role", PRIEL_SWIPE_ROLE_DESTRUCTIVE, NULL);

        f->bin = PRIEL_SWIPE_BIN (g_object_new (PRIEL_TYPE_SWIPE_BIN, "child", child, "start-action", start,
                                                "end-action", end, NULL));
        g_object_unref (start);
        g_object_unref (end);
        host = GTK_WIDGET (f->bin);
      }
      if (form != FORM_SWIPE) {
        GtkWidget *holder = priel_context_bin_new ();

        priel_context_bin_set_child (PRIEL_CONTEXT_BIN (holder), host);
        host = holder;
      }
      f->row = row;
      f->host = host;
      f->label = label;
    }
    gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), host);
    gtk_list_box_append (GTK_LIST_BOX (f->list), row);
  }
  /* The row's selection background is what the strip's corners must match. */
  gtk_list_box_select_row (GTK_LIST_BOX (f->list), GTK_LIST_BOX_ROW (f->row));

  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), LIST_WIDTH, 300);
  gtk_window_set_child (GTK_WINDOW (f->window), f->list);
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (f->row) && gtk_widget_get_width (f->row) > 0); i++)
    spin (10);
  spin (200);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
}

/* WIDGET's border box relative to the row's border box. GTK reports bounds against the target's
 * content box, which would hide the row's padding, so both go through the list (no side
 * padding in a navigation sidebar). */
static graphene_rect_t
in_row (Fixture   *f,
        GtkWidget *widget)
{
  graphene_rect_t r, row;

  g_assert_true (gtk_widget_compute_bounds (widget, f->list, &r));
  g_assert_true (gtk_widget_compute_bounds (f->row, f->list, &row));
  r.origin.x -= row.origin.x;
  r.origin.y -= row.origin.y;
  return r;
}

/* The row's border box: gtk_widget_get_width () is the content box, without the padding. */
static graphene_rect_t
row_box (Fixture *f)
{
  graphene_rect_t row;

  g_assert_true (gtk_widget_compute_bounds (f->row, f->list, &row));
  return row;
}

static void
assert_rect (graphene_rect_t r,
             int             x,
             int             y,
             int             w,
             int             h)
{
  g_assert_cmpint ((int) r.origin.x, ==, x);
  g_assert_cmpint ((int) r.origin.y, ==, y);
  g_assert_cmpint ((int) r.size.width, ==, w);
  g_assert_cmpint ((int) r.size.height, ==, h);
}

/* The row keeps libadwaita's margin and minimum height, the bin fills it, and the child sits
 * where the row's padding put it. */
static void
assert_rest (Fixture *f)
{
  graphene_rect_t row = row_box (f);
  int             rw = row.size.width;
  int             rh = row.size.height;
  graphene_rect_t label = in_row (f, f->label);

  g_assert_cmpint ((int) row.origin.x, ==, ROW_MARGIN);
  g_assert_cmpint (rw, ==, LIST_WIDTH - 2 * ROW_MARGIN);
  g_assert_cmpint (rh, >=, ROW_MIN);
  assert_rect (in_row (f, f->host), 0, 0, rw, rh);
  if (f->bin)
    assert_rect (in_row (f, GTK_WIDGET (f->bin)), 0, 0, rw, rh);
  g_assert_cmpint ((int) label.origin.x, ==, ROW_PADDING);
  g_assert_cmpint ((int) label.size.width, ==, rw - 2 * ROW_PADDING);
}

/* Held open, the content node spans the whole row and the strip ends at the row's edge. */
static void
assert_held (Fixture *f)
{
  graphene_rect_t row = row_box (f);
  int             rw = row.size.width;
  int             rh = row.size.height;

  priel_swipe_bin_hold (f->bin, PRIEL_SWIPE_SIDE_END, OFFSET, FALSE, 0);
  spin (100);
  assert_rect (in_row (f, priel_swipe_bin_get_content (f->bin)), -OFFSET, 0, rw, rh);
  assert_rect (in_row (f, priel_swipe_bin_get_strip (f->bin)), rw - OFFSET, 0, OFFSET, rh);
  /* The icon keeps the row's 8 px from the edge. */
  g_assert_cmpint ((int) (in_row (f, priel_swipe_bin_get_strip_image (f->bin)).origin.x), ==,
                   rw - ROW_PADDING - 16);

  /* A finger opens one side per touch: back to rest before the other. */
  priel_swipe_bin_hold (f->bin, PRIEL_SWIPE_SIDE_NONE, 0, FALSE, 0);
  spin (100);
  priel_swipe_bin_hold (f->bin, PRIEL_SWIPE_SIDE_START, OFFSET, FALSE, 0);
  spin (100);
  assert_rect (in_row (f, priel_swipe_bin_get_content (f->bin)), OFFSET, 0, rw, rh);
  assert_rect (in_row (f, priel_swipe_bin_get_strip (f->bin)), 0, 0, OFFSET, rh);
  g_assert_cmpint ((int) (in_row (f, priel_swipe_bin_get_strip_image (f->bin)).origin.x), ==,
                   ROW_PADDING);
  priel_swipe_bin_hold (f->bin, PRIEL_SWIPE_SIDE_NONE, 0, FALSE, 0);
}

static void
test_swipe (void)
{
  Fixture f;

  fixture_init (&f, FORM_SWIPE, TRUE);
  assert_rest (&f);
  assert_held (&f);
  fixture_done (&f);
}

static void
test_context_swipe (void)
{
  Fixture f;

  fixture_init (&f, FORM_CONTEXT_SWIPE, TRUE);
  assert_rest (&f);
  assert_held (&f);
  fixture_done (&f);
}

static void
test_context (void)
{
  Fixture f;

  fixture_init (&f, FORM_CONTEXT, TRUE);
  assert_rest (&f);
  fixture_done (&f);
}

/* Without the class the row keeps libadwaita's padding and the bin sits inside it: the rim the
 * class exists to remove. */
static void
test_stock_keeps_rim (void)
{
  Fixture f;

  fixture_init (&f, FORM_SWIPE, FALSE);
  graphene_rect_t bin = in_row (&f, GTK_WIDGET (f.bin));

  g_assert_cmpint ((int) bin.origin.x, ==, ROW_PADDING);
  g_assert_cmpint ((int) bin.size.width, ==, (int) row_box (&f).size.width - 2 * ROW_PADDING);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/swipe-bin-hosting/navigation-sidebar/swipe", test_swipe);
  g_test_add_func ("/swipe-bin-hosting/navigation-sidebar/context-swipe", test_context_swipe);
  g_test_add_func ("/swipe-bin-hosting/navigation-sidebar/context", test_context);
  g_test_add_func ("/swipe-bin-hosting/navigation-sidebar/stock-keeps-rim", test_stock_keeps_rim);
  return g_test_run ();
}
