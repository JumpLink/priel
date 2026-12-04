/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-message-entry.h"

G_BEGIN_DECLS

/* The pure rules of docs/design/composer.md, "Keys" and "Geometry", tested as vectors. */

typedef enum {
  PRIEL_MESSAGE_ENTRY_KEY_PASS,
  PRIEL_MESSAGE_ENTRY_KEY_NEWLINE,
  PRIEL_MESSAGE_ENTRY_KEY_SUBMIT,
} PrielMessageEntryKeyAction;

PrielMessageEntryKeyAction priel_message_entry_key_action (guint           keyval,
                                                           GdkModifierType state);

/* The text itself when it has a character that is not whitespace, NULL otherwise. */
const char *priel_message_entry_submittable_text (const char *text);

/* The inset above and below the text, the floor and the cap, from a measured line height. */
void priel_message_entry_height_range (int   line,
                                       guint min_lines,
                                       guint max_lines,
                                       int  *inset,
                                       int  *floor_height,
                                       int  *cap_height);

/* The test seam. */
GtkWidget *priel_message_entry_get_text_view (PrielMessageEntry *self);
GtkWidget *priel_message_entry_get_scrolled_window (PrielMessageEntry *self);
GtkWidget *priel_message_entry_get_hint_label (PrielMessageEntry *self);
int        priel_message_entry_get_line_height (PrielMessageEntry *self);
int        priel_message_entry_get_inset (PrielMessageEntry *self);

/* What the key controller does with a key press: TRUE when the entry consumed it. EVENT may be
 * NULL (a test): the input method is then not asked. */
gboolean priel_message_entry_handle_key (PrielMessageEntry *self,
                                         guint              keyval,
                                         GdkModifierType    state,
                                         GdkEvent          *event);

/* Emits ::submit when the text is submittable; returns whether it did. The bar's default action
 * calls this. */
gboolean priel_message_entry_submit (PrielMessageEntry *self);

G_END_DECLS
