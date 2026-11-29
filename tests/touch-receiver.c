/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* touch-receiver
 *
 * A bare fullscreen GTK window that records every touch and scroll event it
 * receives: type, timestamp, position in surface pixels, source device and
 * whether GDK emulated a pointer from it. One "event" line per event on stdout,
 * then on SIGTERM or SIGINT a "summary" line. `bench/inject --self-test` reads
 * both; the point is to prove that injected touch arrives as touch.
 *
 *   event <type> <time_ms> <x> <y> <source> <seq> <emulated>
 *   summary touch_begin=N touch_update=N touch_end=N touch_cancel=N touchscreen=N
 *           emulated=N scroll=N touchpad=N other=N
 */

#include <gtk/gtk.h>
#include <glib-unix.h>

typedef struct
{
  guint touch_begin, touch_update, touch_end, touch_cancel;
  guint touchscreen, emulated, scroll, touchpad, other;
} Counts;

static Counts     counts;
static GMainLoop *loop;

static const char *
source_name (GdkInputSource source)
{
  switch (source) {
  case GDK_SOURCE_MOUSE:
    return "mouse";
  case GDK_SOURCE_PEN:
    return "pen";
  case GDK_SOURCE_KEYBOARD:
    return "keyboard";
  case GDK_SOURCE_TOUCHSCREEN:
    return "touchscreen";
  case GDK_SOURCE_TOUCHPAD:
    return "touchpad";
  case GDK_SOURCE_TRACKPOINT:
    return "trackpoint";
  case GDK_SOURCE_TABLET_PAD:
    return "tablet-pad";
  default:
    return "unknown";
  }
}

static gboolean
on_event (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
          GdkEvent                            *event,
          gpointer user_data                   G_GNUC_UNUSED)
{
  GdkEventType   type = gdk_event_get_event_type (event);
  GdkDevice     *device = gdk_event_get_device (event);
  GdkInputSource source = device ? gdk_device_get_source (device) : GDK_SOURCE_MOUSE;
  const char    *name = NULL;
  gboolean       emulated;
  double         x = 0, y = 0;

  switch (type) {
  case GDK_TOUCH_BEGIN:
    name = "touch-begin";
    counts.touch_begin++;
    break;
  case GDK_TOUCH_UPDATE:
    name = "touch-update";
    counts.touch_update++;
    break;
  case GDK_TOUCH_END:
    name = "touch-end";
    counts.touch_end++;
    break;
  case GDK_TOUCH_CANCEL:
    name = "touch-cancel";
    counts.touch_cancel++;
    break;
  case GDK_SCROLL:
    name = "scroll";
    counts.scroll++;
    break;
  case GDK_TOUCHPAD_SWIPE:
  case GDK_TOUCHPAD_PINCH:
  case GDK_TOUCHPAD_HOLD:
    name = "touchpad";
    counts.touchpad++;
    break;
  default:
    return GDK_EVENT_PROPAGATE;
  }

  emulated = gdk_event_get_pointer_emulated (event);
  if (emulated)
    counts.emulated++;
  if (source == GDK_SOURCE_TOUCHSCREEN && type != GDK_SCROLL)
    counts.touchscreen++;
  else if (type != GDK_SCROLL && name && g_str_has_prefix (name, "touch-"))
    counts.other++;

  gdk_event_get_position (event, &x, &y);
  {
    /* The log is machine-read: no locale decimal comma. */
    char xs[G_ASCII_DTOSTR_BUF_SIZE], ys[G_ASCII_DTOSTR_BUF_SIZE];

    g_ascii_formatd (xs, sizeof xs, "%.3f", x);
    g_ascii_formatd (ys, sizeof ys, "%.3f", y);
    g_print ("event %s %u %s %s %s %p %d\n", name, gdk_event_get_time (event), xs, ys,
             source_name (source), (gpointer) gdk_event_get_event_sequence (event), emulated);
  }
  fflush (stdout);
  return GDK_EVENT_PROPAGATE;
}

static void
print_summary (void)
{
  g_print ("summary touch_begin=%u touch_update=%u touch_end=%u touch_cancel=%u touchscreen=%u "
           "emulated=%u scroll=%u touchpad=%u other=%u\n",
           counts.touch_begin, counts.touch_update, counts.touch_end, counts.touch_cancel,
           counts.touchscreen, counts.emulated, counts.scroll, counts.touchpad, counts.other);
  fflush (stdout);
}

static gboolean
on_terminate (gpointer user_data G_GNUC_UNUSED)
{
  g_main_loop_quit (loop);
  return G_SOURCE_REMOVE;
}

static gboolean
announce_ready (gpointer user_data G_GNUC_UNUSED)
{
  g_print ("ready\n");
  fflush (stdout);
  return G_SOURCE_REMOVE;
}

static void
on_active (GObject           *object,
           GParamSpec *pspec  G_GNUC_UNUSED,
           gpointer user_data G_GNUC_UNUSED)
{
  static gboolean announced = FALSE;

  /* A fixed delay after map raced the compositor's focus and configure: on a slow run the first
   * touches hit a surface that was not there yet. Active means the compositor has focused it. */
  if (announced || !gtk_window_is_active (GTK_WINDOW (object)))
    return;
  announced = TRUE;
  g_timeout_add (400, announce_ready, NULL);
}

int
main (int argc G_GNUC_UNUSED, char **argv G_GNUC_UNUSED)
{
  GtkWidget          *window;
  GtkEventController *legacy;

  gtk_init ();

  loop = g_main_loop_new (NULL, FALSE);
  g_unix_signal_add (SIGTERM, on_terminate, NULL);
  g_unix_signal_add (SIGINT, on_terminate, NULL);

  window = gtk_window_new ();
  gtk_window_set_title (GTK_WINDOW (window), "touch-receiver");
  gtk_window_fullscreen (GTK_WINDOW (window));
  gtk_window_set_child (GTK_WINDOW (window), gtk_label_new ("touch-receiver"));

  legacy = gtk_event_controller_legacy_new ();
  gtk_event_controller_set_propagation_phase (legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (legacy, "event", G_CALLBACK (on_event), NULL);
  gtk_widget_add_controller (window, legacy);
  g_signal_connect (window, "notify::is-active", G_CALLBACK (on_active), NULL);

  gtk_window_present (GTK_WINDOW (window));
  g_main_loop_run (loop);
  print_summary ();
  return 0;
}
