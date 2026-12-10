/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-composer-bar-private.h"

#include "priel-announce-private.h"
#include "priel-message-entry-private.h"
#include "priel-stylesheet-private.h"

#define _(s) g_dgettext ("priel", s)

/**
 * PrielComposerBar:
 *
 * A rounded bar that holds a message entry, a slot on either side and one action button.
 *
 * The bar creates its own [class@Priel.MessageEntry] and exposes it with
 * [method@Priel.ComposerBar.get_entry]. Children for the start slot and the end slot are
 * appended by the host, and the bottom line of the row holds them, so they stay where they were
 * while the text grows. The action button is "Send" until the host sets another action with
 * [method@Priel.ComposerBar.set_action]. Under the row, a status line shows what the bar has to
 * say.
 *
 * A host's action is a tap by default. With [property@Priel.ComposerBar:action-hold] it is a
 * press and hold: the bar reports the press, the release with the time held, and a cancelled
 * press, and the host decides what a short tap and a hold mean.
 *
 * The bar has no margin of its own: the host places it.
 *
 * # CSS nodes
 *
 * ```
 * composer-bar.card[.focused]
 * ├── box.row
 * │   ├── box.start
 * │   ├── message-entry
 * │   ├── box.end
 * │   ╰── button.circular.image-button[.suggested-action|.destructive-action]
 * │       ╰── stack
 * │           ├── image
 * │           ╰── image
 * ╰── label.status.caption
 * ```
 *
 * # Accessibility
 *
 * The bar adds no role. The button's accessible name is the action's label. The status line is
 * the entry's description while it has text, and a change to a non-empty text is announced. A
 * press-and-hold action is still activated from the keyboard, which emits
 * [signal@Priel.ComposerBar::action-activated].
 */

struct _PrielComposerBar
{
  GtkWidget parent_instance;

  GtkWidget *row;
  GtkWidget *start;
  GtkWidget *end;
  GtkWidget *entry;
  GtkWidget *button;
  GtkWidget *status;
  GtkWidget *icons;
  GtkWidget *icon[2];
  guint      shown_icon;

  gboolean                custom_action;
  PrielComposerActionRole role;
  gboolean                custom_enabled;
  gboolean                action_hold;
  GtkEventController     *own_click; /* the button's own click gesture, owned by the button */
  GtkPropagationPhase     own_phase; /* the phase GTK gave it, to give back */
  gboolean                pressing;
  gint64                  pressed_at;
};

enum {
  PROP_0,
  PROP_ENTRY,
  PROP_STATUS,
  PROP_ACTION_HOLD,
  N_PROPS
};

enum {
  SIGNAL_ACTION_ACTIVATED,
  SIGNAL_ACTION_PRESSED,
  SIGNAL_ACTION_RELEASED,
  SIGNAL_ACTION_CANCELLED,
  N_SIGNALS
};

static GParamSpec *props[N_PROPS];
static guint       signals[N_SIGNALS];

G_DEFINE_ENUM_TYPE (PrielComposerActionRole, priel_composer_action_role, G_DEFINE_ENUM_VALUE (PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED, "suggested"), G_DEFINE_ENUM_VALUE (PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE, "destructive"), G_DEFINE_ENUM_VALUE (PRIEL_COMPOSER_ACTION_ROLE_PLAIN, "plain"))

G_DEFINE_FINAL_TYPE (PrielComposerBar, priel_composer_bar, GTK_TYPE_WIDGET)

static GtkWidget *
text_view_of (PrielComposerBar *self)
{
  return priel_message_entry_get_text_view (PRIEL_MESSAGE_ENTRY (self->entry));
}

static void
sync_button (PrielComposerBar *self)
{
  gboolean enabled;

  if (self->custom_action) {
    enabled = self->custom_enabled;
  } else {
    g_autofree char *text = priel_message_entry_get_text (PRIEL_MESSAGE_ENTRY (self->entry));

    enabled = priel_message_entry_submittable_text (text) != NULL;
  }
  gtk_widget_set_sensitive (self->button, enabled);
}

static void
sync_role (PrielComposerBar *self)
{
  PrielComposerActionRole role = self->custom_action ? self->role : PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED;

  gtk_widget_remove_css_class (self->button, "suggested-action");
  gtk_widget_remove_css_class (self->button, "destructive-action");
  if (role == PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED)
    gtk_widget_add_css_class (self->button, "suggested-action");
  else if (role == PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE)
    gtk_widget_add_css_class (self->button, "destructive-action");
}

/* Two images in a stack, so a new icon fades in over the old one. The same name does nothing, so
 * a host may set its action again on every keystroke. */
static void
sync_icon (PrielComposerBar *self,
           const char       *icon_name)
{
  const char *shown = gtk_image_get_icon_name (GTK_IMAGE (self->icon[self->shown_icon]));

  if (g_strcmp0 (shown, icon_name) == 0)
    return;

  if (shown != NULL)
    self->shown_icon = 1 - self->shown_icon;
  gtk_image_set_from_icon_name (GTK_IMAGE (self->icon[self->shown_icon]), icon_name);
  gtk_stack_set_visible_child (GTK_STACK (self->icons), self->icon[self->shown_icon]);
}

static void
apply_action (PrielComposerBar *self,
              const char       *icon_name,
              const char       *label)
{
  sync_icon (self, icon_name);
  gtk_widget_set_tooltip_text (self->button, label);
  gtk_accessible_update_property (GTK_ACCESSIBLE (self->button), GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
  sync_role (self);
  sync_button (self);
}

static void
entry_changed_cb (PrielMessageEntry *entry G_GNUC_UNUSED,
                  PrielComposerBar        *self)
{
  sync_button (self);
}

static void
button_clicked_cb (GtkButton *button G_GNUC_UNUSED,
                   PrielComposerBar *self)
{
  if (self->custom_action)
    g_signal_emit (self, signals[SIGNAL_ACTION_ACTIVATED], 0);
  else
    priel_message_entry_submit (PRIEL_MESSAGE_ENTRY (self->entry));
}

/* ---- press and hold ----
 *
 * The press is reported at once and never waits for a timer: a host that records while the button
 * is held starts on the press and decides on the release whether that was a tap. */

static void
hold_end (PrielComposerBar *self)
{
  self->pressing = FALSE;
  gtk_widget_unset_state_flags (self->button, GTK_STATE_FLAG_ACTIVE);
}

void
priel_composer_bar_hold_press (PrielComposerBar *self)
{
  self->pressing = TRUE;
  self->pressed_at = g_get_monotonic_time ();
  gtk_widget_set_state_flags (self->button, GTK_STATE_FLAG_ACTIVE, FALSE);
  g_signal_emit (self, signals[SIGNAL_ACTION_PRESSED], 0);
}

void
priel_composer_bar_hold_release (PrielComposerBar *self)
{
  gint64 held;

  if (!self->pressing)
    return;

  held = (g_get_monotonic_time () - self->pressed_at) / 1000;
  hold_end (self);
  g_signal_emit (self, signals[SIGNAL_ACTION_RELEASED], 0, (int) MIN (held, G_MAXINT));
}

void
priel_composer_bar_hold_cancel (PrielComposerBar *self)
{
  if (!self->pressing)
    return;

  hold_end (self);
  g_signal_emit (self, signals[SIGNAL_ACTION_CANCELLED], 0);
}

gboolean
priel_composer_bar_holds (PrielComposerBar *self)
{
  return self->action_hold && self->custom_action;
}

/* While the action holds, the button's own click gesture is switched off. Left on, it claims the
 * press as well, which denies this bar's gesture: the press was reported and then cancelled at
 * once, and the release came out as `clicked`. The keyboard does not go through that gesture. */
static void
sync_hold (PrielComposerBar *self)
{
  if (self->own_click == NULL)
    return;

  gtk_event_controller_set_propagation_phase (self->own_click,
                                              priel_composer_bar_holds (self) ? GTK_PHASE_NONE : self->own_phase);
}

static void
hold_pressed_cb (GtkGestureClick  *gesture,
                 int n_press       G_GNUC_UNUSED,
                 double x          G_GNUC_UNUSED,
                 double y          G_GNUC_UNUSED,
                 PrielComposerBar *self)
{
  if (!priel_composer_bar_holds (self) || self->pressing)
    return;

  /* Claimed, so nothing further along the propagation takes the press. */
  gtk_gesture_set_state (GTK_GESTURE (gesture), GTK_EVENT_SEQUENCE_CLAIMED);
  priel_composer_bar_hold_press (self);
}

static void
hold_released_cb (GtkGestureClick *gesture G_GNUC_UNUSED,
                  int n_press              G_GNUC_UNUSED,
                  double x                 G_GNUC_UNUSED,
                  double y                 G_GNUC_UNUSED,
                  PrielComposerBar        *self)
{
  priel_composer_bar_hold_release (self);
}

static void
hold_cancel_cb (GtkGesture *gesture        G_GNUC_UNUSED,
                GdkEventSequence *sequence G_GNUC_UNUSED,
                PrielComposerBar          *self)
{
  priel_composer_bar_hold_cancel (self);
}

static void
focus_enter_cb (GtkEventControllerFocus *controller G_GNUC_UNUSED,
                PrielComposerBar                   *self)
{
  gtk_widget_add_css_class (GTK_WIDGET (self), "focused");
}

static void
focus_leave_cb (GtkEventControllerFocus *controller G_GNUC_UNUSED,
                PrielComposerBar                   *self)
{
  gtk_widget_remove_css_class (GTK_WIDGET (self), "focused");
}

static void
pressed_cb (GtkGestureClick *gesture G_GNUC_UNUSED,
            int n_press              G_GNUC_UNUSED,
            double                   x,
            double                   y,
            PrielComposerBar        *self)
{
  GtkWidget *picked = gtk_widget_pick (GTK_WIDGET (self), x, y, GTK_PICK_DEFAULT);

  if (picked == GTK_WIDGET (self) || picked == self->row || picked == self->start ||
      picked == self->end || picked == self->status)
    gtk_widget_grab_focus (self->entry);
}

static void
sync_slot (GtkWidget *box)
{
  gtk_widget_set_visible (box, gtk_widget_get_first_child (box) != NULL);
}

static void
sync_description (PrielComposerBar *self)
{
  if (gtk_widget_get_visible (self->status))
    gtk_accessible_update_relation (GTK_ACCESSIBLE (text_view_of (self)),
                                    GTK_ACCESSIBLE_RELATION_DESCRIBED_BY, self->status, NULL, -1);
  else
    gtk_accessible_reset_relation (GTK_ACCESSIBLE (text_view_of (self)), GTK_ACCESSIBLE_RELATION_DESCRIBED_BY);
}

/* ---- GtkWidget ---- */

static gboolean
grab_focus (GtkWidget *widget)
{
  return gtk_widget_grab_focus (PRIEL_COMPOSER_BAR (widget)->entry);
}

static void
root (GtkWidget *widget)
{
  GTK_WIDGET_CLASS (priel_composer_bar_parent_class)->root (widget);

  priel_stylesheet_add (gtk_widget_get_display (widget), "composer");
}

static void
dispose (GObject *object)
{
  PrielComposerBar *self = PRIEL_COMPOSER_BAR (object);

  g_clear_pointer (&self->row, gtk_widget_unparent);
  g_clear_pointer (&self->status, gtk_widget_unparent);
  self->start = self->end = self->entry = self->button = NULL;
  self->icons = self->icon[0] = self->icon[1] = NULL;

  G_OBJECT_CLASS (priel_composer_bar_parent_class)->dispose (object);
}

static void
get_property (GObject    *object,
              guint       prop_id,
              GValue     *value,
              GParamSpec *pspec)
{
  PrielComposerBar *self = PRIEL_COMPOSER_BAR (object);

  switch (prop_id) {
  case PROP_ENTRY:
    g_value_set_object (value, self->entry);
    break;
  case PROP_STATUS:
    g_value_set_string (value, priel_composer_bar_get_status (self));
    break;
  case PROP_ACTION_HOLD:
    g_value_set_boolean (value, self->action_hold);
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
  PrielComposerBar *self = PRIEL_COMPOSER_BAR (object);

  switch (prop_id) {
  case PROP_STATUS:
    priel_composer_bar_set_status (self, g_value_get_string (value));
    break;
  case PROP_ACTION_HOLD:
    priel_composer_bar_set_action_hold (self, g_value_get_boolean (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_composer_bar_class_init (PrielComposerBarClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->get_property = get_property;
  object_class->set_property = set_property;

  widget_class->grab_focus = grab_focus;
  widget_class->root = root;

  /**
   * PrielComposerBar:entry:
   *
   * The bar's message entry. It cannot be replaced.
   */
  props[PROP_ENTRY] = g_param_spec_object ("entry", NULL, NULL, PRIEL_TYPE_MESSAGE_ENTRY,
                                           G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);

  /**
   * PrielComposerBar:status:
   *
   * The text of the status line under the row. Empty hides the line. Plain text, never markup.
   */
  props[PROP_STATUS] = g_param_spec_string ("status", NULL, NULL, "",
                                            G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielComposerBar:action-hold:
   *
   * Whether the host's action is a press and hold rather than a tap.
   *
   * While it is, a pointer or touch press on the button emits
   * [signal@Priel.ComposerBar::action-pressed] at once and its end emits
   * [signal@Priel.ComposerBar::action-released] or
   * [signal@Priel.ComposerBar::action-cancelled]; the pointer does not emit
   * [signal@Priel.ComposerBar::action-activated]. The keyboard still does, so the host gives it a
   * meaning of its own. The default Send is never a press and hold.
   */
  props[PROP_ACTION_HOLD] = g_param_spec_boolean ("action-hold", NULL, NULL, FALSE,
                                                  G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);

  /**
   * PrielComposerBar::action-activated:
   * @self: the bar
   *
   * Emitted when the host's own action was activated. Not emitted for the default Send, which
   * submits the entry's text.
   */
  signals[SIGNAL_ACTION_ACTIVATED] = g_signal_new ("action-activated", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                                   0, NULL, NULL, NULL, G_TYPE_NONE, 0);

  /**
   * PrielComposerBar::action-pressed:
   * @self: the bar
   *
   * Emitted the moment a press-and-hold action is pressed, before anything is known about how
   * long it will be held.
   */
  signals[SIGNAL_ACTION_PRESSED] = g_signal_new ("action-pressed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                                 0, NULL, NULL, NULL, G_TYPE_NONE, 0);

  /**
   * PrielComposerBar::action-released:
   * @self: the bar
   * @held_ms: how long the button was held, in milliseconds
   *
   * Emitted when a press-and-hold action is let go, wherever the pointer is by then. Whether
   * @held_ms was a tap is the host's decision.
   */
  signals[SIGNAL_ACTION_RELEASED] = g_signal_new ("action-released", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                                  0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_INT);

  /**
   * PrielComposerBar::action-cancelled:
   * @self: the bar
   *
   * Emitted when a press that was reported ends without a release, because the windowing system
   * or another gesture took it.
   */
  signals[SIGNAL_ACTION_CANCELLED] = g_signal_new ("action-cancelled", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                                                   0, NULL, NULL, NULL, G_TYPE_NONE, 0);

  gtk_widget_class_set_layout_manager_type (widget_class, GTK_TYPE_BOX_LAYOUT);
  gtk_widget_class_set_css_name (widget_class, "composer-bar");
}

static void
priel_composer_bar_init (PrielComposerBar *self)
{
  GtkEventController *controller;
  GtkGesture         *click;
  GtkGesture         *hold;

  gtk_orientable_set_orientation (GTK_ORIENTABLE (gtk_widget_get_layout_manager (GTK_WIDGET (self))),
                                  GTK_ORIENTATION_VERTICAL);
  gtk_widget_add_css_class (GTK_WIDGET (self), "card");

  self->row = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (self->row, "row");
  gtk_widget_set_parent (self->row, GTK_WIDGET (self));

  self->start = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (self->start, "start");
  gtk_widget_set_valign (self->start, GTK_ALIGN_END);
  gtk_widget_set_visible (self->start, FALSE);
  gtk_box_append (GTK_BOX (self->row), self->start);

  self->entry = priel_message_entry_new ();
  gtk_widget_set_hexpand (self->entry, TRUE);
  gtk_widget_set_valign (self->entry, GTK_ALIGN_END);
  gtk_box_append (GTK_BOX (self->row), self->entry);

  self->end = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_widget_add_css_class (self->end, "end");
  gtk_widget_set_valign (self->end, GTK_ALIGN_END);
  gtk_widget_set_visible (self->end, FALSE);
  gtk_box_append (GTK_BOX (self->row), self->end);

  self->button = gtk_button_new ();
  gtk_widget_add_css_class (self->button, "circular");
  gtk_widget_set_valign (self->button, GTK_ALIGN_END);
  gtk_box_append (GTK_BOX (self->row), self->button);

  /* What gtk_button_set_icon_name () builds, with a second image to fade to. */
  self->icons = gtk_stack_new ();
  gtk_stack_set_transition_type (GTK_STACK (self->icons), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
  gtk_widget_set_valign (self->icons, GTK_ALIGN_CENTER);
  for (guint i = 0; i < G_N_ELEMENTS (self->icon); i++) {
    self->icon[i] = g_object_new (GTK_TYPE_IMAGE, "accessible-role", GTK_ACCESSIBLE_ROLE_PRESENTATION, NULL);
    gtk_stack_add_child (GTK_STACK (self->icons), self->icon[i]);
  }
  gtk_button_set_child (GTK_BUTTON (self->button), self->icons);
  gtk_widget_add_css_class (self->button, "image-button");

  self->status = gtk_label_new ("");
  gtk_widget_add_css_class (self->status, "status");
  gtk_widget_add_css_class (self->status, "caption");
  gtk_label_set_xalign (GTK_LABEL (self->status), 0);
  gtk_label_set_wrap (GTK_LABEL (self->status), TRUE);
  gtk_widget_set_margin_start (self->status, 6);
  gtk_widget_set_margin_end (self->status, 6);
  gtk_widget_set_visible (self->status, FALSE);
  gtk_widget_set_parent (self->status, GTK_WIDGET (self));

  self->role = PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED;
  apply_action (self, "go-up-symbolic", _ ("Send"));

  g_signal_connect (self->entry, "changed", G_CALLBACK (entry_changed_cb), self);
  g_signal_connect (self->button, "clicked", G_CALLBACK (button_clicked_cb), self);

  controller = gtk_event_controller_focus_new ();
  g_signal_connect (controller, "enter", G_CALLBACK (focus_enter_cb), self);
  g_signal_connect (controller, "leave", G_CALLBACK (focus_leave_cb), self);
  gtk_widget_add_controller (text_view_of (self), controller);

  {
    g_autoptr (GListModel) controllers = gtk_widget_observe_controllers (self->button);

    for (guint i = 0; i < g_list_model_get_n_items (controllers); i++) {
      g_autoptr (GtkEventController) own = g_list_model_get_item (controllers, i);

      if (GTK_IS_GESTURE_CLICK (own)) {
        self->own_click = own;
        self->own_phase = gtk_event_controller_get_propagation_phase (own);
      }
    }
  }

  hold = gtk_gesture_click_new ();
  /* Named, so the two click gestures on the button can be told apart whatever order GTK lists them in. */
  gtk_event_controller_set_static_name (GTK_EVENT_CONTROLLER (hold), "priel-composer-hold");
  gtk_event_controller_set_propagation_phase (GTK_EVENT_CONTROLLER (hold), GTK_PHASE_CAPTURE);
  g_signal_connect (hold, "pressed", G_CALLBACK (hold_pressed_cb), self);
  g_signal_connect (hold, "released", G_CALLBACK (hold_released_cb), self);
  g_signal_connect (hold, "cancel", G_CALLBACK (hold_cancel_cb), self);
  gtk_widget_add_controller (self->button, GTK_EVENT_CONTROLLER (hold));

  click = gtk_gesture_click_new ();
  g_signal_connect (click, "pressed", G_CALLBACK (pressed_cb), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (click));
}

/* ---- public API ---- */

/**
 * priel_composer_bar_new:
 *
 * Creates a new `PrielComposerBar`.
 *
 * Returns: (transfer floating): the new bar
 */
GtkWidget *
priel_composer_bar_new (void)
{
  return g_object_new (PRIEL_TYPE_COMPOSER_BAR, NULL);
}

/**
 * priel_composer_bar_get_entry:
 * @self: a composer bar
 *
 * Returns: (transfer none): the bar's message entry
 */
PrielMessageEntry *
priel_composer_bar_get_entry (PrielComposerBar *self)
{
  g_return_val_if_fail (PRIEL_IS_COMPOSER_BAR (self), NULL);

  return PRIEL_MESSAGE_ENTRY (self->entry);
}

/**
 * priel_composer_bar_pack_start:
 * @self: a composer bar
 * @child: the widget to add to the start slot
 *
 * Adds a child to the slot before the entry.
 */
void
priel_composer_bar_pack_start (PrielComposerBar *self,
                               GtkWidget        *child)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));
  g_return_if_fail (GTK_IS_WIDGET (child));

  gtk_box_append (GTK_BOX (self->start), child);
  sync_slot (self->start);
}

/**
 * priel_composer_bar_pack_end:
 * @self: a composer bar
 * @child: the widget to add to the end slot
 *
 * Adds a child to the slot between the entry and the action button.
 */
void
priel_composer_bar_pack_end (PrielComposerBar *self,
                             GtkWidget        *child)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));
  g_return_if_fail (GTK_IS_WIDGET (child));

  gtk_box_append (GTK_BOX (self->end), child);
  sync_slot (self->end);
}

/**
 * priel_composer_bar_remove:
 * @self: a composer bar
 * @child: a child of the start or the end slot
 *
 * Removes a child that was packed with [method@ComposerBar.pack_start] or
 * [method@ComposerBar.pack_end].
 */
void
priel_composer_bar_remove (PrielComposerBar *self,
                           GtkWidget        *child)
{
  GtkWidget *slot;

  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));
  g_return_if_fail (GTK_IS_WIDGET (child));

  slot = gtk_widget_get_parent (child);
  g_return_if_fail (slot == self->start || slot == self->end);

  gtk_box_remove (GTK_BOX (slot), child);
  sync_slot (slot);
}

/**
 * priel_composer_bar_set_action:
 * @self: a composer bar
 * @icon_name: the icon of the button
 * @label: the tooltip and accessible name of the button, never empty
 * @role: the role of the button
 * @enabled: whether the button is sensitive
 *
 * Swaps the action button's content. The text and the keyboard focus stay, and a new icon fades
 * in over the old one. Activating the button emits [signal@Priel.ComposerBar::action-activated].
 */
void
priel_composer_bar_set_action (PrielComposerBar       *self,
                               const char             *icon_name,
                               const char             *label,
                               PrielComposerActionRole role,
                               gboolean                enabled)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));
  g_return_if_fail (icon_name != NULL);
  g_return_if_fail (label != NULL && *label);

  self->custom_action = TRUE;
  self->role = role;
  self->custom_enabled = enabled;
  apply_action (self, icon_name, label);
  sync_hold (self);
}

/**
 * priel_composer_bar_reset_action:
 * @self: a composer bar
 *
 * Goes back to the default Send action.
 */
void
priel_composer_bar_reset_action (PrielComposerBar *self)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));

  self->custom_action = FALSE;
  self->role = PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED;
  apply_action (self, "go-up-symbolic", _ ("Send"));
  /* The default Send never holds: give the button its own click gesture back. */
  sync_hold (self);
}

/**
 * priel_composer_bar_get_action_hold:
 * @self: a composer bar
 *
 * Returns: whether the host's action is a press and hold
 */
gboolean
priel_composer_bar_get_action_hold (PrielComposerBar *self)
{
  g_return_val_if_fail (PRIEL_IS_COMPOSER_BAR (self), FALSE);

  return self->action_hold;
}

/**
 * priel_composer_bar_set_action_hold:
 * @self: a composer bar
 * @action_hold: whether the host's action is a press and hold
 *
 * Sets [property@Priel.ComposerBar:action-hold]. A press that is under way still ends with its
 * release or its cancellation.
 */
void
priel_composer_bar_set_action_hold (PrielComposerBar *self,
                                    gboolean          action_hold)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));

  action_hold = !!action_hold;
  if (self->action_hold == action_hold)
    return;

  self->action_hold = action_hold;
  sync_hold (self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_ACTION_HOLD]);
}

/**
 * priel_composer_bar_get_status:
 * @self: a composer bar
 *
 * Returns: (transfer none): the status text, empty for none
 */
const char *
priel_composer_bar_get_status (PrielComposerBar *self)
{
  g_return_val_if_fail (PRIEL_IS_COMPOSER_BAR (self), NULL);

  return gtk_label_get_text (GTK_LABEL (self->status));
}

/**
 * priel_composer_bar_set_status:
 * @self: a composer bar
 * @status: (nullable): the text, `NULL` or empty to hide the line
 *
 * Sets the status line. A change to a non-empty text is announced.
 */
void
priel_composer_bar_set_status (PrielComposerBar *self,
                               const char       *status)
{
  g_return_if_fail (PRIEL_IS_COMPOSER_BAR (self));

  status = status ? status : "";
  if (g_strcmp0 (gtk_label_get_text (GTK_LABEL (self->status)), status) == 0)
    return;

  gtk_label_set_text (GTK_LABEL (self->status), status);
  gtk_widget_set_visible (self->status, *status != '\0');
  sync_description (self);
  if (*status)
    priel_announce (GTK_ACCESSIBLE (self), status, GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_STATUS]);
}

/* ---- the test seam ---- */

GtkWidget *
priel_composer_bar_get_button (PrielComposerBar *self)
{
  return self->button;
}

GtkWidget *
priel_composer_bar_get_row (PrielComposerBar *self)
{
  return self->row;
}

GtkWidget *
priel_composer_bar_get_start_box (PrielComposerBar *self)
{
  return self->start;
}

GtkWidget *
priel_composer_bar_get_end_box (PrielComposerBar *self)
{
  return self->end;
}

GtkWidget *
priel_composer_bar_get_status_label (PrielComposerBar *self)
{
  return self->status;
}

const char *
priel_composer_bar_get_icon_name (PrielComposerBar *self)
{
  return gtk_image_get_icon_name (GTK_IMAGE (self->icon[self->shown_icon]));
}
