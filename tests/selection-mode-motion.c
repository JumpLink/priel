/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The motion table of docs/design/selection-mode.md ("Motion"), one test per row S1 to S10, each
 * on a GtkListView and on a GtkListBox, each with animations on, with reduced motion and with
 * animations off. The gesture is driven through its seam. What the table gives to the stylesheet
 * (S3, S6) is checked as "the library adds no transition of its own": its stylesheet has none. */

#include <adwaita.h>
#include <priel.h>

#include "priel-selection-check-private.h"
#include "priel-selection-gesture-private.h"
#include "priel-test-log.h"

#define N_ROWS 40
#define ROW_HEIGHT 48
#define WINDOW_HEIGHT 320

typedef enum {
  MOTION_NORMAL,
  MOTION_REDUCED,
  MOTION_OFF,
} Motion;

typedef struct
{
  GtkWidget             *window, *scroll, *list;
  PrielSelectionGesture *gesture;
  GtkStringList         *strings;
  GtkSelectionModel     *model;
  gboolean               view;
  Motion                 motion;
  guint                  active_notifies;
  gboolean               n_final_in_notify;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
setup_item (GtkListItemFactory *factory G_GNUC_UNUSED, GtkListItem *item, gpointer data G_GNUC_UNUSED)
{
  GtkWidget *grid = gtk_grid_new ();
  GtkWidget *label = gtk_label_new ("");

  gtk_widget_set_hexpand (label, TRUE);
  gtk_widget_set_size_request (grid, -1, ROW_HEIGHT);
  gtk_grid_attach (GTK_GRID (grid), priel_selection_check_new (), 0, 0, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), label, 1, 0, 1, 1);
  gtk_list_item_set_child (item, grid);
}

static void
bind_item (GtkListItemFactory *factory G_GNUC_UNUSED, GtkListItem *item, gpointer data G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_widget_get_last_child (gtk_list_item_get_child (item));

  gtk_label_set_text (GTK_LABEL (label), gtk_string_object_get_string (gtk_list_item_get_item (item)));
}

static GtkWidget *
check_of (GtkWidget *row)
{
  return row ? gtk_widget_get_first_child (gtk_widget_get_first_child (row)) : NULL;
}

static GtkWidget *
row_with_text (Fixture *f, const char *want)
{
  for (GtkWidget *c = gtk_widget_get_first_child (f->list); c; c = gtk_widget_get_next_sibling (c)) {
    GtkWidget *label = gtk_widget_get_last_child (gtk_widget_get_first_child (c));

    if (GTK_IS_LABEL (label) && g_str_equal (gtk_label_get_text (GTK_LABEL (label)), want))
      return c;
  }
  return NULL;
}

static GtkWidget *
row_of (Fixture *f, guint i)
{
  char want[16];

  g_snprintf (want, sizeof want, "Row %u", i);
  return row_with_text (f, want);
}

static GtkRevealer *
revealer_of (GtkWidget *row)
{
  return GTK_REVEALER (priel_selection_check_get_revealer (PRIEL_SELECTION_CHECK (check_of (row))));
}

static GtkWidget *
button_of (GtkWidget *row)
{
  return priel_selection_check_get_button (PRIEL_SELECTION_CHECK (check_of (row)));
}

static gboolean
selected (Fixture *f, guint i)
{
  GtkWidget *r = row_of (f, i);

  return r && (gtk_widget_get_state_flags (r) & GTK_STATE_FLAG_SELECTED);
}

static void
on_active_notify (GObject *gesture, GParamSpec *pspec G_GNUC_UNUSED, Fixture *f)
{
  f->active_notifies++;
  /* S5: the selection and n-selected are final in the handler that changes them. */
  f->n_final_in_notify = priel_selection_gesture_get_n_selected (PRIEL_SELECTION_GESTURE (gesture)) ==
                         (priel_selection_gesture_get_active (PRIEL_SELECTION_GESTURE (gesture)) ? 1 : 0);
}

static void
fixture_init (Fixture *f, gconstpointer data)
{
  guint code = GPOINTER_TO_UINT (data);

  memset (f, 0, sizeof *f);
  f->view = code & 1;
  f->motion = code >> 1;
  g_object_set (gtk_settings_get_default (),
                "gtk-enable-animations", f->motion != MOTION_OFF,
                "gtk-interface-reduced-motion", f->motion == MOTION_REDUCED ? GTK_REDUCED_MOTION_REDUCE : GTK_REDUCED_MOTION_NO_PREFERENCE,
                "gtk-dnd-drag-threshold", 8, NULL);
  f->window = gtk_window_new ();
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, WINDOW_HEIGHT);
  f->scroll = priel_scroll_view_new ();
  f->strings = gtk_string_list_new (NULL);
  for (guint i = 0; i < N_ROWS; i++) {
    char *s = g_strdup_printf ("Row %u", i);

    gtk_string_list_append (f->strings, s);
    g_free (s);
  }
  if (f->view) {
    GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();

    g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
    g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
    f->model = GTK_SELECTION_MODEL (gtk_multi_selection_new (g_object_ref (G_LIST_MODEL (f->strings))));
    f->list = gtk_list_view_new (f->model, factory);
  } else {
    f->list = gtk_list_box_new ();
    gtk_list_box_set_selection_mode (GTK_LIST_BOX (f->list), GTK_SELECTION_NONE);
    for (guint i = 0; i < N_ROWS; i++) {
      GtkWidget *grid = gtk_grid_new ();
      char      *s = g_strdup_printf ("Row %u", i);

      gtk_widget_set_size_request (grid, -1, ROW_HEIGHT);
      gtk_grid_attach (GTK_GRID (grid), priel_selection_check_new (), 0, 0, 1, 1);
      gtk_grid_attach (GTK_GRID (grid), gtk_label_new (s), 1, 0, 1, 1);
      g_free (s);
      gtk_list_box_append (GTK_LIST_BOX (f->list), grid);
    }
  }
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (f->scroll), f->list);
  f->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (f->gesture, f->list);
  g_signal_connect (f->gesture, "notify::active", G_CALLBACK (on_active_notify), f);
  gtk_window_set_child (GTK_WINDOW (f->window), f->scroll);
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (f->list) && row_of (f, 3)); i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE,
                "gtk-interface-reduced-motion", GTK_REDUCED_MOTION_NO_PREFERENCE, "gtk-dnd-drag-threshold", 8, NULL);
  g_object_unref (f->gesture);
  gtk_window_destroy (GTK_WINDOW (f->window));
  g_clear_object (&f->strings);
  spin (50);
}

/* The checks are open: at once without motion, after the revealer's 250 ms with it. */
static void
assert_open (Fixture *f, GtkWidget *row, gboolean open)
{
  g_assert_cmpint (gtk_revealer_get_reveal_child (revealer_of (row)), ==, open);
  if (f->motion == MOTION_NORMAL) {
    spin (450);
  } else {
    spin (40);
  }
  g_assert_cmpint (gtk_revealer_get_child_revealed (revealer_of (row)), ==, open);
}

static void
test_s1 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  g_assert_cmpuint (gtk_revealer_get_transition_duration (revealer_of (row_of (&f, 2))), ==, 250);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 2), 1000);
  g_assert_true (priel_selection_gesture_get_active (f.gesture));
  g_assert_true (selected (&f, 2));
  g_assert_true (priel_selection_gesture_get_anchor (f.gesture) == row_of (&f, 2));
  g_assert_true (gtk_widget_has_focus (row_of (&f, 2)) || gtk_widget_is_ancestor (gtk_root_get_focus (gtk_widget_get_root (f.list)), row_of (&f, 2)) ||
                 gtk_root_get_focus (gtk_widget_get_root (f.list)) == row_of (&f, 2));
  assert_open (&f, row_of (&f, 2), TRUE);
  assert_open (&f, row_of (&f, 3), TRUE);
  g_assert_true (gtk_check_button_get_active (GTK_CHECK_BUTTON (button_of (row_of (&f, 2)))));
  priel_selection_gesture_lift (f.gesture);
  fixture_done (&f);
}

static void
select_by_app (Fixture *f, guint i)
{
  if (f->view)
    gtk_selection_model_select_item (f->model, i, FALSE);
  else
    gtk_list_box_select_row (GTK_LIST_BOX (f->list), GTK_LIST_BOX_ROW (row_of (f, i)));
}

static void
test_s2 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 0);
  select_by_app (&f, 1);
  select_by_app (&f, 2);
  g_assert_true (selected (&f, 1) && selected (&f, 2));
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 2);
  assert_open (&f, row_of (&f, 1), TRUE);
  g_assert_true (gtk_check_button_get_active (GTK_CHECK_BUTTON (button_of (row_of (&f, 2)))));
  fixture_done (&f);
}

static void
test_s3 (gconstpointer data)
{
  Fixture    f;
  GBytes    *css;
  GtkWidget *r;

  fixture_init (&f, data);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  r = row_of (&f, 4);
  /* A toggle of the mode is final in the call that makes it, with or without motion. */
  priel_selection_gesture_press_row (f.gesture, r, 1000);
  priel_selection_gesture_lift (f.gesture);
  g_assert_true (selected (&f, 4));
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 1);
  priel_selection_gesture_press_row (f.gesture, r, 2000);
  priel_selection_gesture_lift (f.gesture);
  g_assert_false (selected (&f, 4));
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 0);
  g_assert_true (priel_selection_gesture_get_active (f.gesture));
  /* The colour is the stock row colour's 200 ms: the library's stylesheet adds none of its own. */
  css = g_resources_lookup_data ("/eu/jumplink/priel/stylesheet/selection-mode.css", 0, NULL);
  g_assert_nonnull (css);
  g_assert_null (g_strstr_len (g_bytes_get_data (css, NULL), -1, "transition"));
  g_assert_null (g_strstr_len (g_bytes_get_data (css, NULL), -1, "animation"));
  g_bytes_unref (css);
  fixture_done (&f);
}

static void
test_s4 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 1), 1000);
  priel_selection_gesture_move_to_row (f.gesture, row_of (&f, 4), 1050);
  for (guint i = 1; i <= 4; i++)
    g_assert_true (selected (&f, i));
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), ==, 4);
  g_assert_true (priel_selection_gesture_get_anchor (f.gesture) == row_of (&f, 1));
  priel_selection_gesture_move_to_row (f.gesture, row_of (&f, 2), 1060);
  spin (60);
  g_assert_true (selected (&f, 1) && selected (&f, 2));
  g_assert_false (selected (&f, 3) || selected (&f, 4));
  priel_selection_gesture_lift (f.gesture);
  fixture_done (&f);
}

static void
test_s5 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 1), 1000);
  priel_selection_gesture_lift (f.gesture);
  /* One change of active for the app's stack and bars to follow, and n-selected is final in it. */
  g_assert_cmpuint (f.active_notifies, ==, 1);
  g_assert_true (f.n_final_in_notify);
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_cmpuint (f.active_notifies, ==, 2);
  g_assert_true (f.n_final_in_notify);
  fixture_done (&f);
}

static void
test_s6 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  g_assert_false (gtk_check_button_get_active (GTK_CHECK_BUTTON (button_of (row_of (&f, 5)))));
  select_by_app (&f, 5);
  g_assert_true (gtk_check_button_get_active (GTK_CHECK_BUTTON (button_of (row_of (&f, 5)))));
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (gtk_check_button_get_active (GTK_CHECK_BUTTON (button_of (row_of (&f, 5)))));
  fixture_done (&f);
}

static double
adj_value (Fixture *f)
{
  return gtk_adjustment_get_value (priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (f->scroll)));
}

/* The strip is 30 px, the step (30 - d) / 3, at most 10, whatever the motion setting. */
static void
test_s7 (gconstpointer data)
{
  Fixture f;
  double  h, before, base;
  guint   n;

  fixture_init (&f, data);
  h = gtk_widget_get_height (f.scroll);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 2), 1000);
  spin (300);
  base = adj_value (&f);

  /* d = 30: not in the strip. */
  priel_selection_gesture_move_to_y (f.gesture, h - 30, 1100);
  g_assert_false (priel_selection_gesture_get_ticking (f.gesture));
  priel_selection_gesture_frame (f.gesture, 1116);
  g_assert_cmpfloat (adj_value (&f), ==, base);

  /* d = 15: 5 px a frame. */
  priel_selection_gesture_move_to_y (f.gesture, h - 15, 1200);
  g_assert_true (priel_selection_gesture_get_ticking (f.gesture));
  before = adj_value (&f);
  priel_selection_gesture_frame (f.gesture, 1216);
  g_assert_cmpfloat_with_epsilon (adj_value (&f) - before, 5, 0.01);

  /* d = 0: 10 px, and the rows that come under the finger join the range. */
  priel_selection_gesture_move_to_y (f.gesture, h, 1300);
  n = priel_selection_gesture_get_n_selected (f.gesture);
  for (int i = 0; i < 10; i++) {
    before = adj_value (&f);
    priel_selection_gesture_frame (f.gesture, 1316 + i * 16);
    g_assert_cmpfloat_with_epsilon (adj_value (&f) - before, 10, 0.01);
    spin (30);
  }
  g_assert_cmpuint (priel_selection_gesture_get_n_selected (f.gesture), >, n);

  /* The top strip goes the other way: from a list scrolled down. */
  priel_selection_gesture_lift (f.gesture);
  g_assert_false (priel_selection_gesture_get_ticking (f.gesture));
  priel_selection_gesture_set_active (f.gesture, FALSE);
  gtk_adjustment_set_value (priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (f.scroll)), 700);
  spin (300);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 16), 5000);
  priel_selection_gesture_move_to_y (f.gesture, 0, 5100);
  before = adj_value (&f);
  priel_selection_gesture_frame (f.gesture, 5116);
  g_assert_cmpfloat_with_epsilon (adj_value (&f) - before, -10, 0.01);
  priel_selection_gesture_lift (f.gesture);
  fixture_done (&f);
}

/* Not past the drag threshold since it rested: the strip alone does not scroll. */
static void
test_s7_threshold (gconstpointer data)
{
  Fixture f;
  double  h, base;

  fixture_init (&f, data);
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 1000, NULL);
  h = gtk_widget_get_height (f.scroll);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 2), 1000);
  spin (300);
  base = adj_value (&f);
  priel_selection_gesture_move_to_y (f.gesture, h - 5, 1100);
  g_assert_false (priel_selection_gesture_get_ticking (f.gesture));
  priel_selection_gesture_frame (f.gesture, 1116);
  g_assert_cmpfloat (adj_value (&f), ==, base);
  priel_selection_gesture_lift (f.gesture);
  fixture_done (&f);
}

static void
test_s8 (gconstpointer data)
{
  Fixture f;
  guint   haptics[EBB_HAPTIC_N_EVENTS];

  fixture_init (&f, data);
  priel_selection_gesture_press_row (f.gesture, row_of (&f, 2), 1000);
  priel_selection_gesture_move_to_row (f.gesture, row_of (&f, 3), 1200);
  priel_selection_gesture_lift (f.gesture);
  spin (450);
  for (int e = 0; e < EBB_HAPTIC_N_EVENTS; e++)
    haptics[e] = priel_selection_gesture_get_haptic_count (f.gesture, e);
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (priel_selection_gesture_get_active (f.gesture));
  g_assert_false (selected (&f, 2) || selected (&f, 3));
  assert_open (&f, row_of (&f, 2), FALSE);
  for (int e = 0; e < EBB_HAPTIC_N_EVENTS; e++)
    g_assert_cmpuint (priel_selection_gesture_get_haptic_count (f.gesture, e), ==, haptics[e]);
  fixture_done (&f);
}

static void
test_s9 (gconstpointer data)
{
  Fixture    f;
  GtkWidget *r;

  fixture_init (&f, data);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  spin (450);
  if (f.view) {
    gtk_string_list_splice (f.strings, 0, 0, (const char *const[]){ "New", NULL });
  } else {
    GtkWidget *grid = gtk_grid_new ();

    gtk_widget_set_size_request (grid, -1, ROW_HEIGHT);
    gtk_grid_attach (GTK_GRID (grid), priel_selection_check_new (), 0, 0, 1, 1);
    gtk_grid_attach (GTK_GRID (grid), gtk_label_new ("New"), 1, 0, 1, 1);
    gtk_list_box_prepend (GTK_LIST_BOX (f.list), grid);
  }
  spin (60);
  r = row_with_text (&f, "New");
  g_assert_nonnull (r);
  /* Open in its first frame, whatever the setting: a revealer that is not mapped jumps. */
  g_assert_true (gtk_revealer_get_reveal_child (revealer_of (r)));
  g_assert_true (gtk_revealer_get_child_revealed (revealer_of (r)));
  fixture_done (&f);
}

static void
test_s10 (gconstpointer data)
{
  Fixture f;

  fixture_init (&f, data);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  spin (f.motion == MOTION_NORMAL ? 100 : 40);
  priel_selection_gesture_set_active (f.gesture, FALSE);
  g_assert_false (gtk_revealer_get_reveal_child (revealer_of (row_of (&f, 2))));
  /* Turned round where it was: arrives at closed, and without motion it never reopens. */
  assert_open (&f, row_of (&f, 2), FALSE);
  priel_selection_gesture_set_active (f.gesture, TRUE);
  assert_open (&f, row_of (&f, 2), TRUE);
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  static const struct
  {
    const char   *name;
    GTestDataFunc func;
    gboolean      all_motion;
  } tests[] = {
    { "s1-opens-at-the-long-press", test_s1, TRUE },
    { "s2-other-path", test_s2, TRUE },
    { "s3-toggle-final-at-once", test_s3, TRUE },
    { "s4-range-follows-the-finger", test_s4, TRUE },
    { "s5-active-notifies-once", test_s5, TRUE },
    { "s6-check-follows-selected", test_s6, TRUE },
    { "s7-edge-scroll", test_s7, TRUE },
    { "s7-edge-scroll-needs-the-threshold", test_s7_threshold, FALSE },
    { "s8-leaving-closes", test_s8, TRUE },
    { "s9-row-made-while-on", test_s9, TRUE },
    { "s10-turns-round", test_s10, TRUE },
  };
  static const char *const motions[] = { "animated", "reduced", "off" };

  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  for (guint t = 0; t < G_N_ELEMENTS (tests); t++)
    for (guint v = 0; v < 2; v++)
      for (guint m = 0; m < (tests[t].all_motion ? 3 : 1); m++) {
        char *path = g_strdup_printf ("/selection-mode-motion/%s/%s/%s", tests[t].name, v ? "view" : "box", motions[m]);

        g_test_add_data_func (path, GUINT_TO_POINTER (v | (m << 1)), tests[t].func);
        g_free (path);
      }
  return g_test_run ();
}
