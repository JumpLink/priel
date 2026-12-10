/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The sidebar of Messages without a touchscreen (docs/design/sidebar-gesture.md, "Accessibility"):
 * the toggle button has its name and its state, F9 toggles, and neither a pointer drag nor a
 * two-finger scroll moves the sidebar. */

#include <adwaita.h>
#include <priel.h>

#include "apps/demo-messages.h"
#include "priel-demo-window.h"
#include "priel-test-inject.h"
#include "priel-test-log.h"

typedef struct
{
  PrielDemoWindow  *window;
  DemoMessages     *page;
  DemoMessagesParts parts;
} Fixture;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static void
fixture_init (Fixture *f)
{
  memset (f, 0, sizeof *f);
  g_object_set (gtk_settings_get_default (), "gtk-enable-animations", FALSE, NULL);
  f->window = priel_demo_window_new (NULL, 0, NULL);
  gtk_window_fullscreen (GTK_WINDOW (f->window));
  gtk_window_present (GTK_WINDOW (f->window));
  spin (500);
  f->page = DEMO_MESSAGES (priel_demo_window_open_app (f->window, "messages"));
  spin (800);
  demo_messages_get_parts (f->page, &f->parts);
}

static void
fixture_done (Fixture *f)
{
  gtk_window_destroy (GTK_WINDOW (f->window));
}

static gboolean
shown (Fixture *f)
{
  return adw_overlay_split_view_get_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (f->parts.split));
}

static void
test_toggle_name_and_state (void)
{
  Fixture f;

  fixture_init (&f);
  gtk_test_accessible_assert_role (GTK_ACCESSIBLE (f.parts.toggle), GTK_ACCESSIBLE_ROLE_TOGGLE_BUTTON);
  gtk_test_accessible_assert_property (GTK_ACCESSIBLE (f.parts.toggle), GTK_ACCESSIBLE_PROPERTY_LABEL, "Toggle Sidebar");
  gtk_test_accessible_assert_state (GTK_ACCESSIBLE (f.parts.toggle), GTK_ACCESSIBLE_STATE_PRESSED, GTK_ACCESSIBLE_TRISTATE_FALSE);
  adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (f.parts.split), TRUE);
  gtk_test_accessible_assert_state (GTK_ACCESSIBLE (f.parts.toggle), GTK_ACCESSIBLE_STATE_PRESSED, GTK_ACCESSIBLE_TRISTATE_TRUE);
  fixture_done (&f);
}

static void
inject (const char *first, ...) G_GNUC_NULL_TERMINATED;

static void
inject (const char *first,
        ...)
{
  GPtrArray   *argv = g_ptr_array_new ();
  GError      *error = NULL;
  gboolean     done = FALSE;
  va_list      ap;
  GSubprocess *proc;

  g_ptr_array_add (argv, (gpointer) "python3");
  g_ptr_array_add (argv, (gpointer) INJECT_PROGRAM);
  va_start (ap, first);
  for (const char *a = first; a; a = va_arg (ap, const char *))
    g_ptr_array_add (argv, (gpointer) a);
  va_end (ap);
  g_ptr_array_add (argv, NULL);
  proc = g_subprocess_newv ((const char *const *) argv->pdata, G_SUBPROCESS_FLAGS_NONE, &error);
  g_assert_no_error (error);
  g_subprocess_wait_async (proc, NULL, priel_test_inject_flag, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  g_assert_true (g_subprocess_get_successful (proc));
  priel_test_inject_spin (500);
  g_object_unref (proc);
  g_ptr_array_free (argv, TRUE);
}

/* F9 is the host's shortcut for the toggle. */
static void
test_f9_toggles (void)
{
  Fixture f;

  fixture_init (&f);
  g_assert_false (shown (&f));
  inject ("--keys", "0xffc6", NULL);
  g_assert_true (shown (&f));
  inject ("--keys", "0xffc6", NULL);
  g_assert_false (shown (&f));
  fixture_done (&f);
}

/* A primary-button drag from the edge and a two-finger scroll over the content leave it closed;
 * the same on an open sidebar leaves it open. */
static void
test_pointer_and_scroll_leave_it (void)
{
  Fixture f;

  fixture_init (&f);
  inject ("--drag", "10", "400", "210", "400", NULL);
  g_assert_false (shown (&f));
  inject ("--smooth", "180", "400", "down", "10", NULL);
  g_assert_false (shown (&f));
  adw_overlay_split_view_set_show_sidebar (ADW_OVERLAY_SPLIT_VIEW (f.parts.split), TRUE);
  spin (600);
  inject ("--drag", "250", "400", "40", "400", NULL);
  g_assert_true (shown (&f));
  inject ("--smooth", "150", "400", "down", "10", NULL);
  g_assert_true (shown (&f));
  fixture_done (&f);
}

int
main (int   argc,
      char *argv[])
{
  g_setenv ("GTK_A11Y", "test", TRUE);
  g_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/a11y-sidebar-gesture/toggle", test_toggle_name_and_state);
  g_test_add_func ("/a11y-sidebar-gesture/f9", test_f9_toggles);
  g_test_add_func ("/a11y-sidebar-gesture/pointer-and-scroll", test_pointer_and_scroll_leave_it);
  return g_test_run ();
}
