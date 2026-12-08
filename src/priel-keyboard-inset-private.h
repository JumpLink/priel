/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

#pragma once

#include "priel-keyboard-inset.h"

G_BEGIN_DECLS

/* The test seam. The easing of a CSS cubic-bezier from (0, 0) to (1, 1): the progress for time
 * @t in [0, 1]. */
double priel_keyboard_inset_ease (double x1,
                                  double y1,
                                  double x2,
                                  double y2,
                                  double t);

G_END_DECLS
