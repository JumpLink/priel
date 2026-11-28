/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-view-switcher-bin-private.h"

#include <adwaita.h>
#include <math.h>

#include "priel-stylesheet-private.h"
#include "priel-view-pager-private.h"

/**
 * PrielViewSwitcherBin:
 *
 * A container that lets the selection of a view switcher follow the finger of a
 * [class@Priel.ViewPager].
 *
 * Put an [class@Adw.ViewSwitcher], an [class@Adw.ViewSwitcherBar] or a widget that holds one,
 * such as a header bar, into the bin and set [property@Priel.ViewSwitcherBin:pager]. While a page
 * slides, the bin draws the selection between the two buttons. At rest, and whenever it cannot
 * tell which button belongs to which page, the switcher is the stock one.
 *
 * Any number of bins may name one pager. A bin whose switcher is not mapped does nothing.
 *
 * # CSS nodes
 *
 * ```
 * view-switcher-bin[.sliding|.landed]
 * ├── widget.indicator
 * ╰── <child>
 * ```
 *
 * The `indicator` is a private node. It is child-visible only while the bin has the class
 * `sliding`, and takes the bounds that lie between the buttons of the two pages.
 *
 * # Accessibility
 *
 * `PrielViewSwitcherBin` uses the `GTK_ACCESSIBLE_ROLE_GROUP` role. The indicator uses
 * `GTK_ACCESSIBLE_ROLE_PRESENTATION`: the selected state of the switcher says which page is
 * current.
 */

/* The private node that draws the selection. */
#define PRIEL_TYPE_VIEW_INDICATOR (priel_view_indicator_get_type ())
G_DECLARE_FINAL_TYPE (PrielViewIndicator, priel_view_indicator, PRIEL, VIEW_INDICATOR, GtkWidget)

struct _PrielViewIndicator
{
  GtkWidget parent_instance;
};

G_DEFINE_FINAL_TYPE (PrielViewIndicator, priel_view_indicator, GTK_TYPE_WIDGET)

static void
priel_view_indicator_class_init (PrielViewIndicatorClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  gtk_widget_class_set_css_name (widget_class, "widget");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_PRESENTATION);
}

static void
priel_view_indicator_init (PrielViewIndicator *self)
{
  gtk_widget_add_css_class (GTK_WIDGET (self), "indicator");
  gtk_widget_set_can_target (GTK_WIDGET (self), FALSE);
}

struct _PrielViewSwitcherBin
{
  GtkWidget parent_instance;

  GtkWidget      *child;
  PrielViewPager *pager;
  GtkWidget      *indicator;

  GtkWidget      *switcher; /* weak, taken at the start of a slide */
  gboolean        sliding;
  gboolean        landed;
  double          fraction;
  graphene_rect_t bounds;
  gulong          paint_id;
  GdkFrameClock  *paint_clock;
};

enum {
  PROP_0,
  PROP_CHILD,
  PROP_PAGER,
  N_PROPS,
};

static GParamSpec *props[N_PROPS];

static void priel_view_switcher_bin_buildable_init (GtkBuildableIface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (PrielViewSwitcherBin, priel_view_switcher_bin, GTK_TYPE_WIDGET, G_IMPLEMENT_INTERFACE (GTK_TYPE_BUILDABLE, priel_view_switcher_bin_buildable_init))

static GtkWidget *
find_switcher (GtkWidget *widget)
{
  if (!widget)
    return NULL;
  if (ADW_IS_VIEW_SWITCHER (widget))
    return widget;

  for (GtkWidget *c = gtk_widget_get_first_child (widget); c; c = gtk_widget_get_next_sibling (c)) {
    GtkWidget *found = find_switcher (c);

    if (found)
      return found;
  }
  return NULL;
}

/* The visible button of the counting page at INDEX, or NULL. The counts must agree (the spec's
 * "Buttons and pages"), else the bin stays out. */
static GtkWidget *
button_at (GtkWidget *switcher,
           int        index)
{
  int at = 0;

  for (GtkWidget *b = gtk_widget_get_first_child (switcher); b; b = gtk_widget_get_next_sibling (b)) {
    if (!gtk_widget_get_visible (b))
      continue;
    if (at++ == index)
      return b;
  }
  return NULL;
}

static int
visible_buttons (GtkWidget *switcher)
{
  int n = 0;

  for (GtkWidget *b = gtk_widget_get_first_child (switcher); b; b = gtk_widget_get_next_sibling (b))
    if (gtk_widget_get_visible (b))
      n++;
  return n;
}

static int
counting_pages (PrielViewPager *pager)
{
  AdwViewStack *stack = priel_view_pager_get_stack (pager);
  GListModel   *model;
  int           n = 0;

  if (!stack)
    return 0;
  model = G_LIST_MODEL (adw_view_stack_get_pages (stack));
  for (guint i = 0; i < g_list_model_get_n_items (model); i++) {
    AdwViewStackPage *page = g_list_model_get_item (model, i);

    if (priel_view_pager_get_page_index (pager, adw_view_stack_page_get_child (page)) >= 0)
      n++;
    g_object_unref (page);
  }
  g_object_unref (model);

  return n;
}

static void
clear_paint (PrielViewSwitcherBin *self)
{
  if (self->paint_id && self->paint_clock)
    g_signal_handler_disconnect (self->paint_clock, self->paint_id);
  self->paint_id = 0;
  g_clear_object (&self->paint_clock);
}

static void
after_paint_cb (GdkFrameClock *clock  G_GNUC_UNUSED,
                PrielViewSwitcherBin *self)
{
  clear_paint (self);
  if (self->landed) {
    self->landed = FALSE;
    gtk_widget_remove_css_class (GTK_WIDGET (self), "landed");
  }
}

void
priel_view_switcher_bin_slide_begin (PrielViewSwitcherBin *self)
{
  GtkWidget    *switcher;
  AdwViewStack *stack;

  clear_paint (self);
  if (self->landed) {
    self->landed = FALSE;
    gtk_widget_remove_css_class (GTK_WIDGET (self), "landed");
  }

  g_clear_weak_pointer (&self->switcher);
  self->fraction = 0;
  if (!self->pager)
    return;

  stack = priel_view_pager_get_stack (self->pager);
  switcher = find_switcher (self->child);
  if (!switcher || !stack || !gtk_widget_get_mapped (switcher) ||
      adw_view_switcher_get_stack (ADW_VIEW_SWITCHER (switcher)) != stack ||
      visible_buttons (switcher) != counting_pages (self->pager))
    return;

  g_set_weak_pointer (&self->switcher, switcher);
  self->sliding = TRUE;
  gtk_widget_add_css_class (GTK_WIDGET (self), "sliding");
  gtk_widget_set_child_visible (self->indicator, TRUE);
  gtk_widget_queue_allocate (GTK_WIDGET (self));
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

void
priel_view_switcher_bin_slide_update (PrielViewSwitcherBin *self)
{
  if (!self->sliding)
    return;
  gtk_widget_queue_allocate (GTK_WIDGET (self));
}

void
priel_view_switcher_bin_slide_end (PrielViewSwitcherBin *self)
{
  GdkFrameClock *clock;

  if (!self->sliding)
    return;

  self->sliding = FALSE;
  g_clear_weak_pointer (&self->switcher);
  gtk_widget_remove_css_class (GTK_WIDGET (self), "sliding");
  gtk_widget_set_child_visible (self->indicator, FALSE);
  gtk_widget_queue_allocate (GTK_WIDGET (self));

  clock = gtk_widget_get_frame_clock (GTK_WIDGET (self));
  if (!clock || !gtk_widget_get_mapped (GTK_WIDGET (self)))
    return;

  self->landed = TRUE;
  gtk_widget_add_css_class (GTK_WIDGET (self), "landed");
  self->paint_clock = g_object_ref (clock);
  self->paint_id = g_signal_connect (clock, "after-paint", G_CALLBACK (after_paint_cb), self);
  gdk_frame_clock_request_phase (clock, GDK_FRAME_CLOCK_PHASE_AFTER_PAINT);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

gboolean
priel_view_switcher_bin_is_sliding (PrielViewSwitcherBin *self)
{
  return self->sliding;
}

gboolean
priel_view_switcher_bin_is_landed (PrielViewSwitcherBin *self)
{
  return self->landed;
}

double
priel_view_switcher_bin_get_fraction (PrielViewSwitcherBin *self)
{
  return self->fraction;
}

gboolean
priel_view_switcher_bin_get_indicator_bounds (PrielViewSwitcherBin *self,
                                              graphene_rect_t      *bounds)
{
  if (!self->sliding)
    return FALSE;
  *bounds = self->bounds;
  return TRUE;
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
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (widget);

  *minimum = *natural = 0;
  *minimum_baseline = *natural_baseline = -1;
  if (self->child && gtk_widget_should_layout (self->child))
    gtk_widget_measure (self->child, orientation, for_size, minimum, natural,
                        minimum_baseline, natural_baseline);
}

static gboolean
button_bounds (PrielViewSwitcherBin *self,
               GtkWidget            *page,
               graphene_rect_t      *out)
{
  GtkWidget *button;
  int        index;

  if (!self->switcher || !page)
    return FALSE;
  index = priel_view_pager_get_page_index (self->pager, page);
  button = index < 0 ? NULL : button_at (self->switcher, index);

  return button && gtk_widget_compute_bounds (button, GTK_WIDGET (self), out);
}

static void
size_allocate (GtkWidget *widget,
               int        width,
               int        height,
               int        baseline)
{
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (widget);

  if (self->child && gtk_widget_should_layout (self->child))
    gtk_widget_allocate (self->child, width, height, baseline, NULL);

  if (!self->sliding)
    return;

  {
    GtkWidget      *start = NULL, *neighbour = NULL;
    double          fraction = 0;
    graphene_rect_t a, b;

    if (!self->pager || !priel_view_pager_get_slide (self->pager, &start, &neighbour, &fraction) ||
        !button_bounds (self, start, &a)) {
      gtk_widget_set_child_visible (self->indicator, FALSE);
      return;
    }
    if (!neighbour || !button_bounds (self, neighbour, &b))
      b = a, fraction = 0;

    self->fraction = fraction;
    self->bounds = GRAPHENE_RECT_INIT (
        round (a.origin.x + (b.origin.x - a.origin.x) * fraction),
        round (a.origin.y + (b.origin.y - a.origin.y) * fraction),
        round (a.size.width + (b.size.width - a.size.width) * fraction),
        round (a.size.height + (b.size.height - a.size.height) * fraction));
    gtk_widget_set_child_visible (self->indicator, TRUE);
    gtk_widget_allocate (self->indicator, (int) self->bounds.size.width, (int) self->bounds.size.height, -1,
                         gsk_transform_translate (NULL, &self->bounds.origin));
  }
}

static void
snapshot (GtkWidget   *widget,
          GtkSnapshot *snapshot)
{
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (widget);

  if (self->sliding && gtk_widget_get_child_visible (self->indicator))
    gtk_widget_snapshot_child (widget, self->indicator, snapshot);
  if (self->child)
    gtk_widget_snapshot_child (widget, self->child, snapshot);
}

static void
unmap (GtkWidget *widget)
{
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (widget);

  clear_paint (self);
  if (self->landed) {
    self->landed = FALSE;
    gtk_widget_remove_css_class (widget, "landed");
  }
  GTK_WIDGET_CLASS (priel_view_switcher_bin_parent_class)->unmap (widget);
}

static void
realize (GtkWidget *widget)
{
  GTK_WIDGET_CLASS (priel_view_switcher_bin_parent_class)->realize (widget);
  priel_stylesheet_add (gtk_widget_get_display (widget), "view-pager");
}

static void
dispose (GObject *object)
{
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (object);

  clear_paint (self);
  g_clear_weak_pointer (&self->switcher);
  priel_view_switcher_bin_set_pager (self, NULL);
  if (self->indicator) {
    gtk_widget_unparent (self->indicator);
    self->indicator = NULL;
  }
  g_clear_pointer (&self->child, gtk_widget_unparent);

  G_OBJECT_CLASS (priel_view_switcher_bin_parent_class)->dispose (object);
}

static void
get_property (GObject    *object,
              guint       prop_id,
              GValue     *value,
              GParamSpec *pspec)
{
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (object);

  switch (prop_id) {
  case PROP_CHILD:
    g_value_set_object (value, self->child);
    break;
  case PROP_PAGER:
    g_value_set_object (value, self->pager);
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
  PrielViewSwitcherBin *self = PRIEL_VIEW_SWITCHER_BIN (object);

  switch (prop_id) {
  case PROP_CHILD:
    priel_view_switcher_bin_set_child (self, g_value_get_object (value));
    break;
  case PROP_PAGER:
    priel_view_switcher_bin_set_pager (self, g_value_get_object (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
priel_view_switcher_bin_class_init (PrielViewSwitcherBinClass *klass)
{
  GObjectClass   *object_class = G_OBJECT_CLASS (klass);
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  object_class->dispose = dispose;
  object_class->get_property = get_property;
  object_class->set_property = set_property;

  widget_class->measure = measure;
  widget_class->size_allocate = size_allocate;
  widget_class->snapshot = snapshot;
  widget_class->realize = realize;
  widget_class->unmap = unmap;

  /**
   * PrielViewSwitcherBin:child:
   *
   * The switcher, or the widget that holds one.
   */
  props[PROP_CHILD] = g_param_spec_object ("child", NULL, NULL, GTK_TYPE_WIDGET,
                                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  /**
   * PrielViewSwitcherBin:pager:
   *
   * The pager whose slide the selection follows.
   *
   * The bin keeps a reference to it.
   */
  props[PROP_PAGER] = g_param_spec_object ("pager", NULL, NULL, PRIEL_TYPE_VIEW_PAGER,
                                           G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY | G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);

  gtk_widget_class_set_css_name (widget_class, "view-switcher-bin");
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_GROUP);
}

static void
priel_view_switcher_bin_init (PrielViewSwitcherBin *self)
{
  self->indicator = g_object_new (PRIEL_TYPE_VIEW_INDICATOR, NULL);
  gtk_widget_set_parent (self->indicator, GTK_WIDGET (self));
  gtk_widget_set_child_visible (self->indicator, FALSE);
}

static void
add_child (GtkBuildable       *buildable,
           GtkBuilder *builder G_GNUC_UNUSED,
           GObject            *child,
           const char *type    G_GNUC_UNUSED)
{
  if (GTK_IS_WIDGET (child))
    priel_view_switcher_bin_set_child (PRIEL_VIEW_SWITCHER_BIN (buildable), GTK_WIDGET (child));
}

static void
priel_view_switcher_bin_buildable_init (GtkBuildableIface *iface)
{
  iface->add_child = add_child;
}

/**
 * priel_view_switcher_bin_new:
 *
 * Creates a new `PrielViewSwitcherBin`.
 *
 * Returns: (transfer floating): the new bin
 */
GtkWidget *
priel_view_switcher_bin_new (void)
{
  return g_object_new (PRIEL_TYPE_VIEW_SWITCHER_BIN, NULL);
}

/**
 * priel_view_switcher_bin_get_child:
 * @self: a bin
 *
 * Gets the child.
 *
 * Returns: (transfer none) (nullable): the child
 */
GtkWidget *
priel_view_switcher_bin_get_child (PrielViewSwitcherBin *self)
{
  g_return_val_if_fail (PRIEL_IS_VIEW_SWITCHER_BIN (self), NULL);

  return self->child;
}

/**
 * priel_view_switcher_bin_set_child:
 * @self: a bin
 * @child: (nullable): the switcher, or a widget that holds one
 *
 * Sets the child.
 */
void
priel_view_switcher_bin_set_child (PrielViewSwitcherBin *self,
                                   GtkWidget            *child)
{
  g_return_if_fail (PRIEL_IS_VIEW_SWITCHER_BIN (self));
  g_return_if_fail (child == NULL || GTK_IS_WIDGET (child));

  if (self->child == child)
    return;

  priel_view_switcher_bin_slide_end (self);
  if (self->child)
    gtk_widget_unparent (self->child);
  self->child = child;
  if (child)
    gtk_widget_set_parent (child, GTK_WIDGET (self));
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_CHILD]);
}

/**
 * priel_view_switcher_bin_get_pager:
 * @self: a bin
 *
 * Gets the pager.
 *
 * Returns: (transfer none) (nullable): the pager
 */
PrielViewPager *
priel_view_switcher_bin_get_pager (PrielViewSwitcherBin *self)
{
  g_return_val_if_fail (PRIEL_IS_VIEW_SWITCHER_BIN (self), NULL);

  return self->pager;
}

/**
 * priel_view_switcher_bin_set_pager:
 * @self: a bin
 * @pager: (nullable): the pager whose slide the selection follows
 *
 * Sets the pager.
 */
void
priel_view_switcher_bin_set_pager (PrielViewSwitcherBin *self,
                                   PrielViewPager       *pager)
{
  g_return_if_fail (PRIEL_IS_VIEW_SWITCHER_BIN (self));
  g_return_if_fail (pager == NULL || PRIEL_IS_VIEW_PAGER (pager));

  if (self->pager == pager)
    return;

  priel_view_switcher_bin_slide_end (self);
  if (self->pager) {
    priel_view_pager_remove_bin (self->pager, self);
    g_object_unref (self->pager);
  }
  self->pager = pager ? g_object_ref (pager) : NULL;
  if (pager)
    priel_view_pager_add_bin (pager, self);
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_PAGER]);
}
