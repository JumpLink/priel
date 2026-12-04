/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-filter-chip-private.h"

#include "priel-stylesheet-private.h"

#define _(s) g_dgettext ("priel", s)

/**
 * PrielFilterChip:
 *
 * A pill that is on or off and may carry a button that takes it away.
 *
 * The chip is a toggle button in pill shape with a one-line label. Off, it is a raised button;
 * on, it is filled with the accent colour. A removable chip has a round remove button in its
 * end cap. The chip reports being switched with [property@Priel.FilterChip:selected] and being
 * asked to go with [signal@Priel.FilterChip::removed]; it never removes itself, and it does not
 * lay out its neighbours: a host puts chips in an `AdwWrapBox` or a scrolling box.
 *
 * The Delete keys and BackSpace on a removable chip emit `removed`. The remove button takes no
 * keyboard focus.
 *
 * # CSS nodes
 *
 * ```
 * filter-chip[.removable]
 * ├── button.toggle.text-button[:checked]
 * │   ╰── label
 * ╰── button.flat.circular.remove          only when removable
 *     ╰── image
 * ```
 *
 * # Accessibility
 *
 * The chip has the `GENERIC` role, its toggle the `TOGGLE_BUTTON` role with GTK's `pressed`
 * state, and the remove button the `BUTTON` role named after the chip's label.
 */

struct _PrielFilterChip
{
  GtkWidget parent_instance;

  GtkWidget          *toggle;
  GtkWidget          *label;
  GtkWidget          *remove;
  GtkEventController *keys;

  char    *text;
  gboolean removable;
};

enum {
  PROP_0,
  PROP_LABEL,
  PROP_SELECTED,
  PROP_REMOVABLE,
  N_PROPS
};

enum {
  SIGNAL_REMOVED,
  N_SIGNALS
};

static GParamSpec *props[N_PROPS];
static guint       signals[N_SIGNALS];

G_DEFINE_FINAL_TYPE (PrielFilterChip, priel_filter_chip, GTK_TYPE_WIDGET)

gboolean
priel_filter_chip_key_removes (guint keyval)
{
  return keyval == GDK_KEY_Delete || keyval == GDK_KEY_KP_Delete || keyval == GDK_KEY_BackSpace;
}

static void
sync_label (PrielFilterChip *self)
{
  g_autofree char *name = g_strdup_printf (_ ("Remove “%s”"), self->text);

  gtk_label_set_text (GTK_LABEL (self->label), self->text);
  gtk_widget_set_tooltip_text (self->remove, name);
  gtk_accessible_update_property (GTK_ACCESSIBLE (self->remove), GTK_ACCESSIBLE_PROPERTY_LABEL, name, -1);
}

static void
sync_removable (PrielFilterChip *self)
{
  gtk_widget_set_visible (self->remove, self->removable);
  if (self->removable) {
    gtk_widget_add_css_class (GTK_WIDGET (self), "removable");
    gtk_accessible_update_property (GTK_ACCESSIBLE (self->toggle), GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS, "Delete", -1);
  } else {
    gtk_widget_remove_css_class (GTK_WIDGET (self), "removable");
    gtk_accessible_reset_property (GTK_ACCESSIBLE (self->toggle), GTK_ACCESSIBLE_PROPERTY_KEY_SHORTCUTS);
  }
}

static void
toggled_cb (GtkToggleButton *toggle G_GNUC_UNUSED,
            GParamSpec *pspec       G_GNUC_UNUSED,
            PrielFilterChip        *self)
{
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_SELECTED]);
}

static void
remove_clicked_cb (GtkButton *button G_GNUC_UNUSED,
                   PrielFilterChip  *self)
{
  g_signal_emit (self, signals[SIGNAL_REMOVED], 0);
}

static gboolean
key_pressed_cb (GtkEventControllerKey *controller G_GNUC_UNUSED,
                guint                             keyval,
                guint keycode                     G_GNUC_UNUSED,
                GdkModifierType state             G_GNUC_UNUSED,
                PrielFilterChip                  *self)
{
  if (!self->removable || !priel_filter_chip_key_removes (keyval))
    return GDK_EVENT_PROPAGATE;

  g_signal_emit (self, signals[SIGNAL_REMOVED], 0);
  return GDK_EVENT_STOP;
}

/* ---- GtkWidget ---- */

static gboolean
grab_focus (GtkWidget *widget)
{
  return gtk_widget_grab_focus (PRIEL_FILTER_CHIP (widget)->toggle);
}

static void
root (GtkWidget *widget)
{
  GTK_WIDGET_CLASS (priel_filter_chip_parent_class)->root (widget);

  priel_stylesheet_add (gtk_widget_get_display (widget), "filter-chip");
}

static void
measure (GtkWidget     *widget,
         GtkOrientation orientation,
         int            for_size,
         int           *minimum,
         int           *natural,
         int           *minimum_baseline,
         int           *natural_baseline)
{
  PrielFilterChip *self = PRIEL_FILTER_CHIP (widget);

  gtk_widget_measure (self->toggle, orientation, for_size, minimum, natural, minimum_baseline, natural_baseline);
}

static void
size_allocate (GtkWidget *widget,
               int        width,
               int        height,
               int        baseline)
{
  PrielFilterChip *self = PRIEL_FILTER_CHIP (widget);

  gtk_widget_allocate (self->toggle, width, height, baseline, NULL);

  if (self->removable) {
    int w, h, x;

    gtk_widget_measure (self->remove, GTK_ORIENTATION_HORIZONTAL, -1, NULL, &w, NULL, NULL);
    gtk_widget_measure (self->remove, GTK_ORIENTATION_VERTICAL, w, NULL, &h, NULL, NULL);
    x = gtk_widget_get_direction (widget) == GTK_TEXT_DIR_RTL ? 0 : width - w;
    gtk_widget_allocate (self->remove, w, h, -1, gsk_transform_translate (NULL, &GRAPHENE_POINT_INIT (x, (height - h) / 2)));
  }
}

static void
dispose (GObject *object)
{
  PrielFilterChip *self = PRIEL_FILTER_CHIP (object);

  g_clear_pointer (&self->toggle, gtk_widget_unparent);
  g_clear_pointer (&self->remove, gtk_widget_unparent);
  self->label = NULL;
  self->keys = NULL;

  G_OBJECT_CLASS (priel_filter_chip_parent_class)->dispose (object);
}

static void
finalize (GObject *object)
{
  g_free (PRIEL_FILTER_CHIP (object)->text);

  G_OBJECT_CLASS (priel_filter_chip_parent_class)->finalize (object);
}

static void
get_property (GObject    *object,
              guint       prop_id,
              GValue     *value,
              GParamSpec *pspec)
{
  PrielFilterChip *self = PRIEL_FILTER_CHIP (object);

  switch (prop_id) {
  case PROP_LABEL:
    g_value_set_string (value, self->text);
    break;
  case PROP_SELECTED:
    g_value_set_boolean (value, priel_filter_chip_get_selected (self));
    break;
  case PROP_REMOVABLE:
    g_value_set_boolean (value, self->removable);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
set_property (GObject      *object,
              guint         prop_id,
              const GValue *value,
              GParamSpec   *pspec)
{
  PrielFilterChip *self = PRIEL_FILTER_CHIP (object);

  switch (prop_id) {
  case PROP_LABEL:
    priel_filter_chip_set_label (self, g_value_get_string (value));
    break;
  case PROP_SELECTED:
    priel_filter_chip_set_selected (self, g_value_get_boolean (value));
    break;
  case PROP_REMOVABLE:
    priel_filter_chip_set_removable (self, g_value_get_boolean (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_filter_chip_class_init (PrielFilterChipClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->finalize = finalize;
  object_class->get_property = get_property;
  object_class->set_property = set_property;

  widget_class->grab_focus = grab_focus;
  widget_class->root = root;
  widget_class->measure = measure;
  widget_class->size_allocate = size_allocate;

  /**
   * PrielFilterChip:label:
   *
   * The chip's text, plain. It is ellipsized at the end when the chip gets less than its natural
   * width.
   */
  props[PROP_LABEL] = g_param_spec_string ("label", NULL, NULL, "",
                                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielFilterChip:selected:
   *
   * Whether the chip is on. Notified on every change, also by the person.
   */
  props[PROP_SELECTED] = g_param_spec_boolean ("selected", NULL, NULL, FALSE,
                                               G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielFilterChip:removable:
   *
   * Whether the chip has a remove button and the Delete keys act.
   */
  props[PROP_REMOVABLE] = g_param_spec_boolean ("removable", NULL, NULL, FALSE,
                                                G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);

  /**
   * PrielFilterChip::removed:
   * @self: the chip
   *
   * Emitted when the person asked for the chip to go, by the remove button or a Delete key. The
   * chip stays where it is until its host takes it out; a host may refuse. Never emitted by the
   * chip's own doing.
   */
  signals[SIGNAL_REMOVED] = g_signal_new ("removed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST, 0, NULL, NULL, NULL,
                                          G_TYPE_NONE, 0);

  gtk_widget_class_set_css_name (widget_class, "filter-chip");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_GENERIC);
}

static void
priel_filter_chip_init (PrielFilterChip *self)
{
  GtkEventController *keys;

  self->text = g_strdup ("");

  self->toggle = gtk_toggle_button_new ();
  gtk_widget_set_parent (self->toggle, GTK_WIDGET (self));
  g_signal_connect (self->toggle, "notify::active", G_CALLBACK (toggled_cb), self);

  self->label = gtk_label_new ("");
  gtk_label_set_ellipsize (GTK_LABEL (self->label), PANGO_ELLIPSIZE_END);
  gtk_button_set_child (GTK_BUTTON (self->toggle), self->label);
  gtk_accessible_update_relation (GTK_ACCESSIBLE (self->toggle), GTK_ACCESSIBLE_RELATION_LABELLED_BY, self->label, NULL, -1);

  self->remove = gtk_button_new_from_icon_name ("window-close-symbolic");
  gtk_widget_add_css_class (self->remove, "flat");
  gtk_widget_add_css_class (self->remove, "circular");
  gtk_widget_add_css_class (self->remove, "remove");
  gtk_widget_set_can_focus (self->remove, FALSE);
  gtk_widget_set_visible (self->remove, FALSE);
  gtk_widget_set_parent (self->remove, GTK_WIDGET (self));
  g_signal_connect (self->remove, "clicked", G_CALLBACK (remove_clicked_cb), self);

  keys = gtk_event_controller_key_new ();
  g_signal_connect (keys, "key-pressed", G_CALLBACK (key_pressed_cb), self);
  gtk_widget_add_controller (GTK_WIDGET (self), keys);
  self->keys = keys;

  sync_label (self);
}

/* ---- public API ---- */

/**
 * priel_filter_chip_new:
 * @label: (nullable): the chip's text
 *
 * Creates a new `PrielFilterChip`.
 *
 * Returns: (transfer floating): the new chip
 */
GtkWidget *
priel_filter_chip_new (const char *label)
{
  return g_object_new (PRIEL_TYPE_FILTER_CHIP, "label", label, NULL);
}

/**
 * priel_filter_chip_get_label:
 * @self: a chip
 *
 * Returns: (transfer none): the chip's text
 */
const char *
priel_filter_chip_get_label (PrielFilterChip *self)
{
  g_return_val_if_fail (PRIEL_IS_FILTER_CHIP (self), NULL);

  return self->text;
}

/**
 * priel_filter_chip_set_label:
 * @self: a chip
 * @label: (nullable): the text, plain
 *
 * Sets the chip's text. The remove button's name follows it.
 */
void
priel_filter_chip_set_label (PrielFilterChip *self,
                             const char      *label)
{
  g_return_if_fail (PRIEL_IS_FILTER_CHIP (self));

  label = label ? label : "";
  if (g_strcmp0 (self->text, label) == 0)
    return;

  g_free (self->text);
  self->text = g_strdup (label);
  sync_label (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_LABEL]);
}

/**
 * priel_filter_chip_get_selected:
 * @self: a chip
 *
 * Returns: whether the chip is on
 */
gboolean
priel_filter_chip_get_selected (PrielFilterChip *self)
{
  g_return_val_if_fail (PRIEL_IS_FILTER_CHIP (self), FALSE);

  return gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (self->toggle));
}

/**
 * priel_filter_chip_set_selected:
 * @self: a chip
 * @selected: whether the chip is on
 *
 * Switches the chip on or off.
 */
void
priel_filter_chip_set_selected (PrielFilterChip *self,
                                gboolean         selected)
{
  g_return_if_fail (PRIEL_IS_FILTER_CHIP (self));

  gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (self->toggle), selected);
}

/**
 * priel_filter_chip_get_removable:
 * @self: a chip
 *
 * Returns: whether the chip has a remove button
 */
gboolean
priel_filter_chip_get_removable (PrielFilterChip *self)
{
  g_return_val_if_fail (PRIEL_IS_FILTER_CHIP (self), FALSE);

  return self->removable;
}

/**
 * priel_filter_chip_set_removable:
 * @self: a chip
 * @removable: whether the chip has a remove button
 *
 * Shows or hides the remove button, and turns the Delete keys on or off.
 */
void
priel_filter_chip_set_removable (PrielFilterChip *self,
                                 gboolean         removable)
{
  g_return_if_fail (PRIEL_IS_FILTER_CHIP (self));

  removable = !!removable;
  if (self->removable == removable)
    return;

  self->removable = removable;
  sync_removable (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_REMOVABLE]);
}

/* ---- the test seam ---- */

GtkWidget *
priel_filter_chip_get_toggle (PrielFilterChip *self)
{
  return self->toggle;
}

GtkWidget *
priel_filter_chip_get_remove_button (PrielFilterChip *self)
{
  return self->remove;
}

GtkWidget *
priel_filter_chip_get_label_widget (PrielFilterChip *self)
{
  return self->label;
}

GtkEventController *
priel_filter_chip_get_key_controller (PrielFilterChip *self)
{
  return self->keys;
}
