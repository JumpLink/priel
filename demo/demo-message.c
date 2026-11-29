/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-message.h"

struct _DemoMessage
{
  GObject parent_instance;

  char    *sender;
  char    *subject;
  char    *preview;
  char    *time;
  gboolean unread;
};

G_DEFINE_FINAL_TYPE (DemoMessage, demo_message, G_TYPE_OBJECT)

enum {
  PROP_SENDER = 1,
  PROP_SUBJECT,
  PROP_PREVIEW,
  PROP_TIME,
  PROP_UNREAD,
  N_PROPS
};

static GParamSpec *props[N_PROPS];

static void
demo_message_finalize (GObject *object)
{
  DemoMessage *self = DEMO_MESSAGE (object);

  g_free (self->sender);
  g_free (self->subject);
  g_free (self->preview);
  g_free (self->time);

  G_OBJECT_CLASS (demo_message_parent_class)->finalize (object);
}

static void
demo_message_get_property (GObject    *object,
                           guint       prop_id,
                           GValue     *value,
                           GParamSpec *pspec)
{
  DemoMessage *self = DEMO_MESSAGE (object);

  switch (prop_id) {
  case PROP_SENDER:
    g_value_set_string (value, self->sender);
    break;
  case PROP_SUBJECT:
    g_value_set_string (value, self->subject);
    break;
  case PROP_PREVIEW:
    g_value_set_string (value, self->preview);
    break;
  case PROP_TIME:
    g_value_set_string (value, self->time);
    break;
  case PROP_UNREAD:
    g_value_set_boolean (value, self->unread);
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
demo_message_set_property (GObject      *object,
                           guint         prop_id,
                           const GValue *value,
                           GParamSpec   *pspec)
{
  DemoMessage *self = DEMO_MESSAGE (object);

  switch (prop_id) {
  case PROP_SENDER:
    self->sender = g_value_dup_string (value);
    break;
  case PROP_SUBJECT:
    self->subject = g_value_dup_string (value);
    break;
  case PROP_PREVIEW:
    self->preview = g_value_dup_string (value);
    break;
  case PROP_TIME:
    self->time = g_value_dup_string (value);
    break;
  case PROP_UNREAD:
    demo_message_set_unread (self, g_value_get_boolean (value));
    break;
  default:
    G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
  }
}

static void
demo_message_class_init (DemoMessageClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);
  GParamFlags   ro = G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS;

  object_class->finalize = demo_message_finalize;
  object_class->get_property = demo_message_get_property;
  object_class->set_property = demo_message_set_property;

  props[PROP_SENDER] = g_param_spec_string ("sender", NULL, NULL, "", ro);
  props[PROP_SUBJECT] = g_param_spec_string ("subject", NULL, NULL, "", ro);
  props[PROP_PREVIEW] = g_param_spec_string ("preview", NULL, NULL, "", ro);
  props[PROP_TIME] = g_param_spec_string ("time", NULL, NULL, "", ro);
  props[PROP_UNREAD] = g_param_spec_boolean ("unread", NULL, NULL, FALSE,
                                             G_PARAM_READWRITE | G_PARAM_EXPLICIT_NOTIFY |
                                                 G_PARAM_STATIC_STRINGS);

  g_object_class_install_properties (object_class, N_PROPS, props);
}

static void
demo_message_init (DemoMessage *self G_GNUC_UNUSED)
{
}

DemoMessage *
demo_message_new (const char *sender,
                  const char *subject,
                  const char *preview,
                  const char *time,
                  gboolean    unread)
{
  return g_object_new (DEMO_TYPE_MESSAGE,
                       "sender", sender,
                       "subject", subject,
                       "preview", preview,
                       "time", time,
                       "unread", unread,
                       NULL);
}

const char *
demo_message_get_sender (DemoMessage *self)
{
  g_return_val_if_fail (DEMO_IS_MESSAGE (self), NULL);
  return self->sender;
}

const char *
demo_message_get_subject (DemoMessage *self)
{
  g_return_val_if_fail (DEMO_IS_MESSAGE (self), NULL);
  return self->subject;
}

const char *
demo_message_get_preview (DemoMessage *self)
{
  g_return_val_if_fail (DEMO_IS_MESSAGE (self), NULL);
  return self->preview;
}

const char *
demo_message_get_time (DemoMessage *self)
{
  g_return_val_if_fail (DEMO_IS_MESSAGE (self), NULL);
  return self->time;
}

gboolean
demo_message_get_unread (DemoMessage *self)
{
  g_return_val_if_fail (DEMO_IS_MESSAGE (self), FALSE);
  return self->unread;
}

void
demo_message_set_unread (DemoMessage *self,
                         gboolean     unread)
{
  g_return_if_fail (DEMO_IS_MESSAGE (self));

  unread = !!unread;
  if (self->unread == unread)
    return;

  self->unread = unread;
  g_object_notify_by_pspec (G_OBJECT (self), props[PROP_UNREAD]);
}
