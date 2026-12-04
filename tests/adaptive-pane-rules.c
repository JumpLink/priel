/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* The pure rules of docs/design/adaptive-pane.md, "Breakpoints": which size class a width in sp
 * belongs to and which presentation a class gets, as vectors. The widget has no copy of them: the
 * host's breakpoints do that work, so the vectors hold the breakpoint conditions themselves. */

#include <adwaita.h>
#include <priel.h>

typedef enum {
  CLASS_COMPACT,
  CLASS_MEDIUM,
  CLASS_EXPANDED,
} SizeClass;

static SizeClass
size_class_for_width (double sp)
{
  if (sp >= 1024)
    return CLASS_EXPANDED;
  if (sp >= 600)
    return CLASS_MEDIUM;
  return CLASS_COMPACT;
}

static PrielAdaptivePanePresentation
presentation_for_class (SizeClass size_class)
{
  switch (size_class) {
  case CLASS_EXPANDED:
    return PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE;
  case CLASS_MEDIUM:
    return PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG;
  default:
    return PRIEL_ADAPTIVE_PANE_PRESENTATION_SHEET;
  }
}

static void
test_size_classes (void)
{
  const struct
  {
    double    sp;
    SizeClass size_class;
  } vectors[] = {
    { 0, CLASS_COMPACT },
    { 360, CLASS_COMPACT },
    { 599, CLASS_COMPACT },
    { 599.9, CLASS_COMPACT },
    { 600, CLASS_MEDIUM },
    { 800, CLASS_MEDIUM },
    { 1023, CLASS_MEDIUM },
    { 1023.9, CLASS_MEDIUM },
    { 1024, CLASS_EXPANDED },
    { 1600, CLASS_EXPANDED },
    { 4096, CLASS_EXPANDED },
  };

  for (guint i = 0; i < G_N_ELEMENTS (vectors); i++)
    g_assert_cmpint (size_class_for_width (vectors[i].sp), ==, vectors[i].size_class);
}

static void
test_presentations (void)
{
  g_assert_cmpint (presentation_for_class (CLASS_COMPACT), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_SHEET);
  g_assert_cmpint (presentation_for_class (CLASS_MEDIUM), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG);
  g_assert_cmpint (presentation_for_class (CLASS_EXPANDED), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE);

  /* The four widths of the spec, end to end. */
  g_assert_cmpint (presentation_for_class (size_class_for_width (1024)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE);
  g_assert_cmpint (presentation_for_class (size_class_for_width (1023)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG);
  g_assert_cmpint (presentation_for_class (size_class_for_width (600)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG);
  g_assert_cmpint (presentation_for_class (size_class_for_width (599)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_SHEET);

  /* 200 % text halves the width in sp: a 1024 px window is 512 sp. */
  g_assert_cmpint (presentation_for_class (size_class_for_width (1024 / 2.0)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_SHEET);
  g_assert_cmpint (presentation_for_class (size_class_for_width (1600 / 2.0)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_DIALOG);
  g_assert_cmpint (presentation_for_class (size_class_for_width (2048 / 2.0)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_INLINE);
}

static void
test_conditions (void)
{
  const char *texts[] = { "min-width: 600sp", "min-width: 1024sp" };

  for (guint i = 0; i < G_N_ELEMENTS (texts); i++) {
    AdwBreakpointCondition *condition = adw_breakpoint_condition_parse (texts[i]);
    g_autofree char        *round_trip = NULL;

    g_assert_nonnull (condition);
    round_trip = adw_breakpoint_condition_to_string (condition);
    g_assert_cmpstr (round_trip, ==, texts[i]);
    adw_breakpoint_condition_free (condition);
  }
}

static void
test_defaults (void)
{
  GtkWidget *pane = g_object_ref_sink (priel_adaptive_pane_new ());

  g_assert_cmpint (priel_adaptive_pane_get_presentation (PRIEL_ADAPTIVE_PANE (pane)), ==, PRIEL_ADAPTIVE_PANE_PRESENTATION_SHEET);
  g_assert_false (priel_adaptive_pane_get_open (PRIEL_ADAPTIVE_PANE (pane)));
  g_assert_cmpstr (priel_adaptive_pane_get_title (PRIEL_ADAPTIVE_PANE (pane)), ==, "");
  g_object_unref (pane);
}

int
main (int   argc,
      char *argv[])
{
  g_test_init (&argc, &argv, NULL);
  adw_init ();
  g_test_add_func ("/adaptive-pane-rules/size-classes", test_size_classes);
  g_test_add_func ("/adaptive-pane-rules/presentations", test_presentations);
  g_test_add_func ("/adaptive-pane-rules/conditions", test_conditions);
  g_test_add_func ("/adaptive-pane-rules/defaults", test_defaults);
  return g_test_run ();
}
