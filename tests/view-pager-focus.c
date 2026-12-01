/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The focus a page change moves on its own (docs/design/view-pager.md, "Focus at M7"): a change
 * that touch or pointer input made never leaves the focus on a text input, because that raises the
 * on-screen keyboard nobody asked for; a change the keyboard made keeps GTK's behaviour. Touch and
 * keys are injected through the private compositor (bench/inject). */

#include <adwaita.h>
#include <priel.h>

#include "priel-test-inject.h"
#include "priel-test-log.h"

typedef struct
{
  GtkWidget    *window;
  GtkWidget    *pager;
  GtkWidget    *bar;
  AdwViewStack *stack;
  GtkWidget    *button;
  GtkWidget    *entry;
} Fixture;

static void
fixture_init (Fixture *f)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *a = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *b = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-dnd-drag-threshold", 16, NULL);
  f->button = gtk_button_new_with_label ("Page A");
  f->entry = gtk_entry_new ();
  gtk_box_append (GTK_BOX (a), f->button);
  gtk_box_append (GTK_BOX (b), f->entry);
  f->stack = ADW_VIEW_STACK (adw_view_stack_new ());
  adw_view_stack_add_titled_with_icon (f->stack, a, "a", "A", "go-home-symbolic");
  adw_view_stack_add_titled_with_icon (f->stack, b, "b", "B", "go-home-symbolic");
  adw_view_stack_add_titled_with_icon (f->stack, gtk_label_new ("C"), "c", "C", "go-home-symbolic");
  f->pager = priel_view_pager_new ();
  priel_view_pager_set_stack (PRIEL_VIEW_PAGER (f->pager), f->stack);
  gtk_widget_set_vexpand (f->pager, TRUE);
  f->bar = adw_view_switcher_bar_new ();
  adw_view_switcher_bar_set_stack (ADW_VIEW_SWITCHER_BAR (f->bar), f->stack);
  adw_view_switcher_bar_set_reveal (ADW_VIEW_SWITCHER_BAR (f->bar), TRUE);
  gtk_box_append (GTK_BOX (box), f->pager);
  gtk_box_append (GTK_BOX (box), f->bar);
  gtk_widget_set_halign (box, GTK_ALIGN_START);
  gtk_widget_set_size_request (box, 360, -1);

  f->window = gtk_window_new ();
  gtk_window_set_child (GTK_WINDOW (f->window), box);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  for (int i = 0; i < 200 && !(gtk_widget_get_mapped (f->pager) && gtk_widget_get_width (f->pager) > 0); i++)
    priel_test_inject_spin (10);
  priel_test_inject_spin (500);
  gtk_widget_grab_focus (f->button);
  g_assert_true (gtk_window_get_focus (GTK_WINDOW (f->window)) == f->button);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static gboolean
editable_focused (Fixture *f)
{
  GtkWidget *focus = gtk_window_get_focus (GTK_WINDOW (f->window));

  return focus && (GTK_IS_EDITABLE (focus) || gtk_widget_is_ancestor (focus, f->entry));
}

static const char *
visible (Fixture *f)
{
  return adw_view_stack_get_visible_child_name (f->stack);
}

static void
trace_run (GString *trace)
{
  g_autofree char *path = g_build_filename (g_get_tmp_dir (), "priel-view-pager-focus.trace", NULL);

  g_assert_true (g_file_set_contents (path, trace->str, -1, NULL));
  priel_test_inject_trace (path, 1200);
  g_string_free (trace, TRUE);
}

static void
tap_at (double x,
        double y)
{
  GString *trace = g_string_new ("# surface 360x740\n");

  g_string_append_printf (trace, "0 %d %d\n50 %d %d\n", (int) x, (int) y, (int) x, (int) y);
  trace_run (trace);
}

static void
key (const char *chord)
{
  GError      *error = NULL;
  gboolean     done = FALSE;
  GSubprocess *proc = g_subprocess_new (G_SUBPROCESS_FLAGS_NONE, &error, "python3", INJECT_PROGRAM, "--keys", chord, NULL);

  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, priel_test_inject_flag, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  priel_test_inject_spin (300);
  g_object_unref (proc);
}

static void
test_swipe_leaves_no_text_focus (void)
{
  Fixture         f;
  GString        *trace = g_string_new ("# surface 360x740\n");
  graphene_rect_t bounds;
  int             y;

  fixture_init (&f);
  g_assert_true (gtk_widget_compute_bounds (f.pager, f.window, &bounds));
  y = (int) (bounds.origin.y + bounds.size.height * 0.6);
  for (int i = 0; i <= 14; i++)
    g_string_append_printf (trace, "%d %d %d\n", i * 8, 300 - i * 14, y);
  trace_run (trace);
  g_assert_cmpstr (visible (&f), ==, "b");
  g_assert_false (editable_focused (&f));
  fixture_done (&f);
}

static void
test_switcher_tap_leaves_no_text_focus (void)
{
  Fixture         f;
  graphene_rect_t bounds;

  fixture_init (&f);
  g_assert_true (gtk_widget_compute_bounds (f.bar, f.window, &bounds));
  /* Three equal tabs: the second one. */
  tap_at (bounds.origin.x + bounds.size.width / 2, bounds.origin.y + bounds.size.height / 2);
  g_assert_cmpstr (visible (&f), ==, "b");
  g_assert_false (editable_focused (&f));
  fixture_done (&f);
}

static void
test_keyboard_change_keeps_gtk_focus (void)
{
  Fixture         f;
  graphene_rect_t bounds;

  fixture_init (&f);
  /* A touch first, so that a stale "pointer" would show; then Ctrl+Page Down. */
  g_assert_true (gtk_widget_compute_bounds (f.button, f.window, &bounds));
  tap_at (bounds.origin.x + bounds.size.width / 2, bounds.origin.y + bounds.size.height / 2);
  gtk_widget_grab_focus (f.button);
  key ("0xffe3+0xff56");
  g_assert_cmpstr (visible (&f), ==, "b");
  g_assert_true (editable_focused (&f));
  fixture_done (&f);
}

static void
test_change_long_after_a_touch_keeps_gtk_focus (void)
{
  Fixture         f;
  graphene_rect_t bounds;

  fixture_init (&f);
  g_assert_true (gtk_widget_compute_bounds (f.button, f.window, &bounds));
  tap_at (bounds.origin.x + bounds.size.width / 2, bounds.origin.y + bounds.size.height / 2);
  gtk_widget_grab_focus (f.button);
  priel_test_inject_spin (800);
  adw_view_stack_set_visible_child_name (f.stack, "b");
  g_assert_true (editable_focused (&f));
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/view-pager-focus/swipe-leaves-no-text-focus", test_swipe_leaves_no_text_focus);
  g_test_add_func ("/view-pager-focus/switcher-tap-leaves-no-text-focus", test_switcher_tap_leaves_no_text_focus);
  g_test_add_func ("/view-pager-focus/keyboard-change-keeps-gtk-focus", test_keyboard_change_keeps_gtk_focus);
  g_test_add_func ("/view-pager-focus/change-long-after-a-touch-keeps-gtk-focus",
                   test_change_long_after_a_touch_keeps_gtk_focus);
  return g_test_run ();
}
