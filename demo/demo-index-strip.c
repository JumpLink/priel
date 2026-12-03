/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-index-strip.h"

#include <glib/gi18n.h>

#include "ebb-haptics.h"
#include "priel-adwaita-preset.h"
#include "priel-announce-private.h"

struct _DemoIndexStrip
{
  GtkWidget parent_instance;

  GPtrArray  *letters;
  GtkWidget  *bubble;
  char       *letter;
  EbbHaptics *haptics;
  guint       n_ticks;
  gboolean    touch;
  double      start_y;
};

G_DEFINE_FINAL_TYPE (DemoIndexStrip, demo_index_strip, GTK_TYPE_WIDGET)

enum {
  SIGNAL_LETTER_CHANGED,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

static gboolean
reduced_motion (GtkWidget *widget)
{
  int value = 0;

  g_object_get (gtk_widget_get_settings (widget), "gtk-interface-reduced-motion", &value, NULL);
  return value == GTK_REDUCED_MOTION_REDUCE;
}

/* A pointer has no haptic (P63, the same rule as the refresh view's): a tick is for a finger. */
static void
tick (DemoIndexStrip *self)
{
  if (!self->touch)
    return;

  self->n_ticks++;
  if (!self->haptics) {
    GApplication *app = g_application_get_default ();
    const char   *id = app ? g_application_get_application_id (app) : NULL;

    self->haptics = ebb_haptics_new (id ? id : "eu.jumplink.Priel", priel_adwaita_haptic_names (), NULL);
  }
  ebb_haptics_fire (self->haptics, EBB_HAPTIC_SELECTION);
}

const char *
demo_index_strip_get_letter_at (DemoIndexStrip *self,
                                double          y)
{
  int height = gtk_widget_get_height (GTK_WIDGET (self));
  int index;

  if (self->letters->len == 0 || height <= 0)
    return NULL;
  index = (int) floor (y / height * self->letters->len);

  return g_ptr_array_index (self->letters, CLAMP (index, 0, (int) self->letters->len - 1));
}

void
demo_index_strip_touch (DemoIndexStrip *self,
                        double          y)
{
  const char *letter = demo_index_strip_get_letter_at (self, y);

  if (!letter || g_strcmp0 (letter, self->letter) == 0)
    return;

  g_free (self->letter);
  self->letter = g_strdup (letter);
  tick (self);
  if (self->bubble) {
    gtk_label_set_text (GTK_LABEL (self->bubble), letter);
    gtk_widget_set_visible (self->bubble, TRUE);
    gtk_widget_add_css_class (self->bubble, "shown");
    if (reduced_motion (GTK_WIDGET (self)))
      gtk_widget_add_css_class (self->bubble, "still");
    else
      gtk_widget_remove_css_class (self->bubble, "still");
  }
  priel_announce (GTK_ACCESSIBLE (self), letter, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_LOW);
  g_signal_emit (self, signals[SIGNAL_LETTER_CHANGED], 0, letter);
}

void
demo_index_strip_press (DemoIndexStrip *self,
                        double          y,
                        gboolean        finger)
{
  self->start_y = y;
  self->touch = finger;
  demo_index_strip_touch (self, y);
}

void
demo_index_strip_release (DemoIndexStrip *self)
{
  g_clear_pointer (&self->letter, g_free);
  self->touch = FALSE;
  if (self->bubble)
    gtk_widget_remove_css_class (self->bubble, "shown");
}

const char *
demo_index_strip_get_letter (DemoIndexStrip *self)
{
  return self->letter;
}

guint
demo_index_strip_get_n_ticks (DemoIndexStrip *self)
{
  return self->n_ticks;
}

void
demo_index_strip_set_bubble (DemoIndexStrip *self,
                             GtkWidget      *bubble)
{
  self->bubble = bubble;
}

void
demo_index_strip_set_letters (DemoIndexStrip    *self,
                              const char *const *letters)
{
  GtkWidget *child;

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);
  g_ptr_array_set_size (self->letters, 0);

  for (guint i = 0; letters && letters[i]; i++) {
    GtkWidget *label = gtk_label_new (letters[i]);

    gtk_widget_add_css_class (label, "caption-heading");
    gtk_widget_add_css_class (label, "accent");
    gtk_widget_set_parent (label, GTK_WIDGET (self));
    g_ptr_array_add (self->letters, g_strdup (letters[i]));
  }
  gtk_widget_set_visible (GTK_WIDGET (self), self->letters->len > 0);
}

static void
begin_cb (GtkGestureDrag *gesture,
          double x        G_GNUC_UNUSED,
          double          y,
          DemoIndexStrip *self)
{
  GdkDevice *device = gtk_gesture_get_device (GTK_GESTURE (gesture));

  /* The strip is the finger's: the pager and the list beside it leave this touch alone. */
  gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_CLAIMED);
  demo_index_strip_press (self, y, device && gdk_device_get_source (device) == GDK_SOURCE_TOUCHSCREEN);
}

static void
update_cb (GtkGestureDrag *gesture G_GNUC_UNUSED,
           double dx               G_GNUC_UNUSED,
           double                  dy,
           DemoIndexStrip         *self)
{
  demo_index_strip_touch (self, self->start_y + dy);
}

static void
end_cb (GtkGestureDrag *gesture G_GNUC_UNUSED,
        double dx               G_GNUC_UNUSED,
        double dy               G_GNUC_UNUSED,
        DemoIndexStrip         *self)
{
  demo_index_strip_release (self);
}

static void
cancel_cb (GtkGesture *gesture        G_GNUC_UNUSED,
           GdkEventSequence *sequence G_GNUC_UNUSED,
           DemoIndexStrip            *self)
{
  demo_index_strip_release (self);
}

static void
dispose (GObject *object)
{
  DemoIndexStrip *self = DEMO_INDEX_STRIP (object);
  GtkWidget      *child;

  while ((child = gtk_widget_get_first_child (GTK_WIDGET (self))))
    gtk_widget_unparent (child);
  g_clear_pointer (&self->haptics, ebb_haptics_free);
  g_clear_pointer (&self->letter, g_free);
  g_clear_pointer (&self->letters, g_ptr_array_unref);
  self->bubble = NULL;

  G_OBJECT_CLASS (demo_index_strip_parent_class)->dispose (object);
}

static void
demo_index_strip_class_init (DemoIndexStripClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  G_OBJECT_CLASS (klass)->dispose = dispose;
  signals[SIGNAL_LETTER_CHANGED] = g_signal_new ("letter-changed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                                 0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_STRING);
  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BOX_LAYOUT);
  gtk_widget_class_set_css_name (widget_class, "index-strip");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_GROUP);
}

static void
demo_index_strip_init (DemoIndexStrip *self)
{
  GtkGesture       *drag = gtk_gesture_drag_new ();
  GtkLayoutManager *layout = gtk_widget_get_layout_manager (GTK_WIDGET (self));

  self->letters = g_ptr_array_new_with_free_func (g_free);
  gtk_orientable_set_orientation (GTK_ORIENTABLE (layout), GTK_ORIENTATION_VERTICAL);
  gtk_box_layout_set_homogeneous (GTK_BOX_LAYOUT (layout), TRUE);
  gtk_accessible_update_property (GTK_ACCESSIBLE (self), GTK_ACCESSIBLE_PROPERTY_LABEL, _ ("Index"), -1);

  g_signal_connect (drag, "drag-begin", G_CALLBACK (begin_cb), self);
  g_signal_connect (drag, "drag-update", G_CALLBACK (update_cb), self);
  g_signal_connect (drag, "drag-end", G_CALLBACK (end_cb), self);
  g_signal_connect (drag, "cancel", G_CALLBACK (cancel_cb), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (drag));
  gtk_widget_add_css_class (GTK_WIDGET (self), "index-strip");
}

GtkWidget *
demo_index_strip_new (void)
{
  return g_object_new (DEMO_TYPE_INDEX_STRIP, NULL);
}
