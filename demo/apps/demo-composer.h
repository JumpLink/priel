/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The composer of docs/design/composer.md on a page: a message list above a PrielComposerBar with a
 * slot on either side. Enter sends, Shift+Enter breaks the line, and a switch in the header puts the
 * bar's status line on and off. */
#define DEMO_TYPE_COMPOSER (demo_composer_get_type ())
G_DECLARE_FINAL_TYPE (DemoComposer, demo_composer, DEMO, COMPOSER, AdwNavigationPage)

DemoComposer *demo_composer_new (void);

void demo_composer_set_mouse_drag (DemoComposer *self,
                                   gboolean      mouse_drag);

G_END_DECLS
