/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The motion table of docs/design/scroll-view.md (M2 to M5) driven through the test seam of
 * src/priel-scroll-view-private.h, the rubber band at its table, and the scroll as stock on a
 * GtkListView with 1000 rows, a GtkListBox, a GtkTextView and a viewport. */

#include <adwaita.h>
#include <math.h>
#include <priel.h>

#include "ebb-fling.h"
#include "priel-adwaita-preset.h"
#include "priel-scroll-view-private.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget       *window;
  PrielScrollView *view;
  GtkAdjustment   *vadj;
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

/* A scrollable child that does to the value what a GtkListView does: re-derive it from the anchor
 * row in every allocation and write the result back. Here the rows are a 4 px grid, so the write
 * lands up to 2 px off what the view asked for -- bounded, sub-row, and indistinguishable by
 * distance from a scroll made from outside. A real GtkListView only misses by that much on some
 * hosts (the OnePlus 6T, not this workstation), which is why the symptom needs a child that always
 * does it. */
#define TEST_TYPE_SNAPPING (test_snapping_get_type ())
#define SNAP_GRID 4.0
#define SNAP_CONTENT 20000.0

G_DECLARE_FINAL_TYPE (TestSnapping, test_snapping, TEST, SNAPPING, GtkWidget)

struct _TestSnapping
{
  GtkWidget parent_instance;

  GtkAdjustment      *hadj;
  GtkAdjustment      *vadj;
  GtkScrollablePolicy hpolicy;
  GtkScrollablePolicy vpolicy;
};

G_DEFINE_FINAL_TYPE_WITH_CODE (TestSnapping, test_snapping, GTK_TYPE_WIDGET, G_IMPLEMENT_INTERFACE (GTK_TYPE_SCROLLABLE, NULL))

enum {
  SNAP_PROP_0,
  SNAP_PROP_HADJUSTMENT,
  SNAP_PROP_VADJUSTMENT,
  SNAP_PROP_HSCROLL_POLICY,
  SNAP_PROP_VSCROLL_POLICY,
};

static void
test_snapping_size_allocate (GtkWidget   *widget,
                             int          width,
                             int          height,
                             int baseline G_GNUC_UNUSED)
{
  TestSnapping *self = TEST_SNAPPING (widget);

  if (self->vadj != NULL) {
    double snapped = SNAP_GRID * round (gtk_adjustment_get_value (self->vadj) / SNAP_GRID);

    gtk_adjustment_configure (self->vadj, snapped, 0, SNAP_CONTENT, height / 10.0, height * 0.9, height);
  }
  if (self->hadj != NULL)
    gtk_adjustment_configure (self->hadj, 0, 0, width, width / 10.0, width * 0.9, width);
}

static void
test_snapping_set_adjustment (TestSnapping   *self,
                              GtkAdjustment **slot,
                              GtkAdjustment  *adj)
{
  if (*slot == adj)
    return;
  if (*slot != NULL)
    g_signal_handlers_disconnect_by_func (*slot, gtk_widget_queue_allocate, self);
  g_set_object (slot, adj);
  /* What makes this a loop rather than a one-off: a list view re-lays itself out on every value it
   * is given, and that layout is where it writes back. */
  if (adj != NULL)
    g_signal_connect_swapped (adj, "value-changed", G_CALLBACK (gtk_widget_queue_allocate), self);
  gtk_widget_queue_allocate (GTK_WIDGET (self));
}

static void
test_snapping_set_property (GObject      *object,
                            guint         prop_id,
                            const GValue *value,
                            GParamSpec   *pspec)
{
  TestSnapping *self = TEST_SNAPPING (object);

  switch (prop_id) {
  case SNAP_PROP_HADJUSTMENT:
    test_snapping_set_adjustment (self, &self->hadj, g_value_get_object (value));
    break;
  case SNAP_PROP_VADJUSTMENT:
    test_snapping_set_adjustment (self, &self->vadj, g_value_get_object (value));
    break;
  case SNAP_PROP_HSCROLL_POLICY:
    self->hpolicy = g_value_get_enum (value);
    break;
  case SNAP_PROP_VSCROLL_POLICY:
    self->vpolicy = g_value_get_enum (value);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
test_snapping_get_property (GObject    *object,
                            guint       prop_id,
                            GValue     *value,
                            GParamSpec *pspec)
{
  TestSnapping *self = TEST_SNAPPING (object);

  switch (prop_id) {
  case SNAP_PROP_HADJUSTMENT:
    g_value_set_object (value, self->hadj);
    break;
  case SNAP_PROP_VADJUSTMENT:
    g_value_set_object (value, self->vadj);
    break;
  case SNAP_PROP_HSCROLL_POLICY:
    g_value_set_enum (value, self->hpolicy);
    break;
  case SNAP_PROP_VSCROLL_POLICY:
    g_value_set_enum (value, self->vpolicy);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
test_snapping_dispose (GObject *object)
{
  TestSnapping *self = TEST_SNAPPING (object);

  test_snapping_set_adjustment (self, &self->hadj, NULL);
  test_snapping_set_adjustment (self, &self->vadj, NULL);
  G_OBJECT_CLASS (test_snapping_parent_class)->dispose (object);
}

static void
test_snapping_class_init (TestSnappingClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = test_snapping_dispose;
  object_class->set_property = test_snapping_set_property;
  object_class->get_property = test_snapping_get_property;
  GTK_WIDGET_CLASS (klass)->size_allocate = test_snapping_size_allocate;

  g_object_class_override_property (object_class, SNAP_PROP_HADJUSTMENT, "hadjustment");
  g_object_class_override_property (object_class, SNAP_PROP_VADJUSTMENT, "vadjustment");
  g_object_class_override_property (object_class, SNAP_PROP_HSCROLL_POLICY, "hscroll-policy");
  g_object_class_override_property (object_class, SNAP_PROP_VSCROLL_POLICY, "vscroll-policy");
}

static void
test_snapping_init (TestSnapping *self G_GNUC_UNUSED)
{
}

static GtkWidget *
make_snapping_child (void)
{
  return g_object_new (TEST_TYPE_SNAPPING, NULL);
}

static GtkWidget *
make_list_box (void)
{
  GtkWidget *list = gtk_list_box_new ();

  for (int i = 0; i < 100; i++) {
    char *text = g_strdup_printf ("Row %d", i);

    gtk_list_box_append (GTK_LIST_BOX (list), gtk_label_new (text));
    g_free (text);
  }
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  return list;
}

static void
item_setup (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
            GtkListItem                      *item)
{
  gtk_list_item_set_child (item, gtk_label_new (""));
}

static void
item_bind (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
           GtkListItem                      *item)
{
  gtk_label_set_text (GTK_LABEL (gtk_list_item_get_child (item)),
                      gtk_string_object_get_string (gtk_list_item_get_item (item)));
}

static GtkWidget *
make_list_view (void)
{
  GtkStringList      *strings = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *view;

  for (int i = 0; i < 1000; i++) {
    char *text = g_strdup_printf ("Item %d", i);

    gtk_string_list_append (strings, text);
    g_free (text);
  }
  g_signal_connect (factory, "setup", G_CALLBACK (item_setup), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (item_bind), NULL);
  view = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (strings))), factory);
  return view;
}

/* Rows of differing heights, as the demo's message list has them: a GtkListView then estimates the
 * height of the rows it has not realised yet and corrects the adjustment as it learns the real
 * ones, which is the write the engine used to mistake for a foreign scroll. */
static void
item_bind_varying (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                   GtkListItem                      *item)
{
  GtkLabel *label = GTK_LABEL (gtk_list_item_get_child (item));
  guint     pos = gtk_list_item_get_position (item);
  char     *text = g_strdup_printf ("Item %u%s", pos, (const char *[]){ "", "\n2", "\n2\n3", "\n2\n3\n4" }[pos % 4]);

  gtk_label_set_text (label, text);
  g_free (text);
}

static GtkWidget *
make_varying_list_view (void)
{
  GtkStringList      *strings = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();

  for (int i = 0; i < 1000; i++)
    gtk_string_list_append (strings, "row");
  g_signal_connect (factory, "setup", G_CALLBACK (item_setup), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (item_bind_varying), NULL);
  return gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (G_LIST_MODEL (strings))), factory);
}

static GtkWidget *
make_text_view (void)
{
  GtkWidget *text = gtk_text_view_new ();
  GString   *s = g_string_new (NULL);

  for (int i = 0; i < 200; i++)
    g_string_append_printf (s, "Line %d\n", i);
  gtk_text_buffer_set_text (gtk_text_view_get_buffer (GTK_TEXT_VIEW (text)), s->str, -1);
  g_string_free (s, TRUE);
  return text;
}

/* What the demo puts in its scroller: the list inside an AdwClampScrollable. */
static GtkWidget *
make_clamped_list_view (void)
{
  GtkWidget *clamp = adw_clamp_scrollable_new ();

  adw_clamp_scrollable_set_child (ADW_CLAMP_SCROLLABLE (clamp), make_list_view ());
  return clamp;
}

static GtkWidget *
make_viewport_child (void)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  for (int i = 0; i < 100; i++)
    gtk_box_append (GTK_BOX (box), gtk_label_new ("Row"));
  return box;
}

static void
fixture_init (Fixture *f, GtkWidget *child)
{
  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);
  f->view = PRIEL_SCROLL_VIEW (priel_scroll_view_new ());
  priel_scroll_view_set_hscrollbar_policy (f->view, GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (f->view, GTK_POLICY_EXTERNAL);
  priel_scroll_view_set_child (f->view, child);
  gtk_widget_set_vexpand (GTK_WIDGET (f->view), TRUE);
  f->vadj = priel_scroll_view_get_vadjustment (f->view);

  f->window = gtk_window_new ();
  gtk_window_set_decorated (GTK_WINDOW (f->window), FALSE);
  gtk_window_set_resizable (GTK_WINDOW (f->window), FALSE);
  gtk_window_set_default_size (GTK_WINDOW (f->window), 360, 294);
  gtk_window_set_child (GTK_WINDOW (f->window), GTK_WIDGET (f->view));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (GTK_WIDGET (f->view)) && gtk_widget_get_height (GTK_WIDGET (f->view)) > 0); i++)
    spin (10);
  spin (300);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static double
end_value (Fixture *f)
{
  return gtk_adjustment_get_upper (f->vadj) - gtk_adjustment_get_page_size (f->vadj);
}

/* ---- the rubber band, M2 ---- */

static void
test_band_table (void)
{
  Fixture f;
  struct
  {
    double over, disp;
  } v[] = { { 8, 4.34 }, { 50, 25.15 }, { 100, 46.33 }, { 200, 80.05 }, { 400, 125.84 }, { 740, 170.70 } };

  fixture_init (&f, make_list_box ());
  g_assert_cmpint (gtk_widget_get_height (GTK_WIDGET (f.view)), ==, 294);
  for (guint i = 0; i < G_N_ELEMENTS (v); i++) {
    priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, -v[i].over);
    g_assert_cmpfloat_with_epsilon (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), v[i].disp, 0.01);
    priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, v[i].over);
    g_assert_cmpfloat_with_epsilon (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), -v[i].disp, 0.01);
  }
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 100000);
  g_assert_cmpfloat (fabs (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL)), <, 294);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 0);
  g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
  fixture_done (&f);
}

/* ---- M4 ---- */

static void
test_m4_spring_back (void)
{
  Fixture f;
  double  last;

  fixture_init (&f, make_list_box ());
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, -200);
  last = priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL);
  g_assert_cmpfloat (last, >, 0);
  priel_scroll_view_release_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 0);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_SPRING_BACK);
  for (int i = 0; i < 100; i++) {
    double now;

    spin (16);
    now = priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL);
    g_assert_cmpfloat (now, >=, 0);
    g_assert_cmpfloat (now, <=, last + 1e-6);
    last = now;
  }
  g_assert_cmpfloat (last, ==, 0);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_NONE);
  fixture_done (&f);
}

static void
test_m4_inward_fast_does_not_cross (void)
{
  Fixture f;

  fixture_init (&f, make_list_box ());
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 100);
  priel_scroll_view_release_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 8000);
  for (int i = 0; i < 60; i++) {
    spin (8);
    g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), <=, 0);
  }
  fixture_done (&f);
}

/* ---- M3, M5 ---- */

static void
test_m3_fling_runs_and_stops (void)
{
  Fixture f;
  double  was = 0;

  fixture_init (&f, make_list_box ());
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -1000);
  spin (100);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_FLING);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), >, 0);
  spin (900);
  was = gtk_adjustment_get_value (f.vadj);
  /* AOSP: 194.3 px at 1000 px/s. The first tick is time zero, so a little less may show. */
  g_assert_cmpfloat (was, >, 150);
  g_assert_cmpfloat (was, <, 200);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_NONE);
  fixture_done (&f);
}

/* A fling released in the middle of a long list must coast the whole AOSP distance, whatever the
 * child is. On the device the demo's list (a GtkListView in an AdwClampScrollable) coasted 78 px
 * of the 444 px its 1610 px/s was worth, where libspongy coasted 438: the engine looked like it
 * had no momentum (docs/plan/v2/p72-scroll-stutter.md). */
static void
coasts_the_full_distance (GtkWidget *child,
                          double     velocity)
{
  Fixture         f;
  EbbScrollPreset preset;
  EbbFling        fling;
  double          from, coast, want;

  fixture_init (&f, child);
  gtk_adjustment_set_value (f.vadj, 400);
  spin (100);
  from = gtk_adjustment_get_value (f.vadj);
  g_assert_cmpfloat (end_value (&f) - from, >, 1000);

  /* The distance to expect is the curve's own, read from the preset the view runs on, so this test
   * owns no number of its own: whatever the fling is worth, all of it has to arrive. */
  priel_adwaita_scroll_preset (&preset);
  ebb_fling_init (&fling, preset.fling_friction, preset.fling_ppi);
  ebb_fling_start (&fling, velocity);
  want = fabs (ebb_fling_distance (&fling));

  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -velocity);
  for (int i = 0; i < 300; i++) {
    spin (10);
    if (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL) == PRIEL_SCROLL_MOTION_NONE)
      break;
  }
  coast = gtk_adjustment_get_value (f.vadj) - from;
  g_test_message ("coast %.1f px of %.1f (%.0f%%)", coast, want, 100 * coast / want);
  /* One tick of the curve is spent at time zero, so a frame's worth may be missing. */
  g_assert_cmpfloat (coast, >, want - velocity / 50.0);
  fixture_done (&f);
}

static void
test_m3_fling_full_distance_list_view (void)
{
  coasts_the_full_distance (make_list_view (), 1610);
}

static void
test_m3_fling_full_distance_list_box (void)
{
  coasts_the_full_distance (make_list_box (), 1610);
}

static void
test_m3_fling_full_distance_clamped (void)
{
  coasts_the_full_distance (make_clamped_list_view (), 1610);
}

static void
test_m3_fling_full_distance_varying (void)
{
  coasts_the_full_distance (make_varying_list_view (), 1610);
}

static void
test_m3_fling_full_distance_snapping (void)
{
  coasts_the_full_distance (make_snapping_child (), 1610);
}

static void
test_m5_bounce_peak (void)
{
  Fixture f;
  double  peak = 0;

  fixture_init (&f, make_list_box ());
  gtk_adjustment_set_value (f.vadj, end_value (&f) - 20);
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -2000);
  for (int i = 0; i < 100; i++) {
    peak = MAX (peak, fabs (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL)));
    spin (4);
  }
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, end_value (&f));
  /* v / 86 at the tick that reaches the end: below 2000 / 86 = 23.3 because the fling has slowed. */
  g_assert_cmpfloat (peak, >, 5);
  g_assert_cmpfloat (peak, <, 24);
  g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
  fixture_done (&f);
}

static void
test_m5_animations_off (void)
{
  Fixture f;

  fixture_init (&f, make_list_box ());
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  gtk_adjustment_set_value (f.vadj, end_value (&f) - 20);
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -2000);
  for (int i = 0; i < 100; i++) {
    g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
    spin (4);
  }
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, end_value (&f));
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);
  fixture_done (&f);
}

static void
test_m4_animations_off_jumps (void)
{
  Fixture f;

  fixture_init (&f, make_list_box ());
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, -100);
  priel_scroll_view_release_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 0);
  spin (50);
  g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", TRUE, NULL);
  fixture_done (&f);
}

/* ---- foreign writes and edge signals ---- */

static void
test_foreign_write_stops_fling (void)
{
  Fixture f;
  double  v;

  fixture_init (&f, make_list_box ());
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -3000);
  spin (100);
  gtk_adjustment_set_value (f.vadj, 5);
  spin (50);
  g_assert_cmpint (priel_scroll_view_get_motion (f.view, GTK_ORIENTATION_VERTICAL), ==, PRIEL_SCROLL_MOTION_NONE);
  v = gtk_adjustment_get_value (f.vadj);
  spin (200);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, v);
  fixture_done (&f);
}

static void
on_overshot (PrielScrollView *view G_GNUC_UNUSED, GtkPositionType pos, GArray *seen)
{
  g_array_append_val (seen, pos);
}

static void
test_edge_overshot_once (void)
{
  Fixture f;
  GArray *seen = g_array_new (FALSE, FALSE, sizeof (GtkPositionType));

  fixture_init (&f, make_list_box ());
  g_signal_connect (f.view, "edge-overshot", G_CALLBACK (on_overshot), seen);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, -10);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, -30);
  g_assert_cmpuint (seen->len, ==, 1);
  g_assert_cmpint (g_array_index (seen, GtkPositionType, 0), ==, GTK_POS_TOP);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 0);
  priel_scroll_view_hold_overdrag (f.view, GTK_ORIENTATION_VERTICAL, 10);
  g_assert_cmpuint (seen->len, ==, 2);
  g_assert_cmpint (g_array_index (seen, GtkPositionType, 1), ==, GTK_POS_BOTTOM);
  g_array_unref (seen);
  fixture_done (&f);
}

/* ---- the content kinds, scrolling as stock ---- */

static void
test_child (GtkWidget *child)
{
  Fixture f;

  fixture_init (&f, child);
  g_assert_true (priel_scroll_view_get_child (f.view) == child);
  g_assert_cmpfloat (gtk_adjustment_get_upper (f.vadj), >, gtk_adjustment_get_page_size (f.vadj));
  gtk_adjustment_set_value (f.vadj, 200);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 200);
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -2000);
  spin (500);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), >, 200);
  fixture_done (&f);
}

static void
test_child_list_view (void)
{
  test_child (make_list_view ());
}

static void
test_child_list_box (void)
{
  test_child (make_list_box ());
}

static void
test_child_text_view (void)
{
  test_child (make_text_view ());
}

static void
test_child_viewport (void)
{
  test_child (make_viewport_child ());
}

static void
test_does_not_scroll_when_fits (void)
{
  Fixture    f;
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  gtk_box_append (GTK_BOX (box), gtk_label_new ("one"));
  fixture_init (&f, box);
  priel_scroll_view_start_fling (f.view, GTK_ORIENTATION_VERTICAL, -3000);
  spin (200);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.vadj), ==, 0);
  g_assert_cmpfloat (priel_scroll_view_get_displacement (f.view, GTK_ORIENTATION_VERTICAL), ==, 0);
  fixture_done (&f);
}

int
main (int argc, char **argv)
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_type_ensure (PRIEL_TYPE_SCROLL_VIEW);

  g_test_add_func ("/scroll-view-motion/band-table", test_band_table);
  g_test_add_func ("/scroll-view-motion/m4-spring-back", test_m4_spring_back);
  g_test_add_func ("/scroll-view-motion/m4-inward-fast-does-not-cross", test_m4_inward_fast_does_not_cross);
  g_test_add_func ("/scroll-view-motion/m4-animations-off-jumps", test_m4_animations_off_jumps);
  g_test_add_func ("/scroll-view-motion/m3-fling", test_m3_fling_runs_and_stops);
  g_test_add_func ("/scroll-view-motion/m3-fling-full-distance-list-view", test_m3_fling_full_distance_list_view);
  g_test_add_func ("/scroll-view-motion/m3-fling-full-distance-list-box", test_m3_fling_full_distance_list_box);
  g_test_add_func ("/scroll-view-motion/m3-fling-full-distance-clamped", test_m3_fling_full_distance_clamped);
  g_test_add_func ("/scroll-view-motion/m3-fling-full-distance-varying", test_m3_fling_full_distance_varying);
  g_test_add_func ("/scroll-view-motion/m3-fling-full-distance-snapping", test_m3_fling_full_distance_snapping);
  g_test_add_func ("/scroll-view-motion/m5-bounce-peak", test_m5_bounce_peak);
  g_test_add_func ("/scroll-view-motion/m5-animations-off", test_m5_animations_off);
  g_test_add_func ("/scroll-view-motion/foreign-write-stops-fling", test_foreign_write_stops_fling);
  g_test_add_func ("/scroll-view-motion/edge-overshot-once", test_edge_overshot_once);
  g_test_add_func ("/scroll-view-motion/child-list-view", test_child_list_view);
  g_test_add_func ("/scroll-view-motion/child-list-box", test_child_list_box);
  g_test_add_func ("/scroll-view-motion/child-text-view", test_child_text_view);
  g_test_add_func ("/scroll-view-motion/child-viewport", test_child_viewport);
  g_test_add_func ("/scroll-view-motion/fits-does-not-scroll", test_does_not_scroll_when_fits);

  return g_test_run ();
}
