/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-text-guard-private.h"

struct _EbbTextGuard
{
  GtkLabel           *label;
  GtkWidget          *host; /* the label's parent, which carries the capture controller */
  GtkEventController *legacy;
  guint               touches; /* fingers down while the label is suspended */
  gboolean            had_focus;
  gboolean            had_selection;
  int                 start, end;
};

static void
suspend (EbbTextGuard *self)
{
  self->had_focus = gtk_widget_has_focus (GTK_WIDGET (self->label));
  self->had_selection = gtk_label_get_selection_bounds (self->label, &self->start, &self->end);
  if (!self->had_selection)
    self->start = self->end = 0;
  /* Public API only: with `selectable` off the label drops its click, drag, motion and focus
   * controllers, so nothing claims the press. The capture phase runs before the label's bubble
   * phase, which is the one ordering GTK documents. */
  gtk_label_set_selectable (self->label, FALSE);
}

static void
resume (EbbTextGuard *self)
{
  gtk_label_set_selectable (self->label, TRUE);
  if (self->had_focus)
    gtk_widget_grab_focus (GTK_WIDGET (self->label));
  if (self->had_selection || self->had_focus)
    gtk_label_select_region (self->label, self->start, self->end);
}

gboolean
ebb_text_guard_is_touching (EbbTextGuard *self)
{
  return self->touches > 0;
}

void
ebb_text_guard_feed_begin (EbbTextGuard *self)
{
  if (self->touches == 0) {
    if (!gtk_label_get_selectable (self->label))
      return;
    suspend (self);
  }
  self->touches++;
}

void
ebb_text_guard_feed_end (EbbTextGuard *self)
{
  if (self->touches == 0)
    return;
  if (--self->touches == 0)
    resume (self);
}

/* A grab (the context menu's popover) can take a sequence's end away from the host. Whatever
 * the guard still counts is then stale: the first finger of a new gesture, or a menu action, ends
 * it. */
static void
release_stale (EbbTextGuard *self)
{
  if (self->touches > 0) {
    self->touches = 0;
    resume (self);
  }
}

static gboolean
hits_label (EbbTextGuard *self,
            GdkEvent     *event)
{
  GtkNative       *native = gtk_widget_get_native (self->host);
  double           x, y, sx, sy;
  graphene_point_t in, out;

  if (!native || !gdk_event_get_position (event, &x, &y))
    return FALSE;
  gtk_native_get_surface_transform (native, &sx, &sy);
  in = GRAPHENE_POINT_INIT ((float) (x - sx), (float) (y - sy));
  if (!gtk_widget_compute_point (GTK_WIDGET (native), self->host, &in, &out))
    return FALSE;
  return gtk_widget_pick (self->host, out.x, out.y, GTK_PICK_DEFAULT) == GTK_WIDGET (self->label);
}

static gboolean
legacy_event_cb (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
                 GdkEvent                            *event,
                 EbbTextGuard                        *self)
{
  switch (gdk_event_get_event_type (event)) {
  case GDK_TOUCH_BEGIN:
    if (gdk_touch_event_get_emulating_pointer (event))
      release_stale (self);
    if (hits_label (self, event))
      ebb_text_guard_feed_begin (self);
    break;
  case GDK_TOUCH_END:
  case GDK_TOUCH_CANCEL:
    ebb_text_guard_feed_end (self);
    break;
  default:
    break;
  }

  /* Never consumes: the arbitration map decides who gets the sequence. */
  return GDK_EVENT_PROPAGATE;
}

static void
detach (EbbTextGuard *self)
{
  if (self->host && self->legacy)
    gtk_widget_remove_controller (self->host, self->legacy);
  self->host = NULL;
  self->legacy = NULL;
}

static void
attach (EbbTextGuard *self)
{
  GtkWidget *parent = self->label ? gtk_widget_get_parent (GTK_WIDGET (self->label)) : NULL;

  if (parent == self->host)
    return;
  detach (self);
  if (!parent)
    return;
  /* The capture phase of an ancestor runs before the label's own controllers are asked, so the
   * label can change under its own dispatch no longer: that is the ordering GTK documents. */
  self->host = parent;
  self->legacy = gtk_event_controller_legacy_new ();
  gtk_event_controller_set_propagation_phase (self->legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (self->legacy, "event", G_CALLBACK (legacy_event_cb), self);
  gtk_widget_add_controller (parent, self->legacy);
}

static void
parent_notify_cb (GObject *object   G_GNUC_UNUSED,
                  GParamSpec *pspec G_GNUC_UNUSED,
                  EbbTextGuard     *self)
{
  attach (self);
}

static void
label_gone_cb (gpointer                      data,
               GObject *where_the_object_was G_GNUC_UNUSED)
{
  EbbTextGuard *self = data;

  self->label = NULL;
  self->host = NULL;
  self->legacy = NULL;
}

EbbTextGuard *
ebb_text_guard_new (GtkLabel *label)
{
  EbbTextGuard *self;

  g_return_val_if_fail (GTK_IS_LABEL (label), NULL);

  self = g_new0 (EbbTextGuard, 1);
  self->label = label;
  g_object_weak_ref (G_OBJECT (label), label_gone_cb, self);
  g_signal_connect (label, "notify::parent", G_CALLBACK (parent_notify_cb), self);
  attach (self);

  return self;
}

void
ebb_text_guard_free (EbbTextGuard *self)
{
  if (!self)
    return;

  if (self->label) {
    g_object_weak_unref (G_OBJECT (self->label), label_gone_cb, self);
    g_signal_handlers_disconnect_by_func (self->label, parent_notify_cb, self);
    if (self->touches > 0) {
      self->touches = 0;
      resume (self);
    }
    detach (self);
  }
  g_free (self);
}

void
ebb_text_guard_select_all (EbbTextGuard *self)
{
  if (self->label) {
    release_stale (self);
    gtk_widget_activate_action (GTK_WIDGET (self->label), "selection.select-all", NULL);
  }
}

void
ebb_text_guard_copy (EbbTextGuard *self)
{
  if (self->label) {
    release_stale (self);
    gtk_widget_activate_action (GTK_WIDGET (self->label), "clipboard.copy", NULL);
  }
}
