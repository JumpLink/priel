/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-apps.h"

#include <glib/gi18n.h>

#include "demo-clock.h"
#include "apps/demo-messages.h"
#include "demo-contacts.h"
#include "demo-settings.h"
#include "apps/demo-photos.h"

/* The constructors and engine setters return and take their own type; the casts hide that from
 * the table, so a row stays one line of plain names. */
#define NEW(fn) ((AdwNavigationPage * (*) (void) ) (GCallback) (fn))
#define ENGINE(fn) ((void (*) (AdwNavigationPage *, PrielDemoEngine, gboolean)) (GCallback) (fn))

static const DemoApp apps[] = {
  { "contacts", N_ ("Contacts"), N_ ("People, favourites and recent calls"), "x-office-address-book-symbolic",
    NEW (demo_contacts_new), ENGINE (demo_contacts_set_engine) },
  { "clock", N_ ("Clock"), N_ ("Alarms, world clocks, timer and stopwatch"), "org.gnome.clocks-symbolic",
    NEW (demo_clock_new), ENGINE (demo_clock_set_engine) },
  { "settings", N_ ("Settings"), N_ ("Wi-Fi, display, sound and more"), "emblem-system-symbolic",
    NEW (demo_settings_new), ENGINE (demo_settings_set_engine) },
  { "messages", N_ ("Messages"), N_ ("Conversations, bubbles and archive"), "chat-message-new-symbolic",
    NEW (demo_messages_new), ENGINE (demo_messages_set_engine) },
  { "photos", N_ ("Photos"), N_ ("Photos by month, with a viewer you swipe and zoom"), "image-x-generic-symbolic",
    NEW (demo_photos_new), ENGINE (demo_photos_set_engine) },
};

guint
demo_apps_get_n (void)
{
  return G_N_ELEMENTS (apps);
}

const DemoApp *
demo_apps_get (guint position)
{
  return position < G_N_ELEMENTS (apps) ? &apps[position] : NULL;
}

const DemoApp *
demo_apps_find (const char *id)
{
  for (guint i = 0; id && i < G_N_ELEMENTS (apps); i++) {
    if (g_str_equal (apps[i].id, id))
      return &apps[i];
  }

  return NULL;
}
