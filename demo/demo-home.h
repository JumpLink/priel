/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

G_BEGIN_DECLS

/* The demo's home page: the apps of demo-apps.c as a boxed list. */
#define DEMO_TYPE_HOME (demo_home_get_type ())
G_DECLARE_FINAL_TYPE (DemoHome, demo_home, DEMO, HOME, AdwNavigationPage)

typedef void (*DemoHomeActivate) (const char *id,
                                  gpointer    data);

DemoHome *demo_home_new (DemoHomeActivate activate,
                         gpointer         data);

G_END_DECLS
