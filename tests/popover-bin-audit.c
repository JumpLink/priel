/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

/* What a stock GtkPopoverBin does for a context menu on a list row, one test per measurement
 * (plan P17, docs/design/context-bin.md). Input is real: touch, pointer and keys injected through
 * the private compositor (bench/inject).
 *
 * tests/meson.build runs every path as its own test. A requirement GTK does not meet is marked
 * should_fail there, with the reason at the test below: the suite turns red the day GTK closes the
 * gap. A broken harness must not hide behind that, so everything that is not the measured
 * requirement goes through require (), which exits with 99, meson's hard error.
 *
 *   popover-bin-audit --show [reduced]     hold the specified look open for a screenshot */

#include <adwaita.h>
#include <glib/gstdio.h>

#define BTN_RIGHT "273"
#define KEY_MENU "0xff67"
#define KEY_SHIFT_F10 "0xffe1+0xffc7"
#define KEY_ALT_LEFT "0xffe9+0xff51"
#define KEY_BACK "0x1008ff26"

#define require(expr)                                                           \
  G_STMT_START                                                                  \
  {                                                                             \
    if (!(expr)) {                                                              \
      g_printerr ("harness: %s is false (%s:%d)\n", #expr, __FILE__, __LINE__); \
      exit (99);                                                                \
    }                                                                           \
  }                                                                             \
  G_STMT_END

typedef enum {
  SCENE_STOCK = 0,
  /* The popover an app would hand over: no arrow, start-aligned, as libadwaita builds its own. */
  SCENE_CONFIGURED = 1 << 0,
  /* The list is the top page of an AdwNavigationView with a page below it. */
  SCENE_NAVIGATION = 1 << 1,
  /* No list: the bin holds a button, so the keyboard focus is inside the bin. */
  SCENE_BUTTON = 1 << 2,
} SceneFlags;

typedef struct
{
  GtkWidget *window, *view, *list, *row, *bin, *child, *popover;
  guint      maps, unmaps, activations, feedbacks;
  gboolean   sampling, active_while_down, active_at_map, child_class_at_map, row_class_at_map;
} Scene;

static void
spin (guint ms)
{
  gint64 end = g_get_monotonic_time () + ms * 1000;

  while (g_get_monotonic_time () < end)
    g_main_context_iteration (NULL, FALSE), g_usleep (1000);
}

static gboolean
row_is_active (Scene *s)
{
  return s->row && (gtk_widget_get_state_flags (s->row) & GTK_STATE_FLAG_ACTIVE) != 0;
}

static void
on_map (Scene *s)
{
  s->maps++;
  s->active_at_map = row_is_active (s);
  s->child_class_at_map = gtk_widget_has_css_class (s->child, "has-open-popup");
  s->row_class_at_map = s->row && gtk_widget_has_css_class (s->row, "has-open-popup");
}

static void
on_unmap (Scene *s)
{
  s->unmaps++;
}

static void
on_row_activated (GtkListBox *list   G_GNUC_UNUSED,
                  GtkListBoxRow *row G_GNUC_UNUSED,
                  Scene             *s)
{
  s->activations++;
}

static gboolean
sample_down (gpointer data)
{
  Scene *s = data;

  s->active_while_down = row_is_active (s);
  return G_SOURCE_REMOVE;
}

/* 250 ms into a touch on the list: is the row drawn pressed? The priming tap of bench/inject lands
 * at 0,0, above the list, and is left out. */
static gboolean
on_event (GtkEventControllerLegacy *controller G_GNUC_UNUSED,
          GdkEvent                            *event,
          Scene                               *s)
{
  double x, y;

  if (gdk_event_get_event_type (event) == GDK_KEY_PRESS)
    g_test_message ("key 0x%x, modifiers 0x%x", gdk_key_event_get_keyval (event),
                    gdk_event_get_modifier_state (event));
  if (gdk_event_get_event_type (event) == GDK_TOUCH_BEGIN && !s->sampling &&
      gdk_event_get_position (event, &x, &y) && y > 50) {
    s->sampling = TRUE;
    g_timeout_add (250, sample_down, s);
  }
  return GDK_EVENT_PROPAGATE;
}

static GMenuModel *
menu_model (void)
{
  GMenu *menu = g_menu_new ();

  g_menu_append (menu, "Reply", "ctx.reply");
  g_menu_append (menu, "Delete", "ctx.delete");
  return G_MENU_MODEL (menu);
}

static Scene *
scene_new (SceneFlags flags)
{
  static const GActionEntry entries[] = { { .name = "reply" }, { .name = "delete" } };
  Scene                    *s = g_new0 (Scene, 1);
  GtkWidget                *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);
  GtkWidget                *header = gtk_label_new ("Audit");
  GtkEventController       *legacy = gtk_event_controller_legacy_new ();
  g_autoptr (GMenuModel) model = menu_model ();
  g_autoptr (GSimpleActionGroup) group = g_simple_action_group_new ();

  gtk_widget_set_size_request (header, -1, 100);
  gtk_box_append (GTK_BOX (box), header);

  s->bin = gtk_popover_bin_new ();
  gtk_popover_bin_set_handle_input (GTK_POPOVER_BIN (s->bin), TRUE);
  if (flags & SCENE_CONFIGURED) {
    GtkWidget *popover = gtk_popover_menu_new_from_model (model);

    gtk_popover_set_position (GTK_POPOVER (popover), GTK_POS_BOTTOM);
    gtk_popover_set_has_arrow (GTK_POPOVER (popover), FALSE);
    gtk_widget_set_halign (popover, GTK_ALIGN_START);
    gtk_popover_bin_set_popover (GTK_POPOVER_BIN (s->bin), popover);
  } else {
    gtk_popover_bin_set_menu_model (GTK_POPOVER_BIN (s->bin), model);
  }
  /* Held: a popped navigation page takes its popover along. */
  s->popover = g_object_ref (gtk_popover_bin_get_popover (GTK_POPOVER_BIN (s->bin)));
  require (GTK_IS_POPOVER_MENU (s->popover));
  g_signal_connect_swapped (s->popover, "map", G_CALLBACK (on_map), s);
  g_signal_connect_swapped (s->popover, "unmap", G_CALLBACK (on_unmap), s);

  if (flags & SCENE_BUTTON) {
    s->child = gtk_button_new_with_label ("Message");
    gtk_widget_set_halign (s->bin, GTK_ALIGN_START);
    gtk_box_append (GTK_BOX (box), s->bin);
  } else {
    s->child = gtk_label_new ("Message");
    gtk_label_set_xalign (GTK_LABEL (s->child), 0);
    gtk_widget_set_size_request (s->child, -1, 48);
    s->list = gtk_list_box_new ();
    gtk_list_box_set_selection_mode (GTK_LIST_BOX (s->list), GTK_SELECTION_NONE);
    for (int i = 0; i < 3; i++) {
      GtkWidget *row = gtk_list_box_row_new ();
      GtkWidget *other = gtk_label_new ("Another message");

      gtk_widget_set_size_request (other, -1, 48);
      gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), i == 1 ? s->bin : other);
      if (i == 1)
        s->row = row;
      else
        g_object_ref_sink (other), g_object_unref (other);
      gtk_list_box_append (GTK_LIST_BOX (s->list), row);
    }
    g_signal_connect (s->list, "row-activated", G_CALLBACK (on_row_activated), s);
    gtk_box_append (GTK_BOX (box), s->list);
  }
  gtk_popover_bin_set_child (GTK_POPOVER_BIN (s->bin), s->child);

  s->window = gtk_window_new ();
  if (flags & SCENE_NAVIGATION) {
    s->view = adw_navigation_view_new ();
    adw_navigation_view_add (ADW_NAVIGATION_VIEW (s->view),
                             adw_navigation_page_new (gtk_label_new ("Root"), "Root"));
    adw_navigation_view_push (ADW_NAVIGATION_VIEW (s->view), adw_navigation_page_new (box, "Top"));
    gtk_window_set_child (GTK_WINDOW (s->window), s->view);
  } else {
    gtk_window_set_child (GTK_WINDOW (s->window), box);
  }
  g_action_map_add_action_entries (G_ACTION_MAP (group), entries, G_N_ELEMENTS (entries), NULL);
  gtk_widget_insert_action_group (s->window, "ctx", G_ACTION_GROUP (group));
  gtk_event_controller_set_propagation_phase (legacy, GTK_PHASE_CAPTURE);
  g_signal_connect (legacy, "event", G_CALLBACK (on_event), s);
  gtk_widget_add_controller (s->window, legacy);

  gtk_window_fullscreen (GTK_WINDOW (s->window));
  gtk_window_present (GTK_WINDOW (s->window));
  for (int i = 0; i < 300 && !(gtk_widget_get_mapped (s->child) && gtk_widget_get_width (s->child) > 0); i++)
    spin (10);
  require (gtk_widget_get_mapped (s->child));
  spin (flags & SCENE_NAVIGATION ? 900 : 300);
  return s;
}

static void
scene_free (Scene *s)
{
  gtk_window_destroy (GTK_WINDOW (s->window));
  spin (50);
  g_object_unref (s->popover);
  g_free (s);
}

/* A point of a widget in the coordinates of the window's surface, which are the monitor's while
 * the window is fullscreen. */
static graphene_point_t
at (Scene     *s,
    GtkWidget *widget,
    double     fx,
    double     fy)
{
  graphene_point_t in = GRAPHENE_POINT_INIT (gtk_widget_get_width (widget) * fx,
                                             gtk_widget_get_height (widget) * fy);
  graphene_point_t out;
  double           nx, ny;

  require (gtk_widget_compute_point (widget, s->window, &in, &out));
  gtk_native_get_surface_transform (GTK_NATIVE (s->window), &nx, &ny);
  out.x += nx;
  out.y += ny;
  return out;
}

/* The visible menu, without the popover's shadow margin, in the same coordinates. */
static graphene_rect_t
menu_rect (Scene *s)
{
  GdkSurface     *surface = gtk_native_get_surface (GTK_NATIVE (s->popover));
  GtkWidget      *contents = gtk_widget_get_first_child (s->popover);
  graphene_rect_t bounds;
  double          nx, ny;

  while (contents && !g_str_equal (gtk_widget_get_css_name (contents), "contents"))
    contents = gtk_widget_get_next_sibling (contents);
  require (contents != NULL && surface != NULL);
  require (gtk_widget_compute_bounds (contents, s->popover, &bounds));
  gtk_native_get_surface_transform (GTK_NATIVE (s->popover), &nx, &ny);
  bounds.origin.x += gdk_popup_get_position_x (GDK_POPUP (surface)) + nx;
  bounds.origin.y += gdk_popup_get_position_y (GDK_POPUP (surface)) + ny;
  return bounds;
}

static void
on_injected (GObject *source      G_GNUC_UNUSED,
             GAsyncResult *result G_GNUC_UNUSED,
             gpointer             done)
{
  *(gboolean *) done = TRUE;
}

static void
inject (const char *mode,
        const char *a,
        const char *b,
        const char *c)
{
  const char  *argv[] = { "python3", INJECT_PROGRAM, mode, a, b, c, NULL };
  GError      *error = NULL;
  GSubprocess *proc;
  gboolean     done = FALSE;

  if (!g_str_has_prefix (mode, "--"))
    argv[2] = a, argv[3] = NULL;
  proc = g_subprocess_newv (argv, G_SUBPROCESS_FLAGS_NONE, &error);
  require (error == NULL);
  g_subprocess_wait_async (proc, NULL, on_injected, &done);
  while (!done)
    g_main_context_iteration (NULL, TRUE);
  require (g_subprocess_get_successful (proc));
  spin (500);
  g_object_unref (proc);
}

static void
click_secondary (graphene_point_t p)
{
  g_autofree char *x = g_strdup_printf ("%d", (int) p.x);
  g_autofree char *y = g_strdup_printf ("%d", (int) p.y);

  inject ("--click", BTN_RIGHT, x, y);
}

static void
keys (const char *chord)
{
  inject ("--keys", chord, NULL, NULL);
}

/* samples: lines of `t_ms x y`, the first the down and the last the up. */
static void
touch (const char *samples)
{
  g_autofree char *path = NULL;
  int              fd = g_file_open_tmp ("priel-audit-XXXXXX.trace", &path, NULL);

  require (fd >= 0);
  close (fd);
  require (g_file_set_contents (path, samples, -1, NULL));
  inject ("trace", path, NULL, NULL);
  g_unlink (path);
}

/* A finger that rests for 900 ms: longer than gtk-long-press-time (500 ms). */
static void
long_press (graphene_point_t p)
{
  g_autofree char *samples = g_strdup_printf ("0 %d %d\n900 %d %d\n", (int) p.x, (int) p.y,
                                              (int) p.x, (int) p.y);

  touch (samples);
}

static void
popup_from_action (Scene *s)
{
  require (gtk_widget_activate_action (s->bin, "menu.popup", NULL));
  spin (400);
  require (gtk_widget_get_mapped (s->popover));
}

/* 1. The same menu from a secondary click, a touch long press, the Menu key and Shift+F10. */

static void
test_secondary_click (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  click_secondary (at (s, s->row, 0.5, 0.5));
  g_assert_cmpuint (s->maps, ==, 1);
  g_assert_true (gtk_widget_get_mapped (s->popover));
  g_assert_cmpuint (s->activations, ==, 0);
  scene_free (s);
}

static void
test_long_press (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  long_press (at (s, s->row, 0.5, 0.5));
  g_test_message ("row :active 250 ms into the press: %d, when the menu maps: %d",
                  s->active_while_down, s->active_at_map);
  g_assert_cmpuint (s->maps, ==, 1);
  /* The finger's release must not close what the press opened. */
  g_assert_true (gtk_widget_get_mapped (s->popover));
  /* The pressed appearance until then is the row's own. */
  g_assert_true (s->active_while_down);
  scene_free (s);
}

static void
test_keyboard_focus_inside (void)
{
  Scene *s = scene_new (SCENE_BUTTON);

  require (gtk_widget_grab_focus (s->child));
  keys (KEY_MENU);
  g_assert_cmpuint (s->maps, ==, 1);
  gtk_popover_bin_popdown (GTK_POPOVER_BIN (s->bin));
  spin (400);
  require (gtk_widget_grab_focus (s->child));
  keys (KEY_SHIFT_F10);
  g_assert_cmpuint (s->maps, ==, 2);
  scene_free (s);
}

/* GAP. In a list the row holds the focus and the bin is its child. The bin's shortcut controller
 * only sees keys whose focus is inside the bin, so neither key opens the menu of a focused row. */
static void
test_keyboard_on_row (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  require (gtk_widget_grab_focus (s->row));
  require (gtk_window_get_focus (GTK_WINDOW (s->window)) == s->row);
  keys (KEY_MENU);
  g_test_message ("Menu key on the focused row: %u map(s)", s->maps);
  gtk_popover_bin_popdown (GTK_POPOVER_BIN (s->bin));
  spin (400);
  keys (KEY_SHIFT_F10);
  g_test_message ("then Shift+F10: %u map(s)", s->maps);
  g_assert_cmpuint (s->maps, ==, 2);
  scene_free (s);
}

/* 2. Movement beyond the drag threshold cancels the press. */

static void
test_movement_cancels (void)
{
  Scene           *s = scene_new (SCENE_STOCK);
  graphene_point_t p = at (s, s->row, 0.5, 0.5);
  /* 12 px in 96 ms, past gtk-dnd-drag-threshold (8 px), then at rest until 900 ms. */
  g_autofree char *samples = g_strdup_printf ("0 %d %d\n48 %d %d\n96 %d %d\n500 %d %d\n900 %d %d\n",
                                              (int) p.x, (int) p.y, (int) p.x, (int) p.y + 6,
                                              (int) p.x, (int) p.y + 12, (int) p.x, (int) p.y + 12,
                                              (int) p.x, (int) p.y + 12);

  touch (samples);
  require (s->sampling);
  g_assert_cmpuint (s->maps, ==, 0);
  scene_free (s);
}

/* 3. The release after a long press does not activate the row. */

static void
test_tap_activates (void)
{
  Scene           *s = scene_new (SCENE_STOCK);
  graphene_point_t p = at (s, s->row, 0.5, 0.5);
  g_autofree char *samples = g_strdup_printf ("0 %d %d\n", (int) p.x, (int) p.y);

  touch (samples);
  g_assert_cmpuint (s->activations, ==, 1);
  g_assert_cmpuint (s->maps, ==, 0);
  scene_free (s);
}

static void
test_release_does_not_activate (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  long_press (at (s, s->row, 0.5, 0.5));
  require (s->maps == 1);
  g_assert_cmpuint (s->activations, ==, 0);
  g_assert_false (row_is_active (s));
  scene_free (s);
}

/* 4. Adwaita's context menu: no arrow, start-aligned, at the press point. */

static void
test_at_press_point (void)
{
  Scene           *s = scene_new (SCENE_STOCK);
  graphene_point_t p = at (s, s->row, 0.25, 0.5), origin = at (s, s->bin, 0, 0);
  GdkRectangle     rect;

  click_secondary (p);
  require (s->maps == 1);
  g_assert_true (gtk_popover_get_pointing_to (GTK_POPOVER (s->popover), &rect));
  /* The bin asks for 0x0; gtk_popover_set_pointing_to () stores no less than 1x1. */
  g_assert_cmpint (rect.width, ==, 1);
  g_assert_cmpint (rect.height, ==, 1);
  g_assert_cmpfloat_with_epsilon (origin.x + rect.x, (int) p.x, 1);
  g_assert_cmpfloat_with_epsilon (origin.y + rect.y, (int) p.y, 1);
  scene_free (s);
}

/* GAP. gtk_popover_bin_set_menu_model () sets the position and nothing else. */
static void
test_no_arrow (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  g_assert_false (gtk_popover_get_has_arrow (GTK_POPOVER (s->popover)));
  scene_free (s);
}

/* GAP. The same: the menu is centred under the press point. */
static void
test_start_aligned (void)
{
  Scene           *s = scene_new (SCENE_STOCK);
  graphene_point_t p = at (s, s->row, 0.25, 0.5);
  graphene_rect_t  menu;

  click_secondary (p);
  require (s->maps == 1);
  menu = menu_rect (s);
  g_test_message ("press %d,%d; menu %.0f,%.0f %.0fx%.0f", (int) p.x, (int) p.y, menu.origin.x,
                  menu.origin.y, menu.size.width, menu.size.height);
  g_assert_cmpfloat_with_epsilon (menu.origin.x, (int) p.x, 1);
  scene_free (s);
}

/* An app can close both gaps of 4 with a popover it configures itself. */
static void
test_configured_at_press_point (void)
{
  Scene           *s = scene_new (SCENE_CONFIGURED);
  graphene_point_t p = at (s, s->row, 0.25, 0.5);
  graphene_rect_t  menu;

  click_secondary (p);
  require (s->maps == 1);
  menu = menu_rect (s);
  g_test_message ("press %d,%d; menu %.0f,%.0f %.0fx%.0f", (int) p.x, (int) p.y, menu.origin.x,
                  menu.origin.y, menu.size.width, menu.size.height);
  g_assert_cmpfloat_with_epsilon (menu.origin.x, (int) p.x, 1);
  /* Below the 1 px the popover points at. */
  g_assert_cmpfloat_with_epsilon (menu.origin.y, (int) p.y + 1, 1);
  scene_free (s);
}

/* 5. From the keyboard the menu sits at the bottom start corner, mirrored in RTL. The corner is
 * the bin's; what the row's padding adds to that is requirement 7. */

static void
keyboard_anchor (SceneFlags flags,
                 gboolean   rtl)
{
  Scene           *s;
  graphene_point_t corner, row_corner;
  graphene_rect_t  menu;

  if (rtl)
    gtk_widget_set_default_direction (GTK_TEXT_DIR_RTL);
  s = scene_new (flags);
  popup_from_action (s);
  corner = at (s, s->bin, rtl ? 1 : 0, 1);
  row_corner = at (s, s->row, rtl ? 1 : 0, 1);
  menu = menu_rect (s);
  g_test_message ("bin corner %.0f,%.0f; row corner %.0f,%.0f; menu %.0f,%.0f %.0fx%.0f",
                  corner.x, corner.y, row_corner.x, row_corner.y, menu.origin.x, menu.origin.y,
                  menu.size.width, menu.size.height);
  g_assert_cmpfloat_with_epsilon (menu.origin.x + (rtl ? menu.size.width : 0), corner.x, 1);
  g_assert_cmpfloat_with_epsilon (menu.origin.y, corner.y, 1);
  scene_free (s);
}

/* GAP. menu.popup points at the whole bin, and the stock popover is centred under it. */
static void
test_keyboard_anchor (void)
{
  keyboard_anchor (SCENE_STOCK, FALSE);
}

static void
test_configured_keyboard_anchor (void)
{
  keyboard_anchor (SCENE_CONFIGURED, FALSE);
}

static void
test_configured_keyboard_anchor_rtl (void)
{
  keyboard_anchor (SCENE_CONFIGURED, TRUE);
}

/* 6. GAP. The class goes on the bin's child; the stylesheet draws it on row.activatable. */

static void
test_open_class_on_row (void)
{
  Scene *s = scene_new (SCENE_STOCK);

  popup_from_action (s);
  g_test_message (".has-open-popup on the child: %d, on the row: %d", s->child_class_at_map,
                  s->row_class_at_map);
  require (s->child_class_at_map);
  g_assert_true (gtk_widget_has_css_class (s->row, "has-open-popup"));
  scene_free (s);
}

/* 7. GAP. `list > row { padding: 2px }` lies outside the bin, so a press there opens nothing. */

static void
test_row_edge (void)
{
  Scene           *s = scene_new (SCENE_STOCK);
  graphene_point_t edge, inside = at (s, s->bin, 0, 0.5);
  graphene_rect_t  border;
  double           nx, ny;

  /* A widget's own coordinates start at its content; its bounds are the border box. */
  require (gtk_widget_compute_bounds (s->row, s->window, &border));
  gtk_native_get_surface_transform (GTK_NATIVE (s->window), &nx, &ny);
  edge = GRAPHENE_POINT_INIT (border.origin.x + nx + 1, inside.y);
  g_test_message ("row from x %.0f, bin from x %.0f; press at x %.0f", border.origin.x + nx,
                  inside.x, edge.x);
  require (edge.x < inside.x);
  long_press (edge);
  require (s->sampling);
  g_assert_cmpuint (s->maps, ==, 1);
  scene_free (s);
}

/* 8. GAP. There is no signal before the menu maps. */

static void
test_setup_menu (void)
{
  g_assert_cmpuint (g_signal_lookup ("setup-menu", GTK_TYPE_POPOVER_BIN), !=, 0);
}

/* 9. GAP. GTK has no haptics; nothing calls feedbackd when a touch opens the menu. */

static void
on_feedback_call (GDBusConnection *connection G_GNUC_UNUSED,
                  const char *sender          G_GNUC_UNUSED,
                  const char *path            G_GNUC_UNUSED,
                  const char *iface           G_GNUC_UNUSED,
                  const char *method          G_GNUC_UNUSED,
                  GVariant *parameters        G_GNUC_UNUSED,
                  GDBusMethodInvocation      *invocation,
                  gpointer                    scene)
{
  ((Scene *) scene)->feedbacks++;
  g_dbus_method_invocation_return_value (invocation, g_variant_new ("(u)", 1));
}

static void
test_haptic (void)
{
  static const char xml[] =
      "<node><interface name='org.sigxcpu.Feedback'><method name='TriggerFeedback'>"
      "<arg type='s' direction='in'/><arg type='s' direction='in'/>"
      "<arg type='a{sv}' direction='in'/><arg type='i' direction='in'/>"
      "<arg type='u' direction='out'/></method></interface></node>";
  static const GDBusInterfaceVTable vtable = { .method_call = on_feedback_call };
  Scene                            *s = scene_new (SCENE_STOCK);
  GDBusConnection                  *bus = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, NULL);
  GDBusNodeInfo                    *info = g_dbus_node_info_new_for_xml (xml, NULL);

  require (bus != NULL && info != NULL);
  require (g_dbus_connection_register_object (bus, "/org/sigxcpu/Feedback", info->interfaces[0],
                                              &vtable, s, NULL, NULL) != 0);
  g_bus_own_name_on_connection (bus, "org.sigxcpu.Feedback", G_BUS_NAME_OWNER_FLAGS_NONE, NULL,
                                NULL, NULL, NULL);
  spin (300);
  long_press (at (s, s->row, 0.5, 0.5));
  require (s->maps == 1);
  g_assert_cmpuint (s->feedbacks, ==, 1);
  scene_free (s);
}

/* 10. Without a menu, Alt+Left and the Back key go back. With the menu open they close it and the
 * page stays: one Back, one level (docs/design/context-bin.md, decision 7). Stock GTK swallows
 * the key there and nothing happens. */

static void
back (const char *chord,
      gboolean    menu_open)
{
  Scene             *s = scene_new (SCENE_NAVIGATION);
  AdwNavigationView *view = ADW_NAVIGATION_VIEW (s->view);
  const char        *title;

  require (g_str_equal (adw_navigation_page_get_title (adw_navigation_view_get_visible_page (view)), "Top"));
  if (menu_open)
    popup_from_action (s);
  keys (chord);
  spin (1000);
  title = adw_navigation_page_get_title (adw_navigation_view_get_visible_page (view));
  g_test_message ("visible page %s; popover mapped %d, visible %d", title,
                  gtk_widget_get_mapped (s->popover), gtk_widget_get_visible (s->popover));
  g_assert_cmpstr (title, ==, menu_open ? "Top" : "Root");
  g_assert_false (gtk_widget_get_mapped (s->popover));
  g_assert_false (gtk_widget_get_visible (s->popover));
  scene_free (s);
}

static void
test_alt_left_pops (void)
{
  back (KEY_ALT_LEFT, FALSE);
}

static void
test_alt_left_closes_menu (void)
{
  back (KEY_ALT_LEFT, TRUE);
}

static void
test_back_key_pops (void)
{
  back (KEY_BACK, FALSE);
}

static void
test_back_key_closes_menu (void)
{
  back (KEY_BACK, TRUE);
}

/* 11. GAP. Nothing tells assistive technology that the row has a menu. */

static void
test_has_popup (void)
{
  Scene *s = scene_new (SCENE_STOCK);
  char  *on_row = gtk_test_accessible_check_property (GTK_ACCESSIBLE (s->row),
                                                      GTK_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE);
  char  *on_bin = gtk_test_accessible_check_property (GTK_ACCESSIBLE (s->bin),
                                                      GTK_ACCESSIBLE_PROPERTY_HAS_POPUP, TRUE);

  g_test_message ("bin role %d; has-popup on the row: %s; on the bin: %s",
                  gtk_accessible_get_accessible_role (GTK_ACCESSIBLE (s->bin)),
                  on_row ? on_row : "set", on_bin ? on_bin : "set");
  g_assert_null (on_row);
  scene_free (s);
}

/* The look docs/design/context-bin.md specifies, built from stock parts and held open. */
static int
show (gboolean reduced)
{
  Scene *s;

  if (reduced)
    g_object_set (gtk_settings_get_default (), "gtk-interface-reduced-motion",
                  GTK_REDUCED_MOTION_REDUCE, NULL);
  s = scene_new (SCENE_CONFIGURED);
  gtk_widget_add_css_class (s->row, "has-open-popup");
  popup_from_action (s);
  spin (30000);
  return 0;
}

/* The headless compositor now and then presents a frame twice; GDK warns, and a warning is fatal
 * under GTest. It says nothing about the widget. */
static gboolean
on_fatal_log (const char         *domain,
              GLogLevelFlags      level,
              const char *message G_GNUC_UNUSED,
              gpointer data       G_GNUC_UNUSED)
{
  return !(g_strcmp0 (domain, "Gdk") == 0 && (level & G_LOG_LEVEL_WARNING));
}

int
main (int   argc,
      char *argv[])
{
  if (argc > 1 && g_str_equal (argv[1], "--show")) {
    adw_init ();
    return show (argc > 2 && g_str_equal (argv[2], "reduced"));
  }

  /* dev/headless-run turns accessibility off; requirement 11 reads it through the test backend. */
  g_setenv ("GTK_A11Y", "test", TRUE);
  g_test_init (&argc, &argv, NULL);
  /* A gap fails with exit status 1 and its message, not with a core dump. */
  g_test_set_nonfatal_assertions ();
  g_test_log_set_fatal_handler (on_fatal_log, NULL);
  adw_init ();
  g_test_add_func ("/popover-bin/01-inputs/secondary-click", test_secondary_click);
  g_test_add_func ("/popover-bin/01-inputs/long-press", test_long_press);
  g_test_add_func ("/popover-bin/01-inputs/keyboard-focus-inside", test_keyboard_focus_inside);
  g_test_add_func ("/popover-bin/01-inputs/keyboard-on-row", test_keyboard_on_row);
  g_test_add_func ("/popover-bin/02-movement-cancels", test_movement_cancels);
  g_test_add_func ("/popover-bin/03-release/tap-activates", test_tap_activates);
  g_test_add_func ("/popover-bin/03-release/long-press-does-not", test_release_does_not_activate);
  g_test_add_func ("/popover-bin/04-menu/at-press-point", test_at_press_point);
  g_test_add_func ("/popover-bin/04-menu/no-arrow", test_no_arrow);
  g_test_add_func ("/popover-bin/04-menu/start-aligned", test_start_aligned);
  g_test_add_func ("/popover-bin/04-menu/configured", test_configured_at_press_point);
  g_test_add_func ("/popover-bin/05-keyboard-anchor/stock", test_keyboard_anchor);
  g_test_add_func ("/popover-bin/05-keyboard-anchor/configured", test_configured_keyboard_anchor);
  g_test_add_func ("/popover-bin/05-keyboard-anchor/configured-rtl", test_configured_keyboard_anchor_rtl);
  g_test_add_func ("/popover-bin/06-open-class-on-row", test_open_class_on_row);
  g_test_add_func ("/popover-bin/07-row-edge", test_row_edge);
  g_test_add_func ("/popover-bin/08-setup-menu", test_setup_menu);
  g_test_add_func ("/popover-bin/09-haptic", test_haptic);
  g_test_add_func ("/popover-bin/10-back/alt-left-pops", test_alt_left_pops);
  g_test_add_func ("/popover-bin/10-back/alt-left-closes-menu", test_alt_left_closes_menu);
  g_test_add_func ("/popover-bin/10-back/back-key-pops", test_back_key_pops);
  g_test_add_func ("/popover-bin/10-back/back-key-closes-menu", test_back_key_closes_menu);
  g_test_add_func ("/popover-bin/11-has-popup", test_has_popup);
  return g_test_run ();
}
