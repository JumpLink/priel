/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* Plan P54: PrielSelectionGesture and PrielSelectionCheck on a GtkListView and on a boxed list of
 * AdwActionRow, with the header bar the spec asks the app to bind.
 *
 *   priel-selection-demo                  both lists, long press a row to select
 *   priel-selection-demo --self-test      long press, drag and leave through the seam (dev/headless-run)
 */

#include <adwaita.h>
#include <priel.h>

#include "priel-selection-gesture-private.h"

#define APP_ID "eu.jumplink.PrielSelectionDemo"
#define N_ITEMS 30

static gboolean self_test;
static int      failures;

typedef struct
{
  PrielSelectionGesture *gesture;
  GtkWidget             *list;
} Page;

static void
check (gboolean ok, const char *what)
{
  g_print ("%s: %s\n", ok ? "ok" : "FAIL", what);
  if (!ok)
    failures++;
}

static void
on_select (GtkButton *button G_GNUC_UNUSED, PrielSelectionGesture *gesture)
{
  priel_selection_gesture_set_active (gesture, TRUE);
}

static void
on_cancel (GtkButton *button G_GNUC_UNUSED, PrielSelectionGesture *gesture)
{
  priel_selection_gesture_set_active (gesture, FALSE);
}

static void
setup_item (GtkListItemFactory *factory G_GNUC_UNUSED, GtkListItem *item, gpointer data G_GNUC_UNUSED)
{
  GtkWidget *grid = gtk_grid_new ();
  GtkWidget *label = gtk_label_new ("");

  gtk_widget_set_hexpand (label, TRUE);
  gtk_label_set_xalign (GTK_LABEL (label), 0);
  gtk_widget_set_margin_top (label, 14);
  gtk_widget_set_margin_bottom (label, 14);
  gtk_grid_attach (GTK_GRID (grid), priel_selection_check_new (), 0, 0, 1, 1);
  gtk_grid_attach (GTK_GRID (grid), label, 1, 0, 1, 1);
  gtk_list_item_set_child (item, grid);
}

static void
bind_item (GtkListItemFactory *factory G_GNUC_UNUSED, GtkListItem *item, gpointer data G_GNUC_UNUSED)
{
  GtkWidget *label = gtk_widget_get_last_child (gtk_list_item_get_child (item));

  gtk_label_set_text (GTK_LABEL (label), gtk_string_object_get_string (gtk_list_item_get_item (item)));
}

static GtkWidget *
make_view_page (Page *page)
{
  GtkStringList      *strings = gtk_string_list_new (NULL);
  GtkListItemFactory *factory = gtk_signal_list_item_factory_new ();
  GtkWidget          *scroll = priel_scroll_view_new ();

  for (guint i = 0; i < N_ITEMS; i++) {
    char *s = g_strdup_printf ("Harbour entry %u", i + 1);

    gtk_string_list_append (strings, s);
    g_free (s);
  }
  g_signal_connect (factory, "setup", G_CALLBACK (setup_item), NULL);
  g_signal_connect (factory, "bind", G_CALLBACK (bind_item), NULL);
  page->list = gtk_list_view_new (GTK_SELECTION_MODEL (gtk_multi_selection_new (G_LIST_MODEL (strings))), factory);
  gtk_widget_add_css_class (page->list, "rich-list");
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroll), page->list);
  page->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (page->gesture, page->list);
  return scroll;
}

static GtkWidget *
make_boxed_page (Page *page)
{
  GtkWidget *scroll = priel_scroll_view_new ();

  page->list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (page->list), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (page->list, "boxed-list");
  gtk_widget_set_margin_top (page->list, 12);
  gtk_widget_set_margin_bottom (page->list, 12);
  gtk_widget_set_margin_start (page->list, 12);
  gtk_widget_set_margin_end (page->list, 12);
  gtk_widget_set_valign (page->list, GTK_ALIGN_START);
  for (guint i = 0; i < N_ITEMS; i++) {
    GtkWidget *row = adw_action_row_new ();
    char      *s = g_strdup_printf ("Boxed entry %u", i + 1);

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), s);
    g_free (s);
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);
    adw_action_row_add_prefix (ADW_ACTION_ROW (row), priel_selection_check_new ());
    gtk_list_box_append (GTK_LIST_BOX (page->list), row);
  }
  priel_scroll_view_set_child (PRIEL_SCROLL_VIEW (scroll), page->list);
  page->gesture = priel_selection_gesture_new ();
  priel_selection_gesture_set_list (page->gesture, page->list);
  return scroll;
}

static GtkWidget *
nth_child (GtkWidget *w, int n)
{
  GtkWidget *c = gtk_widget_get_first_child (w);

  while (c && n-- > 0)
    c = gtk_widget_get_next_sibling (c);
  return c;
}

static Page       pages[2];
static GtkWidget *demo_stack;

static gboolean
run_self_test (gpointer data)
{
  int                    p = GPOINTER_TO_INT (data);
  PrielSelectionGesture *g = pages[p].gesture;
  GtkWidget             *l = pages[p].list;

  priel_selection_gesture_press_row (g, nth_child (l, 1), 1000);
  check (priel_selection_gesture_get_active (g), "the long press enters the mode");
  priel_selection_gesture_move_to_row (g, nth_child (l, 3), 1300);
  priel_selection_gesture_lift (g);
  check (priel_selection_gesture_get_n_selected (g) == 3, "the drag selects three rows");
  priel_selection_gesture_set_active (g, FALSE);
  check (!priel_selection_gesture_get_active (g) && priel_selection_gesture_get_n_selected (g) == 0,
         "leaving unselects");
  if (p == 0) {
    adw_view_stack_set_visible_child_name (ADW_VIEW_STACK (demo_stack), "boxed");
    g_timeout_add (600, run_self_test, GINT_TO_POINTER (1));
  } else {
    g_application_quit (g_application_get_default ());
  }
  return G_SOURCE_REMOVE;
}

static void
activate (GApplication *app, gpointer user_data G_GNUC_UNUSED)
{
  GtkWidget *window = adw_application_window_new (GTK_APPLICATION (app));
  GtkWidget *toolbar = adw_toolbar_view_new ();
  GtkWidget *header = adw_header_bar_new ();
  GtkWidget *stack = adw_view_stack_new ();
  GtkWidget *select = gtk_button_new_with_label ("Select");
  GtkWidget *cancel = gtk_button_new_with_label ("Cancel");
  GtkWidget *switcher = adw_view_switcher_new ();

  demo_stack = stack;
  adw_view_stack_add_titled (ADW_VIEW_STACK (stack), make_view_page (&pages[0]), "view", "List view");
  adw_view_stack_add_titled (ADW_VIEW_STACK (stack), make_boxed_page (&pages[1]), "boxed", "Boxed");
  adw_view_switcher_set_stack (ADW_VIEW_SWITCHER (switcher), ADW_VIEW_STACK (stack));
  adw_view_switcher_set_policy (ADW_VIEW_SWITCHER (switcher), ADW_VIEW_SWITCHER_POLICY_WIDE);
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), switcher);
  adw_header_bar_pack_start (ADW_HEADER_BAR (header), select);
  adw_header_bar_pack_end (ADW_HEADER_BAR (header), cancel);
  for (int p = 0; p < 2; p++) {
    g_signal_connect (select, "clicked", G_CALLBACK (on_select), pages[p].gesture);
    g_signal_connect (cancel, "clicked", G_CALLBACK (on_cancel), pages[p].gesture);
    g_object_bind_property (pages[p].gesture, "active", cancel, "visible", G_BINDING_SYNC_CREATE);
    g_object_bind_property (pages[p].gesture, "active", select, "visible", G_BINDING_SYNC_CREATE | G_BINDING_INVERT_BOOLEAN);
  }
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), stack);
  adw_application_window_set_content (ADW_APPLICATION_WINDOW (window), toolbar);
  gtk_window_set_default_size (GTK_WINDOW (window), 360, 740);
  gtk_window_present (GTK_WINDOW (window));
  if (self_test)
    g_timeout_add (800, run_self_test, GINT_TO_POINTER (0));
}

int
main (int    argc,
      char **argv)
{
  AdwApplication *app;
  int             status, out = 0;

  for (int i = 1; i < argc; i++) {
    if (g_str_equal (argv[i], "--self-test"))
      self_test = TRUE;
    else
      argv[++out] = argv[i];
  }
  argc = out + 1;

  adw_init ();
  app = adw_application_new (APP_ID, G_APPLICATION_NON_UNIQUE);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);
  return failures ? 1 : status;
}
