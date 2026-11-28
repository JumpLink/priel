/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-contact.h"

#include <glib/gi18n.h>

enum {
  PROP_NAME = 1,
  PROP_NUMBER,
  PROP_TIME,
  PROP_INITIAL,
  PROP_FAVOURITE,
  N_PROPS,
};

struct _DemoContact
{
  GObject parent_instance;

  char    *name;
  char    *number;
  char    *time;
  char    *initial;
  gboolean favourite;
};

G_DEFINE_FINAL_TYPE (DemoContact, demo_contact, G_TYPE_OBJECT)

static GParamSpec *props[N_PROPS];

static void
demo_contact_get_property (GObject    *object,
                           guint       id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  DemoContact *self = DEMO_CONTACT (object);

  switch (id) {
  case PROP_NAME:
    g_value_set_string (value, self->name);
    break;
  case PROP_NUMBER:
    g_value_set_string (value, self->number);
    break;
  case PROP_TIME:
    g_value_set_string (value, self->time);
    break;
  case PROP_INITIAL:
    g_value_set_string (value, self->initial);
    break;
  case PROP_FAVOURITE:
    g_value_set_boolean (value, self->favourite);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, id, pspec);
  }
}

static void
demo_contact_finalize (GObject *object)
{
  DemoContact *self = DEMO_CONTACT (object);

  g_free (self->name);
  g_free (self->number);
  g_free (self->time);
  g_free (self->initial);

  G_OBJECT_CLASS (demo_contact_parent_class)->finalize (object);
}

static void
demo_contact_class_init (DemoContactClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->get_property = demo_contact_get_property;
  object_class->finalize = demo_contact_finalize;

  props[PROP_NAME] = g_param_spec_string ("name", NULL, NULL, "", G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  props[PROP_NUMBER] = g_param_spec_string ("number", NULL, NULL, "", G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  props[PROP_TIME] = g_param_spec_string ("time", NULL, NULL, "", G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  props[PROP_INITIAL] = g_param_spec_string ("initial", NULL, NULL, "", G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  props[PROP_FAVOURITE] = g_param_spec_boolean ("favourite", NULL, NULL, FALSE, G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
  g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
demo_contact_init (DemoContact *self G_GNUC_UNUSED)
{
}

DemoContact *
demo_contact_new (const char *name,
                  const char *number,
                  const char *time,
                  gboolean    favourite)
{
  DemoContact *self = g_object_new (DEMO_TYPE_CONTACT, NULL);
  const char  *end = g_utf8_next_char (name);

  self->name = g_strdup (name);
  self->number = g_strdup (number);
  self->time = g_strdup (time ? time : "");
  self->initial = g_utf8_strup (name, end - name);
  self->favourite = favourite;

  return self;
}

const char *
demo_contact_get_name (DemoContact *self)
{
  return self->name;
}

const char *
demo_contact_get_number (DemoContact *self)
{
  return self->number;
}

const char *
demo_contact_get_time (DemoContact *self)
{
  return self->time;
}

const char *
demo_contact_get_initial (DemoContact *self)
{
  return self->initial;
}

gboolean
demo_contact_get_favourite (DemoContact *self)
{
  return self->favourite;
}

void
demo_contact_set_favourite (DemoContact *self,
                            gboolean     favourite)
{
  if (self->favourite == favourite)
    return;
  self->favourite = favourite;
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_FAVOURITE]);
}

/* ---- the data ---- */

/* Twenty first names with twenty initials, fifteen surnames: 300 names that are all different, in
 * twenty sections of fifteen. Names of the German coast and Friesland. */
static const char *const first_names[] = {
  "Anke",
  "Birte",
  "Claas",
  "Dörte",
  "Eilert",
  "Fenja",
  "Gesa",
  "Hauke",
  "Imke",
  "Jorrit",
  "Kerrin",
  "Levke",
  "Maren",
  "Nele",
  "Okke",
  "Pidder",
  "Rieke",
  "Sönke",
  "Tammo",
  "Wiebke",
};

static const char *const last_names[] = {
  "Brodersen",
  "Detlefsen",
  "Feddersen",
  "Ipsen",
  "Jessen",
  "Lorenzen",
  "Nissen",
  "Ohlsen",
  "Petersen",
  "Rickmers",
  "Sörensen",
  "Tamsen",
  "Thomsen",
  "Volquardsen",
  "Wiese",
};

GListStore *
demo_contacts_new_store (void)
{
  GListStore *store = g_list_store_new (DEMO_TYPE_CONTACT);

  for (guint i = 0; i < DEMO_N_CONTACTS; i++) {
    g_autofree char *name = g_strdup_printf ("%s %s", first_names[i % G_N_ELEMENTS (first_names)],
                                             last_names[(i / G_N_ELEMENTS (first_names)) % G_N_ELEMENTS (last_names)]);
    /* 030 23125 000 to 999 is the block the regulator keeps for films and demos. */
    g_autofree char *number = g_strdup_printf ("030 23125 %03u", (i * 37 + 11) % 1000);
    g_autoptr (DemoContact) contact =
        demo_contact_new (name, number, NULL, i % (DEMO_N_CONTACTS / DEMO_N_FAVOURITES) == 5);

    g_list_store_append (store, contact);
  }

  return store;
}

GListStore *
demo_contacts_new_recent (GListModel *contacts)
{
  GListStore       *store = g_list_store_new (DEMO_TYPE_CONTACT);
  const char *const days[] = { N_ ("Today"), N_ ("Yesterday"), N_ ("Tuesday"), N_ ("Monday"), N_ ("Sunday"),
                               N_ ("Saturday"), N_ ("Friday") };

  for (guint k = 0; k < DEMO_N_RECENT; k++) {
    g_autoptr (DemoContact) source = g_list_model_get_item (contacts, (k * 7 + 3) % DEMO_N_CONTACTS);
    g_autofree char *time = g_strdup_printf ("%s, %02u:%02u", _ (days[k / 6]), 21 - (k % 6) * 3, (k * 17) % 60);
    g_autoptr (DemoContact) call = demo_contact_new (demo_contact_get_name (source),
                                                     demo_contact_get_number (source), time, FALSE);

    g_list_store_append (store, call);
  }

  return store;
}
