/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/*
 * The one loader for the stylesheets of all widgets: one provider per display at
 * GTK_STYLE_PROVIDER_PRIORITY_THEME, its media features bound to the settings. Adds the file
 * stylesheet/<name>.css of the library's resources once per display.
 */
void priel_stylesheet_add (GdkDisplay *display,
                           const char *name);

G_END_DECLS
