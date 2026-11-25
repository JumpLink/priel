/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: CC0-1.0
 */

#pragma once

#include <gio/gio.h>

G_BEGIN_DECLS

/* The twelve messages of docs/design/demo.md, fictional, translated by the
 * priel domain. Every call returns a fresh store of fresh objects. */
GListStore *demo_data_new_messages (void);

/* The time column of a message from DATE: the demo's clock is fixed at
 * Thursday, 19 November 2026, 10:00, so it never reads the real one. */
char *demo_data_format_date (GDateTime *date);

G_END_DECLS
