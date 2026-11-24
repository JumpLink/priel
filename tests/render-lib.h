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
