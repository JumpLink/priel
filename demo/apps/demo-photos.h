/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The Photos app of P73 (docs/plan/v2/p73-app-suite.md): a grid of generated photos in sections by
 * month, a selection mode, and a viewer that behaves like GNOME's Loupe. */
#define DEMO_TYPE_PHOTOS (demo_photos_get_type ())
G_DECLARE_FINAL_TYPE (DemoPhotos, demo_photos, DEMO, PHOTOS, AdwNavigationPage)

DemoPhotos *demo_photos_new (void);

/* What scrolls the grid, and whether the mouse drags it. Rebuilds the scroller when it changed. */
void demo_photos_set_engine (DemoPhotos     *self,
                             PrielDemoEngine engine,
                             gboolean        mouse_drag);

/* For the self-test: the pieces a touch is aimed at, and what the viewer shows. */
typedef struct
{
  GtkWidget     *scroller;
  GtkAdjustment *vadjustment;
  GtkWidget     *viewer;
  guint          n_photos;
  guint          n_selected;
  gboolean       selecting;
  gboolean       viewer_open;
  gboolean       chrome_visible;
  guint          viewer_index;
  double         viewer_zoom;
} DemoPhotosParts;

void       demo_photos_get_parts (DemoPhotos      *self,
                                  DemoPhotosParts *parts);
GtkWidget *demo_photos_get_tile (DemoPhotos *self,
                                 guint       photo);
/* A pinch by SCALE about the middle of the viewer, as two fingers would make it. */
void demo_photos_pinch (DemoPhotos *self,
                        double      scale);

G_END_DECLS
