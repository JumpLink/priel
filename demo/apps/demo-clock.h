/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The clock of the app suite (docs/plan/v2/p73-app-suite.md): alarms, world clocks, a timer and a
 * stopwatch, as GNOME Clocks shows them on a narrow screen. */
#define DEMO_TYPE_CLOCK (demo_clock_get_type ())
G_DECLARE_FINAL_TYPE (DemoClock, demo_clock, DEMO, CLOCK, AdwNavigationPage)

DemoClock *demo_clock_new (void);

/* What scrolls the lists, and whether the mouse drags them. Rebuilds the pages when it changed. */
void demo_clock_set_engine (DemoClock      *self,
                            PrielDemoEngine engine,
                            gboolean        mouse_drag);

/* For the self-test: the pieces a touch is aimed at. */
typedef struct
{
  GtkWidget      *pager;
  AdwViewStack   *stack;
  GtkWidget      *alarms_scroller;
  GtkWidget      *alarm_box;
  AdwBottomSheet *sheet;
  guint           n_alarms;
} DemoClockParts;

void demo_clock_get_parts (DemoClock      *self,
                           DemoClockParts *parts);

G_END_DECLS
