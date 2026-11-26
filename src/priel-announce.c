/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-announce-private.h"

static PrielAnnounceHook announce_hook;
static gpointer          announce_hook_data;

void
priel_announce (GtkAccessible                    *accessible,
                const char                       *message,
                GtkAccessibleAnnouncementPriority priority)
{
  if (announce_hook)
    announce_hook (accessible, message, priority, announce_hook_data);

  gtk_accessible_announce (accessible, message, priority);
}

void
priel_announce_set_hook (PrielAnnounceHook hook,
                         gpointer          user_data)
{
  announce_hook = hook;
  announce_hook_data = user_data;
}
