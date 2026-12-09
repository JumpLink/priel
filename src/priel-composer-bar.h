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
#include "priel-message-entry.h"

G_BEGIN_DECLS

typedef enum {
  PRIEL_COMPOSER_ACTION_ROLE_SUGGESTED,
  PRIEL_COMPOSER_ACTION_ROLE_DESTRUCTIVE,
  PRIEL_COMPOSER_ACTION_ROLE_PLAIN,
} PrielComposerActionRole;

#define PRIEL_TYPE_COMPOSER_ACTION_ROLE (priel_composer_action_role_get_type ())

PRIEL_API GType priel_composer_action_role_get_type (void) G_GNUC_CONST;

#define PRIEL_TYPE_COMPOSER_BAR (priel_composer_bar_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielComposerBar, priel_composer_bar, PRIEL, COMPOSER_BAR, GtkWidget)

PRIEL_API GtkWidget *priel_composer_bar_new (void);

PRIEL_API PrielMessageEntry *priel_composer_bar_get_entry (PrielComposerBar *self);

PRIEL_API void priel_composer_bar_pack_start (PrielComposerBar *self,
                                              GtkWidget        *child);
PRIEL_API void priel_composer_bar_pack_end (PrielComposerBar *self,
                                            GtkWidget        *child);
PRIEL_API void priel_composer_bar_remove (PrielComposerBar *self,
                                          GtkWidget        *child);

PRIEL_API void priel_composer_bar_set_action (PrielComposerBar       *self,
                                              const char             *icon_name,
                                              const char             *label,
                                              PrielComposerActionRole role,
                                              gboolean                enabled);
PRIEL_API void priel_composer_bar_reset_action (PrielComposerBar *self);

PRIEL_API gboolean priel_composer_bar_get_action_hold (PrielComposerBar *self);
PRIEL_API void     priel_composer_bar_set_action_hold (PrielComposerBar *self,
                                                       gboolean          action_hold);

PRIEL_API const char *priel_composer_bar_get_status (PrielComposerBar *self);
PRIEL_API void        priel_composer_bar_set_status (PrielComposerBar *self,
                                                     const char       *status);

G_END_DECLS
