/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The haptics client for -Dhaptics=disabled and every non-Linux build: same API, does nothing. */

#include "ebb-haptics.h"

struct _EbbHaptics
{
  int unused;
};

EbbHaptics *
ebb_haptics_new (const char *app_id       G_GNUC_UNUSED,
                 const char *const *names G_GNUC_UNUSED,
                 GDBusConnection *bus     G_GNUC_UNUSED)
{
  return g_new0 (EbbHaptics, 1);
}

void
ebb_haptics_fire (EbbHaptics *self     G_GNUC_UNUSED,
                  EbbHapticEvent event G_GNUC_UNUSED)
{
}

void
ebb_haptics_free (EbbHaptics *self)
{
  g_free (self);
}
