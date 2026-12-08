/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-keyboard-inset-private.h"

#include <gio/gio.h>
#include <math.h>

#define BUS_NAME "eu.jumplink.Atoll"
#define OBJECT_PATH "/eu/jumplink/Atoll/KeyboardInset"
#define INTERFACE "eu.jumplink.Atoll.KeyboardInset1"

/* How far from its end a scroller may be and still count as at its end. */
#define ANCHOR_TOLERANCE 2.0

/**
 * PrielKeyboardInset:
 *
 * Lets a window animate its own bottom bar with the on-screen keyboard, where the shell offers
 * it, and does nothing everywhere else.
 *
 * GTK and libadwaita have no API for the keyboard's area and Wayland has no adopted protocol for
 * it. A shell that knows the area (Atoll, the GNOME Shell Mobile fork) publishes it on the
 * session bus as `eu.jumplink.Atoll.KeyboardInset1`: the keyboard's height, and for each show
 * and hide the start time, the duration and the curve of its animation. The helper reads that
 * and registers the application as "handles the keyboard itself", so the shell neither
 * translates nor resizes its windows. Without the service (plain GNOME, Phosh, KDE, a desktop
 * session, Windows, macOS) the helper does nothing, logs nothing and changes nothing: the window
 * gets whatever its shell does. No app may depend on Atoll.
 *
 * Give the helper three parts of the window:
 *
 * - [property@Priel.KeyboardInset:bar], a [class@Priel.KeyboardInsetBin] around the bottom bar
 *   (a composer, for example). While the keyboard moves, the bar is translated on the frame
 *   clock, which relayouts the bin and nothing above it.
 * - [property@Priel.KeyboardInset:content], the widget around the scroller and the bar. Its
 *   bottom margin is the keyboard's height once the animation ends, so the window is relaid out
 *   once, in the frame in which the translation is dropped. The bottom edge of the bar does not
 *   move in that frame.
 * - [property@Priel.KeyboardInset:scroll-content] and [property@Priel.KeyboardInset:vadjustment],
 *   the child of the scroller and its adjustment. A scroller that was at its end is kept at its
 *   end, so the last message stays above the bar. A scroller that was not is left alone.
 *
 * All four are optional. The helper takes none of them: it sets the margin of the content and of
 * the scroll content and restores what it found when the keyboard is hidden.
 *
 * The animation follows the frame clock, using the start time the shell sent, which is on the
 * monotonic clock. With animations switched off, or while the bar is not mapped, the helper
 * settles at the target at once.
 */

struct _PrielKeyboardInset
{
  GObject parent_instance;

  GtkWindow             *window;
  gulong                 window_handler;
  char                  *app_id;
  PrielKeyboardInsetBin *bar;
  GtkWidget             *content;
  GtkWidget             *scroll_content;
  GtkAdjustment         *vadjustment;

  GCancellable    *cancellable;
  GDBusConnection *connection;
  guint            watch_id;
  guint            animation_sub;
  guint            properties_sub;
  gboolean         available;
  char            *registered_id;

  /* What the layout holds. */
  int      content_base;
  gboolean content_base_valid;
  int      spacer_base;
  gboolean spacer_base_valid;
  guint    target;
  double   inset;

  /* The running animation. */
  gboolean   animating;
  double     from;
  gint64     start;
  guint      duration;
  double     curve[4];
  int        layout_margin;
  gboolean   anchored;
  gboolean   skip_value;
  double     v_start;
  guint      tick_id;
  GtkWidget *tick_widget;
};

enum {
  PROP_0,
  PROP_WINDOW,
  PROP_APP_ID,
  PROP_BAR,
  PROP_CONTENT,
  PROP_SCROLL_CONTENT,
  PROP_VADJUSTMENT,
  PROP_INSET,
  PROP_TARGET_INSET,
  PROP_ANIMATING,
  PROP_AVAILABLE,
  N_PROPS
};

static GParamSpec *props[N_PROPS];

G_DEFINE_FINAL_TYPE (PrielKeyboardInset, priel_keyboard_inset, G_TYPE_OBJECT)

static double
bezier_axis (double a,
             double b,
             double s)
{
  double u = 1.0 - s;

  return 3.0 * u * u * s * a + 3.0 * u * s * s * b + s * s * s;
}

double
priel_keyboard_inset_ease (double x1,
                           double y1,
                           double x2,
                           double y2,
                           double t)
{
  double lo = 0.0, hi = 1.0, s = 0.5;

  t = CLAMP (t, 0.0, 1.0);
  x1 = CLAMP (x1, 0.0, 1.0);
  x2 = CLAMP (x2, 0.0, 1.0);

  /* x(s) is monotonic for x1 and x2 in [0, 1], so a bisection finds the s of the time. */
  for (int i = 0; i < 32; i++) {
    s = (lo + hi) / 2.0;
    if (bezier_axis (x1, x2, s) < t)
      lo = s;
    else
      hi = s;
  }

  return bezier_axis (y1, y2, s);
}

static void
set_weak (gpointer *slot,
          gpointer  object)
{
  if (*slot)
    g_object_remove_weak_pointer (*slot, slot);
  *slot = object;
  if (object)
    g_object_add_weak_pointer (object, slot);
}

/* The widget's bottom margin is its own plus @extra. A margin the app set is found again when
 * @extra goes back to 0. */
static void
set_margin (GtkWidget *widget,
            int       *base,
            gboolean  *valid,
            int        extra)
{
  if (!widget)
    return;

  if (!*valid) {
    *base = gtk_widget_get_margin_bottom (widget);
    *valid = TRUE;
  }
  gtk_widget_set_margin_bottom (widget, *base + extra);
  if (extra == 0)
    *valid = FALSE;
}

static void
stop_tick (PrielKeyboardInset *self)
{
  if (self->tick_id && self->tick_widget)
    gtk_widget_remove_tick_callback (self->tick_widget, self->tick_id);
  self->tick_id = 0;
  set_weak ((gpointer *) &self->tick_widget, NULL);
}

static void
set_translation (PrielKeyboardInset *self,
                 double              translation)
{
  if (self->bar)
    priel_keyboard_inset_bin_set_translation (self->bar, translation);
}

/* The keyboard is at @to and nothing moves: the margin, the translation and the spacer of the
 * animation are replaced by the final layout in one go, so they reach the same frame. */
static void
settle (PrielKeyboardInset *self,
        guint               to)
{
  gboolean was_animating = self->animating;
  gboolean target_changed = self->target != to;
  gboolean inset_changed = self->inset != (double) to;

  stop_tick (self);
  self->animating = FALSE;
  self->target = to;
  self->inset = to;

  set_margin (self->content, &self->content_base, &self->content_base_valid, (int) to);
  set_margin (self->scroll_content, &self->spacer_base, &self->spacer_base_valid, 0);
  set_translation (self, 0.0);

  if (was_animating)
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ANIMATING]);
  if (inset_changed)
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_INSET]);
  if (target_changed)
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_TARGET_INSET]);
}

static void
set_value_from_inset (PrielKeyboardInset *self,
                      double              inset)
{
  if (self->anchored && self->vadjustment)
    gtk_adjustment_set_value (self->vadjustment, self->v_start + (inset - self->from));
}

static gboolean
tick_cb (GtkWidget *widget G_GNUC_UNUSED,
         GdkFrameClock    *clock,
         gpointer          data)
{
  PrielKeyboardInset *self = data;
  gint64              now = gdk_frame_clock_get_frame_time (clock);
  double              t = self->duration ? (double) (now - self->start) / (self->duration * 1000.0) : 1.0;
  double              inset;

  if (t >= 1.0) {
    self->tick_id = 0;
    if (!self->skip_value)
      set_value_from_inset (self, self->target);
    settle (self, self->target);
    return G_SOURCE_REMOVE;
  }

  t = MAX (t, 0.0);
  inset = self->from + ((double) self->target - self->from) * priel_keyboard_inset_ease (self->curve[0], self->curve[1], self->curve[2], self->curve[3], t);
  self->inset = inset;
  set_translation (self, inset - self->layout_margin);

  /* The first frame still holds the bounds of the layout before the animation began. */
  if (!self->skip_value)
    set_value_from_inset (self, inset);
  self->skip_value = FALSE;

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_INSET]);
  return G_SOURCE_CONTINUE;
}

static gboolean
can_animate (PrielKeyboardInset *self,
             guint               duration)
{
  gboolean enabled = TRUE;

  if (duration == 0 || !self->bar || !gtk_widget_get_mapped (GTK_WIDGET (self->bar)))
    return FALSE;

  g_object_get (gtk_settings_get_for_display (gtk_widget_get_display (GTK_WIDGET (self->bar))),
                "gtk-enable-animations", &enabled, NULL);
  return enabled;
}

static void
begin_animation (PrielKeyboardInset *self,
                 guint               to,
                 gint64              start,
                 guint               duration,
                 const double        curve[4])
{
  double   from = self->inset;
  int      low;
  gboolean was_animating = self->animating;

  if (!can_animate (self, duration) || from == (double) to) {
    settle (self, to);
    return;
  }

  stop_tick (self);

  if (self->vadjustment && self->scroll_content) {
    double upper = gtk_adjustment_get_upper (self->vadjustment);
    double page = gtk_adjustment_get_page_size (self->vadjustment);
    double value = gtk_adjustment_get_value (self->vadjustment);

    if (!was_animating)
      self->anchored = upper - page > 0.5 && upper - page - value <= ANCHOR_TOLERANCE;
    self->v_start = value;
  } else {
    self->anchored = FALSE;
  }

  self->animating = TRUE;
  self->from = from;
  self->target = to;
  self->start = start;
  self->duration = duration;
  for (int i = 0; i < 4; i++)
    self->curve[i] = curve[i];
  self->skip_value = TRUE;

  /* One relayout, now: the bottom margin of the content is the lower end of the movement, the
   * bar is translated up from there, and the scroll content gets as much room as the movement
   * covers, so the scroller can follow it. Nothing visible changes at this point. */
  low = (int) floor (MIN (from, (double) to));
  self->layout_margin = low;
  set_margin (self->content, &self->content_base, &self->content_base_valid, low);
  set_margin (self->scroll_content, &self->spacer_base, &self->spacer_base_valid,
              self->anchored ? (int) ceil (fabs ((double) to - from)) : 0);
  set_translation (self, from - low);

  set_weak ((gpointer *) &self->tick_widget, self->bar);
  self->tick_id = gtk_widget_add_tick_callback (GTK_WIDGET (self->bar), tick_cb, self, NULL);

  if (!was_animating)
    g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ANIMATING]);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_TARGET_INSET]);
}

/**
 * priel_keyboard_inset_simulate:
 * @self: a helper
 * @to: the keyboard's height to move to, in logical pixels
 * @duration_ms: how long the animation takes
 *
 * Runs the animation a shell would send, from the current inset to @to, with the CSS `ease`
 * curve, starting now.
 *
 * It is for a demo or a test on a system where no shell publishes a keyboard. It does not
 * talk to the shell.
 */
void
priel_keyboard_inset_simulate (PrielKeyboardInset *self,
                               guint               to,
                               guint               duration_ms)
{
  static const double ease[4] = { 0.25, 0.1, 0.25, 1.0 };

  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));

  begin_animation (self, to, g_get_monotonic_time (), duration_ms, ease);
}

static const char *
resolve_app_id (PrielKeyboardInset *self)
{
  GtkApplication *app;

  if (self->app_id)
    return self->app_id;

  app = self->window ? gtk_window_get_application (self->window) : NULL;
  if (app && g_application_get_application_id (G_APPLICATION (app)))
    return g_application_get_application_id (G_APPLICATION (app));

  return g_get_prgname ();
}

/* Fire and forget: a service that went away between two calls is the same as no service. */
static void
call_register (PrielKeyboardInset *self,
               const char         *method,
               const char         *app_id)
{
  g_dbus_connection_call (self->connection, BUS_NAME, OBJECT_PATH, INTERFACE, method,
                          g_variant_new ("(s)", app_id), NULL,
                          G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, NULL, NULL, NULL);
}

static void
sync_registration (PrielKeyboardInset *self)
{
  const char *id;

  if (!self->available || !self->connection)
    return;

  id = resolve_app_id (self);
  if (g_strcmp0 (id, self->registered_id) == 0)
    return;

  if (self->registered_id) {
    call_register (self, "Unregister", self->registered_id);
    g_clear_pointer (&self->registered_id, g_free);
  }
  if (id) {
    call_register (self, "Register", id);
    self->registered_id = g_strdup (id);
  }
}

static void
height_changed (PrielKeyboardInset *self,
                guint               height)
{
  /* An Animation signal comes first and carries the target. A height alone is a jump. */
  if (!self->animating && self->target != height)
    settle (self, height);
}

static void
animation_cb (GDBusConnection *connection G_GNUC_UNUSED,
              const char *sender          G_GNUC_UNUSED,
              const char *path            G_GNUC_UNUSED,
              const char *interface       G_GNUC_UNUSED,
              const char *signal          G_GNUC_UNUSED,
              GVariant                   *parameters,
              gpointer                    data)
{
  PrielKeyboardInset *self = data;
  guint               from, to, duration;
  gint64              start;
  double              curve[4];

  if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(uuxu(dddd))")))
    return;

  g_variant_get (parameters, "(uuxu(dddd))", &from, &to, &start, &duration,
                 &curve[0], &curve[1], &curve[2], &curve[3]);
  begin_animation (self, to, start, duration, curve);
}

static void
properties_cb (GDBusConnection *connection G_GNUC_UNUSED,
               const char *sender          G_GNUC_UNUSED,
               const char *path            G_GNUC_UNUSED,
               const char *interface       G_GNUC_UNUSED,
               const char *signal          G_GNUC_UNUSED,
               GVariant                   *parameters,
               gpointer                    data)
{
  PrielKeyboardInset *self = data;
  const char         *iface;
  GVariant           *changed = NULL;
  GVariant           *height;

  if (!g_variant_is_of_type (parameters, G_VARIANT_TYPE ("(sa{sv}as)")))
    return;

  g_variant_get (parameters, "(&s@a{sv}as)", &iface, &changed, NULL);
  if (g_strcmp0 (iface, INTERFACE) == 0 && (height = g_variant_lookup_value (changed, "Height", G_VARIANT_TYPE_UINT32))) {
    height_changed (self, g_variant_get_uint32 (height));
    g_variant_unref (height);
  }
  g_variant_unref (changed);
}

static void
height_read_cb (GObject      *source,
                GAsyncResult *result,
                gpointer      data)
{
  PrielKeyboardInset *self;
  GVariant           *reply, *value = NULL;
  GError             *error = NULL;

  reply = g_dbus_connection_call_finish (G_DBUS_CONNECTION (source), result, &error);
  if (!reply) {
    if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
      g_debug ("PrielKeyboardInset: cannot read Height: %s", error->message);
    g_clear_error (&error);
    return;
  }

  self = data;
  g_variant_get (reply, "(v)", &value);
  if (g_variant_is_of_type (value, G_VARIANT_TYPE_UINT32))
    height_changed (self, g_variant_get_uint32 (value));
  g_variant_unref (value);
  g_variant_unref (reply);
}

static void
name_appeared_cb (GDBusConnection *connection G_GNUC_UNUSED,
                  const char *name            G_GNUC_UNUSED,
                  const char *owner           G_GNUC_UNUSED,
                  gpointer                    data)
{
  PrielKeyboardInset *self = data;

  self->available = TRUE;
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_AVAILABLE]);

  sync_registration (self);
  g_dbus_connection_call (self->connection, BUS_NAME, OBJECT_PATH, "org.freedesktop.DBus.Properties", "Get",
                          g_variant_new ("(ss)", INTERFACE, "Height"), G_VARIANT_TYPE ("(v)"),
                          G_DBUS_CALL_FLAGS_NO_AUTO_START, -1, self->cancellable, height_read_cb, self);
}

/* The name is also reported as vanished when the watch starts and there never was a service. */
static void
name_vanished_cb (GDBusConnection *connection G_GNUC_UNUSED,
                  const char *name            G_GNUC_UNUSED,
                  gpointer                    data)
{
  PrielKeyboardInset *self = data;

  if (!self->available)
    return;

  self->available = FALSE;
  g_clear_pointer (&self->registered_id, g_free);
  settle (self, 0);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_AVAILABLE]);
}

static void
bus_cb (GObject *source G_GNUC_UNUSED,
        GAsyncResult   *result,
        gpointer        data)
{
  PrielKeyboardInset *self;
  GDBusConnection    *connection;
  GError             *error = NULL;

  connection = g_bus_get_finish (result, &error);
  if (!connection) {
    /* No session bus is the same as no service. A cancelled call must not touch the helper. */
    if (!g_error_matches (error, G_IO_ERROR, G_IO_ERROR_CANCELLED))
      g_debug ("PrielKeyboardInset: no session bus: %s", error->message);
    g_clear_error (&error);
    return;
  }

  self = data;
  self->connection = connection;
  self->animation_sub = g_dbus_connection_signal_subscribe (connection, BUS_NAME, INTERFACE, "Animation", OBJECT_PATH, NULL,
                                                            G_DBUS_SIGNAL_FLAGS_NONE, animation_cb, self, NULL);
  self->properties_sub = g_dbus_connection_signal_subscribe (connection, BUS_NAME, "org.freedesktop.DBus.Properties", "PropertiesChanged", OBJECT_PATH, INTERFACE,
                                                             G_DBUS_SIGNAL_FLAGS_NONE, properties_cb, self, NULL);
  self->watch_id = g_bus_watch_name_on_connection (connection, BUS_NAME, G_BUS_NAME_WATCHER_FLAGS_NONE,
                                                   name_appeared_cb, name_vanished_cb, self, NULL);
}

static void
application_changed_cb (GObject *window   G_GNUC_UNUSED,
                        GParamSpec *pspec G_GNUC_UNUSED,
                        gpointer          data)
{
  sync_registration (data);
}

static void
priel_keyboard_inset_constructed (GObject *object)
{
  PrielKeyboardInset *self = PRIEL_KEYBOARD_INSET (object);

  G_OBJECT_CLASS (priel_keyboard_inset_parent_class)->constructed (object);

  /* Windows and macOS have no session bus a shell publishes on. */
#if !defined(G_OS_WIN32) && !defined(__APPLE__)
  self->cancellable = g_cancellable_new ();
  g_bus_get (G_BUS_TYPE_SESSION, self->cancellable, bus_cb, self);
#endif
}

static void
priel_keyboard_inset_dispose (GObject *object)
{
  PrielKeyboardInset *self = PRIEL_KEYBOARD_INSET (object);

  if (self->cancellable) {
    g_cancellable_cancel (self->cancellable);
    g_clear_object (&self->cancellable);
  }
  if (self->connection) {
    if (self->registered_id)
      call_register (self, "Unregister", self->registered_id);
    if (self->watch_id)
      g_bus_unwatch_name (self->watch_id);
    if (self->animation_sub)
      g_dbus_connection_signal_unsubscribe (self->connection, self->animation_sub);
    if (self->properties_sub)
      g_dbus_connection_signal_unsubscribe (self->connection, self->properties_sub);
    self->watch_id = self->animation_sub = self->properties_sub = 0;
    g_clear_object (&self->connection);
  }
  g_clear_pointer (&self->registered_id, g_free);

  stop_tick (self);
  set_translation (self, 0.0);
  set_margin (self->content, &self->content_base, &self->content_base_valid, 0);
  set_margin (self->scroll_content, &self->spacer_base, &self->spacer_base_valid, 0);

  priel_keyboard_inset_set_window (self, NULL);
  set_weak ((gpointer *) &self->bar, NULL);
  set_weak ((gpointer *) &self->content, NULL);
  set_weak ((gpointer *) &self->scroll_content, NULL);
  set_weak ((gpointer *) &self->vadjustment, NULL);

  G_OBJECT_CLASS (priel_keyboard_inset_parent_class)->dispose (object);
}

static void
priel_keyboard_inset_finalize (GObject *object)
{
  g_free (PRIEL_KEYBOARD_INSET (object)->app_id);

  G_OBJECT_CLASS (priel_keyboard_inset_parent_class)->finalize (object);
}

static void
priel_keyboard_inset_get_property (GObject    *object,
                                   guint       prop_id,
                                   GValue     *value,
                                   GParamSpec *pspec)
{
  PrielKeyboardInset *self = PRIEL_KEYBOARD_INSET (object);

  switch (prop_id) {
  case PROP_WINDOW:
    g_value_set_object (value, self->window);
    break;
  case PROP_APP_ID:
    g_value_set_string (value, self->app_id);
    break;
  case PROP_BAR:
    g_value_set_object (value, self->bar);
    break;
  case PROP_CONTENT:
    g_value_set_object (value, self->content);
    break;
  case PROP_SCROLL_CONTENT:
    g_value_set_object (value, self->scroll_content);
    break;
  case PROP_VADJUSTMENT:
    g_value_set_object (value, self->vadjustment);
    break;
  case PROP_INSET:
    g_value_set_double (value, self->inset);
    break;
  case PROP_TARGET_INSET:
    g_value_set_uint (value, self->target);
    break;
  case PROP_ANIMATING:
    g_value_set_boolean (value, self->animating);
    break;
  case PROP_AVAILABLE:
    g_value_set_boolean (value, self->available);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_keyboard_inset_set_property (GObject      *object,
                                   guint         prop_id,
                                   const GValue *value,
                                   GParamSpec   *pspec)
{
  PrielKeyboardInset *self = PRIEL_KEYBOARD_INSET (object);

  switch (prop_id) {
  case PROP_WINDOW:
    priel_keyboard_inset_set_window (self, g_value_get_object (value));
    break;
  case PROP_APP_ID:
    priel_keyboard_inset_set_app_id (self, g_value_get_string (value));
    break;
  case PROP_BAR:
    priel_keyboard_inset_set_bar (self, g_value_get_object (value));
    break;
  case PROP_CONTENT:
    priel_keyboard_inset_set_content (self, g_value_get_object (value));
    break;
  case PROP_SCROLL_CONTENT:
    priel_keyboard_inset_set_scroll_content (self, g_value_get_object (value));
    break;
  case PROP_VADJUSTMENT:
    priel_keyboard_inset_set_vadjustment (self, g_value_get_object (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_keyboard_inset_class_init (PrielKeyboardInsetClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->constructed = priel_keyboard_inset_constructed;
  object_class->dispose = priel_keyboard_inset_dispose;
  object_class->finalize = priel_keyboard_inset_finalize;
  object_class->get_property = priel_keyboard_inset_get_property;
  object_class->set_property = priel_keyboard_inset_set_property;

  /**
   * PrielKeyboardInset:window:
   *
   * The window the helper serves. It names the application that is registered with the shell.
   */
  props[PROP_WINDOW] = g_param_spec_object ("window", NULL, NULL, GTK_TYPE_WINDOW, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:app-id:
   *
   * The application id to register with the shell, which is the Wayland `app_id` of the
   * window. When it is unset, the id of the window's [class@Gtk.Application] is used, or the
   * program name.
   */
  props[PROP_APP_ID] = g_param_spec_string ("app-id", NULL, NULL, NULL, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:bar:
   *
   * The bin around the bottom bar, which is translated while the keyboard moves.
   */
  props[PROP_BAR] = g_param_spec_object ("bar", NULL, NULL, PRIEL_TYPE_KEYBOARD_INSET_BIN, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:content:
   *
   * The widget around the scroller and the bar. Its bottom margin is raised by the keyboard's
   * height.
   */
  props[PROP_CONTENT] = g_param_spec_object ("content", NULL, NULL, GTK_TYPE_WIDGET, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:scroll-content:
   *
   * The child of the scroller, whose bottom margin gives the scroller room to follow the
   * keyboard while it moves.
   */
  props[PROP_SCROLL_CONTENT] = g_param_spec_object ("scroll-content", NULL, NULL, GTK_TYPE_WIDGET, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:vadjustment:
   *
   * The vertical adjustment of the scroller. A scroller at its end stays at its end.
   */
  props[PROP_VADJUSTMENT] = g_param_spec_object ("vadjustment", NULL, NULL, GTK_TYPE_ADJUSTMENT, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:inset:
   *
   * How far the keyboard covers the window right now, in logical pixels. It follows the
   * animation frame by frame.
   */
  props[PROP_INSET] = g_param_spec_double ("inset", NULL, NULL, 0.0, G_MAXDOUBLE, 0.0, G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:target-inset:
   *
   * Where the keyboard is, or where the running animation ends, in logical pixels.
   */
  props[PROP_TARGET_INSET] = g_param_spec_uint ("target-inset", NULL, NULL, 0, G_MAXUINT, 0, G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:animating:
   *
   * Whether a show or hide animation is running.
   */
  props[PROP_ANIMATING] = g_param_spec_boolean ("animating", NULL, NULL, FALSE, G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInset:available:
   *
   * Whether a shell publishes the keyboard on the session bus. It is `FALSE` where nothing
   * does, and then the helper does nothing.
   */
  props[PROP_AVAILABLE] = g_param_spec_boolean ("available", NULL, NULL, FALSE, G_PARAM_READABLE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
priel_keyboard_inset_init (PrielKeyboardInset *self G_GNUC_UNUSED)
{
}

/**
 * priel_keyboard_inset_new:
 * @window: (nullable): the window to serve
 *
 * Creates a helper and starts looking for the shell's service.
 *
 * Returns: (transfer full): the new helper
 */
PrielKeyboardInset *
priel_keyboard_inset_new (GtkWindow *window)
{
  return g_object_new (PRIEL_TYPE_KEYBOARD_INSET, "window", window, NULL);
}

/**
 * priel_keyboard_inset_get_window:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the window
 */
GtkWindow *
priel_keyboard_inset_get_window (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->window;
}

/**
 * priel_keyboard_inset_set_window:
 * @self: a helper
 * @window: (nullable): the window to serve
 *
 * Sets the window, which names the application that is registered with the shell.
 */
void
priel_keyboard_inset_set_window (PrielKeyboardInset *self,
                                 GtkWindow          *window)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));
  g_return_if_fail (window == NULL || GTK_IS_WINDOW (window));

  if (self->window == window)
    return;

  if (self->window && self->window_handler)
    g_signal_handler_disconnect (self->window, self->window_handler);
  self->window_handler = 0;
  set_weak ((gpointer *) &self->window, window);
  if (window)
    self->window_handler = g_signal_connect (window, "notify::application", G_CALLBACK (application_changed_cb), self);

  sync_registration (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_WINDOW]);
}

/**
 * priel_keyboard_inset_get_app_id:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the application id set with
 *   [method@Priel.KeyboardInset.set_app_id]
 */
const char *
priel_keyboard_inset_get_app_id (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->app_id;
}

/**
 * priel_keyboard_inset_set_app_id:
 * @self: a helper
 * @app_id: (nullable): the application id to register
 *
 * Sets the application id the shell is told handles the keyboard itself.
 */
void
priel_keyboard_inset_set_app_id (PrielKeyboardInset *self,
                                 const char         *app_id)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));

  if (g_strcmp0 (self->app_id, app_id) == 0)
    return;

  g_free (self->app_id);
  self->app_id = g_strdup (app_id);
  sync_registration (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_APP_ID]);
}

/**
 * priel_keyboard_inset_get_bar:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the bin that is translated
 */
PrielKeyboardInsetBin *
priel_keyboard_inset_get_bar (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->bar;
}

/**
 * priel_keyboard_inset_set_bar:
 * @self: a helper
 * @bar: (nullable): the bin around the bottom bar
 *
 * Sets the bin that is translated while the keyboard moves.
 */
void
priel_keyboard_inset_set_bar (PrielKeyboardInset    *self,
                              PrielKeyboardInsetBin *bar)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));
  g_return_if_fail (bar == NULL || PRIEL_IS_KEYBOARD_INSET_BIN (bar));

  if (self->bar == bar)
    return;

  stop_tick (self);
  set_translation (self, 0.0);
  set_weak ((gpointer *) &self->bar, bar);
  if (self->animating)
    settle (self, self->target);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_BAR]);
}

/**
 * priel_keyboard_inset_get_content:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the widget whose bottom margin follows the keyboard
 */
GtkWidget *
priel_keyboard_inset_get_content (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->content;
}

/**
 * priel_keyboard_inset_set_content:
 * @self: a helper
 * @content: (nullable): the widget around the scroller and the bar
 *
 * Sets the widget whose bottom margin is raised by the keyboard's height.
 */
void
priel_keyboard_inset_set_content (PrielKeyboardInset *self,
                                  GtkWidget          *content)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));
  g_return_if_fail (content == NULL || GTK_IS_WIDGET (content));

  if (self->content == content)
    return;

  set_margin (self->content, &self->content_base, &self->content_base_valid, 0);
  set_weak ((gpointer *) &self->content, content);
  if (self->target)
    set_margin (self->content, &self->content_base, &self->content_base_valid, (int) self->target);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CONTENT]);
}

/**
 * priel_keyboard_inset_get_scroll_content:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the child of the scroller
 */
GtkWidget *
priel_keyboard_inset_get_scroll_content (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->scroll_content;
}

/**
 * priel_keyboard_inset_set_scroll_content:
 * @self: a helper
 * @scroll_content: (nullable): the child of the scroller
 *
 * Sets the child of the scroller, which is given room while the keyboard moves.
 */
void
priel_keyboard_inset_set_scroll_content (PrielKeyboardInset *self,
                                         GtkWidget          *scroll_content)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));
  g_return_if_fail (scroll_content == NULL || GTK_IS_WIDGET (scroll_content));

  if (self->scroll_content == scroll_content)
    return;

  set_margin (self->scroll_content, &self->spacer_base, &self->spacer_base_valid, 0);
  set_weak ((gpointer *) &self->scroll_content, scroll_content);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SCROLL_CONTENT]);
}

/**
 * priel_keyboard_inset_get_vadjustment:
 * @self: a helper
 *
 * Returns: (transfer none) (nullable): the scroller's vertical adjustment
 */
GtkAdjustment *
priel_keyboard_inset_get_vadjustment (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), NULL);

  return self->vadjustment;
}

/**
 * priel_keyboard_inset_set_vadjustment:
 * @self: a helper
 * @vadjustment: (nullable): the scroller's vertical adjustment
 *
 * Sets the adjustment of the scroller that is kept at its end.
 */
void
priel_keyboard_inset_set_vadjustment (PrielKeyboardInset *self,
                                      GtkAdjustment      *vadjustment)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET (self));
  g_return_if_fail (vadjustment == NULL || GTK_IS_ADJUSTMENT (vadjustment));

  if (self->vadjustment == vadjustment)
    return;

  set_weak ((gpointer *) &self->vadjustment, vadjustment);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_VADJUSTMENT]);
}

/**
 * priel_keyboard_inset_get_inset:
 * @self: a helper
 *
 * Returns: how far the keyboard covers the window right now, in logical pixels
 */
double
priel_keyboard_inset_get_inset (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), 0.0);

  return self->inset;
}

/**
 * priel_keyboard_inset_get_target_inset:
 * @self: a helper
 *
 * Returns: where the keyboard is, or where the running animation ends, in logical pixels
 */
guint
priel_keyboard_inset_get_target_inset (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), 0);

  return self->target;
}

/**
 * priel_keyboard_inset_get_animating:
 * @self: a helper
 *
 * Returns: whether a show or hide animation is running
 */
gboolean
priel_keyboard_inset_get_animating (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), FALSE);

  return self->animating;
}

/**
 * priel_keyboard_inset_get_available:
 * @self: a helper
 *
 * Returns: whether a shell publishes the keyboard on the session bus
 */
gboolean
priel_keyboard_inset_get_available (PrielKeyboardInset *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET (self), FALSE);

  return self->available;
}
