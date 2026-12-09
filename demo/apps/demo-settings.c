/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-settings.h"

#include <glib/gi18n.h>
#include <priel.h>

#include "demo-app-scroller.h"
#include "demo-haptics.h"
#include "demo-large-title.h"

typedef struct
{
  char    *name;
  int      signal;
  gboolean secured;
  gboolean connected;
} Network;

struct _DemoSettings
{
  AdwNavigationPage parent_instance;

  gboolean mouse_drag;

  GtkWidget *bin;
  GtkWidget *root_scroller;
  GtkWidget *root_content;
  GtkWidget *root_large;
  GtkWidget *wifi_row;

  GtkWidget      *header;
  GtkWidget      *window_title;
  DemoLargeTitle *large_title;

  GPtrArray *networks;
  gboolean   wifi_on;
  GtkWidget *wifi_refresh;
  GtkWidget *wifi_list;
  GtkWidget *wifi_overlay;
  guint      refresh_timeout;
  guint      n_refreshes;

  GtkWidget *style_group;
};

G_DEFINE_FINAL_TYPE (DemoSettings, demo_settings, ADW_TYPE_NAVIGATION_PAGE)

static void
network_free (gpointer data)
{
  Network *network = data;

  g_free (network->name);
  g_free (network);
}

static void
network_add (DemoSettings *self,
             const char   *name,
             int           signal,
             gboolean      secured,
             gboolean      connected)
{
  Network *network = g_new0 (Network, 1);

  network->name = g_strdup (name);
  network->signal = signal;
  network->secured = secured;
  network->connected = connected;
  g_ptr_array_add (self->networks, network);
}

static GtkWidget *
clamped (GtkWidget *child)
{
  GtkWidget *clamp = adw_clamp_new ();

  adw_clamp_set_maximum_size (ADW_CLAMP (clamp), 600);
  adw_clamp_set_child (ADW_CLAMP (clamp), child);
  gtk_widget_set_valign (clamp, GTK_ALIGN_START);
  gtk_widget_set_margin_top (clamp, 12);
  gtk_widget_set_margin_bottom (clamp, 12);
  gtk_widget_set_margin_start (clamp, 12);
  gtk_widget_set_margin_end (clamp, 12);

  return clamp;
}

static GtkWidget *
column_new (void)
{
  return gtk_box_new (GTK_ORIENTATION_VERTICAL, 18);
}

static GtkWidget *
group_new (GtkWidget  *column,
           const char *title)
{
  GtkWidget *group = adw_preferences_group_new ();

  if (title)
    adw_preferences_group_set_title (ADW_PREFERENCES_GROUP (group), title);
  gtk_box_append (GTK_BOX (column), group);

  return group;
}

static GtkWidget *
switch_row (GtkWidget  *group,
            const char *title,
            const char *subtitle,
            gboolean    active)
{
  GtkWidget *row = adw_switch_row_new ();

  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  if (subtitle)
    adw_action_row_set_subtitle (ADW_ACTION_ROW (row), subtitle);
  adw_switch_row_set_active (ADW_SWITCH_ROW (row), active);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), row);
  demo_haptics_watch_switch (ADW_SWITCH_ROW (row));

  return row;
}

static GtkWidget *
scale_row (GtkWidget  *group,
           const char *title,
           const char *icon,
           double      value)
{
  GtkWidget *row = adw_action_row_new (), *scale = gtk_scale_new_with_range (GTK_ORIENTATION_HORIZONTAL, 0, 100, 1);

  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  if (icon)
    adw_action_row_add_prefix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name (icon));
  gtk_scale_set_draw_value (GTK_SCALE (scale), FALSE);
  gtk_range_set_value (GTK_RANGE (scale), value);
  gtk_widget_set_size_request (scale, 140, -1);
  gtk_widget_set_valign (scale, GTK_ALIGN_CENTER);
  gtk_widget_set_hexpand (scale, TRUE);
  adw_action_row_add_suffix (ADW_ACTION_ROW (row), scale);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), row);

  return row;
}

/* A subpage: its own header bar (the back button comes with the navigation view) and a scroller of
 * the demo. */
static AdwNavigationPage *
subpage_new (DemoSettings *self,
             const char   *tag,
             const char   *title,
             GtkWidget    *content,
             GtkWidget   **overlay_out,
             GtkWidget   **scroller_out,
             gboolean      refreshable)
{
  GtkWidget         *toolbar = adw_toolbar_view_new (), *header = adw_header_bar_new (), *scroller, *overlay, *inner;
  AdwNavigationPage *page = adw_navigation_page_new (toolbar, title);

  adw_navigation_page_set_tag (page, tag);
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  scroller = demo_app_scroller_new (self->mouse_drag);
  demo_app_scroller_set_child (scroller, clamped (content));
  inner = scroller;
  if (refreshable) {
    inner = priel_refresh_view_new ();
    priel_refresh_view_set_allow_mouse_drag (PRIEL_REFRESH_VIEW (inner), self->mouse_drag);
    priel_refresh_view_set_child (PRIEL_REFRESH_VIEW (inner), scroller);
    if (scroller_out)
      *scroller_out = inner;
  }
  overlay = adw_toast_overlay_new ();
  adw_toast_overlay_set_child (ADW_TOAST_OVERLAY (overlay), inner);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), overlay);
  if (overlay_out)
    *overlay_out = overlay;

  return page;
}

/* ---- Wi-Fi ---- */

static const char *
signal_icon (int signal)
{
  if (signal > 75)
    return "network-wireless-signal-excellent-symbolic";
  if (signal > 50)
    return "network-wireless-signal-good-symbolic";
  if (signal > 25)
    return "network-wireless-signal-ok-symbolic";
  return "network-wireless-signal-weak-symbolic";
}

static int
network_compare (gconstpointer a,
                 gconstpointer b)
{
  /* g_ptr_array_sort_values() hands over the elements themselves, not pointers to them. */
  const Network *x = a, *y = b;

  if (x->connected != y->connected)
    return x->connected ? -1 : 1;

  return y->signal - x->signal;
}

static void
wifi_fill (DemoSettings *self);

static void
wifi_update_subtitle (DemoSettings *self)
{
  const char *text = _ ("Off");

  if (self->wifi_on) {
    text = _ ("Not connected");
    for (guint i = 0; i < self->networks->len; i++) {
      Network *network = g_ptr_array_index (self->networks, i);

      if (network->connected)
        text = network->name;
    }
  }
  if (self->wifi_row)
    adw_action_row_set_subtitle (ADW_ACTION_ROW (self->wifi_row), text);
}

static void
join (DemoSettings *self,
      Network      *joined)
{
  for (guint i = 0; i < self->networks->len; i++)
    ((Network *) g_ptr_array_index (self->networks, i))->connected = FALSE;
  if (joined)
    joined->connected = TRUE;
  wifi_update_subtitle (self);
  if (self->wifi_list)
    wifi_fill (self);
}

static void
join_response_cb (AdwAlertDialog *dialog,
                  const char     *response,
                  DemoSettings   *self)
{
  Network *network = g_object_get_data (G_OBJECT (dialog), "network");

  if (g_str_equal (response, "join"))
    join (self, network);
  else if (g_str_equal (response, "forget"))
    join (self, NULL);
}

static void
network_activated_cb (AdwActionRow *row,
                      DemoSettings *self)
{
  Network         *network = g_object_get_data (G_OBJECT (row), "network");
  AdwDialog       *dialog;
  g_autofree char *heading = NULL;

  if (network->connected) {
    heading = g_strdup_printf (_ ("Forget “%s”?"), network->name);
    dialog = adw_alert_dialog_new (heading, _ ("The password is deleted and the phone does not join this network again by itself."));
    adw_alert_dialog_add_responses (ADW_ALERT_DIALOG (dialog), "cancel", _ ("_Cancel"), "forget", _ ("_Forget"), NULL);
    adw_alert_dialog_set_response_appearance (ADW_ALERT_DIALOG (dialog), "forget", ADW_RESPONSE_DESTRUCTIVE);
  } else {
    heading = g_strdup_printf (_ ("Join “%s”?"), network->name);
    dialog = adw_alert_dialog_new (heading, network->secured ? _ ("This network needs a password.") : NULL);
    if (network->secured) {
      GtkWidget *entry = gtk_password_entry_new ();

      gtk_password_entry_set_show_peek_icon (GTK_PASSWORD_ENTRY (entry), TRUE);
      g_object_set (entry, "placeholder-text", _ ("Password"), NULL);
      adw_alert_dialog_set_extra_child (ADW_ALERT_DIALOG (dialog), entry);
    }
    adw_alert_dialog_add_responses (ADW_ALERT_DIALOG (dialog), "cancel", _ ("_Cancel"), "join", _ ("_Join"), NULL);
    adw_alert_dialog_set_response_appearance (ADW_ALERT_DIALOG (dialog), "join", ADW_RESPONSE_SUGGESTED);
    adw_alert_dialog_set_default_response (ADW_ALERT_DIALOG (dialog), "join");
  }
  adw_alert_dialog_set_close_response (ADW_ALERT_DIALOG (dialog), "cancel");
  g_object_set_data (G_OBJECT (dialog), "network", network);
  g_signal_connect (dialog, "response", G_CALLBACK (join_response_cb), self);
  adw_dialog_present (dialog, GTK_WIDGET (row));
}

static void
wifi_fill (DemoSettings *self)
{
  g_ptr_array_sort_values (self->networks, network_compare);
  gtk_list_box_remove_all (GTK_LIST_BOX (self->wifi_list));
  for (guint i = 0; i < self->networks->len; i++) {
    Network   *network = g_ptr_array_index (self->networks, i);
    GtkWidget *row = adw_action_row_new ();

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), network->name);
    if (network->connected)
      adw_action_row_set_subtitle (ADW_ACTION_ROW (row), _ ("Connected"));
    adw_action_row_add_prefix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name (signal_icon (network->signal)));
    if (network->connected)
      adw_action_row_add_suffix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name ("object-select-symbolic"));
    else if (network->secured)
      adw_action_row_add_suffix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name ("network-wireless-encrypted-symbolic"));
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);
    g_object_set_data (G_OBJECT (row), "network", network);
    g_signal_connect (row, "activated", G_CALLBACK (network_activated_cb), self);
    gtk_list_box_append (GTK_LIST_BOX (self->wifi_list), row);
  }
}

static gboolean
refresh_done_cb (gpointer data)
{
  DemoSettings            *self = data;
  static const char *const extra[] = { "Sielwall-Gast", "Waddenpost", "Nordwind 2.4", "Kaap Hoorn" };

  self->refresh_timeout = 0;
  /* A scan finds other strengths and, now and then, a network that was out of reach. */
  for (guint i = 0; i < self->networks->len; i++) {
    Network *network = g_ptr_array_index (self->networks, i);

    network->signal = CLAMP (network->signal + (int) g_random_int_range (-25, 26), 8, 100);
  }
  if (self->networks->len < 10)
    network_add (self, extra[self->networks->len % G_N_ELEMENTS (extra)], g_random_int_range (10, 70), g_random_boolean (), FALSE);
  if (self->wifi_list) {
    wifi_fill (self);
    priel_refresh_view_set_refreshing (PRIEL_REFRESH_VIEW (self->wifi_refresh), FALSE);
  }

  return G_SOURCE_REMOVE;
}

static void
refresh_requested_cb (DemoSettings *self)
{
  if (self->refresh_timeout)
    return;
  self->n_refreshes++;
  self->refresh_timeout = g_timeout_add (1200, refresh_done_cb, self);
}

static void
refreshing_changed_cb (DemoSettings *self)
{
  if (priel_refresh_view_get_refreshing (PRIEL_REFRESH_VIEW (self->wifi_refresh)))
    refresh_requested_cb (self);
}

static void
wifi_switch_cb (AdwSwitchRow     *row,
                GParamSpec *pspec G_GNUC_UNUSED,
                DemoSettings     *self)
{
  self->wifi_on = adw_switch_row_get_active (row);
  gtk_widget_set_visible (self->wifi_list, self->wifi_on);
  priel_refresh_view_set_enabled (PRIEL_REFRESH_VIEW (self->wifi_refresh), self->wifi_on);
  wifi_update_subtitle (self);
}

static AdwNavigationPage *
wifi_page_new (DemoSettings *self)
{
  GtkWidget         *column = column_new (), *group, *toggle, *hint;
  AdwNavigationPage *page;

  group = group_new (column, NULL);
  toggle = switch_row (group, _ ("Wi-Fi"), NULL, self->wifi_on);
  group = group_new (column, _ ("Visible Networks"));
  self->wifi_list = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (self->wifi_list), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (self->wifi_list, "boxed-list");
  gtk_widget_set_visible (self->wifi_list, self->wifi_on);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), self->wifi_list);
  hint = gtk_label_new (_ ("Pull the list down to look for networks"));
  gtk_widget_add_css_class (hint, "dimmed");
  gtk_widget_add_css_class (hint, "caption");
  gtk_box_append (GTK_BOX (column), hint);
  wifi_fill (self);

  page = subpage_new (self, "wifi", _ ("Wi-Fi"), column, &self->wifi_overlay, &self->wifi_refresh, TRUE);
  g_object_add_weak_pointer (G_OBJECT (self->wifi_list), (gpointer *) &self->wifi_list);
  g_object_add_weak_pointer (G_OBJECT (self->wifi_refresh), (gpointer *) &self->wifi_refresh);
  g_object_add_weak_pointer (G_OBJECT (self->wifi_overlay), (gpointer *) &self->wifi_overlay);
  priel_refresh_view_set_enabled (PRIEL_REFRESH_VIEW (self->wifi_refresh), self->wifi_on);
  g_signal_connect_swapped (self->wifi_refresh, "refresh-requested", G_CALLBACK (refresh_requested_cb), self);
  g_signal_connect_swapped (self->wifi_refresh, "notify::refreshing", G_CALLBACK (refreshing_changed_cb), self);
  g_signal_connect (toggle, "notify::active", G_CALLBACK (wifi_switch_cb), self);

  return page;
}

/* ---- display ---- */

static void
style_changed_cb (AdwToggleGroup   *group,
                  GParamSpec *pspec G_GNUC_UNUSED,
                  gpointer data     G_GNUC_UNUSED)
{
  const char    *name = adw_toggle_group_get_active_name (group);
  AdwColorScheme scheme = ADW_COLOR_SCHEME_DEFAULT;

  if (g_strcmp0 (name, "light") == 0)
    scheme = ADW_COLOR_SCHEME_FORCE_LIGHT;
  else if (g_strcmp0 (name, "dark") == 0)
    scheme = ADW_COLOR_SCHEME_FORCE_DARK;
  adw_style_manager_set_color_scheme (adw_style_manager_get_default (), scheme);
}

static void
toggle_add (GtkWidget  *group,
            const char *name,
            const char *label,
            const char *icon)
{
  AdwToggle *toggle = adw_toggle_new ();

  adw_toggle_set_name (toggle, name);
  adw_toggle_set_label (toggle, label);
  adw_toggle_set_icon_name (toggle, icon);
  adw_toggle_group_add (ADW_TOGGLE_GROUP (group), toggle);
}

static void
style_group_sync (GtkWidget *group)
{
  switch (adw_style_manager_get_color_scheme (adw_style_manager_get_default ())) {
  case ADW_COLOR_SCHEME_FORCE_LIGHT:
    adw_toggle_group_set_active_name (ADW_TOGGLE_GROUP (group), "light");
    break;
  case ADW_COLOR_SCHEME_FORCE_DARK:
  case ADW_COLOR_SCHEME_PREFER_DARK:
    adw_toggle_group_set_active_name (ADW_TOGGLE_GROUP (group), "dark");
    break;
  default:
    adw_toggle_group_set_active_name (ADW_TOGGLE_GROUP (group), "system");
  }
}

static AdwNavigationPage *
display_page_new (DemoSettings *self)
{
  GtkWidget *column = column_new (), *group, *row, *style;

  group = group_new (column, _ ("Style"));
  style = adw_toggle_group_new ();
  toggle_add (style, "system", _ ("Default"), "preferences-desktop-appearance-symbolic");
  toggle_add (style, "light", _ ("Light"), "weather-clear-symbolic");
  toggle_add (style, "dark", _ ("Dark"), "weather-clear-night-symbolic");
  adw_toggle_group_set_homogeneous (ADW_TOGGLE_GROUP (style), TRUE);
  gtk_widget_set_halign (style, GTK_ALIGN_FILL);
  gtk_widget_set_margin_top (style, 6);
  gtk_widget_set_margin_bottom (style, 6);
  style_group_sync (style);
  g_signal_connect (style, "notify::active-name", G_CALLBACK (style_changed_cb), NULL);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), style);
  self->style_group = style;
  g_object_add_weak_pointer (G_OBJECT (style), (gpointer *) &self->style_group);

  group = group_new (column, _ ("Screen"));
  scale_row (group, _ ("Brightness"), "display-brightness-symbolic", 60);
  switch_row (group, _ ("Adaptive Brightness"), _ ("Follow the light around the phone"), TRUE);
  row = adw_spin_row_new_with_range (15, 600, 15);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), _ ("Screen Off After"));
  adw_action_row_set_subtitle (ADW_ACTION_ROW (row), _ ("Seconds without a touch"));
  adw_spin_row_set_value (ADW_SPIN_ROW (row), 60);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), row);

  group = group_new (column, _ ("Night Light"));
  switch_row (group, _ ("Night Light"), _ ("Warmer colours after sunset"), FALSE);

  return subpage_new (self, "display", _ ("Display"), column, NULL, NULL, FALSE);
}

/* ---- sound and notifications ---- */

static AdwNavigationPage *
sound_page_new (DemoSettings *self)
{
  GtkWidget        *column = column_new (), *group, *row;
  const char *const tones[] = { N_ ("Tide"), N_ ("Foghorn"), N_ ("Gull"), N_ ("Lighthouse"), NULL };
  GtkStringList    *list = gtk_string_list_new (NULL);

  group = group_new (column, _ ("Volume"));
  scale_row (group, _ ("Media"), "audio-volume-high-symbolic", 70);
  scale_row (group, _ ("Ringtone"), "audio-speakers-symbolic", 85);
  scale_row (group, _ ("Alarms"), "alarm-symbolic", 90);

  group = group_new (column, _ ("Ringing"));
  for (guint i = 0; tones[i]; i++)
    gtk_string_list_append (list, _ (tones[i]));
  row = adw_combo_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), _ ("Ringtone"));
  adw_combo_row_set_model (ADW_COMBO_ROW (row), G_LIST_MODEL (list));
  g_object_unref (list);
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), row);
  switch_row (group, _ ("Vibrate When Ringing"), NULL, TRUE);
  switch_row (group, _ ("Touch Sounds"), NULL, FALSE);

  return subpage_new (self, "sound", _ ("Sound"), column, NULL, NULL, FALSE);
}

static AdwNavigationPage *
notifications_page_new (DemoSettings *self)
{
  GtkWidget *column = column_new (), *group;

  group = group_new (column, NULL);
  switch_row (group, _ ("Do Not Disturb"), _ ("Hide banners and stay silent"), FALSE);
  group = group_new (column, _ ("Lock Screen"));
  switch_row (group, _ ("Show Notifications"), NULL, TRUE);
  switch_row (group, _ ("Show Message Text"), _ ("Otherwise only the sender is shown"), FALSE);
  group = group_new (column, _ ("Apps"));
  switch_row (group, _ ("Messages"), NULL, TRUE);
  switch_row (group, _ ("Clock"), _ ("Alarms always ring"), TRUE);
  switch_row (group, _ ("Contacts"), NULL, FALSE);

  return subpage_new (self, "notifications", _ ("Notifications"), column, NULL, NULL, FALSE);
}

/* ---- about ---- */

static void
reset_response_cb (AdwAlertDialog *dialog,
                   const char     *response,
                   DemoSettings   *self)
{
  if (!g_str_equal (response, "reset"))
    return;
  adw_style_manager_set_color_scheme (adw_style_manager_get_default (), ADW_COLOR_SCHEME_DEFAULT);
  if (self->style_group)
    style_group_sync (self->style_group);
  adw_toast_overlay_add_toast (ADW_TOAST_OVERLAY (g_object_get_data (G_OBJECT (dialog), "overlay")),
                               adw_toast_new (_ ("Settings reset")));
}

static void
reset_clicked_cb (GtkButton    *button,
                  DemoSettings *self)
{
  AdwDialog *dialog = adw_alert_dialog_new (_ ("Reset All Settings?"), _ ("Your apps and files stay as they are."));

  adw_alert_dialog_add_responses (ADW_ALERT_DIALOG (dialog), "cancel", _ ("_Cancel"), "reset", _ ("_Reset"), NULL);
  adw_alert_dialog_set_response_appearance (ADW_ALERT_DIALOG (dialog), "reset", ADW_RESPONSE_DESTRUCTIVE);
  adw_alert_dialog_set_close_response (ADW_ALERT_DIALOG (dialog), "cancel");
  g_object_set_data (G_OBJECT (dialog), "overlay", g_object_get_data (G_OBJECT (button), "overlay"));
  g_signal_connect (dialog, "response", G_CALLBACK (reset_response_cb), self);
  adw_dialog_present (dialog, GTK_WIDGET (button));
}

static void
info_row (GtkWidget  *group,
          const char *title,
          const char *value)
{
  GtkWidget *row = adw_action_row_new ();

  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), title);
  adw_action_row_set_subtitle (ADW_ACTION_ROW (row), value);
  gtk_widget_add_css_class (row, "property");
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), row);
}

static AdwNavigationPage *
about_page_new (DemoSettings *self)
{
  GtkWidget         *column = column_new (), *group, *name, *button, *overlay;
  AdwNavigationPage *page;

  group = group_new (column, NULL);
  name = adw_entry_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (name), _ ("Device Name"));
  adw_entry_row_set_show_apply_button (ADW_ENTRY_ROW (name), TRUE);
  gtk_editable_set_text (GTK_EDITABLE (name), "priel-phone");
  adw_preferences_group_add (ADW_PREFERENCES_GROUP (group), name);

  group = group_new (column, _ ("System"));
  info_row (group, _ ("Operating System"), "VibeOS");
  info_row (group, _ ("Toolkit"), "GTK 4 · libadwaita · Priel");
  info_row (group, _ ("Memory"), "6 GB");
  info_row (group, _ ("Storage"), "128 GB");

  button = gtk_button_new_with_mnemonic (_ ("_Reset Settings…"));
  gtk_widget_add_css_class (button, "destructive-action");
  gtk_widget_add_css_class (button, "pill");
  gtk_widget_set_halign (button, GTK_ALIGN_CENTER);
  g_signal_connect (button, "clicked", G_CALLBACK (reset_clicked_cb), self);
  gtk_box_append (GTK_BOX (column), button);

  page = subpage_new (self, "about", _ ("About"), column, &overlay, NULL, FALSE);
  g_object_set_data (G_OBJECT (button), "overlay", overlay);

  return page;
}

/* ---- the root ---- */

void
demo_settings_show_section (DemoSettings *self,
                            const char   *name)
{
  AdwNavigationView *nav = ADW_NAVIGATION_VIEW (gtk_widget_get_ancestor (GTK_WIDGET (self), ADW_TYPE_NAVIGATION_VIEW));
  AdwNavigationPage *page = NULL;

  if (!nav || adw_navigation_view_find_page (nav, name))
    return;
  if (g_str_equal (name, "wifi"))
    page = wifi_page_new (self);
  else if (g_str_equal (name, "display"))
    page = display_page_new (self);
  else if (g_str_equal (name, "sound"))
    page = sound_page_new (self);
  else if (g_str_equal (name, "notifications"))
    page = notifications_page_new (self);
  else if (g_str_equal (name, "about"))
    page = about_page_new (self);
  if (page)
    adw_navigation_view_push (nav, page);
}

static void
section_activated_cb (AdwActionRow *row,
                      DemoSettings *self)
{
  demo_settings_show_section (self, g_object_get_data (G_OBJECT (row), "section"));
}

static GtkWidget *
root_content_new (DemoSettings *self)
{
  static const struct
  {
    const char *section, *title, *subtitle, *icon;
  } sections[] = {
    { "wifi", N_ ("Wi-Fi"), "", "org.gnome.Settings-network-symbolic" },
    { "display", N_ ("Display"), N_ ("Style, brightness, screen timeout"), "org.gnome.Settings-display-symbolic" },
    { "sound", N_ ("Sound"), N_ ("Volume and ringtone"), "org.gnome.Settings-sound-symbolic" },
    { "notifications", N_ ("Notifications"), N_ ("Do not disturb, lock screen"), "org.gnome.Settings-notifications-symbolic" },
    { "about", N_ ("About"), N_ ("Device name and system"), "org.gnome.Settings-about-symbolic" },
  };
  GtkWidget *list = gtk_list_box_new ();
  GtkWidget *box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 0);

  /* The clamp's own margin already insets it: the title lines up with the edge of the list. */
  self->root_large = demo_large_title_label_new (_ ("Settings"));
  gtk_widget_set_margin_start (self->root_large, 0);
  gtk_widget_set_margin_end (self->root_large, 0);
  gtk_widget_set_margin_top (self->root_large, 0);
  gtk_box_append (GTK_BOX (box), self->root_large);
  gtk_box_append (GTK_BOX (box), list);
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (list, "boxed-list");
  for (guint i = 0; i < G_N_ELEMENTS (sections); i++) {
    GtkWidget *row = adw_action_row_new ();

    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (row), _ (sections[i].title));
    if (*sections[i].subtitle)
      adw_action_row_set_subtitle (ADW_ACTION_ROW (row), _ (sections[i].subtitle));
    adw_action_row_add_prefix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name (sections[i].icon));
    adw_action_row_add_suffix (ADW_ACTION_ROW (row), gtk_image_new_from_icon_name ("go-next-symbolic"));
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), TRUE);
    g_object_set_data (G_OBJECT (row), "section", (gpointer) sections[i].section);
    g_signal_connect (row, "activated", G_CALLBACK (section_activated_cb), self);
    gtk_list_box_append (GTK_LIST_BOX (list), row);
    if (i == 0)
      self->wifi_row = row;
  }
  wifi_update_subtitle (self);

  return g_object_ref_sink (clamped (box));
}

static void
build_root (DemoSettings *self)
{
  if (self->root_scroller) {
    demo_app_scroller_set_child (self->root_scroller, NULL);
    adw_bin_set_child (ADW_BIN (self->bin), NULL);
    g_clear_object (&self->root_scroller);
  }
  self->root_scroller = demo_app_scroller_new (self->mouse_drag);
  demo_app_scroller_set_child (self->root_scroller, self->root_content);
  adw_bin_set_child (ADW_BIN (self->bin), self->root_scroller);
  demo_large_title_set_scroller (self->large_title, self->root_scroller);
}

void
demo_settings_set_mouse_drag (DemoSettings *self,
                              gboolean      mouse_drag)
{
  if (self->root_scroller && self->mouse_drag == mouse_drag)
    return;
  self->mouse_drag = mouse_drag;
  build_root (self);
}

static void
demo_settings_init (DemoSettings *self)
{
  GtkWidget *toolbar, *header;

  self->networks = g_ptr_array_new_with_free_func (network_free);
  self->wifi_on = TRUE;
  network_add (self, "Hafenamt-Gast", 82, FALSE, FALSE);
  network_add (self, "Küstenfunk", 71, TRUE, TRUE);
  network_add (self, "Fähre 5G", 55, TRUE, FALSE);
  network_add (self, "Leeuwarden Open", 38, FALSE, FALSE);
  network_add (self, "FRITZ!Box 7590 NH", 24, TRUE, FALSE);
  network_add (self, "Dijkhuis", 12, TRUE, FALSE);

  adw_navigation_page_set_title (ADW_NAVIGATION_PAGE (self), _ ("Settings"));
  adw_navigation_page_set_tag (ADW_NAVIGATION_PAGE (self), "settings");

  self->root_content = root_content_new (self);
  self->bin = adw_bin_new ();
  header = adw_header_bar_new ();
  self->window_title = adw_window_title_new (_ ("Settings"), "");
  adw_header_bar_set_title_widget (ADW_HEADER_BAR (header), self->window_title);
  self->header = header;
  self->large_title = demo_large_title_new (self->window_title);
  demo_large_title_set_label (self->large_title, self->root_large);
  demo_large_title_attach_header (self->large_title, header);
  toolbar = adw_toolbar_view_new ();
  adw_toolbar_view_add_top_bar (ADW_TOOLBAR_VIEW (toolbar), header);
  adw_toolbar_view_set_content (ADW_TOOLBAR_VIEW (toolbar), self->bin);
  adw_navigation_page_set_child (ADW_NAVIGATION_PAGE (self), toolbar);

  demo_settings_set_mouse_drag (self, FALSE);
}

static void
demo_settings_dispose (GObject *object)
{
  DemoSettings *self = DEMO_SETTINGS (object);

  g_clear_handle_id (&self->refresh_timeout, g_source_remove);
  self->large_title = NULL;
  if (self->root_scroller)
    demo_app_scroller_set_child (self->root_scroller, NULL);
  g_clear_object (&self->root_scroller);
  g_clear_object (&self->root_content);
  g_clear_pointer (&self->networks, g_ptr_array_unref);

  G_OBJECT_CLASS (demo_settings_parent_class)->dispose (object);
}

static void
demo_settings_class_init (DemoSettingsClass *klass)
{
  G_OBJECT_CLASS (klass)->dispose = demo_settings_dispose;
}

DemoSettings *
demo_settings_new (void)
{
  return g_object_new (DEMO_TYPE_SETTINGS, NULL);
}

void
demo_settings_get_parts (DemoSettings      *self,
                         DemoSettingsParts *parts)
{
  parts->root_scroller = self->root_scroller;
  parts->wifi_refresh_view = self->wifi_refresh;
  parts->wifi_list = self->wifi_list;
  parts->style_group = self->style_group;
  parts->n_networks = self->networks->len;
  parts->n_refreshes = self->n_refreshes;
  parts->root_content = self->root_content;
  parts->header = self->header;
  parts->title_widget = self->window_title;
  parts->large_title = self->large_title;
}
