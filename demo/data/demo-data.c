/*
 * SPDX-FileCopyrightText: 2026 Pascal Garber
 * SPDX-License-Identifier: CC0-1.0
 */

#include "demo-data.h"

#include "demo-message.h"

#include <glib/gi18n.h>

#define DEMO_CLOCK_YEAR 2026

typedef struct
{
  gboolean    unread;
  const char *sender;
  const char *subject;
  const char *preview;
  const char *time;
} Row;

/* Rows 1 to 10 carry their time as a string, rows 11 and 12 a date. */
static const Row rows[] = {
  { TRUE, N_ ("Harbour Office"), N_ ("Berth 12 is free again"),
    N_ ("The dredger left this morning, so you can bring the boat back after high water."),
    NC_ ("message time", "09:41") },
  { TRUE, N_ ("Wiebke Tamsen"), N_ ("Mudflat walk on Saturday"),
    N_ ("Low water is at 14:20, so we set off from the old jetty at noon. Bring boots."),
    NC_ ("message time", "09:12") },
  { TRUE, N_ ("Island Ferry"), N_ ("Timetable change from Monday"),
    N_ ("The 07:15 crossing leaves ten minutes earlier until the end of the month."),
    NC_ ("message time", "08:30") },
  { FALSE, N_ ("Okke Brodersen"), N_ ("Your bike is ready"),
    N_ ("New chain and both brake cables. Pick it up whenever the shop is open."),
    NC_ ("message time", "Yesterday") },
  { TRUE, N_ ("Bird Station"), N_ ("Ringing count for October"),
    N_ ("We ringed 212 waders last month, more than in any October so far."),
    NC_ ("message time", "Yesterday") },
  { FALSE, N_ ("Maren Ipsen"), N_ ("Recipe for the tea bread"),
    N_ ("Here it is at last. Soak the fruit overnight, the rest takes ten minutes."),
    NC_ ("message time", "Tuesday") },
  { FALSE, N_ ("Island Library"), N_ ("A book is waiting for you"),
    N_ ("‘The Weather at Sea’ is at the desk until Friday."),
    NC_ ("message time", "Monday") },
  { FALSE, N_ ("Fenja Lorenzen"), N_ ("Choir practice moved"),
    N_ ("The hall is being painted, so we sing in the boathouse this week."),
    NC_ ("message time", "Sunday") },
  { FALSE, N_ ("Lighthouse Society"), N_ ("Volunteers for the open day"),
    N_ ("We still need two people for the stairs and one for the lamp room."),
    NC_ ("message time", "Saturday") },
  { FALSE, N_ ("Jorrit Feddersen"), N_ ("Photos from the regatta"),
    N_ ("Forty pictures, most of them sharp. Yours is the one with the red sail."),
    NC_ ("message time", "Friday") },
  { FALSE, N_ ("Seal Station"), N_ ("Two pups back at sea"),
    N_ ("Both swam straight for the sandbank. The photos are on the notice board."),
    NULL },
  { FALSE, N_ ("Hauke Detlefsen"), N_ ("Key for the boat shed"),
    N_ ("It hangs behind the barometer again. Please lock up when you leave."),
    NULL },
};

/* The three that wait for scene 3, in the order they arrive. */
static const Row waiting[] = {
  { TRUE, N_ ("Island Ferry"), N_ ("16:30 crossing cancelled"),
    N_ ("Strong wind from the north-west. The next ferry leaves at 18:00."),
    NC_ ("message time", "Now") },
  { TRUE, N_ ("Wiebke Tamsen"), N_ ("Re: Mudflat walk on Saturday"),
    N_ ("One more thing. The creek by the jetty is deeper than it looks, so we cross further south."),
    NC_ ("message time", "Now") },
  { TRUE, N_ ("Harbour Office"), N_ ("Storm warning for tonight"),
    N_ ("Please check your lines before dark. The office is open until 18:00."),
    NC_ ("message time", "Now") },
};

char *
demo_data_format_date (GDateTime *date)
{
  const char *format;

  if (g_date_time_get_year (date) == DEMO_CLOCK_YEAR)
    format = C_ ("message date", "%-e %b");
  else
    format = C_ ("message date", "%-e %b %Y");

  return g_date_time_format (date, format);
}

GListStore *
demo_data_new_messages (void)
{
  g_autoptr (GListStore) store = g_list_store_new (DEMO_TYPE_MESSAGE);

  for (guint i = 0; i < G_N_ELEMENTS (rows); i++) {
    const Row       *row = &rows[i];
    g_autofree char *time = NULL;
    g_autoptr (DemoMessage) message = NULL;

    if (row->time) {
      time = g_strdup (g_dpgettext2 (GETTEXT_PACKAGE, "message time", row->time));
    } else {
      /* Rows 11 and 12: 12 and 11 November 2026. */
      g_autoptr (GDateTime) date = g_date_time_new_local (DEMO_CLOCK_YEAR, 11, 12 - (int) (i - 10), 10, 0, 0);

      time = demo_data_format_date (date);
    }

    message = demo_message_new (_ (row->sender), _ (row->subject), _ (row->preview), time, row->unread);
    g_list_store_append (store, message);
  }

  return g_steal_pointer (&store);
}

GListStore *
demo_data_new_long_messages (void)
{
  g_autoptr (GListStore) store = demo_data_new_messages ();
  g_autoptr (GDateTime) start = g_date_time_new_local (DEMO_CLOCK_YEAR, 11, 10, 10, 0, 0);

  /* Row 13 on repeats the data set, a day further back each row. */
  for (guint i = G_N_ELEMENTS (rows); i < DEMO_LONG_LIST_LENGTH; i++) {
    const Row *row = &rows[i % G_N_ELEMENTS (rows)];
    g_autoptr (GDateTime) date = g_date_time_add_days (start, -(int) (i - G_N_ELEMENTS (rows)));
    g_autofree char *time = demo_data_format_date (date);
    g_autoptr (DemoMessage) message = demo_message_new (_ (row->sender), _ (row->subject), _ (row->preview),
                                                        time, row->unread);

    g_list_store_append (store, message);
  }

  return g_steal_pointer (&store);
}

guint
demo_data_n_waiting (void)
{
  return G_N_ELEMENTS (waiting);
}

DemoMessage *
demo_data_new_waiting (guint index)
{
  const Row *row;

  g_return_val_if_fail (index < G_N_ELEMENTS (waiting), NULL);

  row = &waiting[index];
  return demo_message_new (_ (row->sender), _ (row->subject), _ (row->preview),
                           g_dpgettext2 (GETTEXT_PACKAGE, "message time", row->time), TRUE);
}
