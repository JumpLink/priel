/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <glib.h>

#include "ebb-decision.h"

static const EbbPreset preset = {
  .drag_threshold = 8,
  .arm_px = 72,
  .arm_fraction = 0.35,
  .flick_velocity = { 300, 300 },
  .estimator = EBB_VELOCITY_MEAN,
  .velocity_window_ms = 100,
  .velocity_idle_gap_ms = 50,
  .touchpad_base_distance = 400,
  .touchpad_orientation_factor = 1,
};

static void
test_reminder_vectors (gconstpointer data)
{
  EbbDevice device = GPOINTER_TO_INT (data);

  g_assert_true (ebb_is_armed (72, 100, &preset));
  g_assert_false (ebb_is_armed (71, 100, &preset));
  g_assert_true (ebb_is_armed (140, 400, &preset));
  g_assert_false (ebb_is_armed (139, 400, &preset));
  g_assert_true (ebb_is_armed (-72, 100, &preset));
  g_assert_false (ebb_is_armed (-71, 100, &preset));

  g_assert_cmpint (ebb_decide (72, 0, 100, device, &preset), ==, EBB_DECISION_COMMIT);
  g_assert_cmpint (ebb_decide (71, 0, 100, device, &preset), ==, EBB_DECISION_CANCEL);
  g_assert_cmpint (ebb_decide (140, 0, 400, device, &preset), ==, EBB_DECISION_COMMIT);
  g_assert_cmpint (ebb_decide (139, 0, 400, device, &preset), ==, EBB_DECISION_CANCEL);
}

static void
test_flick (gconstpointer data)
{
  EbbDevice device = GPOINTER_TO_INT (data);

  g_assert_cmpint (ebb_decide (20, 300, 400, device, &preset), ==, EBB_DECISION_COMMIT);
  g_assert_cmpint (ebb_decide (20, 299, 400, device, &preset), ==, EBB_DECISION_CANCEL);
  g_assert_cmpint (ebb_decide (20, -300, 400, device, &preset), ==, EBB_DECISION_CANCEL);
  /* Armed, but flicked back. */
  g_assert_true (ebb_is_armed (200, 400, &preset));
  g_assert_cmpint (ebb_decide (200, -300, 400, device, &preset), ==, EBB_DECISION_CANCEL);
  /* Negative offsets mirror. */
  g_assert_cmpint (ebb_decide (-20, -300, 400, device, &preset), ==, EBB_DECISION_COMMIT);
  g_assert_cmpint (ebb_decide (-20, 300, 400, device, &preset), ==, EBB_DECISION_CANCEL);
}

static void
test_device_classes_differ (void)
{
  EbbPreset p = preset;

  p.flick_velocity[EBB_DEVICE_TOUCHPAD] = 500;
  g_assert_cmpint (ebb_decide (20, 300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, EBB_DECISION_COMMIT);
  g_assert_cmpint (ebb_decide (20, 300, 400, EBB_DEVICE_TOUCHPAD, &p), ==, EBB_DECISION_CANCEL);
}

static void
test_settle_direction (void)
{
  EbbPreset p = preset;

  /* Without flick_reverses it is ebb_decide (): a flick against the offset cancels. */
  g_assert_cmpint (ebb_settle_direction (20, -300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 0);
  g_assert_cmpint (ebb_settle_direction (200, 0, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 1);
  g_assert_cmpint (ebb_settle_direction (-200, 0, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, -1);

  p.flick_reverses = true;
  g_assert_cmpint (ebb_settle_direction (20, -300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, -1);
  g_assert_cmpint (ebb_settle_direction (-20, 300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 1);
  /* Below the flick velocity nothing changes. */
  g_assert_cmpint (ebb_settle_direction (20, -299, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 0);
  /* Projected past the start: opposite side; still beyond the midpoint: Adwaita commits forward. */
  g_assert_cmpint (ebb_settle_direction (200, -300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 1);
  /* A flick along the offset still commits. */
  g_assert_cmpint (ebb_settle_direction (20, 300, 400, EBB_DEVICE_TOUCHSCREEN, &p), ==, 1);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_data_func ("/ebb/decision/reminder-vectors/touchscreen",
                        GINT_TO_POINTER (EBB_DEVICE_TOUCHSCREEN), test_reminder_vectors);
  g_test_add_data_func ("/ebb/decision/reminder-vectors/touchpad",
                        GINT_TO_POINTER (EBB_DEVICE_TOUCHPAD), test_reminder_vectors);
  g_test_add_data_func ("/ebb/decision/flick/touchscreen",
                        GINT_TO_POINTER (EBB_DEVICE_TOUCHSCREEN), test_flick);
  g_test_add_data_func ("/ebb/decision/flick/touchpad",
                        GINT_TO_POINTER (EBB_DEVICE_TOUCHPAD), test_flick);
  g_test_add_func ("/ebb/decision/settle-direction", test_settle_direction);
  g_test_add_func ("/ebb/decision/device-classes-differ", test_device_classes_differ);

  return g_test_run ();
}
