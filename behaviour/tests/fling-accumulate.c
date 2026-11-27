/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>
#include <math.h>

#include "ebb-fling.h"

#define MAX_V 8000

static void
test_table (void)
{
  static const double rows[][3] = {
    { 2000, 0, 2000 },
    { 2000, 1000, 3000 },
    { 2000, 2000, 4000 },
    { 2000, 200, 2200 },
    { 600, 2000, 2600 },
    { 2000, -1000, 2000 },
    { -2000, 1272, -2000 },
    { -2000, -1500, -3500 },
    { 4000, 3000, 7000 },
    { 6000, 3000, 8000 },
    { -6000, -3000, -8000 },
  };

  for (unsigned i = 0; i < G_N_ELEMENTS (rows); i++)
    g_assert_cmpfloat (ebb_fling_accumulate (rows[i][0], rows[i][1], MAX_V), ==, rows[i][2]);
}

/* The wind-up of "Parity vectors": 2000 px/s flicks 200 ms apart. */
static void
test_wind_up (void)
{
  static const double leaves[] = { 2000, 3272.0, 4501.7, 5838.9, 7224.3, 8000, 8000 };
  EbbFling            f;
  double              last = 0;

  for (unsigned i = 0; i < G_N_ELEMENTS (leaves); i++) {
    double v = ebb_fling_accumulate (2000, last, MAX_V);

    g_assert_cmpfloat (fabs (v - leaves[i]), <, 0.5);
    ebb_fling_init (&f, 0.015, 160);
    ebb_fling_start (&f, v);
    last = ebb_fling_velocity_at (&f, 200);
  }
}

static void
test_cap_and_rest (void)
{
  g_assert_cmpfloat (ebb_fling_accumulate (9000, 0, MAX_V), ==, MAX_V);
  g_assert_cmpfloat (ebb_fling_accumulate (-9000, 0, MAX_V), ==, -MAX_V);
  /* a finger below the minimum is the caller's business; a zero velocity adds nothing */
  g_assert_cmpfloat (ebb_fling_accumulate (0, 2000, MAX_V), ==, 0);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  g_test_add_func ("/ebb/fling-accumulate/table", test_table);
  g_test_add_func ("/ebb/fling-accumulate/wind-up", test_wind_up);
  g_test_add_func ("/ebb/fling-accumulate/cap-and-rest", test_cap_and_rest);
  return g_test_run ();
}
