/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include "priel-version.h"

/**
 * priel_get_major_version:
 *
 * Returns the major version number of the Priel library that is running.
 *
 * Returns: the major version number
 */
guint
priel_get_major_version (void)
{
  return PRIEL_MAJOR_VERSION;
}
