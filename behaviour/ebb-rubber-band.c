/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "ebb-rubber-band.h"

double
ebb_rubber_band (double amount,
                 double d)
{
  if (d == 0)
    return amount;

  return (1 - 1 / (1 + amount * d)) / d;
}
