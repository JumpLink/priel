/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* replay TRACE
 *
 * Feeds a trace into the numbers a gesture decision reads, with no compositor: the displacement
 * along x, the velocity over the last 40 ms before release, and the burst statistics of the sample
 * intervals. The generated traces carry `# expect-displacement` and `# expect-velocity` headers;
 * replay fails when the trace does not deliver them, so a boundary pair (71 and 72 px) is proven
 * to sit on the boundary before any decision is tested against it. The commit decision itself
 * (plan P02) plugs in here once it exists; this runner is the corpus' own check until then. */

#include "stats.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SAMPLES 4096
#define VELOCITY_WINDOW_MS 40.0
#define REFRESH_MS (1000.0 / 120.0)

typedef struct
{
  double t, x, y;
  int    id;
} Sample;

static Sample samples[MAX_SAMPLES];

int
main (int    argc,
      char **argv)
{
  FILE      *f;
  char       line[256];
  size_t     n = 0, i;
  int        have_disp = 0, have_vel = 0, first_id = -1, vertical = 0;
  double     want_disp = 0, want_vel = 0, disp, vel = 0;
  double     intervals[MAX_SAMPLES];
  size_t     ni = 0, last = 0;
  double     prev_t = 0;
  BenchStats stats;
  int        failed = 0;

  if (argc != 2) {
    fprintf (stderr, "usage: replay TRACE\n");
    return 2;
  }
  f = fopen (argv[1], "r");
  if (!f) {
    perror (argv[1]);
    return 2;
  }
  while (fgets (line, sizeof line, f)) {
    Sample s = { 0 };
    int    k;

    if (line[0] == '#') {
      if (strncmp (line, "# axis vertical", 15) == 0)
        vertical = 1;
      else if (sscanf (line, "# expect-displacement %lf", &want_disp) == 1)
        have_disp = 1;
      else if (sscanf (line, "# expect-velocity %lf", &want_vel) == 1)
        have_vel = 1;
      continue;
    }
    s.id = 0;
    k = sscanf (line, "%lf %lf %lf %d", &s.t, &s.x, &s.y, &s.id);
    if (k < 3)
      continue;
    if (n == MAX_SAMPLES) {
      fprintf (stderr, "replay: trace too long\n");
      return 2;
    }
    samples[n++] = s;
  }
  fclose (f);
  if (n < 2) {
    fprintf (stderr, "replay: %s: fewer than two samples\n", argv[1]);
    return 1;
  }

  first_id = samples[0].id;
  {
    size_t first = n;
    int    seen = 0;

    for (i = 0; i < n; i++) {
      if (samples[i].id != first_id)
        continue;
      if (!seen) {
        first = i;
        seen = 1;
      } else {
        intervals[ni++] = samples[i].t - prev_t;
      }
      prev_t = samples[i].t;
      last = i;
    }
    disp = vertical ? samples[last].y - samples[first].y : samples[last].x - samples[first].x;
    for (i = last; i-- > first;) {
      if (samples[i].id != first_id)
        continue;
      if (samples[last].t - samples[i].t >= VELOCITY_WINDOW_MS - 1e-9) {
        vel = (vertical ? samples[last].y - samples[i].y : samples[last].x - samples[i].x) / ((samples[last].t - samples[i].t) / 1000.0);
        break;
      }
    }
  }

  bench_stats_compute (intervals, ni, REFRESH_MS, &stats);
  printf ("%s: displacement %.3f px, release velocity %.1f px/s, %zu intervals p50 %.1f p95 %.1f max %.1f missed %zu\n",
          argv[1], disp, vel, stats.n, stats.p50, stats.p95, stats.max, stats.missed);

  if (have_disp && fabs (disp - want_disp) > 0.001) {
    fprintf (stderr, "replay: expected displacement %.3f, got %.3f\n", want_disp, disp);
    failed = 1;
  }
  if (have_vel && fabs (vel - want_vel) > fabs (want_vel) * 0.001) {
    fprintf (stderr, "replay: expected release velocity %.1f, got %.1f\n", want_vel, vel);
    failed = 1;
  }
  return failed;
}
