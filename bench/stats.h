/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stddef.h>

/* The burst statistics of VibeOS's extension/framelog.js: interval p50, p95 (index
 * floor (n * 0.95) of the sorted intervals), max, and how many intervals exceed 1.5
 * refresh periods (a frame missed). */
typedef struct
{
  size_t n;
  double p50, p95, max;
  size_t missed;
} BenchStats;

/* `intervals` is sorted in place. */
void bench_stats_compute (double     *intervals,
                          size_t      n,
                          double      refresh_ms,
                          BenchStats *out);
