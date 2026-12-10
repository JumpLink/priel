/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: MIT
 */

#include "demo-swipe-registry.h"

static GHashTable *bins;

static void
bin_gone (gpointer data G_GNUC_UNUSED,
          GObject      *where_the_object_was)
{
  if (bins)
    g_hash_table_remove (bins, where_the_object_was);
}

void
demo_swipe_registry_add (GtkWidget *bin)
{
  if (!bins)
    bins = g_hash_table_new (g_direct_hash, g_direct_equal);
  if (g_hash_table_add (bins, bin))
    g_object_weak_ref (G_OBJECT (bin), bin_gone, NULL);
}

void
demo_swipe_registry_foreach (GtkWidget *root,
                             GFunc      func,
                             gpointer   user_data)
{
  g_autoptr (GPtrArray) found = g_ptr_array_new ();
  GHashTableIter iter;
  gpointer       key;

  if (!bins)
    return;
  g_hash_table_iter_init (&iter, bins);
  while (g_hash_table_iter_next (&iter, &key, NULL))
    if (!root || gtk_widget_is_ancestor (key, root))
      g_ptr_array_add (found, key);
  for (guint i = 0; i < found->len; i++)
    func (g_ptr_array_index (found, i), user_data);
}
