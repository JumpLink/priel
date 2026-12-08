/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-keyboard-inset.h"

G_BEGIN_DECLS

/* The shell's curve by name, as AdwEasing's nicks have it; an unknown name is linear. */
double priel_keyboard_inset_ease (const char *curve,
                                  double      t);

/* The keys' top edge above the window's bottom at @now (µs, CLOCK_MONOTONIC), for a motion
 * from @from to @to that starts at @start and lasts @duration ms on @curve. */
double priel_keyboard_inset_edge_at (int         from,
                                     int         to,
                                     gint64      start,
                                     guint       duration,
                                     const char *curve,
                                     gint64      now);

/* What the D-Bus layer feeds the state machine; tests feed it directly. */
void priel_keyboard_inset_feed_overlap (PrielKeyboardInset *self,
                                        guint               overlap);
void priel_keyboard_inset_feed_motion (PrielKeyboardInset *self,
                                       int                 from,
                                       int                 to,
                                       gint64              start,
                                       guint               duration,
                                       const char         *curve);

/* One frame at @now; the window's tick callback calls it with the frame clock's time. */
void priel_keyboard_inset_advance (PrielKeyboardInset *self,
                                   gint64              now);

/* The bottom widget's translation in logical px, negative is up. */
double   priel_keyboard_inset_get_translation (PrielKeyboardInset *self);
gboolean priel_keyboard_inset_get_moving (PrielKeyboardInset *self);
/* The asynchronous bind has finished, with or without a shell. */
gboolean priel_keyboard_inset_get_bound (PrielKeyboardInset *self);
gboolean priel_keyboard_inset_get_motion_supported (PrielKeyboardInset *self);

/* The vertical adjustment taken from the scroller's `vadjustment`, or NULL. */
GtkAdjustment *priel_keyboard_inset_get_adjustment (PrielKeyboardInset *self);

/* A headless compositor may never activate the test's window. */
void priel_keyboard_inset_assume_active (PrielKeyboardInset *self);

/* How long an overlap change waits for the motion that a shell with KeyboardMotion announces
 * at the slide's first frame, before it is taken as a jump (a turn of the screen). */
#define PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS 100

G_END_DECLS
