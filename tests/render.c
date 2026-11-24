/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* render FILE.ui OUT.png [WIDTHxHEIGHT]  — default 320x120 */

#include "render-lib.h"

int
main (int argc, char **argv)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (GdkTexture) texture = NULL;
  int width = 320, height = 120;

  if (argc < 3) {
    g_printerr ("usage: render FILE.ui OUT.png [WIDTHxHEIGHT]\n");
    return 2;
  }

  if (argc > 3 && sscanf (argv[3], "%dx%d", &width, &height) != 2) {
    g_printerr ("render: bad size '%s'\n", argv[3]);
    return 2;
  }

  gtk_init ();

  texture = priel_test_render_ui (argv[1], width, height, &error);
  if (!texture) {
    g_printerr ("render: %s\n", error->message);
    return 1;
  }

  if (!gdk_texture_save_to_png (texture, argv[2])) {
    g_printerr ("render: cannot write %s\n", argv[2]);
    return 1;
  }

  return 0;
}
