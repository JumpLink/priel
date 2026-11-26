/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The demo with Drag with Mouse on, fed by a real mouse through the private compositor
 * (bench/inject): a vertical drag over a row scrolls the list and activates nothing, a click still
 * opens the row, a horizontal drag still swipes it, and a downward drag at the top still pulls to
 * refresh instead of scrolling (docs/design/demo.md, "Drag with Mouse"). */

#include <adwaita.h>
#include <priel.h>

#include "demo-message.h"
#include "priel-demo-window.h"
#include "priel-test-log.h"

typedef struct
{
  PrielDemoWindow *window;
  GtkWidget       *nav;
  GtkWidget       *row;
  GtkAdjustment   *adjustment;
  graphene_rect_t  bounds;
  guint            requested;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static GtkWidget *
find_type (GtkWidget *widget,
           GType      type)
{
  if (G_TYPE_CHECK_INSTANCE_TYPE (widget, type))
    return widget;
  for (GtkWidget *child = gtk_widget_get_first_child (widget); child; child = gtk_widget_get_next_sibling (child)) {
    GtkWidget *found = find_type (child, type);

    if (found)
      return found;
  }
  return NULL;
}

static void
on_requested (PrielRefreshView *view G_GNUC_UNUSED,
              Fixture               *f)
{
  f->requested++;
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

static void
inject (const char *a,
        const char *b,
        const char *c,
        const char *d,
        const char *e)
{
  g_autoptr (GError) error = NULL;
  const char  *argv[] = { "python3", INJECT_PROGRAM, a, b, c, d, e, NULL };
  GSubprocess *proc = g_subprocess_newv (argv, G_SUBPROCESS_FLAGS_NONE, &error);
  gboolean     done = FALSE;

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  g_object_unref (proc);
  spin (1500);
}

static void
inject_drag (double x1,
             double y1,
             double x2,
             double y2)
{
  g_autofree char *a = g_strdup_printf ("%d", (int) x1);
  g_autofree char *b = g_strdup_printf ("%d", (int) y1);
  g_autofree char *c = g_strdup_printf ("%d", (int) x2);
  g_autofree char *d = g_strdup_printf ("%d", (int) y2);

  inject ("--drag", a, b, c, d);
}

static void
fixture_init (Fixture *f)
{
  PrielDemoSwitches sw;
  GtkWidget        *refresh;

  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  f->window = priel_demo_window_new (NULL, 0, NULL);
  priel_demo_window_get_switches (f->window, &sw);
  sw.mouse_drag = TRUE;
  /* The window starts with twelve messages although Long List reads on; switching it off and on
   * loads the thousand, so that the list has something to scroll. */
  sw.long_list = FALSE;
  priel_demo_window_set_switches (f->window, &sw);
  sw.long_list = TRUE;
  priel_demo_window_set_switches (f->window, &sw);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  f->nav = find_type (GTK_WIDGET (f->window), ADW_TYPE_NAVIGATION_VIEW);
  g_assert_nonnull (f->nav);
  f->row = find_type (GTK_WIDGET (f->window), PRIEL_TYPE_SWIPE_BIN);
  for (int i = 0; i < 200 && !f->row; i++) {
    spin (10);
    f->row = find_type (GTK_WIDGET (f->window), PRIEL_TYPE_SWIPE_BIN);
  }
  g_assert_nonnull (f->row);
  f->adjustment = gtk_scrolled_window_get_vadjustment (
      GTK_SCROLLED_WINDOW (gtk_widget_get_ancestor (f->row, GTK_TYPE_SCROLLED_WINDOW)));
  refresh = find_type (GTK_WIDGET (f->window), PRIEL_TYPE_REFRESH_VIEW);
  g_assert_nonnull (refresh);
  g_signal_connect (refresh, "refresh-requested", G_CALLBACK (on_requested), f);
  spin (500);
  g_assert_true (gtk_widget_compute_bounds (f->row, GTK_WIDGET (f->window), &f->bounds));
}

static gboolean
pushed (Fixture *f)
{
  return adw_navigation_view_get_visible_page (ADW_NAVIGATION_VIEW (f->nav)) !=
         adw_navigation_view_find_page (ADW_NAVIGATION_VIEW (f->nav), "root");
}

static void
test_vertical_scrolls (void)
{
  Fixture f;
  double  x, y;

  fixture_init (&f);
  x = f.bounds.origin.x + f.bounds.size.width / 2;
  y = f.bounds.origin.y + f.bounds.size.height / 2 + 200;
  inject_drag (x, y, x, y - 150);
  g_assert_cmpfloat (gtk_adjustment_get_value (f.adjustment), >, 100);
  g_assert_false (pushed (&f));
  g_assert_cmpuint (f.requested, ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_click_activates (void)
{
  Fixture          f;
  g_autofree char *x = NULL;
  g_autofree char *y = NULL;

  fixture_init (&f);
  x = g_strdup_printf ("%d", (int) (f.bounds.origin.x + f.bounds.size.width / 2));
  y = g_strdup_printf ("%d", (int) (f.bounds.origin.y + f.bounds.size.height / 2));
  inject ("--click", "272", x, y, NULL);
  g_assert_true (pushed (&f));
  g_assert_cmpfloat (gtk_adjustment_get_value (f.adjustment), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_horizontal_swipes (void)
{
  Fixture      f;
  GtkWidget   *item;
  DemoMessage *message;
  gboolean     unread;
  double       y;

  fixture_init (&f);
  item = f.row;
  while (item && !g_object_get_data (G_OBJECT (item), "demo-message"))
    item = gtk_widget_get_parent (item);
  g_assert_nonnull (item);
  message = g_object_get_data (G_OBJECT (item), "demo-message");
  unread = demo_message_get_unread (message);
  y = f.bounds.origin.y + f.bounds.size.height / 2;
  inject_drag (f.bounds.origin.x + 20, y, f.bounds.origin.x + f.bounds.size.width * 0.9, y);
  g_assert_true (demo_message_get_unread (message) != unread);
  g_assert_false (pushed (&f));
  g_assert_cmpfloat (gtk_adjustment_get_value (f.adjustment), ==, 0);
  gtk_window_destroy (GTK_WINDOW (f.window));
}

static void
test_pull_at_top (void)
{
  Fixture f;
  double  x, y;

  fixture_init (&f);
  x = f.bounds.origin.x + f.bounds.size.width / 2;
  y = f.bounds.origin.y + f.bounds.size.height / 2;
  inject_drag (x, y, x, y + 200);
  g_assert_cmpuint (f.requested, ==, 1);
  g_assert_false (pushed (&f));
  gtk_window_destroy (GTK_WINDOW (f.window));
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/demo/mouse-scroll/vertical-scrolls-and-does-not-activate", test_vertical_scrolls);
  g_test_add_func ("/demo/mouse-scroll/click-activates", test_click_activates);
  g_test_add_func ("/demo/mouse-scroll/horizontal-swipes", test_horizontal_swipes);
  g_test_add_func ("/demo/mouse-scroll/pull-at-top-refreshes", test_pull_at_top);
  return g_test_run ();
}
