/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#if !defined(_PRIEL_INSIDE) && !defined(PRIEL_COMPILATION)
#error "Only <priel.h> can be included directly."
#endif

/* The library is built with hidden visibility; a symbol is public when its
 * declaration carries PRIEL_API. */
#if defined(PRIEL_COMPILATION) && defined(__GNUC__)
#define _PRIEL_EXTERN __attribute__ ((visibility ("default"))) extern
#else
#define _PRIEL_EXTERN extern
#endif

#define PRIEL_API _PRIEL_EXTERN
