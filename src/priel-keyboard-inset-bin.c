/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-keyboard-inset-bin.h"

/**
 * PrielKeyboardInsetBin:
 *
 * A one-child wrapper that can hold its child above its own place without a relayout of the
 * window.
 *
 * Put the bottom bar of a window into it and give it to a [class@Priel.KeyboardInset]. While the
 * keyboard slides in or out, the helper sets [property@Priel.KeyboardInsetBin:translation] every
 * frame. The bin allocates its child with a translation of that many pixels upwards, which
 * reallocates the bin and nothing above it. Outside an animation the translation is 0 and the bin
 * is as plain as an `AdwBin`.
 *
 * The translated child draws and takes input where it is shown, outside the bin's own bounds.
 *
 * # CSS nodes
 *
 * ```
 * keyboard-inset-bin
 * ╰── <child>
 * ```
 *
 * # Accessibility
 *
 * `PrielKeyboardInsetBin` uses the `GTK_ACCESSIBLE_ROLE_GENERIC` role.
 */

struct _PrielKeyboardInsetBin
{
  GtkWidget parent_instance;

  GtkWidget *child;
  double     translation;
};

enum {
  PROP_0,
  PROP_CHILD,
  PROP_TRANSLATION,
  N_PROPS
};

static GParamSpec *props[N_PROPS];

G_DEFINE_FINAL_TYPE (PrielKeyboardInsetBin, priel_keyboard_inset_bin, GTK_TYPE_WIDGET)

static void
priel_keyboard_inset_bin_measure (GtkWidget     *widget,
                                  GtkOrientation orientation,
                                  int            for_size,
                                  int           *minimum,
                                  int           *natural,
                                  int           *minimum_baseline,
                                  int           *natural_baseline)
{
  PrielKeyboardInsetBin *self = PRIEL_KEYBOARD_INSET_BIN (widget);

  if (self->child) {
    gtk_widget_measure (self->child, orientation, for_size, minimum, natural, minimum_baseline, natural_baseline);
    return;
  }

  *minimum = 0;
  *natural = 0;
  if (minimum_baseline)
    *minimum_baseline = -1;
  if (natural_baseline)
    *natural_baseline = -1;
}

static void
priel_keyboard_inset_bin_size_allocate (GtkWidget *widget,
                                        int        width,
                                        int        height,
                                        int        baseline)
{
  PrielKeyboardInsetBin *self = PRIEL_KEYBOARD_INSET_BIN (widget);
  GskTransform          *transform = NULL;

  if (!self->child)
    return;

  if (self->translation != 0.0)
    transform = gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT (0, -self->translation));

  gtk_widget_allocate (self->child, width, height, baseline, transform);
}

static void
priel_keyboard_inset_bin_dispose (GObject *object)
{
  PrielKeyboardInsetBin *self = PRIEL_KEYBOARD_INSET_BIN (object);

  g_clear_pointer (&self->child, gtk_widget_unparent);

  G_OBJECT_CLASS (priel_keyboard_inset_bin_parent_class)->dispose (object);
}

static void
priel_keyboard_inset_bin_get_property (GObject    *object,
                                       guint       prop_id,
                                       GValue     *value,
                                       GParamSpec *pspec)
{
  PrielKeyboardInsetBin *self = PRIEL_KEYBOARD_INSET_BIN (object);

  switch (prop_id) {
  case PROP_CHILD:
    g_value_set_object (value, self->child);
    break;
  case PROP_TRANSLATION:
    g_value_set_double (value, self->translation);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_keyboard_inset_bin_set_property (GObject      *object,
                                       guint         prop_id,
                                       const GValue *value,
                                       GParamSpec   *pspec)
{
  PrielKeyboardInsetBin *self = PRIEL_KEYBOARD_INSET_BIN (object);

  switch (prop_id) {
  case PROP_CHILD:
    priel_keyboard_inset_bin_set_child (self, g_value_get_object (value));
    break;
  case PROP_TRANSLATION:
    priel_keyboard_inset_bin_set_translation (self, g_value_get_double (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_keyboard_inset_bin_class_init (PrielKeyboardInsetBinClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = priel_keyboard_inset_bin_dispose;
  object_class->get_property = priel_keyboard_inset_bin_get_property;
  object_class->set_property = priel_keyboard_inset_bin_set_property;

  widget_class->measure = priel_keyboard_inset_bin_measure;
  widget_class->size_allocate = priel_keyboard_inset_bin_size_allocate;

  /**
   * PrielKeyboardInsetBin:child:
   *
   * The child that is translated.
   */
  props[PROP_CHILD] = g_param_spec_object ("child", NULL, NULL, GTK_TYPE_WIDGET, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielKeyboardInsetBin:translation:
   *
   * How many pixels the child is held above its place. 0 is no translation.
   */
  props[PROP_TRANSLATION] = g_param_spec_double ("translation", NULL, NULL, -G_MAXDOUBLE, G_MAXDOUBLE, 0.0, G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);

  gtk_widget_class_set_css_name (widget_class, "keyboard-inset-bin");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_GENERIC);
}

static void
priel_keyboard_inset_bin_init (PrielKeyboardInsetBin *self G_GNUC_UNUSED)
{
}

/**
 * priel_keyboard_inset_bin_new:
 *
 * Creates an empty bin.
 *
 * Returns: (transfer floating): the new bin
 */
GtkWidget *
priel_keyboard_inset_bin_new (void)
{
  return g_object_new (PRIEL_TYPE_KEYBOARD_INSET_BIN, NULL);
}

/**
 * priel_keyboard_inset_bin_get_child:
 * @self: a bin
 *
 * Returns: (transfer none) (nullable): the child
 */
GtkWidget *
priel_keyboard_inset_bin_get_child (PrielKeyboardInsetBin *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET_BIN (self), NULL);

  return self->child;
}

/**
 * priel_keyboard_inset_bin_set_child:
 * @self: a bin
 * @child: (nullable): the new child
 *
 * Sets the child, which is the bar that is translated.
 */
void
priel_keyboard_inset_bin_set_child (PrielKeyboardInsetBin *self,
                                    GtkWidget             *child)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET_BIN (self));
  g_return_if_fail (child == NULL || GTK_IS_WIDGET (child));

  if (self->child == child)
    return;

  g_clear_pointer (&self->child, gtk_widget_unparent);
  self->child = child;
  if (child)
    gtk_widget_set_parent (child, GTK_WIDGET (self));

  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CHILD]);
}

/**
 * priel_keyboard_inset_bin_get_translation:
 * @self: a bin
 *
 * Returns: how many pixels the child is held above its place
 */
double
priel_keyboard_inset_bin_get_translation (PrielKeyboardInsetBin *self)
{
  g_return_val_if_fail (PRIEL_IS_KEYBOARD_INSET_BIN (self), 0.0);

  return self->translation;
}

/**
 * priel_keyboard_inset_bin_set_translation:
 * @self: a bin
 * @translation: pixels upwards
 *
 * Holds the child @translation pixels above its place, without a relayout above the bin.
 */
void
priel_keyboard_inset_bin_set_translation (PrielKeyboardInsetBin *self,
                                          double                 translation)
{
  g_return_if_fail (PRIEL_IS_KEYBOARD_INSET_BIN (self));

  if (self->translation == translation)
    return;

  self->translation = translation;
  gtk_widget_queue_allocate (GTK_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_TRANSLATION]);
}
