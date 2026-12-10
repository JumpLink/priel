/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <adwaita.h>
#include <priel.h>

#include "demo-large-title.h"
#include "priel-demo-window.h"

G_BEGIN_DECLS

/* The messaging app of the demo suite (docs/plan/v2/p73-app-suite.md): conversations you swipe to
 * archive, and a conversation with bubbles, an entry above the keyboard and older messages that
 * load at the top. */
#define DEMO_TYPE_MESSAGES (demo_messages_get_type ())
G_DECLARE_FINAL_TYPE (DemoMessages, demo_messages, DEMO, MESSAGES, AdwNavigationPage)

DemoMessages *demo_messages_new (void);

void demo_messages_set_mouse_drag (DemoMessages *self,
                                   gboolean      mouse_drag);

gboolean demo_messages_state_known (const char *state);
/* `--state=chat` opens the first conversation. */
void demo_messages_apply_state (DemoMessages *self,
                                const char   *state);

/* For the self-test: the pieces a touch is aimed at. */
typedef struct
{
  GtkWidget             *scroller;
  GtkWidget             *list;
  GtkAdjustment         *vadjustment;
  GListModel            *model;
  PrielSelectionGesture *gesture;
  guint                  n_refreshes;
  GtkWidget             *header;
  GtkWidget             *title_widget;
  DemoLargeTitle        *large_title;
  GtkWidget             *split;        /* the AdwOverlaySplitView around the list */
  GtkWidget             *toggle;       /* the sidebar's toggle button */
  GtkWidget             *sidebar_list; /* the folders */
} DemoMessagesParts;

void demo_messages_get_parts (DemoMessages      *self,
                              DemoMessagesParts *parts);

/* The open conversation, if any. */
typedef struct
{
  GtkWidget     *list;
  GtkAdjustment *vadjustment;
  GtkWidget     *entry;
  GListModel    *model;
  gboolean       ready;
} DemoMessagesChat;

gboolean demo_messages_get_chat (DemoMessages     *self,
                                 DemoMessagesChat *chat);

G_END_DECLS
