/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

#include <gtk/gtk.h>

#include "priel-macros.h"

G_BEGIN_DECLS

#define PRIEL_TYPE_MESSAGE_ENTRY (priel_message_entry_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielMessageEntry, priel_message_entry, PRIEL, MESSAGE_ENTRY, GtkWidget)

PRIEL_API GtkWidget *priel_message_entry_new (void);

PRIEL_API char *priel_message_entry_get_text (PrielMessageEntry *self);
PRIEL_API void  priel_message_entry_set_text (PrielMessageEntry *self,
                                              const char        *text);

PRIEL_API const char *priel_message_entry_get_hint (PrielMessageEntry *self);
PRIEL_API void        priel_message_entry_set_hint (PrielMessageEntry *self,
                                                    const char        *hint);

PRIEL_API guint priel_message_entry_get_min_lines (PrielMessageEntry *self);
PRIEL_API void  priel_message_entry_set_min_lines (PrielMessageEntry *self,
                                                   guint              min_lines);

PRIEL_API guint priel_message_entry_get_max_lines (PrielMessageEntry *self);
PRIEL_API void  priel_message_entry_set_max_lines (PrielMessageEntry *self,
                                                   guint              max_lines);

PRIEL_API gboolean priel_message_entry_get_accepts_tab (PrielMessageEntry *self);
PRIEL_API void     priel_message_entry_set_accepts_tab (PrielMessageEntry *self,
                                                        gboolean           accepts_tab);

PRIEL_API gboolean priel_message_entry_get_editable (PrielMessageEntry *self);
PRIEL_API void     priel_message_entry_set_editable (PrielMessageEntry *self,
                                                     gboolean           editable);

PRIEL_API GtkTextBuffer *priel_message_entry_get_buffer (PrielMessageEntry *self);

G_END_DECLS
