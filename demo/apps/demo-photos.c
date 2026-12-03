/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-photos.h"

#include <glib/gi18n.h>
#include <math.h>

#include "demo-haptics.h"
#include "demo-large-title.h"
#include "priel-pinned-header-private.h"
#include "priel-scroll-view-private.h"

#define N_PHOTOS 120
#define PER_ROW 3
#define PAGE_GAP 12
#define ZOOM_MAX 4.0
#define ZOOM_DOUBLE 2.5
#define RESIST 0.35

static const guint month_sizes[12] = { 14, 9, 12, 7, 11, 10, 8, 13, 9, 10, 8, 9 };
static guint       photo_month[N_PHOTOS];

static double
lerp (double a,
      double b,
      double t)
{
  return a + (b - a) * t;
}

/* Past the limit a finger moves the content by a third, as the rubber band of the other blocks. */
static double
resist (double d,
        double lo,
        double hi)
{
  if (d > hi)
    return hi + (d - hi) * RESIST;
  if (d < lo)
    return lo + (d - lo) * RESIST;
  return d;
}

static void
init_months (void)
{
  guint p = 0;

  if (photo_month[N_PHOTOS - 1])
    return;
  for (guint m = 0; m < G_N_ELEMENTS (month_sizes); m++)
    for (guint k = 0; k < month_sizes[m]; k++)
      photo_month[p++] = m;
}

/* ---- the generated photos ---- */

static double
hash01 (int photo,
        int k)
{
  double x = sin (photo * 12.9898 + k * 78.233) * 43758.5453;

  return x - floor (x);
}

static void
hsv_rgb (double  h,
         double  s,
         double  v,
         double *r,
         double *g,
         double *b)
{
  double c, x, m;
  int    sector;

  h = fmod (h, 360);
  if (h < 0)
    h += 360;
  c = v * s;
  x = c * (1 - fabs (fmod (h / 60, 2) - 1));
  m = v - c;
  sector = (int) (h / 60);
  switch (sector) {
  case 0:
    *r = c;
    *g = x;
    *b = 0;
    break;
  case 1:
    *r = x;
    *g = c;
    *b = 0;
    break;
  case 2:
    *r = 0;
    *g = c;
    *b = x;
    break;
  case 3:
    *r = 0;
    *g = x;
    *b = c;
    break;
  case 4:
    *r = x;
    *g = 0;
    *b = c;
    break;
  default:
    *r = c;
    *g = 0;
    *b = x;
    break;
  }
  *r += m;
  *g += m;
  *b += m;
}

static void
stop (cairo_pattern_t *pattern,
      double           offset,
      double           h,
      double           s,
      double           v)
{
  double r, g, b;

  hsv_rgb (h, s, v, &r, &g, &b);
  cairo_pattern_add_color_stop_rgb (pattern, offset, r, g, b);
}

static gboolean
photo_portrait (int photo)
{
  return photo % 5 == 0;
}

/* Sky, a sun or moon, clouds and three hills: six themes, each photo its own jitter. */
static void
paint_photo (cairo_t *cr,
             double   w,
             double   h,
             int      photo)
{
  static const double hues[6] = { 18, 125, 205, 38, 255, 190 };
  int                 theme = photo % 6;
  gboolean            night = theme == 4;
  double              hue = hues[theme] + (hash01 (photo, 0) - 0.5) * 30;
  cairo_pattern_t    *sky = cairo_pattern_create_linear (0, 0, 0, h);
  cairo_pattern_t    *glow;
  double              cx = w * (0.2 + 0.6 * hash01 (photo, 1));
  double              cy = h * (0.2 + 0.2 * hash01 (photo, 2));
  double              rad = h * (0.05 + 0.05 * hash01 (photo, 3));
  double              r, g, b;

  stop (sky, 0, hue - 25, 0.65, night ? 0.2 : 0.55);
  stop (sky, 0.55, hue, 0.5, night ? 0.35 : 0.85);
  stop (sky, 1, hue + 25, 0.35, night ? 0.5 : 0.98);
  cairo_set_source (cr, sky);
  cairo_paint (cr);
  cairo_pattern_destroy (sky);

  glow = cairo_pattern_create_radial (cx, cy, rad * 0.3, cx, cy, rad * 4);
  cairo_pattern_add_color_stop_rgba (glow, 0, 1, 1, 0.9, 0.55);
  cairo_pattern_add_color_stop_rgba (glow, 1, 1, 1, 0.9, 0);
  cairo_set_source (cr, glow);
  cairo_paint (cr);
  cairo_pattern_destroy (glow);
  cairo_set_source_rgba (cr, 1, 0.98, night ? 0.85 : 0.8, 0.95);
  cairo_arc (cr, cx, cy, rad, 0, 2 * G_PI);
  cairo_fill (cr);

  for (int i = 0; i < 3; i++) {
    double x = w * hash01 (photo, 10 + i), y = h * (0.12 + 0.3 * hash01 (photo, 20 + i));
    double sx = w * (0.08 + 0.1 * hash01 (photo, 30 + i));

    cairo_save (cr);
    cairo_translate (cr, x, y);
    cairo_scale (cr, sx, sx * 0.3);
    cairo_set_source_rgba (cr, 1, 1, 1, night ? 0.1 : 0.28);
    cairo_arc (cr, 0, 0, 1, 0, 2 * G_PI);
    cairo_fill (cr);
    cairo_restore (cr);
  }

  for (int l = 0; l < 3; l++) {
    double y0 = h * (0.55 + 0.12 * l + 0.06 * hash01 (photo, 40 + l));
    double a = h * (0.06 + 0.12 * hash01 (photo, 50 + l)), c = h * (0.04 + 0.1 * hash01 (photo, 60 + l));

    cairo_move_to (cr, 0, y0);
    cairo_curve_to (cr, w * 0.3, y0 - a, w * 0.6, y0 + c, w, y0 - h * 0.04 * hash01 (photo, 70 + l));
    cairo_line_to (cr, w, h);
    cairo_line_to (cr, 0, h);
    cairo_close_path (cr);
    hsv_rgb (hue + 12 * l + (theme == 1 ? 10 : 0), 0.45 + 0.1 * l, (night ? 0.28 : 0.66) - 0.17 * l, &r, &g, &b);
    cairo_set_source_rgb (cr, r, g, b);
    cairo_fill (cr);
  }
}

static GdkTexture *
render_texture (int photo,
                int long_side)
{
  gboolean         portrait = photo_portrait (photo);
  int              w = portrait ? long_side * 2 / 3 : long_side;
  int              h = portrait ? long_side : long_side * 2 / 3;
  cairo_surface_t *surface = cairo_image_surface_create (CAIRO_FORMAT_ARGB32, w, h);
  cairo_t         *cr = cairo_create (surface);
  GdkTexture      *texture;
  g_autoptr (GBytes) bytes = NULL;
  int stride;

  cairo_scale (cr, w / (portrait ? 800.0 : 1200.0), h / (portrait ? 1200.0 : 800.0));
  paint_photo (cr, portrait ? 800 : 1200, portrait ? 1200 : 800, photo);
  cairo_destroy (cr);
  cairo_surface_flush (surface);
  stride = cairo_image_surface_get_stride (surface);
  bytes = g_bytes_new (cairo_image_surface_get_data (surface), (gsize) stride * h);
  texture = gdk_memory_texture_new (w, h,
                                    G_BYTE_ORDER == G_LITTLE_ENDIAN ? GDK_MEMORY_B8G8R8A8_PREMULTIPLIED
                                                                    : GDK_MEMORY_A8R8G8B8_PREMULTIPLIED,
                                    bytes, stride);
  cairo_surface_destroy (surface);

  return texture;
}

static GHashTable *small_cache, *big_cache;
static GQueue      big_order = G_QUEUE_INIT;

/* The tiles' pictures, kept; the viewer's, the last eight. */
static GdkTexture *
texture_small (int photo)
{
  GdkTexture *texture;

  if (!small_cache)
    small_cache = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL, g_object_unref);
  texture = g_hash_table_lookup (small_cache, GINT_TO_POINTER (photo + 1));
  if (!texture) {
    texture = render_texture (photo, 360);
    g_hash_table_insert (small_cache, GINT_TO_POINTER (photo + 1), texture);
  }

  return texture;
}

static GdkTexture *
texture_big (int photo)
{
  GdkTexture *texture;

  if (!big_cache)
    big_cache = g_hash_table_new_full (g_direct_hash, g_direct_equal, NULL, g_object_unref);
  texture = g_hash_table_lookup (big_cache, GINT_TO_POINTER (photo + 1));
  if (!texture) {
    texture = render_texture (photo, 1800);
    g_hash_table_insert (big_cache, GINT_TO_POINTER (photo + 1), texture);
    g_queue_push_tail (&big_order, GINT_TO_POINTER (photo + 1));
    if (g_queue_get_length (&big_order) > 8)
      g_hash_table_remove (big_cache, g_queue_pop_head (&big_order));
  }

  return texture;
}

/* ---- a tile: a square cut of one photo ---- */

#define DEMO_TYPE_PICTURE (demo_picture_get_type ())
G_DECLARE_FINAL_TYPE (DemoPicture, demo_picture, DEMO, PICTURE, GtkWidget)

struct _DemoPicture
{
  GtkWidget parent_instance;
  int       photo;
  gboolean  selected;
};

G_DEFINE_FINAL_TYPE (DemoPicture, demo_picture, GTK_TYPE_WIDGET)

static GtkSizeRequestMode
demo_picture_get_request_mode (GtkWidget *widget G_GNUC_UNUSED)
{
  return GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
demo_picture_measure (GtkWidget *widget          G_GNUC_UNUSED,
                      GtkOrientation orientation G_GNUC_UNUSED,
                      int                        for_size,
                      int                       *minimum,
                      int                       *natural,
                      int                       *minimum_baseline,
                      int                       *natural_baseline)
{
  int size = for_size > 0 ? for_size : 40;

  *minimum = orientation == GTK_ORIENTATION_VERTICAL ? size : 40;
  *natural = orientation == GTK_ORIENTATION_VERTICAL ? size : 120;
  *minimum_baseline = *natural_baseline = -1;
}

static void
demo_picture_snapshot (GtkWidget   *widget,
                       GtkSnapshot *snapshot)
{
  DemoPicture    *self = DEMO_PICTURE (widget);
  double          w = gtk_widget_get_width (widget), h = gtk_widget_get_height (widget);
  double          inset = self->selected ? MIN (w, h) * 0.1 : 0;
  double          aw = w - 2 * inset, ah = h - 2 * inset, pw, ph, s;
  GdkTexture     *texture;
  graphene_rect_t clip;

  if (self->photo < 0)
    return;
  texture = texture_small (self->photo);
  pw = gdk_texture_get_width (texture);
  ph = gdk_texture_get_height (texture);
  s = MAX (aw / pw, ah / ph);
  graphene_rect_init (&clip, inset, inset, aw, ah);
  gtk_snapshot_push_clip (snapshot, &clip);
  gtk_snapshot_append_scaled_texture (snapshot, texture, GSK_SCALING_FILTER_TRILINEAR,
                                      &GRAPHENE_RECT_INIT (inset + (aw - pw * s) / 2, inset + (ah - ph * s) / 2, pw * s, ph * s));
  gtk_snapshot_pop (snapshot);
}

static void
demo_picture_class_init (DemoPictureClass *klass)
{
  GtkWidgetClass *widget_class = GTK_WIDGET_CLASS (klass);

  widget_class->get_request_mode = demo_picture_get_request_mode;
  widget_class->measure = demo_picture_measure;
  widget_class->snapshot = demo_picture_snapshot;
  gtk_widget_class_set_accessible_role (widget_class, GTK_ACCESSIBLE_ROLE_IMG);
}

static void
demo_picture_init (DemoPicture *self)
{
  self->photo = -1;
  gtk_widget_set_hexpand (GTK_WIDGET (self), TRUE);
  gtk_widget_set_overflow (GTK_WIDGET (self), GTK_OVERFLOW_HIDDEN);
}

static void
demo_picture_set (DemoPicture *self,
                  int          photo,
                  gboolean     selected)
{
  if (self->photo == photo && self->selected == selected)
    return;
  self->photo = photo;
  self->selected = selected;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

/* ---- the viewer's canvas: the picture, its paging, zoom, pan and dismiss ---- */

typedef enum {
  EV_CHROME,
  EV_INDEX,
  EV_CLOSED,
} CanvasEvent;

typedef gboolean (*TileRectFunc) (gpointer         data,
                                  guint            index,
                                  graphene_rect_t *rect);
typedef void (*NotifyFunc) (gpointer    data,
                            CanvasEvent event);

/* Everything the finger and the spring move. PAGE: the sideways offset; DX, DY: the dismiss drag;
 * T: the backdrop and the shrink; H: how far the picture has left its tile (0 in the tile, 1 on
 * screen); ZOOM, PX, PY: the zoom and the pan of the current picture. */
typedef struct
{
  double page, dx, dy, t, h, zoom, px, py;
} View;

typedef enum {
  AXIS_NONE,
  AXIS_PAGE,
  AXIS_DISMISS,
  AXIS_PAN,
} Axis;

#define DEMO_TYPE_CANVAS (demo_canvas_get_type ())
G_DECLARE_FINAL_TYPE (DemoCanvas, demo_canvas, DEMO, CANVAS, GtkWidget)

struct _DemoCanvas
{
  GtkWidget parent_instance;

  const int *photos;
  guint      n, index;
  gboolean   open, closing, chrome;
  View       v, from, to;
  int        commit_dir;

  graphene_rect_t hero;
  gboolean        have_hero;
  TileRectFunc    tile_rect;
  NotifyFunc      notify;
  gpointer        data;

  AdwAnimation *anim;
  void (*after) (DemoCanvas *self);

  Axis     axis;
  View     start;
  double   base_x, base_y, last_x, last_y, vel_x, vel_y;
  guint32  last_time;
  gboolean pinching, ignore_drag;
  double   zoom0, pan0_x, pan0_y, f0_x, f0_y;
  guint    tap_id, idle_id;
  gint64   last_tap;
  double   tap_x, tap_y;
};

G_DEFINE_FINAL_TYPE (DemoCanvas, demo_canvas, GTK_TYPE_WIDGET)

static void
photo_aspect (int     photo,
              double *pw,
              double *ph)
{
  *pw = photo_portrait (photo) ? 2 : 3;
  *ph = photo_portrait (photo) ? 3 : 2;
}

static int
photo_at (DemoCanvas *self,
          guint       i)
{
  return self->photos[i];
}

static void
fit_rect (DemoCanvas      *self,
          int              photo,
          double           zoom,
          double           px,
          double           py,
          graphene_rect_t *r)
{
  double W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self)), pw, ph, s;

  photo_aspect (photo, &pw, &ph);
  s = MIN (W / pw, H / ph) * zoom;
  graphene_rect_init (r, (W - pw * s) / 2 + px, (H - ph * s) / 2 + py, pw * s, ph * s);
}

static void
pan_limits (DemoCanvas *self,
            double      zoom,
            double     *mx,
            double     *my)
{
  graphene_rect_t r;

  fit_rect (self, photo_at (self, self->index), zoom, 0, 0, &r);
  *mx = MAX (0, (r.size.width - gtk_widget_get_width (GTK_WIDGET (self))) / 2);
  *my = MAX (0, (r.size.height - gtk_widget_get_height (GTK_WIDGET (self))) / 2);
}

static void
current_rects (DemoCanvas      *self,
               graphene_rect_t *pic,
               graphene_rect_t *clip)
{
  double          W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));
  int             photo = photo_at (self, self->index);
  double          h = CLAMP (self->v.h, 0, 1), t = CLAMP (self->v.t, 0, 1), pw, ph, cs, w, hh, cx, cy;
  double          shrink = 1 - 0.5 * (1 - t) * h;
  graphene_rect_t fit, tile;

  fit_rect (self, photo, self->v.zoom, self->v.px, self->v.py, &fit);
  if (self->have_hero)
    tile = self->hero;
  else
    graphene_rect_init (&tile, W * 0.35, H * 0.4, W * 0.3, W * 0.3);
  photo_aspect (photo, &pw, &ph);
  cs = MAX (tile.size.width / pw, tile.size.height / ph);
  w = lerp (pw * cs, fit.size.width, h) * shrink;
  hh = lerp (ph * cs, fit.size.height, h) * shrink;
  cx = lerp (tile.origin.x + tile.size.width / 2, fit.origin.x + fit.size.width / 2, h) + self->v.page + self->v.dx;
  cy = lerp (tile.origin.y + tile.size.height / 2, fit.origin.y + fit.size.height / 2, h) + self->v.dy;
  graphene_rect_init (pic, cx - w / 2, cy - hh / 2, w, hh);
  graphene_rect_init (clip,
                      lerp (tile.origin.x, 0, h) + self->v.dx * (1 - h),
                      lerp (tile.origin.y, 0, h) + self->v.dy * (1 - h),
                      lerp (tile.size.width, W, h),
                      lerp (tile.size.height, H, h));
}

static gboolean canvas_fades (DemoCanvas *self);

static void
demo_canvas_snapshot (GtkWidget   *widget,
                      GtkSnapshot *snapshot)
{
  DemoCanvas     *self = DEMO_CANVAS (widget);
  double          W = gtk_widget_get_width (widget), H = gtk_widget_get_height (widget);
  GdkRGBA         bg;
  graphene_rect_t pic, clip, all;
  gboolean        fade;

  if (!self->open || !self->n)
    return;
  bg = (GdkRGBA){ 0, 0, 0, CLAMP (self->v.t, 0, 1) };
  graphene_rect_init (&all, 0, 0, W, H);
  gtk_snapshot_append_color (snapshot, &bg, &all);

  if (self->v.h >= 1 && fabs (self->v.page) > 0.5) {
    for (int d = -1; d <= 1; d += 2) {
      int i = (int) self->index + d;

      if (i < 0 || i >= (int) self->n)
        continue;
      fit_rect (self, photo_at (self, i), 1, 0, 0, &pic);
      pic.origin.x += self->v.page + d * (W + PAGE_GAP);
      if (pic.origin.x >= W || pic.origin.x + pic.size.width <= 0)
        continue;
      gtk_snapshot_append_scaled_texture (snapshot, texture_big (photo_at (self, i)), GSK_SCALING_FILTER_LINEAR, &pic);
    }
  }

  current_rects (self, &pic, &clip);
  fade = canvas_fades (self) && self->axis != AXIS_DISMISS;
  if (fade)
    gtk_snapshot_push_opacity (snapshot, CLAMP (self->v.t, 0, 1));
  gtk_snapshot_push_clip (snapshot, &clip);
  gtk_snapshot_append_scaled_texture (snapshot, texture_big (photo_at (self, self->index)), GSK_SCALING_FILTER_LINEAR, &pic);
  gtk_snapshot_pop (snapshot);
  if (fade)
    gtk_snapshot_pop (snapshot);
}

/* Reduced motion: the picture stays at its place and the viewer fades, as AdwNavigationView crossfades. */
static gboolean
canvas_reduced_motion (DemoCanvas *self)
{
  int value = 0;

  g_object_get (gtk_widget_get_settings (GTK_WIDGET (self)), "gtk-interface-reduced-motion", &value, NULL);
  return value == GTK_REDUCED_MOTION_REDUCE;
}

/* A picture with no tile to go to, or told not to travel, fades instead. */
static gboolean
canvas_fades (DemoCanvas *self)
{
  return !self->have_hero || canvas_reduced_motion (self);
}

static void
canvas_notify (DemoCanvas *self,
               CanvasEvent event)
{
  if (self->notify)
    self->notify (self->data, event);
}

static void
set_chrome (DemoCanvas *self,
            gboolean    on)
{
  if (self->chrome == on)
    return;
  self->chrome = on;
  canvas_notify (self, EV_CHROME);
}

static gboolean
prerender_cb (gpointer data)
{
  DemoCanvas *self = data;

  self->idle_id = 0;
  if (!self->open)
    return G_SOURCE_REMOVE;
  for (int d = -1; d <= 1; d++) {
    int i = (int) self->index + d;

    if (i >= 0 && i < (int) self->n)
      texture_big (photo_at (self, i));
  }
  gtk_widget_queue_draw (GTK_WIDGET (self));

  return G_SOURCE_REMOVE;
}

static void
queue_prerender (DemoCanvas *self)
{
  if (!self->idle_id)
    self->idle_id = g_idle_add (prerender_cb, self);
}

/* ---- the spring ---- */

static void
anim_tick (double   value,
           gpointer data)
{
  DemoCanvas   *self = data;
  const double *a = (const double *) &self->from, *b = (const double *) &self->to;
  double       *v = (double *) &self->v;

  for (guint i = 0; i < sizeof (View) / sizeof (double); i++)
    v[i] = lerp (a[i], b[i], value);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
anim_done_cb (AdwAnimation *animation G_GNUC_UNUSED,
              DemoCanvas             *self)
{
  void (*after) (DemoCanvas *) = self->after;

  self->v = self->to;
  self->after = NULL;
  gtk_widget_queue_draw (GTK_WIDGET (self));
  if (after)
    after (self);
}

static void
canvas_stop (DemoCanvas *self)
{
  if (self->anim && adw_animation_get_state (self->anim) == ADW_ANIMATION_PLAYING)
    adw_animation_pause (self->anim);
  self->after = NULL;
}

/* The navigation spring of libadwaita: damping 1, mass 1, stiffness 1000. */
static void
settle (DemoCanvas *self,
        View        to,
        void (*after) (DemoCanvas *))
{
  canvas_stop (self);
  g_clear_object (&self->anim);
  self->from = self->v;
  self->to = to;
  self->after = after;
  self->anim = adw_spring_animation_new (GTK_WIDGET (self), 0, 1, adw_spring_params_new (1, 1, 1000),
                                         adw_callback_animation_target_new (anim_tick, self, NULL));
  g_signal_connect (self->anim, "done", G_CALLBACK (anim_done_cb), self);
  adw_animation_play (self->anim);
}

/* Where everything rests: on screen, the zoom inside its limits, the pan inside its edges. */
static View
rest_view (DemoCanvas *self)
{
  View   r = self->v;
  double mx, my;

  r.page = r.dx = r.dy = 0;
  r.t = r.h = 1;
  r.zoom = CLAMP (r.zoom, 1, ZOOM_MAX);
  if (r.zoom < 1.05)
    r.zoom = 1;
  pan_limits (self, r.zoom, &mx, &my);
  r.px = CLAMP (r.px, -mx, mx);
  r.py = CLAMP (r.py, -my, my);

  return r;
}

static void
commit_after (DemoCanvas *self)
{
  self->index += self->commit_dir;
  self->v.page = 0;
  self->v.zoom = 1;
  self->v.px = self->v.py = 0;
  canvas_notify (self, EV_INDEX);
  queue_prerender (self);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
canvas_go (DemoCanvas *self,
           int         dir)
{
  View   to;
  double W = gtk_widget_get_width (GTK_WIDGET (self));

  if (!self->open || self->closing || (dir < 0 && self->index == 0) || (dir > 0 && self->index + 1 >= self->n))
    return;
  to = rest_view (self);
  to.zoom = 1;
  to.px = to.py = 0;
  to.page = -dir * (W + PAGE_GAP);
  self->commit_dir = dir;
  settle (self, to, commit_after);
}

static void
close_after (DemoCanvas *self)
{
  self->open = FALSE;
  self->closing = FALSE;
  gtk_widget_queue_draw (GTK_WIDGET (self));
  canvas_notify (self, EV_CLOSED);
}

static void
canvas_close (DemoCanvas *self)
{
  View to = self->v;

  if (!self->open || self->closing)
    return;
  self->closing = TRUE;
  set_chrome (self, FALSE);
  self->have_hero = self->tile_rect && self->tile_rect (self->data, self->index, &self->hero);
  to.page = to.dx = to.dy = 0;
  to.t = 0;
  to.h = canvas_reduced_motion (self) ? 1 : 0;
  to.zoom = 1;
  to.px = to.py = 0;
  settle (self, to, close_after);
}

static void
open_after (DemoCanvas *self)
{
  queue_prerender (self);
}

static void
canvas_open (DemoCanvas *self,
             guint       index)
{
  View to = { 0, 0, 0, 1, 1, 1, 0, 0 };

  if (!self->n || self->open)
    return;
  self->index = MIN (index, self->n - 1);
  self->have_hero = self->tile_rect && self->tile_rect (self->data, self->index, &self->hero);
  self->v = (View){ 0, 0, 0, 0, canvas_reduced_motion (self) ? 1 : 0, 1, 0, 0 };
  self->open = TRUE;
  self->closing = FALSE;
  self->chrome = TRUE;
  canvas_notify (self, EV_INDEX);
  canvas_notify (self, EV_CHROME);
  settle (self, to, open_after);
}

static void
canvas_zoom_to (DemoCanvas *self,
                double      zoom,
                double      fx,
                double      fy)
{
  View   to = rest_view (self);
  double W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));
  double mx, my, ratio;

  if (!self->open || self->closing)
    return;
  zoom = CLAMP (zoom, 1, ZOOM_MAX);
  if (zoom < 1.05)
    zoom = 1;
  ratio = zoom / self->v.zoom;
  to.zoom = zoom;
  to.px = fx - W / 2 - (fx - W / 2 - self->v.px) * ratio;
  to.py = fy - H / 2 - (fy - H / 2 - self->v.py) * ratio;
  pan_limits (self, zoom, &mx, &my);
  to.px = CLAMP (to.px, -mx, mx);
  to.py = CLAMP (to.py, -my, my);
  set_chrome (self, FALSE);
  settle (self, to, NULL);
}

/* ---- the gestures ---- */

static void
drag_begin_cb (GtkGestureDrag *gesture G_GNUC_UNUSED,
               double x                G_GNUC_UNUSED,
               double y                G_GNUC_UNUSED,
               DemoCanvas             *self)
{
  if (!self->open || self->closing)
    return;
  canvas_stop (self);
  self->axis = AXIS_NONE;
  self->ignore_drag = self->pinching;
}

static void
drag_update_cb (GtkGestureDrag *gesture,
                double          ox,
                double          oy,
                DemoCanvas     *self)
{
  double  W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));
  double  mx, my, lx, ly, raw;
  guint32 now = gtk_event_controller_get_current_event_time (GTK_EVENT_CONTROLLER (gesture));

  if (!self->open || self->closing || self->pinching || self->ignore_drag)
    return;
  if (self->axis == AXIS_NONE) {
    if (hypot (ox, oy) < 8)
      return;
    self->axis = self->v.zoom > 1.001 ? AXIS_PAN : (fabs (ox) > fabs (oy) ? AXIS_PAGE : AXIS_DISMISS);
    self->base_x = self->last_x = ox;
    self->base_y = self->last_y = oy;
    self->start = self->v;
    self->vel_x = self->vel_y = 0;
    self->last_time = now;
    set_chrome (self, FALSE);
    return;
  }

  if (now > self->last_time) {
    self->vel_x = lerp (self->vel_x, (ox - self->last_x) / (now - self->last_time), 0.5);
    self->vel_y = lerp (self->vel_y, (oy - self->last_y) / (now - self->last_time), 0.5);
    self->last_time = now;
    self->last_x = ox;
    self->last_y = oy;
  }
  mx = ox - self->base_x;
  my = oy - self->base_y;

  switch (self->axis) {
  case AXIS_PAGE:
    raw = self->start.page + mx;
    if ((raw > 0 && self->index == 0) || (raw < 0 && self->index + 1 >= self->n))
      raw *= RESIST;
    self->v.page = raw;
    break;
  case AXIS_DISMISS:
    self->v.dx = self->start.dx + mx;
    self->v.dy = self->start.dy + my;
    self->v.t = 1 - MIN (1, fabs (self->v.dy) / (H * 0.6));
    break;
  case AXIS_PAN:
    pan_limits (self, self->v.zoom, &lx, &ly);
    raw = self->start.px + mx;
    self->v.page = 0;
    if (raw > lx) {
      self->v.px = lx;
      self->v.page = raw - lx;
    } else if (raw < -lx) {
      self->v.px = -lx;
      self->v.page = raw + lx;
    } else {
      self->v.px = raw;
    }
    if ((self->v.page > 0 && self->index == 0) || (self->v.page < 0 && self->index + 1 >= self->n))
      self->v.page *= RESIST;
    self->v.py = resist (self->start.py + my, -ly, ly);
    break;
  default:
    break;
  }
  (void) W;
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static gboolean tap_cb (gpointer data);

static void
tap_at (DemoCanvas *self,
        double      x,
        double      y)
{
  gint64 now = g_get_monotonic_time ();

  if (self->tap_id && now - self->last_tap < 400000 && hypot (x - self->tap_x, y - self->tap_y) < 60) {
    g_clear_handle_id (&self->tap_id, g_source_remove);
    self->last_tap = 0;
    canvas_zoom_to (self, self->v.zoom > 1.05 ? 1 : ZOOM_DOUBLE, x, y);
    return;
  }
  g_clear_handle_id (&self->tap_id, g_source_remove);
  self->last_tap = now;
  self->tap_x = x;
  self->tap_y = y;
  self->tap_id = g_timeout_add (300, tap_cb, self);
}

static void
drag_end_cb (GtkGestureDrag *gesture,
             double          ox,
             double          oy,
             DemoCanvas     *self)
{
  Axis     axis = self->axis;
  gboolean ignored = self->ignore_drag;
  double   W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));
  double   sx, sy;

  self->axis = AXIS_NONE;
  self->ignore_drag = FALSE;
  if (!self->open || self->closing || self->pinching || ignored)
    return;
  if (axis == AXIS_NONE) {
    if (hypot (ox, oy) < 8 && gtk_gesture_drag_get_start_point (gesture, &sx, &sy))
      tap_at (self, sx, sy);
    return;
  }

  if (axis == AXIS_DISMISS) {
    if (fabs (self->v.dy) > MAX (72, H * 0.2) || fabs (self->vel_y) > 0.6) {
      if (demo_haptics_is_touch (GTK_GESTURE (gesture)))
        demo_haptics_fire (EBB_HAPTIC_COMMIT);
      canvas_close (self);
    } else
      settle (self, rest_view (self), NULL);
    return;
  }

  if ((self->v.page > W * 0.33 || (self->v.page > 0 && self->vel_x > 0.5)) && self->index > 0)
    canvas_go (self, -1);
  else if ((self->v.page < -W * 0.33 || (self->v.page < 0 && self->vel_x < -0.5)) && self->index + 1 < self->n)
    canvas_go (self, 1);
  else
    settle (self, rest_view (self), NULL);
}

static void
zoom_begin_cb (GtkGesture                *gesture,
               GdkEventSequence *sequence G_GNUC_UNUSED,
               DemoCanvas                *self)
{
  double W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));

  if (!self->open || self->closing)
    return;
  canvas_stop (self);
  self->pinching = TRUE;
  self->zoom0 = self->v.zoom;
  self->pan0_x = self->v.px;
  self->pan0_y = self->v.py;
  if (!gtk_gesture_get_bounding_box_center (gesture, &self->f0_x, &self->f0_y)) {
    self->f0_x = W / 2;
    self->f0_y = H / 2;
  }
  self->v.page = self->v.dx = self->v.dy = 0;
  self->v.t = self->v.h = 1;
  set_chrome (self, FALSE);
}

static void
zoom_scale_changed_cb (GtkGestureZoom *gesture,
                       double          scale,
                       DemoCanvas     *self)
{
  double W = gtk_widget_get_width (GTK_WIDGET (self)), H = gtk_widget_get_height (GTK_WIDGET (self));
  double fx = W / 2, fy = H / 2, z = self->zoom0 * scale, ratio, mx, my;

  if (!self->open || self->closing || !self->pinching)
    return;
  gtk_gesture_get_bounding_box_center (GTK_GESTURE (gesture), &fx, &fy);
  z = resist (z, 1, ZOOM_MAX);
  ratio = z / self->zoom0;
  pan_limits (self, z, &mx, &my);
  self->v.zoom = z;
  self->v.px = resist (fx - W / 2 - (self->f0_x - W / 2 - self->pan0_x) * ratio, -mx, mx);
  self->v.py = resist (fy - H / 2 - (self->f0_y - H / 2 - self->pan0_y) * ratio, -my, my);
  gtk_widget_queue_draw (GTK_WIDGET (self));
}

static void
zoom_end_cb (GtkGesture *gesture        G_GNUC_UNUSED,
             GdkEventSequence *sequence G_GNUC_UNUSED,
             DemoCanvas                *self)
{
  if (!self->pinching)
    return;
  self->pinching = FALSE;
  self->ignore_drag = TRUE;
  if (self->open && !self->closing)
    settle (self, rest_view (self), NULL);
}

static gboolean
tap_cb (gpointer data)
{
  DemoCanvas *self = data;

  self->tap_id = 0;
  if (self->open && !self->closing)
    set_chrome (self, !self->chrome);

  return G_SOURCE_REMOVE;
}

static void
demo_canvas_dispose (GObject *object)
{
  DemoCanvas *self = DEMO_CANVAS (object);

  g_clear_handle_id (&self->tap_id, g_source_remove);
  g_clear_handle_id (&self->idle_id, g_source_remove);
  g_clear_object (&self->anim);
  G_OBJECT_CLASS (demo_canvas_parent_class)->dispose (object);
}

static void
demo_canvas_class_init (DemoCanvasClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = demo_canvas_dispose;
  GTK_WIDGET_CLASS (klass)->snapshot = demo_canvas_snapshot;
  gtk_widget_class_set_accessible_role (GTK_WIDGET_CLASS (klass), GTK_ACCESSIBLE_ROLE_IMG);
}

static void
demo_canvas_init (DemoCanvas *self)
{
  GtkGesture *drag = gtk_gesture_drag_new (), *zoom = gtk_gesture_zoom_new ();

  gtk_widget_add_css_class (GTK_WIDGET (self), "photo-canvas");
  gtk_widget_set_hexpand (GTK_WIDGET (self), TRUE);
  gtk_widget_set_vexpand (GTK_WIDGET (self), TRUE);
  gtk_widget_set_can_target (GTK_WIDGET (self), FALSE);
  g_signal_connect (drag, "drag-begin", G_CALLBACK (drag_begin_cb), self);
  g_signal_connect (drag, "drag-update", G_CALLBACK (drag_update_cb), self);
  g_signal_connect (drag, "drag-end", G_CALLBACK (drag_end_cb), self);
  g_signal_connect (zoom, "begin", G_CALLBACK (zoom_begin_cb), self);
  g_signal_connect (zoom, "scale-changed", G_CALLBACK (zoom_scale_changed_cb), self);
  g_signal_connect (zoom, "end", G_CALLBACK (zoom_end_cb), self);
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (drag));
  gtk_widget_add_controller (GTK_WIDGET (self), GTK_EVENT_CONTROLLER (zoom));
}

/* ---- the strips: the photos of a month, three to a row, as a list model with sections ---- */

typedef struct
{
  guint month, start, count;
} Strip;

#define DEMO_TYPE_STRIPS (demo_strips_get_type ())
G_DECLARE_FINAL_TYPE (DemoStrips, demo_strips, DEMO, STRIPS, GObject)

struct _DemoStrips
{
  GObject parent_instance;
  GArray *strips;
};

static GType
strips_get_item_type (GListModel *model G_GNUC_UNUSED)
{
  return G_TYPE_OBJECT;
}

static guint
strips_get_n_items (GListModel *model)
{
  return DEMO_STRIPS (model)->strips->len;
}

static gpointer
strips_get_item (GListModel *model,
                 guint       position)
{
  return position < DEMO_STRIPS (model)->strips->len ? g_object_new (G_TYPE_OBJECT, NULL) : NULL;
}

static void
strips_list_model_init (GListModelInterface *iface)
{
  iface->get_item_type = strips_get_item_type;
  iface->get_n_items = strips_get_n_items;
  iface->get_item = strips_get_item;
}

static void
strips_get_section (GtkSectionModel *model,
                    guint            position,
                    guint           *out_start,
                    guint           *out_end)
{
  GArray *a = DEMO_STRIPS (model)->strips;
  guint   start = position, end = position + 1;

  if (position >= a->len) {
    *out_start = a->len;
    *out_end = G_MAXUINT;
    return;
  }
  while (start > 0 && g_array_index (a, Strip, start - 1).month == g_array_index (a, Strip, position).month)
    start--;
  while (end < a->len && g_array_index (a, Strip, end).month == g_array_index (a, Strip, position).month)
    end++;
  *out_start = start;
  *out_end = end;
}

static void
strips_section_model_init (GtkSectionModelInterface *iface)
{
  iface->get_section = strips_get_section;
}

G_DEFINE_FINAL_TYPE_WITH_CODE (DemoStrips, demo_strips, G_TYPE_OBJECT, G_IMPLEMENT_INTERFACE (G_TYPE_LIST_MODEL, strips_list_model_init) G_IMPLEMENT_INTERFACE (GTK_TYPE_SECTION_MODEL, strips_section_model_init))

static void
demo_strips_finalize (GObject *object)
{
  g_array_unref (DEMO_STRIPS (object)->strips);
  G_OBJECT_CLASS (demo_strips_parent_class)->finalize (object);
}

static void
demo_strips_class_init (DemoStripsClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = demo_strips_finalize;
}

static void
demo_strips_init (DemoStrips *self)
{
  self->strips = g_array_new (FALSE, FALSE, sizeof (Strip));
}

static void
strips_rebuild (DemoStrips *self,
                GArray     *visible)
{
  guint old = self->strips->len, i = 0;

  g_array_set_size (self->strips, 0);
  while (i < visible->len) {
    guint month = photo_month[g_array_index (visible, int, i)], j = i;

    while (j < visible->len && photo_month[g_array_index (visible, int, j)] == month)
      j++;
    for (guint k = i; k < j; k += PER_ROW) {
      Strip s = { month, k, MIN (PER_ROW, j - k) };

      g_array_append_val (self->strips, s);
    }
    i = j;
  }
  g_list_model_items_changed (G_LIST_MODEL (self), 0, old, self->strips->len);
  gtk_section_model_sections_changed (GTK_SECTION_MODEL (self), 0, self->strips->len);
}

static char *
month_label (guint month)
{
  guint total = 2026 * 12 + 10 - month;
  g_autoptr (GDateTime) date = g_date_time_new_local (total / 12, total % 12 + 1, 1, 0, 0, 0);

  return g_date_time_format (date, "%B %Y");
}

/* ---- the page ---- */

struct _DemoPhotos
{
  AdwNavigationPage parent_instance;

  gboolean mouse_drag;

  GtkWidget       *holder, *scroller, *pinned, *list;
  AdwToastOverlay *toasts;
  GtkWidget       *title_stack, *count, *cancel_button, *delete_button;
  GtkWidget       *header, *window_title;
  DemoLargeTitle  *large_title;
  DemoStrips      *strips;
  GArray          *visible;

  gboolean deleted[N_PHOTOS], selected[N_PHOTOS];
  guint    n_selected;
  gboolean selecting, long_pressed;
  GArray  *undo;

  DemoCanvas   *canvas;
  GtkWidget    *chrome, *counter;
  AdwAnimation *chrome_anim;
};

G_DEFINE_FINAL_TYPE (DemoPhotos, demo_photos, ADW_TYPE_NAVIGATION_PAGE)

/* ---- the scroller ---- */

static GtkWidget *
scroller_new (gboolean mouse_drag)
{
  GtkWidget *scroller;

  scroller = priel_scroll_view_new ();
  priel_scroll_view_set_hscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_NEVER);
  priel_scroll_view_set_vscrollbar_policy (PRIEL_SCROLL_VIEW (scroller), GTK_POLICY_AUTOMATIC);
  priel_scroll_view_set_allow_mouse_drag (PRIEL_SCROLL_VIEW (scroller), mouse_drag);
  gtk_widget_set_vexpand (scroller, TRUE);

  return scroller;
}

static void
scroller_set_child (GtkWidget *scroller,
                    GtkWidget *child)
{
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroller), child);
}

static GtkAdjustment *
scroller_vadjustment (GtkWidget *scroller)
{
  return priel_scroll_view_get_vadjustment (PRIEL_SCROLL_VIEW (scroller));
}

static void
rebuild_scroller (DemoPhotos *self)
{
  if (self->scroller) {
    scroller_set_child (self->scroller, NULL);
    gtk_box_remove (GTK_BOX (self->holder), self->scroller);
  }
  self->scroller = scroller_new (self->mouse_drag);
  scroller_set_child (self->scroller, self->pinned);
  gtk_box_append (GTK_BOX (self->holder), self->scroller);
  demo_large_title_set_scroller (self->large_title, self->scroller);
}

void
demo_photos_set_mouse_drag (DemoPhotos *self,
                            gboolean    mouse_drag)
{
  if (self->scroller && self->mouse_drag == mouse_drag)
    return;
  self->mouse_drag = mouse_drag;
  rebuild_scroller (self);
}

/* ---- the tiles ---- */

static guint
tile_position (GtkWidget *tile)
{
  return GPOINTER_TO_UINT (g_object_get_data (G_OBJECT (tile), "demo-pos"));
}

static void
tile_update (DemoPhotos *self,
             GtkWidget  *tile)
{
  guint        p = tile_position (tile);
  DemoPicture *picture = g_object_get_data (G_OBJECT (tile), "demo-picture");
  GtkWidget   *check = g_object_get_data (G_OBJECT (tile), "demo-check");

  gtk_widget_set_can_target (tile, p != 0);
  if (!p || p > self->visible->len) {
    demo_picture_set (picture, -1, FALSE);
    gtk_widget_set_visible (check, FALSE);
    return;
  }
  {
    int              photo = g_array_index (self->visible, int, p - 1);
    g_autofree char *label = g_strdup_printf (_ ("Photo %d"), photo + 1);

    demo_picture_set (picture, photo, self->selected[photo]);
    gtk_check_button_set_active (GTK_CHECK_BUTTON (check), self->selected[photo]);
    gtk_widget_set_visible (check, self->selecting);
    gtk_accessible_update_property (GTK_ACCESSIBLE (picture), GTK_ACCESSIBLE_PROPERTY_LABEL, label, -1);
  }
}

static void
walk_tiles (DemoPhotos *self,
            GtkWidget  *widget)
{
  for (GtkWidget *c = gtk_widget_get_first_child (widget); c; c = gtk_widget_get_next_sibling (c)) {
    if (g_object_get_data (G_OBJECT (c), "demo-tile"))
      tile_update (self, c);
    else
      walk_tiles (self, c);
  }
}

static GtkWidget *
find_tile (GtkWidget *widget,
           guint      position)
{
  for (GtkWidget *c = gtk_widget_get_first_child (widget); c; c = gtk_widget_get_next_sibling (c)) {
    GtkWidget *found;

    if (g_object_get_data (G_OBJECT (c), "demo-tile")) {
      if (tile_position (c) == position + 1 && gtk_widget_get_mapped (c))
        return c;
      continue;
    }
    found = find_tile (c, position);
    if (found)
      return found;
  }

  return NULL;
}

GtkWidget *
demo_photos_get_tile (DemoPhotos *self,
                      guint       photo)
{
  return find_tile (self->list, photo);
}

/* ---- selection mode ---- */

static void
update_selection_ui (DemoPhotos *self)
{
  g_autofree char *text = g_strdup_printf (ngettext ("%d selected", "%d selected", self->n_selected), self->n_selected);

  gtk_stack_set_visible_child_name (GTK_STACK (self->title_stack), self->selecting ? "count" : "title");
  gtk_label_set_label (GTK_LABEL (self->count), self->n_selected ? text : _ ("Select Photos"));
  gtk_widget_set_visible (self->cancel_button, self->selecting);
  gtk_widget_set_visible (self->delete_button, self->selecting);
  gtk_widget_set_sensitive (self->delete_button, self->n_selected > 0);
  walk_tiles (self, self->list);
}

static void
end_selection (DemoPhotos *self)
{
  memset (self->selected, 0, sizeof self->selected);
  self->n_selected = 0;
  self->selecting = FALSE;
  update_selection_ui (self);
}

static void
toggle_selected (DemoPhotos *self,
                 int         photo)
{
  self->selected[photo] = !self->selected[photo];
  self->n_selected += self->selected[photo] ? 1 : -1;
  update_selection_ui (self);
}

static void
cancel_cb (GtkButton *button G_GNUC_UNUSED,
           DemoPhotos       *self)
{
  end_selection (self);
}

static void
rebuild_visible (DemoPhotos *self)
{
  g_array_set_size (self->visible, 0);
  for (int i = 0; i < N_PHOTOS; i++)
    if (!self->deleted[i])
      g_array_append_val (self->visible, i);
  if (self->strips)
    strips_rebuild (self->strips, self->visible);
}

static void
undo_cb (AdwToast *toast G_GNUC_UNUSED,
         DemoPhotos     *self)
{
  for (guint i = 0; i < self->undo->len; i++)
    self->deleted[g_array_index (self->undo, int, i)] = FALSE;
  g_array_set_size (self->undo, 0);
  rebuild_visible (self);
}

static void
delete_cb (GtkButton *button G_GNUC_UNUSED,
           DemoPhotos       *self)
{
  guint            n = self->n_selected;
  AdwToast        *toast;
  g_autofree char *title = g_strdup_printf (ngettext ("%d photo deleted", "%d photos deleted", n), n);

  g_array_set_size (self->undo, 0);
  for (int i = 0; i < N_PHOTOS; i++)
    if (self->selected[i]) {
      self->deleted[i] = TRUE;
      g_array_append_val (self->undo, i);
    }
  end_selection (self);
  rebuild_visible (self);
  toast = adw_toast_new (title);
  adw_toast_set_button_label (toast, _ ("Undo"));
  g_signal_connect (toast, "button-clicked", G_CALLBACK (undo_cb), self);
  adw_toast_overlay_add_toast (self->toasts, toast);
}

/* ---- the viewer ---- */

static gboolean
canvas_tile_rect (gpointer         data,
                  guint            index,
                  graphene_rect_t *rect)
{
  DemoPhotos     *self = data;
  GtkWidget      *tile = find_tile (self->list, index);
  graphene_rect_t canvas;

  if (!tile || !gtk_widget_compute_bounds (tile, GTK_WIDGET (self->canvas), rect))
    return FALSE;
  graphene_rect_init (&canvas, 0, 0, gtk_widget_get_width (GTK_WIDGET (self->canvas)), gtk_widget_get_height (GTK_WIDGET (self->canvas)));

  return graphene_rect_intersection (rect, &canvas, NULL);
}

static void
update_counter (DemoPhotos *self)
{
  g_autofree char *text = g_strdup_printf (_ ("%u of %u"), self->canvas->index + 1, self->canvas->n);

  gtk_label_set_label (GTK_LABEL (self->counter), text);
}

static void
chrome_show (DemoPhotos *self,
             gboolean    show)
{
  gtk_widget_set_can_target (self->chrome, show);
  if (self->chrome_anim)
    adw_animation_pause (self->chrome_anim);
  g_clear_object (&self->chrome_anim);
  self->chrome_anim = adw_timed_animation_new (self->chrome, gtk_widget_get_opacity (self->chrome), show ? 1 : 0, 200,
                                               adw_property_animation_target_new (G_OBJECT (self->chrome), "opacity"));
  adw_animation_play (self->chrome_anim);
}

static void
canvas_event_cb (gpointer    data,
                 CanvasEvent event)
{
  DemoPhotos *self = data;

  switch (event) {
  case EV_CHROME:
    chrome_show (self, self->canvas->chrome);
    break;
  case EV_INDEX:
    update_counter (self);
    break;
  case EV_CLOSED:
    gtk_widget_set_can_target (GTK_WIDGET (self->canvas), FALSE);
    adw_navigation_page_set_can_pop (ADW_NAVIGATION_PAGE (self), TRUE);
    break;
  }
}

static void
open_viewer (DemoPhotos *self,
             guint       position)
{
  self->canvas->photos = (const int *) self->visible->data;
  self->canvas->n = self->visible->len;
  gtk_widget_set_can_target (GTK_WIDGET (self->canvas), TRUE);
  adw_navigation_page_set_can_pop (ADW_NAVIGATION_PAGE (self), FALSE);
  canvas_open (self->canvas, position);
}

static void
close_clicked_cb (GtkButton *button G_GNUC_UNUSED,
                  DemoPhotos       *self)
{
  canvas_close (self->canvas);
}

static gboolean
key_pressed_cb (GtkEventControllerKey *controller G_GNUC_UNUSED,
                guint                             keyval,
                guint keycode                     G_GNUC_UNUSED,
                GdkModifierType state             G_GNUC_UNUSED,
                DemoPhotos                       *self)
{
  DemoCanvas *c = self->canvas;
  double      W = gtk_widget_get_width (GTK_WIDGET (c)), H = gtk_widget_get_height (GTK_WIDGET (c));

  if (!c->open || c->closing)
    return GDK_EVENT_PROPAGATE;
  switch (keyval) {
  case GDK_KEY_Escape:
  case GDK_KEY_BackSpace:
    canvas_close (c);
    break;
  case GDK_KEY_Right:
    canvas_go (c, gtk_widget_get_direction (GTK_WIDGET (c)) == GTK_TEXT_DIR_RTL ? -1 : 1);
    break;
  case GDK_KEY_Left:
    canvas_go (c, gtk_widget_get_direction (GTK_WIDGET (c)) == GTK_TEXT_DIR_RTL ? 1 : -1);
    break;
  case GDK_KEY_plus:
  case GDK_KEY_equal:
  case GDK_KEY_KP_Add:
    canvas_zoom_to (c, c->v.zoom * 1.5, W / 2, H / 2);
    break;
  case GDK_KEY_minus:
  case GDK_KEY_KP_Subtract:
    canvas_zoom_to (c, c->v.zoom / 1.5, W / 2, H / 2);
    break;
  case GDK_KEY_0:
  case GDK_KEY_KP_0:
    canvas_zoom_to (c, 1, W / 2, H / 2);
    break;
  default:
    return GDK_EVENT_PROPAGATE;
  }

  return GDK_EVENT_STOP;
}

void
demo_photos_pinch (DemoPhotos *self,
                   double      scale)
{
  DemoCanvas *c = self->canvas;

  canvas_zoom_to (c, c->v.zoom * scale, gtk_widget_get_width (GTK_WIDGET (c)) / 2.0, gtk_widget_get_height (GTK_WIDGET (c)) / 2.0);
}

/* ---- the list ---- */

static void
tile_pressed_cb (GtkGestureClick *gesture G_GNUC_UNUSED,
                 int n_press              G_GNUC_UNUSED,
                 double x                 G_GNUC_UNUSED,
                 double y                 G_GNUC_UNUSED,
                 DemoPhotos              *self)
{
  self->long_pressed = FALSE;
}

static void
tile_released_cb (GtkGestureClick *gesture,
                  int n_press      G_GNUC_UNUSED,
                  double x         G_GNUC_UNUSED,
                  double y         G_GNUC_UNUSED,
                  DemoPhotos      *self)
{
  GtkWidget *tile = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (gesture));
  guint      p = tile_position (tile);

  if (self->long_pressed) {
    self->long_pressed = FALSE;
    return;
  }
  if (!p || p > self->visible->len)
    return;
  if (self->selecting)
    toggle_selected (self, g_array_index (self->visible, int, p - 1));
  else
    open_viewer (self, p - 1);
}

static void
tile_long_pressed_cb (GtkGestureLongPress *gesture,
                      double x             G_GNUC_UNUSED,
                      double y             G_GNUC_UNUSED,
                      DemoPhotos          *self)
{
  GtkWidget *tile = gtk_event_controller_get_widget (GTK_EVENT_CONTROLLER (gesture));
  guint      p = tile_position (tile);

  if (self->selecting || !p || p > self->visible->len)
    return;
  if (demo_haptics_is_touch (GTK_GESTURE (gesture)))
    demo_haptics_fire (EBB_HAPTIC_LONG_PRESS);
  self->long_pressed = TRUE;
  self->selecting = TRUE;
  toggle_selected (self, g_array_index (self->visible, int, p - 1));
}

static GtkWidget *
tile_new (DemoPhotos *self)
{
  GtkWidget  *overlay = gtk_overlay_new (), *picture = g_object_new (DEMO_TYPE_PICTURE, NULL), *check = gtk_check_button_new ();
  GtkGesture *click = gtk_gesture_click_new (), *press = gtk_gesture_long_press_new ();

  gtk_overlay_set_child (GTK_OVERLAY (overlay), picture);
  gtk_widget_add_css_class (check, "selection-mode");
  gtk_widget_set_halign (check, GTK_ALIGN_START);
  gtk_widget_set_valign (check, GTK_ALIGN_START);
  gtk_widget_set_margin_start (check, 6);
  gtk_widget_set_margin_top (check, 6);
  gtk_widget_set_can_target (check, FALSE);
  gtk_widget_set_can_focus (check, FALSE);
  gtk_widget_set_visible (check, FALSE);
  gtk_overlay_add_overlay (GTK_OVERLAY (overlay), check);
  g_object_set_data (G_OBJECT (overlay), "demo-tile", GINT_TO_POINTER (1));
  g_object_set_data (G_OBJECT (overlay), "demo-picture", picture);
  g_object_set_data (G_OBJECT (overlay), "demo-check", check);
  g_signal_connect (click, "pressed", G_CALLBACK (tile_pressed_cb), self);
  g_signal_connect (click, "released", G_CALLBACK (tile_released_cb), self);
  g_signal_connect (press, "pressed", G_CALLBACK (tile_long_pressed_cb), self);
  gtk_widget_add_controller (overlay, GTK_EVENT_CONTROLLER (click));
  gtk_widget_add_controller (overlay, GTK_EVENT_CONTROLLER (press));
  gtk_widget_set_hexpand (overlay, TRUE);
  gtk_widget_add_css_class (overlay, "priel-tile");

  return overlay;
}

static void
row_setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
              GtkListItem                      *item,
              DemoPhotos                       *self)
{
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 2);

  gtk_box_set_homogeneous (GTK_BOX (box), TRUE);
  gtk_widget_set_margin_bottom (box, 2);
  for (guint i = 0; i < PER_ROW; i++)
    gtk_box_append (GTK_BOX (box), tile_new (self));
  gtk_list_item_set_child (item, box);
  gtk_list_item_set_activatable (item, FALSE);
  gtk_list_item_set_focusable (item, FALSE);
}

static void
row_bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
             GtkListItem                      *item,
             DemoPhotos                       *self)
{
  Strip      s = g_array_index (self->strips->strips, Strip, gtk_list_item_get_position (item));
  GtkWidget *tile = gtk_widget_get_first_child (gtk_list_item_get_child (item));

  for (guint i = 0; i < PER_ROW; i++, tile = gtk_widget_get_next_sibling (tile)) {
    g_object_set_data (G_OBJECT (tile), "demo-pos", GUINT_TO_POINTER (i < s.count ? s.start + i + 1 : 0));
    tile_update (self, tile);
  }
}

static void
header_setup_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                 GtkListHeader                    *header,
                 gpointer data                     G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_label_new (NULL);

  gtk_widget_add_css_class (label, "heading");
  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_set_margin_start (label, 12);
  gtk_widget_set_margin_end (label, 12);
  gtk_widget_set_margin_top (label, 12);
  gtk_widget_set_margin_bottom (label, 6);
  gtk_list_header_set_child (header, demo_large_title_header_new (_ ("Photos"), label));
}

static void
header_bind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                GtkListHeader                    *header,
                DemoPhotos                       *self)
{
  guint            start = gtk_list_header_get_start (header);
  g_autofree char *text = month_label (g_array_index (self->strips->strips, Strip, start).month);

  gtk_label_set_label (GTK_LABEL (g_object_get_data (G_OBJECT (gtk_list_header_get_child (header)), "heading")), text);
  demo_large_title_header_bind (self->large_title, header);
}

static void
header_unbind_cb (GtkSignalListItemFactory *factory G_GNUC_UNUSED,
                  GtkListHeader                    *header,
                  DemoPhotos                       *self)
{
  demo_large_title_header_unbind (self->large_title, header);
}

/* ---- construction ---- */

static void
demo_photos_dispose (GObject *object)
{
  DemoPhotos *self = DEMO_PHOTOS (object);

  /* The tracker belongs to the bar title and goes with it; a list header that unbinds later has none. */
  self->large_title = NULL;
  g_clear_object (&self->chrome_anim);
  g_clear_object (&self->pinned);
  g_clear_object (&self->strips);
  g_clear_pointer (&self->visible, g_array_unref);
  g_clear_pointer (&self->undo, g_array_unref);
  G_OBJECT_CLASS (demo_photos_parent_class)->dispose (object);
}

static void
demo_photos_class_init (DemoPhotosClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = demo_photos_dispose;
}

static void
demo_photos_init (DemoPhotos *self)
{
  GtkWidget          *outer, *toolbar, *header, *title, *center, *back;
  GtkListItemFactory *rows = gtk_signal_list_item_factory_new (), *headers = gtk_signal_list_item_factory_new ();
  GtkEventController *keys = gtk_event_controller_key_new ();

  init_months ();
  self->visible = g_array_new (FALSE, FALSE, sizeof (int));
  self->undo = g_array_new (FALSE, FALSE, sizeof (int));
  self->strips = g_object_new (DEMO_TYPE_STRIPS, NULL);
  rebuild_visible (self);
  strips_rebuild (self->strips, self->visible);

  g_signal_connect (rows, "setup", G_CALLBACK (row_setup_cb), self);
  g_signal_connect (rows, "bind", G_CALLBACK (row_bind_cb), self);
  g_signal_connect (headers, "setup", G_CALLBACK (header_setup_cb), NULL);
  g_signal_connect (headers, "bind", G_CALLBACK (header_bind_cb), self);
  g_signal_connect (headers, "unbind", G_CALLBACK (header_unbind_cb), self);
  self->list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_no_selection_new (g_object_ref (G_LIST_MODEL (self->strips)))), rows);
  gtk_list_view_set_header_factory (GTK_LIST_VIEW (self->list), headers);
  g_object_unref (headers);
  gtk_widget_add_css_class (self->list, "photo-grid");
  self->pinned = g_object_ref_sink (priel_pinned_header_new ());
  priel_pinned_header_set_child (PRIEL_PINNED_HEADER (self->pinned), GTK_LIST_VIEW (self->list));

  /* The header bar: the title and, in selection mode, the count. */
  self->title_stack = gtk_stack_new ();
  self->window_title = adw_window_title_new (_ ("Photos"), "");
  gtk_stack_add_named (GTK_STACK (self->title_stack), self->window_title, "title");
  self->count = gtk_label_new (_ ("Select Photos"));
  gtk_widget_add_css_class (self->count, "heading");
  gtk_stack_add_named (GTK_STACK (self->title_stack), self->count, "count");
  self->cancel_button = gtk_button_new_with_label (_ ("Cancel"));
  g_signal_connect (self->cancel_button, "clicked", G_CALLBACK (cancel_cb), self);
  self->delete_button = gtk_button_new_with_label (_ ("Delete"));
  gtk_widget_add_css_class (self->delete_button, "destructive-action");
  g_signal_connect (self->delete_button, "clicked", G_CALLBACK (delete_cb), self);
  header = adw_header_bar_new ();
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), self->title_stack);
  adw_header_bar_pack_start (ADW_HEADER_BAR (header), self->cancel_button);
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), self->delete_button);
  self->header = header;
  self->large_title = demo_large_title_new (self->window_title);
  demo_large_title_attach_header (self->large_title, header);
  demo_large_title_attach_list (self->large_title, self->list);
  gtk_widget_set_visible (self->cancel_button, FALSE);
  gtk_widget_set_visible (self->delete_button, FALSE);

  self->holder = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  toolbar = adw_toolbar_view_new ();
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), self->holder);
  self->toasts = ADW_TOAST_OVERLAY (adw_toast_overlay_new ());
  adw_toast_overlay_set_child (self->toasts, toolbar);

  /* The viewer lies over the whole page, the header bar included. */
  self->canvas = g_object_new (DEMO_TYPE_CANVAS, NULL);
  self->canvas->tile_rect = canvas_tile_rect;
  self->canvas->notify = canvas_event_cb;
  self->canvas->data = self;
  back = gtk_button_new_from_icon_name ("go-previous-symbolic");
  gtk_widget_add_css_class (back, "osd");
  gtk_widget_add_css_class (back, "circular");
  gtk_widget_set_tooltip_text (back, _ ("Close"));
  g_signal_connect (back, "clicked", G_CALLBACK (close_clicked_cb), self);
  self->counter = gtk_label_new ("");
  gtk_widget_add_css_class (self->counter, "osd");
  gtk_widget_add_css_class (self->counter, "photo-counter");
  gtk_widget_set_valign (self->counter, GTK_ALIGN_CENTER);
  center = gtk_center_box_new ();
  gtk_center_box_set_start_widget (GTK_CENTER_BOX (center), back);
  gtk_center_box_set_center_widget (GTK_CENTER_BOX (center), self->counter);
  gtk_widget_set_margin_start (center, 12);
  gtk_widget_set_margin_end (center, 12);
  gtk_widget_set_margin_top (center, 12);
  gtk_widget_set_valign (center, GTK_ALIGN_START);
  self->chrome = center;
  gtk_widget_set_opacity (self->chrome, 0);
  gtk_widget_set_can_target (self->chrome, FALSE);

  outer = gtk_overlay_new ();
  gtk_overlay_set_child (GTK_OVERLAY (outer), GTK_WIDGET (self->toasts));
  gtk_overlay_add_overlay (GTK_OVERLAY (outer), GTK_WIDGET (self->canvas));
  gtk_overlay_add_overlay (GTK_OVERLAY (outer), self->chrome);
  g_signal_connect (keys, "key-pressed", G_CALLBACK (key_pressed_cb), self);
  gtk_event_controller_set_propagation_phase (keys, GTK_PHASE_CAPTURE);
  gtk_widget_add_controller (GTK_WIDGET (self), keys);

  title = NULL;
  (void) title;
  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Photos"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "photos");
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), outer);
  update_selection_ui (self);
  demo_photos_set_mouse_drag (self, FALSE);
}

DemoPhotos *
demo_photos_new (void)
{
  return g_object_new (DEMO_TYPE_PHOTOS, NULL);
}

void
demo_photos_open_viewer (DemoPhotos *self,
                         guint       position)
{
  if (position < self->visible->len)
    open_viewer (self, position);
}

void
demo_photos_close_viewer (DemoPhotos *self)
{
  canvas_close (self->canvas);
}

void
demo_photos_get_parts (DemoPhotos      *self,
                       DemoPhotosParts *parts)
{
  parts->scroller = self->scroller;
  parts->vadjustment = scroller_vadjustment (self->scroller);
  parts->viewer = GTK_WIDGET (self->canvas);
  parts->header = self->header;
  parts->title_widget = self->window_title;
  parts->large_title = self->large_title;
  parts->n_photos = self->visible->len;
  parts->n_selected = self->n_selected;
  parts->selecting = self->selecting;
  parts->viewer_open = self->canvas->open && !self->canvas->closing;
  parts->chrome_visible = self->canvas->chrome;
  parts->viewer_index = self->canvas->index;
  parts->viewer_zoom = self->canvas->v.zoom;
  parts->viewer_settled = !self->canvas->anim || adw_animation_get_state (self->canvas->anim) != ADW_ANIMATION_PLAYING;
  if (self->canvas->n)
    current_rects (self->canvas, &parts->picture, &parts->clip);
  else
    graphene_rect_init (&parts->picture, 0, 0, 0, 0), graphene_rect_init (&parts->clip, 0, 0, 0, 0);
}
