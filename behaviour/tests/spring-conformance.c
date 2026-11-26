/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include <adwaita.h>
#include <math.h>

#include "ebb-spring.h"
#include "../../tests/priel-test-log.h"

static void
noop (G_GNUC_UNUSED double   value,
      G_GNUC_UNUSED gpointer user_data)
{
}

static const struct
{
  double ratio, mass, stiffness;
} params[] = {
  { 1, 1, 1000 },
  { 0.8, 1, 400 },
  { 1, 0.5, 500 },
};

static const double velocities[] = { 0, 500, -500, 3000, -3000 };

static void
compare (double   ratio,
         double   mass,
         double   stiffness,
         double   v0,
         gboolean clamp)
{
  GtkWidget          *widget = gtk_label_new ("x");
  AdwAnimationTarget *target = adw_callback_animation_target_new (noop, NULL, NULL);
  AdwSpringParams    *sp = adw_spring_params_new (ratio, mass, stiffness);
  AdwAnimation       *adw = adw_spring_animation_new (widget, 360, 0, sp, target);
  EbbSpring           ebb;
  double              end, t;

  adw_spring_animation_set_initial_velocity (ADW_SPRING_ANIMATION (adw), v0);
  adw_spring_animation_set_clamp (ADW_SPRING_ANIMATION (adw), clamp);
  adw_spring_animation_set_epsilon (ADW_SPRING_ANIMATION (adw), 0.001);

  ebb_spring_init (&ebb, ratio, mass, stiffness, 0.001);
  ebb_spring_start (&ebb, 360, 0, v0, clamp);

  end = ebb_spring_duration (&ebb);
  g_assert_true (isfinite (end));
  if (clamp)
    g_assert_cmpfloat (end, ==, adw_spring_animation_get_estimated_duration (ADW_SPRING_ANIMATION (adw)));
  else
    end = MAX (end, adw_spring_animation_get_estimated_duration (ADW_SPRING_ANIMATION (adw)));

  for (t = 0; t <= end; t += 1) {
    double va = adw_spring_animation_calculate_value (ADW_SPRING_ANIMATION (adw), (guint) t);
    double vv = adw_spring_animation_calculate_velocity (ADW_SPRING_ANIMATION (adw), (guint) t);

    if (clamp && t >= end)
      break;
    if (fabs (ebb_spring_value_at (&ebb, t) - va) > 0.5 ||
        fabs (ebb_spring_velocity_at (&ebb, t) - vv) > 0.01 * fabs (vv) + 1e-6)
      g_error ("mismatch (%g,%g,%g) v0=%g clamp=%d t=%g: value %g vs %g, velocity %g vs %g",
               ratio, mass, stiffness, v0, clamp, t,
               ebb_spring_value_at (&ebb, t), va, ebb_spring_velocity_at (&ebb, t), vv);
  }

  g_object_unref (adw);
  g_object_ref_sink (widget);
  g_object_unref (widget);
  adw_spring_params_unref (sp);
}

static void
test_conformance (void)
{
  guint i, j;

  for (i = 0; i < G_N_ELEMENTS (params); i++)
    for (j = 0; j < G_N_ELEMENTS (velocities); j++) {
      compare (params[i].ratio, params[i].mass, params[i].stiffness, velocities[j], FALSE);
      compare (params[i].ratio, params[i].mass, params[i].stiffness, velocities[j], TRUE);
    }
}

int
main (int   argc,
      char *argv[])
{
  gtk_test_init (&argc, &argv, NULL);
  priel_test_tolerate_headless_frame_timings ();
  adw_init ();
  g_test_add_func ("/ebb/spring/conformance-adw", test_conformance);
  return g_test_run ();
}
