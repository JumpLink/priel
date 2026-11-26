/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include <gtk/gtk.h>

G_BEGIN_DECLS

/*
 * Every announcement of the library goes through here. GtkTestATContext does not record
 * announcements, so a test installs a hook and asserts on message and priority.
 */
typedef void (*PrielAnnounceHook) (GtkAccessible                    *accessible,
                                   const char                       *message,
                                   GtkAccessibleAnnouncementPriority priority,
                                   gpointer                          user_data);

void priel_announce (GtkAccessible                    *accessible,
                     const char                       *message,
                     GtkAccessibleAnnouncementPriority priority);

void priel_announce_set_hook (PrielAnnounceHook hook,
                              gpointer          user_data);

G_END_DECLS
