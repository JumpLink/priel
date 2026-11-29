/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The one real screen of the demo (docs/plan/v2/p71-contacts-screen.md): a contacts app that uses
 * every Priel block together. */
#define DEMO_TYPE_CONTACTS (demo_contacts_get_type ())
G_DECLARE_FINAL_TYPE (DemoContacts, demo_contacts, DEMO, CONTACTS, AdwNavigationPage)

DemoContacts *demo_contacts_new (void);

/* What scrolls the three lists, and whether the mouse drags them. Rebuilds the pages when it changed. */
void demo_contacts_set_engine (DemoContacts   *self,
                               PrielDemoEngine engine,
                               gboolean        mouse_drag);

/* The states of `--state` on the contacts screen. */
gboolean demo_contacts_state_known (const char *state);
void     demo_contacts_apply_state (DemoContacts *self,
                                    const char   *state);

/* For the self-test: the pieces a touch is aimed at. */
typedef struct
{
  GtkWidget             *pager;
  GtkWidget             *all_scroller, *favourites_scroller, *recent_scroller;
  GtkWidget             *all_list, *recent_list;
  GtkWidget             *refresh_view;
  GtkWidget             *pinned_header;
  GtkAdjustment         *all_vadjustment;
  GListModel            *all_model;
  PrielSelectionGesture *gesture;
  AdwViewStack          *stack;
  guint                  n_contacts;
  guint                  n_refreshes;
  guint                  n_calls;
} DemoContactsParts;

void  demo_contacts_get_parts (DemoContacts      *self,
                               DemoContactsParts *parts);
guint demo_contacts_get_n_refreshes (DemoContacts *self);
void  demo_contacts_select_row (DemoContacts *self,
                                guint         position);

G_END_DECLS
