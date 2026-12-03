/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "demo-large-title.h"
#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The Photos app of P73 (docs/plan/v2/p73-app-suite.md): a grid of generated photos in sections by
 * month, a selection mode, and a viewer that behaves like GNOME's Loupe. */
#define DEMO_TYPE_PHOTOS (demo_photos_get_type ())
G_DECLARE_FINAL_TYPE (DemoPhotos, demo_photos, DEMO, PHOTOS, AdwNavigationPage)

DemoPhotos *demo_photos_new (void);

/* Whether the mouse drags the lists. Rebuilds the pages when it changed. */
void demo_photos_set_mouse_drag (DemoPhotos *self,
                                 gboolean    mouse_drag);

/* For the self-test: the pieces a touch is aimed at, and what the viewer shows. */
typedef struct
{
  GtkWidget      *scroller;
  GtkAdjustment  *vadjustment;
  GtkWidget      *viewer;
  GtkWidget      *header;
  GtkWidget      *title_widget;
  DemoLargeTitle *large_title;
  guint           n_photos;
  guint           n_selected;
  gboolean        selecting;
  gboolean        viewer_open;
  gboolean        chrome_visible;
  guint           viewer_index;
  double          viewer_zoom;
  gboolean        viewer_settled;
  /* The picture and the window it shows through, in the viewer's coordinates. */
  graphene_rect_t picture, clip;
} DemoPhotosParts;

void       demo_photos_get_parts (DemoPhotos      *self,
                                  DemoPhotosParts *parts);
GtkWidget *demo_photos_get_tile (DemoPhotos *self,
                                 guint       photo);
/* Open the viewer on the photo at POSITION, and close it, as a tap and a back button do. */
void demo_photos_open_viewer (DemoPhotos *self,
                              guint       position);
void demo_photos_close_viewer (DemoPhotos *self);
/* A pinch by SCALE about the middle of the viewer, as two fingers would make it. */
void demo_photos_pinch (DemoPhotos *self,
                        double      scale);

G_END_DECLS
