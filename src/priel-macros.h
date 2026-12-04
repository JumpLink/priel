/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

/* The library is built with hidden visibility; a symbol is public when its
 * declaration carries PRIEL_API. On Windows the DLL exports it and a consumer imports it.
 * PRIEL_STATIC marks the static build that tests and the demo link, which has neither. */
#if defined(PRIEL_STATIC)
#define _PRIEL_EXTERN extern
#elif defined(_WIN32)
#if defined(PRIEL_COMPILATION)
#define _PRIEL_EXTERN __declspec (dllexport) extern
#else
#define _PRIEL_EXTERN __declspec (dllimport) extern
#endif
#elif defined(PRIEL_COMPILATION) && defined(__GNUC__)
#define _PRIEL_EXTERN __attribute__ ((visibility ("default"))) extern
#else
#define _PRIEL_EXTERN extern
#endif

#define PRIEL_API _PRIEL_EXTERN
