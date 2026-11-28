/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>

#include "priel-demo-window.h"

G_BEGIN_DECLS

/* One app of the demo's suite (docs/plan/v2/p73-app-suite.md). An app is a final type derived
 * from AdwNavigationPage with `demo_<id>_new ()` and `demo_<id>_set_engine ()`; adding one is a
 * row in demo-apps.c, its files, and nothing else. */
typedef struct
{
  const char *id;          /* `--app=<id>` and the page's tag */
  const char *name;        /* N_ () */
  const char *description; /* N_ (), one line */
  const char *icon;        /* a symbolic icon of the Adwaita theme */
  AdwNavigationPage *(*create) (void);
  void (*set_engine) (AdwNavigationPage *page,
                      PrielDemoEngine    engine,
                      gboolean           mouse_drag);
} DemoApp;

guint          demo_apps_get_n (void);
const DemoApp *demo_apps_get (guint position);
const DemoApp *demo_apps_find (const char *id);

G_END_DECLS
