/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* PrielKeyboardInset on a page: a message list above a composer. A shell that publishes the
 * keyboard (Atoll) drives it; a button in the header plays a keyboard of 300 px where there is
 * none, so the page can be seen anywhere. */
#define DEMO_TYPE_KEYBOARD (demo_keyboard_get_type ())
G_DECLARE_FINAL_TYPE (DemoKeyboard, demo_keyboard, DEMO, KEYBOARD, AdwNavigationPage)

DemoKeyboard *demo_keyboard_new (void);

void demo_keyboard_set_mouse_drag (DemoKeyboard *self,
                                   gboolean      mouse_drag);

G_END_DECLS
