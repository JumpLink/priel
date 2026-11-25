/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <glib-object.h>

G_BEGIN_DECLS

#define DEMO_TYPE_MESSAGE (demo_message_get_type ())
G_DECLARE_FINAL_TYPE (DemoMessage, demo_message, DEMO, MESSAGE, GObject)

DemoMessage *demo_message_new (const char *sender,
                               const char *subject,
                               const char *preview,
                               const char *time,
                               gboolean    unread);

const char *demo_message_get_sender (DemoMessage *self);
const char *demo_message_get_subject (DemoMessage *self);
const char *demo_message_get_preview (DemoMessage *self);
const char *demo_message_get_time (DemoMessage *self);
gboolean    demo_message_get_unread (DemoMessage *self);
void        demo_message_set_unread (DemoMessage *self,
                                     gboolean     unread);

G_END_DECLS
