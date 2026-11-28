/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <gio/gio.h>

G_BEGIN_DECLS

#define DEMO_TYPE_CONTACT (demo_contact_get_type ())
G_DECLARE_FINAL_TYPE (DemoContact, demo_contact, DEMO, CONTACT, GObject)

#define DEMO_N_CONTACTS 300
#define DEMO_N_FAVOURITES 12
#define DEMO_N_RECENT 40

DemoContact *demo_contact_new (const char *name,
                               const char *number,
                               const char *time,
                               gboolean    favourite);

const char *demo_contact_get_name (DemoContact *self);
const char *demo_contact_get_number (DemoContact *self);
/* "When", for an entry of the call log; "" for a contact. */
const char *demo_contact_get_time (DemoContact *self);
/* The first letter of the name, upper case: the section a contact sits in. */
const char *demo_contact_get_initial (DemoContact *self);
gboolean    demo_contact_get_favourite (DemoContact *self);
void        demo_contact_set_favourite (DemoContact *self,
                                        gboolean     favourite);

/* The 300 contacts of the contacts screen: German and Frisian names, numbers from the range
 * reserved for fiction, twelve of them favourites. */
GListStore *demo_contacts_new_store (void);

/* The 40 calls of the call log, in the order they happened, newest first. */
GListStore *demo_contacts_new_recent (GListModel *contacts);

G_END_DECLS
