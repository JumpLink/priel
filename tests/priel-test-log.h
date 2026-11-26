/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <glib.h>

/* GDK logs through g_log_structured, and GTest's fatal-warnings mask aborts in the default writer,
 * before g_test_log_set_fatal_handler is ever asked. The headless compositor's presentation
 * feedback now and then disagrees with the frame clock by a few milliseconds, GDK warns "Duplicate
 * call to gdk_frame_timings_presented() with different values", and the test dies with SIGABRT
 * although the widget did nothing wrong. This writer drops exactly that warning; every other
 * message, every other domain and every other level still reaches the default writer and stays
 * fatal. */
static GLogWriterOutput
priel_test_log_writer (GLogLevelFlags   level,
                       const GLogField *fields,
                       gsize            n_fields,
                       gpointer         user_data)
{
  const char *domain = NULL;
  const char *message = NULL;

  for (gsize i = 0; i < n_fields; i++) {
    if (g_strcmp0 (fields[i].key, "GLIB_DOMAIN") == 0)
      domain = fields[i].value;
    else if (g_strcmp0 (fields[i].key, "MESSAGE") == 0)
      message = fields[i].value;
  }

  if ((level & G_LOG_LEVEL_WARNING) && g_strcmp0 (domain, "Gdk") == 0 && message != NULL &&
      g_str_has_prefix (message, "Duplicate call to gdk_frame_timings_presented()"))
    return G_LOG_WRITER_HANDLED;

  return g_log_writer_default (level, fields, n_fields, user_data);
}

/* Call once, right after g_test_init. */
static inline void
priel_test_tolerate_headless_frame_timings (void)
{
  g_log_set_writer_func (priel_test_log_writer, NULL, NULL);
}
