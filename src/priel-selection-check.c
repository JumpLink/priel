/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-selection-check-private.h"

#include "priel-selection-gesture-private.h"
#include "priel-stylesheet-private.h"

/**
 * PrielSelectionCheck:
 *
 * The check button of a row in selection mode.
 *
 * Put one at the start of every row of a list that has a [class@Priel.SelectionGesture]. It
 * shows a stock check button while the gesture's [property@Priel.SelectionGesture:active] is
 * `TRUE`, checked exactly when its row is selected, and costs no width while the mode is off. The
 * check takes no input: the row is the target.
 *
 * In a row the app builds, put the check into column 0 of a `GtkGrid` and the content into
 * column 1. In an `AdwActionRow`, add it as the last prefix, because
 * `adw_action_row_add_prefix()` prepends.
 *
 * Every row of a list gets a check, or none does.
 *
 * # CSS nodes
 *
 * ```
 * selection-check
 * ╰── revealer
 *     ╰── checkbutton.selection-mode
 *         ╰── check
 *
 * row.has-selection-check
 * ```
 *
 * The check sets `has-selection-check` on the row that holds it.
 *
 * # Accessibility
 *
 * `PrielSelectionCheck` uses the `GTK_ACCESSIBLE_ROLE_PRESENTATION` role and its button is hidden
 * from assistive technology: the row already says whether it is selected.
 */

struct _PrielSelectionCheck
{
  GtkWidget parent_instance;

  GtkWidget *revealer;
  GtkWidget *button;

  GtkWidget             *row;
  GtkWidget             *list;
  PrielSelectionGesture *gesture;
  gulong                 row_handler;
  gulong                 gesture_handler;
};

G_DEFINE_FINAL_TYPE (PrielSelectionCheck, priel_selection_check, GTK_TYPE_WIDGET)

static void
sync_checked (PrielSelectionCheck *self)
{
  gboolean selected = self->row && (gtk_widget_get_state_flags (self->row) & GTK_STATE_FLAG_SELECTED);

  gtk_check_button_set_active (GTK_CHECK_BUTTON (self->button), selected);
}

static void
sync_open (PrielSelectionCheck *self)
{
  gboolean open = self->gesture && priel_selection_gesture_get_active (self->gesture);

  if (open)
    gtk_widget_set_visible (self->button, TRUE);
  gtk_revealer_set_reveal_child (GTK_REVEALER (self->revealer), open);
}

/* A closed check keeps no visible button: GTK revalidates every visible CSS node of every row after
 * a changed one, and the button with its check node is two of the four a resting row would carry. */
static void
child_revealed_cb (GtkRevealer         *revealer,
                   GParamSpec *pspec    G_GNUC_UNUSED,
                   PrielSelectionCheck *self)
{
  if (!gtk_revealer_get_reveal_child (revealer) && !gtk_revealer_get_child_revealed (revealer))
    gtk_widget_set_visible (self->button, FALSE);
}

static void
gesture_gone (gpointer       data,
              GObject *where G_GNUC_UNUSED)
{
  PrielSelectionCheck *self = data;

  self->gesture = NULL;
  self->gesture_handler = 0;
}

static void
forget_gesture (PrielSelectionCheck *self)
{
  if (self->gesture) {
    g_signal_handler_disconnect (self->gesture, self->gesture_handler);
    g_object_weak_unref (G_OBJECT (self->gesture), gesture_gone, self);
  }
  self->gesture = NULL;
  self->gesture_handler = 0;
}

static void
state_flags_changed_cb (GtkWidget *row      G_GNUC_UNUSED,
                        GtkStateFlags flags G_GNUC_UNUSED,
                        gpointer            user_data)
{
  sync_checked (user_data);
}

static void
active_cb (PrielSelectionCheck *self)
{
  sync_open (self);
}

static void
lookup (PrielSelectionCheck *self)
{
  forget_gesture (self);
  if (self->list)
    self->gesture = priel_selection_gesture_get_for_list (self->list);
  if (self->gesture) {
    g_object_weak_ref (G_OBJECT (self->gesture), gesture_gone, self);
    self->gesture_handler = g_signal_connect_swapped (self->gesture, "notify::active", G_CALLBACK (active_cb), self);
  }
  sync_open (self);
}

static void
find_row (PrielSelectionCheck *self)
{
  GtkWidget *w = gtk_widget_get_parent (GTK_WIDGET (self));

  while (w) {
    GtkWidget *p = gtk_widget_get_parent (w);

    if (p && (GTK_IS_LIST_VIEW (p) || GTK_IS_LIST_BOX (p))) {
      self->row = w;
      self->list = p;
      return;
    }
    w = p;
  }
}

static void
root (GtkWidget *widget)
{
  PrielSelectionCheck *self = PRIEL_SELECTION_CHECK (widget);

  GTK_WIDGET_CLASS (priel_selection_check_parent_class)->root (widget);

  priel_stylesheet_add (gtk_widget_get_display (widget), "selection-mode");

  find_row (self);
  if (self->row) {
    gtk_widget_add_css_class (self->row, "has-selection-check");
    self->row_handler = g_signal_connect (self->row, "state-flags-changed", G_CALLBACK (state_flags_changed_cb), self);
  }
  sync_checked (self);
  lookup (self);
}

static void
unroot (GtkWidget *widget)
{
  PrielSelectionCheck *self = PRIEL_SELECTION_CHECK (widget);

  forget_gesture (self);
  if (self->row) {
    g_signal_handler_disconnect (self->row, self->row_handler);
    gtk_widget_remove_css_class (self->row, "has-selection-check");
  }
  self->row = NULL;
  self->list = NULL;
  self->row_handler = 0;
  gtk_revealer_set_reveal_child (GTK_REVEALER (self->revealer), FALSE);
  gtk_widget_set_visible (self->button, FALSE);

  GTK_WIDGET_CLASS (priel_selection_check_parent_class)->unroot (widget);
}

static void
dispose (GObject *object)
{
  PrielSelectionCheck *self = PRIEL_SELECTION_CHECK (object);

  forget_gesture (self);
  g_clear_pointer (&self->revealer, gtk_widget_unparent);
  self->button = NULL;

  G_OBJECT_CLASS (priel_selection_check_parent_class)->dispose (object);
}

static void
priel_selection_check_class_init (PrielSelectionCheckClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  widget_class->root = root;
  widget_class->unroot = unroot;

  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BIN_LAYOUT);
  gtk_widget_class_set_css_name (widget_class, "selection-check");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_PRESENTATION);
}

static void
priel_selection_check_init (PrielSelectionCheck *self)
{
  self->revealer = gtk_revealer_new ();
  gtk_revealer_set_transition_type (GTK_REVEALER (self->revealer), GTK_REVEALER_TRANSITION_TYPE_SLIDE_RIGHT);

  self->button = gtk_check_button_new ();
  gtk_widget_set_valign (self->button, GTK_ALIGN_CENTER);
  gtk_widget_set_can_target (self->button, FALSE);
  gtk_widget_set_focusable (self->button, FALSE);
  gtk_widget_add_css_class (self->button, "selection-mode");
  gtk_accessible_update_state (GTK_ACCESSIBLE (self->button), GTK_ACCESSIBLE_STATE_HIDDEN, TRUE, -1);

  gtk_widget_set_visible (self->button, FALSE);
  gtk_revealer_set_child (GTK_REVEALER (self->revealer), self->button);
  g_signal_connect (self->revealer, "notify::child-revealed", G_CALLBACK (child_revealed_cb), self);
  gtk_widget_set_parent (self->revealer, GTK_WIDGET (self));
}

GtkWidget *
priel_selection_check_new (void)
{
  return g_object_new (PRIEL_TYPE_SELECTION_CHECK, NULL);
}

GtkWidget *
priel_selection_check_get_revealer (PrielSelectionCheck *self)
{
  g_return_val_if_fail (PRIEL_IS_SELECTION_CHECK (self), NULL);
  return self->revealer;
}

GtkWidget *
priel_selection_check_get_button (PrielSelectionCheck *self)
{
  g_return_val_if_fail (PRIEL_IS_SELECTION_CHECK (self), NULL);
  return self->button;
}

static void
refresh_walk (GtkWidget *w)
{
  for (GtkWidget *c = gtk_widget_get_first_child (w); c; c = gtk_widget_get_next_sibling (c)) {
    if (PRIEL_IS_SELECTION_CHECK (c))
      lookup (PRIEL_SELECTION_CHECK (c));
    refresh_walk (c);
  }
}

void
priel_selection_check_refresh_in (GtkWidget *list)
{
  refresh_walk (list);
}
