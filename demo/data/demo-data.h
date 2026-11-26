/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#include <gio/gio.h>

#include "demo-message.h"

G_BEGIN_DECLS

/* The twelve messages of docs/design/demo.md, fictional, translated by the
 * priel domain. Every call returns a fresh store of fresh objects. */
GListStore *demo_data_new_messages (void);

#define DEMO_LONG_LIST_LENGTH 1000

/* The long list: the twelve, then the data set again with dates going back a day per row. */
GListStore *demo_data_new_long_messages (void);

/* The time column of a message from DATE: the demo's clock is fixed at
 * Thursday, 19 November 2026, 10:00, so it never reads the real one. */
char *demo_data_format_date (GDateTime *date);

/* The messages that scene 3 finds, one per refresh: how many, and a fresh unread
 * message with the time "Now". */
guint        demo_data_n_waiting (void);
DemoMessage *demo_data_new_waiting (guint index);

G_END_DECLS
