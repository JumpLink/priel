/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* stats REFRESH_MS < intervals     one interval in ms per line
 * stats --self-test
 *
 * Also linked into bench/replay (compiled with BENCH_STATS_NO_MAIN). */

#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int
cmp_double (const void *a,
            const void *b)
{
  double x = *(const double *) a, y = *(const double *) b;

  return (x > y) - (x < y);
}

void
bench_stats_compute (double     *intervals,
                     size_t      n,
                     double      refresh_ms,
                     BenchStats *out)
{
  size_t i, p95;

  memset (out, 0, sizeof *out);
  out->n = n;
  if (n == 0)
    return;

  qsort (intervals, n, sizeof (double), cmp_double);
  p95 = (size_t) ((double) n * 0.95);
  if (p95 > n - 1)
    p95 = n - 1;
  out->p50 = intervals[n / 2];
  out->p95 = intervals[p95];
  out->max = intervals[n - 1];
  for (i = 0; i < n; i++)
    if (intervals[i] > refresh_ms * 1.5)
      out->missed++;
}

#ifndef BENCH_STATS_NO_MAIN

static int
self_test (void)
{
  /* 20 intervals at 16.6 ms, one 33 ms (> 24.9), one 17 ms: 22 values. */
  double     v[22];
  BenchStats s;
  size_t     i;

  for (i = 0; i < 20; i++)
    v[i] = 16.6;
  v[20] = 33.0;
  v[21] = 17.0;
  bench_stats_compute (v, 22, 16.6, &s);
  if (s.n != 22 || s.missed != 1 || s.max != 33.0 || s.p50 != 16.6) {
    fprintf (stderr, "stats: self-test failed (missed %zu max %g p50 %g)\n", s.missed, s.max, s.p50);
    return 1;
  }
  /* index floor (22 * 0.95) = 20 of the sorted values: 17.0 */
  if (s.p95 != 17.0) {
    fprintf (stderr, "stats: self-test failed (p95 %g, want 17)\n", s.p95);
    return 1;
  }
  return 0;
}

int
main (int    argc,
      char **argv)
{
  double    *v = NULL;
  size_t     n = 0, cap = 0;
  double     x;
  BenchStats s;

  if (argc == 2 && strcmp (argv[1], "--self-test") == 0)
    return self_test ();
  if (argc != 2) {
    fprintf (stderr, "usage: stats REFRESH_MS < intervals | stats --self-test\n");
    return 2;
  }
  while (scanf ("%lf", &x) == 1) {
    if (n == cap) {
      cap = cap ? cap * 2 : 256;
      v = realloc (v, cap * sizeof (double));
      if (!v)
        return 1;
    }
    v[n++] = x;
  }
  bench_stats_compute (v, n, atof (argv[1]), &s);
  printf ("n %zu p50 %.3f p95 %.3f max %.3f missed %zu\n", s.n, s.p50, s.p95, s.max, s.missed);
  free (v);
  return 0;
}

#endif
