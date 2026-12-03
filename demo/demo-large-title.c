/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-large-title.h"

#include <priel.h>

#include "ebb-preset.h"
#include "priel-adwaita-preset.h"
#include "priel-scroll-view-private.h"

struct _DemoLargeTitle
{
  GtkWidget     *bar_title;
  GtkWidget     *label;
  GtkWidget     *scroller;
  GtkAdjustment *adjustment;
  GdkFrameClock *clock;
  gboolean       enabled;
  double         progress;
  double         fade_px;
  guint          top_id;
};

static gboolean
reduced_motion (GtkWidget *widget)
{
  int value = 0;

  g_object_get (gtk_widget_get_settings (widget), "gtk-interface-reduced-motion", &value, NULL);
  return value == GTK_REDUCED_MOTION_REDUCE;
}

static void
update (DemoLargeTitle *self)
{
  double progress = 1;

  if (self->enabled && self->label && self->scroller) {
    graphene_rect_t bounds;

    progress = 0;
    if (gtk_widget_compute_bounds (self->label, self->scroller, &bounds)) {
      double bottom = bounds.origin.y + bounds.size.height;

      if (reduced_motion (self->bar_title))
        progress = bottom <= 0 ? 1 : 0;
      else
        progress = CLAMP (1 - bottom / self->fade_px, 0, 1);
    }
  }

  self->progress = progress;
  gtk_widget_set_opacity (self->bar_title, progress);
}

/* After the layout of the frame, so the label is where this frame puts it and not where the last one
 * did: the scroll position and the list's layout of it arrive in the same frame. */
static void
layout_cb (GdkFrameClock *clock G_GNUC_UNUSED,
           DemoLargeTitle      *self)
{
  update (self);
}

static void
clock_disconnect (DemoLargeTitle *self)
{
  if (self->clock) {
    g_signal_handlers_disconnect_by_data (self->clock, self);
    self->clock = NULL;
  }
}

static void
clock_connect (DemoLargeTitle *self)
{
  clock_disconnect (self);
  self->clock = gtk_widget_get_frame_clock (self->bar_title);
  if (self->clock)
    g_signal_connect_after (self->clock, "layout", G_CALLBACK (layout_cb), self);
}

static void
realize_cb (GtkWidget *widget G_GNUC_UNUSED,
            DemoLargeTitle   *self)
{
  clock_connect (self);
  update (self);
}

static void
unrealize_cb (GtkWidget *widget G_GNUC_UNUSED,
              DemoLargeTitle   *self)
{
  clock_disconnect (self);
}

static void
adjustment_cb (GtkAdjustment *adjustment G_GNUC_UNUSED,
               DemoLargeTitle           *self)
{
  if (self->scroller)
    gtk_widget_queue_allocate (self->scroller);
}

static void
adjustment_set (DemoLargeTitle *self,
                GtkAdjustment  *adjustment)
{
  if (self->adjustment) {
    g_signal_handlers_disconnect_by_data (self->adjustment, self);
    g_object_remove_weak_pointer (G_OBJECT (self->adjustment), (gpointer *) &self->adjustment);
  }
  self->adjustment = adjustment;
  if (adjustment) {
    g_object_add_weak_pointer (G_OBJECT (adjustment), (gpointer *) &self->adjustment);
    g_signal_connect (adjustment, "value-changed", G_CALLBACK (adjustment_cb), self);
    g_signal_connect (adjustment, "changed", G_CALLBACK (adjustment_cb), self);
  }
}

static void
large_title_free (gpointer data)
{
  DemoLargeTitle *self = data;

  g_clear_handle_id (&self->top_id, g_source_remove);
  clock_disconnect (self);
  adjustment_set (self, NULL);
  demo_large_title_set_label (self, NULL);
  demo_large_title_set_scroller (self, NULL);
  g_free (self);
}

static void
header_tapped_cb (GtkGestureClick *gesture G_GNUC_UNUSED,
                  int n_press              G_GNUC_UNUSED,
                  double x                 G_GNUC_UNUSED,
                  double y                 G_GNUC_UNUSED,
                  DemoLargeTitle          *self)
{
  demo_large_title_scroll_to_top (self);
}

void
demo_large_title_attach_header (DemoLargeTitle *self,
                                GtkWidget      *header)
{
  GtkGesture *click = gtk_gesture_click_new ();

  /* A button takes its press in the target phase and claims it, so this only sees what is empty. */
  gtk_gesture_single_set_touch_only (GTK_GESTURE_SINGLE (click), TRUE);
  g_signal_connect (click, "released", G_CALLBACK (header_tapped_cb), self);
  gtk_widget_add_controller (header, GTK_EVENT_CONTROLLER (click));
}

void
demo_large_title_scroll_to_top (DemoLargeTitle *self)
{
  if (self->scroller)
    priel_scroll_view_scroll_to (PRIEL_SCROLL_VIEW (self->scroller), GTK_ORIENTATION_VERTICAL, 0);
}

static gboolean
top_idle_cb (gpointer data)
{
  DemoLargeTitle *self = data;

  self->top_id = 0;
  demo_large_title_scroll_to_top (self);

  return G_SOURCE_REMOVE;
}

static gboolean
list_key_cb (GtkEventControllerKey *controller G_GNUC_UNUSED,
             guint                             keyval,
             guint keycode                     G_GNUC_UNUSED,
             GdkModifierType                   state,
             DemoLargeTitle                   *self)
{
  /* Seen first and let through: the list does what it does, then the idle takes it to the top. */
  if (keyval == GDK_KEY_Home && !(state & GDK_SHIFT_MASK))
    if (!self->top_id)
      self->top_id = g_idle_add_full (G_PRIORITY_DEFAULT_IDLE + 10, top_idle_cb, self, NULL);

  return GDK_EVENT_PROPAGATE;
}

void
demo_large_title_attach_list (DemoLargeTitle *self,
                              GtkWidget      *list)
{
  GtkEventController *keys = gtk_event_controller_key_new ();

  gtk_event_controller_set_propagation_phase (keys, GTK_PHASE_CAPTURE);
  g_signal_connect (keys, "key-pressed", G_CALLBACK (list_key_cb), self);
  gtk_widget_add_controller (list, keys);
}

GtkWidget *
demo_large_title_label_new (const char *text)
{
  GtkWidget *label = gtk_label_new (text);

  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_label_set_wrap (GTK_LABEL (label), TRUE);
  gtk_widget_add_css_class (label, "title-1");
  gtk_widget_set_margin_start (label, 12);
  gtk_widget_set_margin_end (label, 12);
  gtk_widget_set_margin_top (label, 12);
  gtk_widget_set_margin_bottom (label, 6);

  return label;
}

/* A header is a heading, and the first one of the list also carries the page's large title. The
 * copy that the pinned header shows at the top leaves the large title out: it is only the heading. */
GtkWidget *
demo_large_title_header_new (const char *text,
                             GtkWidget  *heading)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget *large = demo_large_title_label_new (text);

  gtk_widget_set_visible (large, FALSE);
  gtk_box_append (GTK_BOX (box), large);
  gtk_box_append (GTK_BOX (box), heading);
  g_object_set_data (G_OBJECT (box), "large", large);
  g_object_set_data (G_OBJECT (box), "heading", heading);

  return box;
}

void
demo_large_title_header_bind (DemoLargeTitle *self,
                              GtkListHeader  *header)
{
  GtkWidget *box = gtk_list_header_get_child (header);
  GtkWidget *large = g_object_get_data (G_OBJECT (box), "large");
  GtkWidget *list = gtk_widget_get_ancestor (box, GTK_TYPE_LIST_VIEW);
  gboolean   first = gtk_list_header_get_start (header) == 0 && list && !gtk_widget_has_css_class (list, "pinned");

  gtk_widget_set_visible (large, first);
  if (first && self)
    demo_large_title_set_label (self, large);
}

void
demo_large_title_header_unbind (DemoLargeTitle *self,
                                GtkListHeader  *header)
{
  GtkWidget *large = g_object_get_data (G_OBJECT (gtk_list_header_get_child (header)), "large");

  if (self && self->label == large)
    demo_large_title_set_label (self, NULL);
}

DemoLargeTitle *
demo_large_title_new (GtkWidget *bar_title)
{
  DemoLargeTitle *self = g_new0 (DemoLargeTitle, 1);
  EbbScrollPreset preset;

  priel_adwaita_scroll_preset (&preset);
  self->bar_title = bar_title;
  self->enabled = TRUE;
  self->fade_px = preset.large_title_fade_px;
  g_object_set_data_full (G_OBJECT (bar_title), "demo-large-title", self, large_title_free);
  g_signal_connect (bar_title, "realize", G_CALLBACK (realize_cb), self);
  g_signal_connect (bar_title, "unrealize", G_CALLBACK (unrealize_cb), self);
  if (gtk_widget_get_realized (bar_title))
    clock_connect (self);
  update (self);

  return self;
}

void
demo_large_title_set_label (DemoLargeTitle *self,
                            GtkWidget      *label)
{
  if (self->label == label)
    return;
  if (self->label)
    g_object_remove_weak_pointer (G_OBJECT (self->label), (gpointer *) &self->label);
  self->label = label;
  if (label)
    g_object_add_weak_pointer (G_OBJECT (label), (gpointer *) &self->label);
  update (self);
}

GtkWidget *
demo_large_title_get_label (DemoLargeTitle *self)
{
  return self->label;
}

void
demo_large_title_set_scroller (DemoLargeTitle *self,
                               GtkWidget      *scroller)
{
  if (self->scroller)
    g_object_remove_weak_pointer (G_OBJECT (self->scroller), (gpointer *) &self->scroller);
  self->scroller = scroller;
  adjustment_set (self, scroller ? priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller)) : NULL);
  if (scroller)
    g_object_add_weak_pointer (G_OBJECT (scroller), (gpointer *) &self->scroller);
  update (self);
}

void
demo_large_title_set_enabled (DemoLargeTitle *self,
                              gboolean        enabled)
{
  self->enabled = enabled;
  update (self);
}

double
demo_large_title_get_progress (DemoLargeTitle *self)
{
  return self->progress;
}
