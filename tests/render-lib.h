/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gtk/gtk.h>

/* Loads UI_PATH (a GtkBuilder file whose widget has the id "root", plus a
 * .css file beside it if there is one), renders it offscreen at the given
 * size and returns the texture. Needs a display: run under dev/headless-run. */
GdkTexture *priel_test_render_ui (const char *ui_path,
                                  int         width,
                                  int         height,
                                  GError    **error);

/* The same, but PREPARE runs on the built tree before the window is shown: a test puts a widget
 * into the state its reference shows. */
typedef void (*PrielTestPrepareFunc) (GtkBuilder *builder,
                                      gpointer    user_data);

GdkTexture *priel_test_render_ui_prepared (const char          *ui_path,
                                           int                  width,
                                           int                  height,
                                           PrielTestPrepareFunc prepare,
                                           gpointer             user_data,
                                           GError             **error);
