/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* haptics-fire <event>: fire one event with the Adwaita map, for the phone session. Silent when
 * there is no feedbackd. */

#include <stdio.h>
#include <string.h>

#include "haptics-events.h"
#include "priel-adwaita-preset.h"

int
main (int argc, char **argv)
{
  GDBusConnection *bus;
  EbbHaptics      *haptics;

  if (argc != 2) {
    fprintf (stderr, "usage: haptics-fire selection|armed|commit|long-press|limit\n");
    return 2;
  }

  for (int i = 0; i < EBB_HAPTIC_N_EVENTS; i++) {
    if (strcmp (argv[1], event_nicks[i]) != 0)
      continue;

    bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
    haptics = ebb_haptics_new ("eu.jumplink.PrielDemo", priel_adwaita_haptic_names (), bus);
    ebb_haptics_fire (haptics, i);
    if (bus)
      g_dbus_connection_flush_sync (bus, NULL, NULL);
    ebb_haptics_free (haptics);
    g_clear_object (&bus);
    return 0;
  }

  fprintf (stderr, "haptics-fire: unknown event '%s'\n", argv[1]);
  return 2;
}
