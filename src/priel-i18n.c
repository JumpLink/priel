/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#include <glib.h>
#include <libintl.h>

/* The gettext domain "priel" belongs to the library: the application only
 * picks it as its default. PRIEL_LOCALEDIR points a build tree at its own
 * po/<lang>/LC_MESSAGES/priel.mo. */
static void
priel_i18n_init (void)
{
  const char *dir = g_getenv ("PRIEL_LOCALEDIR");

  bindtextdomain ("priel", dir ? dir : PRIEL_LOCALEDIR);
  bind_textdomain_codeset ("priel", "UTF-8");
}

/* MSVC has no constructor attribute: it runs what sits in the .CRT$XCU section. */
#if defined(_MSC_VER)
#pragma section(".CRT$XCU", read)
static void __cdecl
priel_i18n_init_crt (void)
{
  priel_i18n_init ();
}
__declspec (allocate (".CRT$XCU")) static void (__cdecl *priel_i18n_init_ptr) (void) = priel_i18n_init_crt;
#else
static void __attribute__ ((constructor))
priel_i18n_init_ctor (void)
{
  priel_i18n_init ();
}
#endif
