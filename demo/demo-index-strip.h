/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The letters down the trailing edge of a sectioned list. A touch or a drag along it names a
 * letter and tells whoever listens ("letter-changed"); the bubble shows the letter while the finger
 * is down. It sits beside the list, not in it, so the list's own scrolling is untouched. */
#define DEMO_TYPE_INDEX_STRIP (demo_index_strip_get_type ())
G_DECLARE_FINAL_TYPE (DemoIndexStrip, demo_index_strip, DEMO, INDEX_STRIP, GtkWidget)

GtkWidget *demo_index_strip_new (void);

/* The letters, top to bottom, as a NULL-terminated array. */
void demo_index_strip_set_letters (DemoIndexStrip    *self,
                                   const char *const *letters);

/* A label that shows the letter while the strip is touched. */
void demo_index_strip_set_bubble (DemoIndexStrip *self,
                                  GtkWidget      *bubble);

/* The letter at Y, in the strip's own coordinates, or NULL for no letters. */
const char *demo_index_strip_get_letter_at (DemoIndexStrip *self,
                                            double          y);

/* What a finger does: down and moving at Y, and up. The gestures call these; so do the tests. */
void demo_index_strip_press (DemoIndexStrip *self,
                             double          y,
                             gboolean        finger);
void demo_index_strip_touch (DemoIndexStrip *self,
                             double          y);
void demo_index_strip_release (DemoIndexStrip *self);

/* The letter last named, NULL while nothing is touched, and how many haptic ticks the strip asked for. */
const char *demo_index_strip_get_letter (DemoIndexStrip *self);
guint       demo_index_strip_get_n_ticks (DemoIndexStrip *self);

G_END_DECLS
