/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "adw-swipeable-fixture.h"

struct _SwipeableFixture
{
  GtkBox parent_instance;

  double distance;
  int    first;
  int    last;
};

static void swipeable_init (AdwSwipeableInterface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (SwipeableFixture, swipeable_fixture, GTK_TYPE_BOX, G_IMPLEMENT_INTERFACE (ADW_TYPE_SWIPEABLE, swipeable_init))

static double
get_distance (AdwSwipeable *swipeable)
{
  return SWIPEABLE_FIXTURE (swipeable)->distance;
}

static double *
get_snap_points (AdwSwipeable *swipeable,
                 int          *n_points)
{
  SwipeableFixture *self = SWIPEABLE_FIXTURE (swipeable);
  int               n = self->last - self->first + 1;
  double           *points = g_new (double, n);

  for (int i = 0; i < n; i++)
    points[i] = self->first + i;
  *n_points = n;
  return points;
}

static double
get_progress (AdwSwipeable *swipeable G_GNUC_UNUSED)
{
  return 0;
}

static void
get_swipe_area (AdwSwipeable                    *swipeable,
                AdwNavigationDirection direction G_GNUC_UNUSED,
                gboolean is_drag                 G_GNUC_UNUSED,
                GdkRectangle                    *rect)
{
  *rect = (GdkRectangle){ 0, 0, gtk_widget_get_width (GTK_WIDGET (swipeable)),
                          gtk_widget_get_height (GTK_WIDGET (swipeable)) };
}

static void
swipeable_init (AdwSwipeableInterface *iface)
{
  iface->get_distance = get_distance;
  iface->get_snap_points = get_snap_points;
  iface->get_progress = get_progress;
  iface->get_cancel_progress = get_progress;
  iface->get_swipe_area = get_swipe_area;
}

static void
swipeable_fixture_class_init (SwipeableFixtureClass *klass G_GNUC_UNUSED)
{
}

static void
swipeable_fixture_init (SwipeableFixture *self G_GNUC_UNUSED)
{
}

GtkWidget *
swipeable_fixture_new (double distance,
                       int    first,
                       int    last)
{
  SwipeableFixture *self = g_object_new (SWIPEABLE_TYPE_FIXTURE, "orientation", GTK_ORIENTATION_VERTICAL,
                                         "hexpand", TRUE, "vexpand", TRUE, NULL);

  self->distance = distance;
  self->first = first;
  self->last = last;
  return GTK_WIDGET (self);
}
