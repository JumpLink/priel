# Priel Demo, specified

The spec for `eu.jumplink.PrielDemo`. P11 builds the shell from it and P22 the six scenes and the
screenshots. Neither chooses a layout, a margin, a sample text or a caption. A gap here means stop
and report.

Written 2026-11-24 by `paid-opus` with Fable (plan phase P10). Values come from
[adwaita-vocabulary.md](adwaita-vocabulary.md). Every layout below ran as a throwaway mock under
`headless-run` at the three sizes, in German and at 200 % text, before it was written down. Numbers
marked *measured* come from those runs.

What this file does not decide is the look and motion of the three Priel widgets. Those belong to
`swipe-bin.md` (P13), the context menu spec (P17) and `refresh-view.md` (P20). This file decides
what surrounds them.

## Shell

| Decision | Value | Reason |
|---|---|---|
| Container | `AdwOverlaySplitView`, sidebar at the start | See the next paragraph |
| Sidebar content | `AdwViewSwitcherSidebar` (libadwaita 1.9) on an `AdwViewStack` with one page per scene | libadwaita's own switcher for more views than a view switcher holds. It has sections and needs no code to stay in sync with the stack |
| Sidebar width | `min-sidebar-width` 220, the rest at defaults (max 280, fraction 0.25) | 220 is libadwaita's demo (`adw-demo-window.ui:46`). *Measured* 250 px at 1000, 220 px at 800 |
| Gestures | `enable-show-gesture` FALSE at every size. `enable-hide-gesture` FALSE, set TRUE by the breakpoint | Files does the same on the desktop (`nautilus-window.ui`). The show gesture stays off on the phone too, see below |
| Collapsed sidebar | overlay, 280 px wide. The breakpoint also sets `sidebar-width-unit` to `px` | Files sets the same unit on collapse. With `sp` the 220 minimum becomes 440 px at 200 % text and the window can no longer be 360 px wide. *Measured:* window 440 px with `sp` and 360 px with `px`, overlay 280 px at 100 % and at 200 % |
| Picking a scene while collapsed | `AdwViewSwitcherSidebar::activated` sets `show-sidebar` FALSE | The widget's documentation names this use |
| Stack transition | none (`AdwViewStack` default) | No motion of our own in the shell |
| Toasts | one `AdwToastOverlay` around the split view | libadwaita's demo (`adw-demo-window.ui`) |
| Start | scene 2, Swipe Actions | First item in the sidebar and the first screenshot |

**Why not the navigation split view that libadwaita's demo uses.** Collapsed, an
`AdwNavigationSplitView` turns every scene into a pushed page. A pushed page pops on a one-finger
swipe towards the end of the row, which is the same movement as the start action of a swipe row.
Under arbitration rule 1 (P07) scene 2 would then lose its start action on the phone, the one
place where the demo is measured. With the overlay split view no scene has a navigation ancestor,
so every scene is a root page at every size. Scene 2 shows both actions on the 6T under each rule.

- Rule 1, navigation outranks row actions. There is no page to pop, so the row keeps both sides.
- Rule 2, row inside and navigation from the edge. The only edge gesture in the shell would be the
  sidebar's show gesture, a 32 px strip (`ADW_SWIPE_BORDER`). It is off. With the sidebar closed the
  split view then reports a single snap point, and `AdwSwipeTracker` denies a sequence whose first
  and last snap point are the same (`adw_overlay_split_view_get_snap_points`,
  `adw-swipe-tracker.c`). The strip belongs to nobody and the row keeps both sides.
- Rule 3, first mover. The row is the only tracker on that axis.

The demo has no swipe row on a pushed page on purpose. The conflict is studied in the P07
prototype and shows up in a real app in Curlew.

### Sidebar

`AdwToolbarView` with one top bar: `AdwHeaderBar`, title `AdwWindowTitle` "Priel Demo", at the end
a `GtkMenuButton` (`open-menu-symbolic`, `primary` TRUE, tooltip "Main Menu").

Items have a title and no icon. The stock icon theme has no symbol for a swipe, a pull or a long
press, and six invented symbols would be six pieces of look outside the vocabulary.
`AdwViewStackPage:icon-name` is optional.

| Order | Scene | Title | German | Section |
|---|---|---|---|---|
| 1 | 2 | Swipe Actions | Wischaktionen | first section, no title |
| 2 | 3 | Pull to Refresh | Aktualisieren | |
| 3 | 6 | Context Menu | Kontextmenü | |
| 4 | 1 | Long List | Lange Liste | "Platform", German "Plattform" (`starts-section`, `section-title`) |
| 5 | 4 | Back Swipe | Zurückwischen | |
| 6 | 5 | Bottom Sheet | Unteres Blatt | |

Priel's own scenes come first because they are the product. The second section says in one word
that the other three are the platform's widgets. Scene numbers stay the concept's (§3.3), because
`--scene=<n>` and the result log use them.

The German title of scene 3 is the short form. "Zum Aktualisieren ziehen" *measured* 179 px
against the 180 px a 220 px sidebar leaves, and it is cut off at 200 % text.

### Scene header

Each scene is an `AdwToolbarView` with the style class `.view` and one top bar in the default
flat style: `AdwHeaderBar` with an `AdwWindowTitle` whose title is the scene's title. The list and
its header bar share the view colour, as in Files.

At the start of the header bar sits a `GtkToggleButton`, `sidebar-show-symbolic`, tooltip "Toggle
Sidebar" (libadwaita's string, German "Seitenleiste umschalten"), action `win.toggle-sidebar`,
which is a property action on `show-sidebar`. The button is visible only while the split view is
collapsed, and the action is enabled only then. A navigation sidebar is not a utility pane, so at
desktop sizes it stays.

*Measured:* header bar 46 px, the list starts at y = 46.

### Primary menu

| Section | Item | German | Action |
|---|---|---|---|
| 1 | _Record Measurements | _Messung aufzeichnen | `win.probe`, a check item |
| 1 | _Inspector | I_nspektor | `app.inspector` |
| 1 | A_daptive Preview | A_daptive Vorschau | `window.adaptive-preview` |
| 2 | _Keyboard Shortcuts | _Tastenkürzel | `app.shortcuts` |
| 2 | _About Priel Demo | _Info zu Priel Demo | `app.about` |

Inspector, Adaptive Preview and the second section are libadwaita's demo menu, built the way that
demo builds them: `app.inspector` calls `gtk_window_set_interactive_debugging`, and
`window.adaptive-preview` is a widget action on the window class that flips
`AdwApplicationWindow:adaptive-preview`. There are no preferences because the demo has no setting.

### Keyboard

| Keys | Does | Source |
|---|---|---|
| F9 | toggles the sidebar while collapsed | HIG standard shortcuts, Side Pane |
| F10 | opens the primary menu | HIG, Menu. GTK does it for a `primary` menu button |
| Ctrl+? | shortcuts dialog (`AdwShortcutsDialog`) | HIG |
| Ctrl+W, Ctrl+Q | close the window, quit | HIG |
| Menu key, Shift+F10 | the focused row's context menu, scenes 2 and 6 | GTK's menu shortcut |
| Delete | deletes the focused row, scenes 2 and 6 | Files |
| Ctrl+Z | Undo while the toast shows | HIG, Undo |
| Ctrl+R, F5 | refresh, scene 3 | HIG, Reload. The concept asks for both |
| Alt+Left | back, scene 4 | built into `AdwNavigationView` |
| Escape | closes the sheet, scene 5 | built into `AdwBottomSheet` |

The shortcuts dialog lists exactly these rows in three sections: General, Messages, Scenes.
German: Allgemein, Nachrichten, Szenen.

### About

`AdwAboutDialog` filled from the metainfo. Application name "Priel Demo", developer name as in
the metainfo, licence MIT, website and issue tracker from the metainfo URLs.

## Window

| Decision | Value | Reason |
|---|---|---|
| Class | `AdwApplicationWindow`, title "Priel Demo" | libadwaita's demo |
| Default size | 1000 × 700 | Flathub's ceiling, so the default window is the first screenshot |
| Minimum size | 360 × 294 (`width-request`, `height-request`) | HIG, Scaling and Adaptiveness. Files uses the same pair |
| Breakpoint | one, `max-width: 580sp`, setting `collapsed`, `enable-hide-gesture` and `sidebar-width-unit` | 220 px of sidebar plus 360 px, the narrowest width the scenes are laid out for |
| Wide | 1000 × 700 | sidebar 250 px, content 750 px |
| Medium | 800 × 600 | sidebar at its 220 px minimum, content 580 px. Fits GNOME's smallest desktop of 1024 × 600 |
| Compact | 360 × 700 | collapsed. The width of the 6T and of the HIG's phone |

The plan's `--size 360x740` runs are the compact layout with the window filling the monitor. For a
screenshot with its shadow the monitor has to be larger than the window. *Measured:* `window-matte`
refuses a window that fills the monitor.

The spec adds one command-line switch to P11's list: `--size=<width>x<height>` sets the default
size. Without it no script can produce the three sizes.

## What every scene shares

### The message row

All six scenes show the same list of the same rows. Scenes 1, 4 and 5 build it from stock widgets
only, and it is pixel for pixel the row of the other three.

```
GtkListView.message-list, model GtkNoSelection
└ row
  └ [scene 2: PrielSwipeBin, scene 6: the context menu holder, otherwise nothing]
    └ GtkBox.message, horizontal
      ├ AdwAvatar, size 32, text = sender, show-initials, valign center
      └ GtkBox, vertical, spacing 3, hexpand, valign center
        ├ GtkBox, horizontal, spacing 6
        │ ├ GtkLabel sender, xalign 0, hexpand, ellipsize end
        │ └ GtkLabel time, xalign 1, classes .caption .dimmed .numeric
        ├ GtkLabel subject, xalign 0, ellipsize end
        └ GtkLabel preview, xalign 0, ellipsize end, one line, classes .caption .dimmed
```

An unread message puts `.heading` on the sender and the subject. Nothing else marks it.

The demo's stylesheet has two rules and no others:

```css
.message-list > row { padding: 0; }
.message-list > row .message { padding: 8px 12px; border-spacing: 12px; }
```

These are the numbers of `.rich-list` (`_lists.scss:103`), moved from the row to the content. A
swipe backdrop has to reach the row's edges, so the padding cannot stay on the row. libadwaita does
the same for `.navigation-sidebar` rows that carry a context menu. *Measured:* 0 differing pixels
against a stock `.rich-list` list at 800 × 600. P11 keeps that comparison as a reftest.

*Measured:* a row is 75 px tall at 100 % text and 128 px at 200 %. Nothing sets a height. At 200 %
and 360 px the sender is cut off before the time is, and no text is clipped.

Rows cannot be activated except in scene 4 (`GtkListItem:activatable`). They keep keyboard focus
everywhere.

Accessible name of a row: `GtkListItem:accessible-label` is "%s, %s" with sender and subject. An
unread row also gets `accessible-description` "Unread", German "Ungelesen", because bold type alone
is state that can only be seen.

### Shared states

Every scene takes `--state=rest` (the default) and `--state=sidebar`, which shows the overlay
sidebar and only means something while collapsed. `home` in `dev/screenshot.sh` is scene 2 at
`rest`.

A state that names a row means the row of the data set with that number, counted from 1.

From P11 on, a scene whose phase has not come yet shows the list at rest without its gesture. No
placeholder text exists, so nothing has to be translated and removed again.

Each scene has its own copy of the data set. Nothing is saved, and every start begins with the
twelve messages.

## Content

One data set, fictional, CC0. The setting is an island in the Wadden Sea, where a Priel is. No
sender is a real person or a real organisation, and no place is named.

The demo's clock is fixed at Thursday, 19 November 2026, 10:00. The time column never reads the
real clock, so a screenshot taken next year matches. Times use the 24-hour clock in both languages.
For rows 1 to 10 the time column is the string in the table, translated like any other. From row
11 on it is a date, formatted with the translatable formats "%-e %b" (German "%-e. %b") and
"%-e %b %Y" (German "%-e. %b %Y") for a year other than 2026.

| # | Unread | Sender | Subject | Preview | Time |
|---|---|---|---|---|---|
| 1 | yes | Harbour Office | Berth 12 is free again | The dredger left this morning, so you can bring the boat back after high water. | 09:41 |
| 2 | yes | Wiebke Tamsen | Mudflat walk on Saturday | Low water is at 14:20, so we set off from the old jetty at noon. Bring boots. | 09:12 |
| 3 | yes | Island Ferry | Timetable change from Monday | The 07:15 crossing leaves ten minutes earlier until the end of the month. | 08:30 |
| 4 | | Okke Brodersen | Your bike is ready | New chain and both brake cables. Pick it up whenever the shop is open. | Yesterday |
| 5 | yes | Bird Station | Ringing count for October | We ringed 212 waders last month, more than in any October so far. | Yesterday |
| 6 | | Maren Ipsen | Recipe for the tea bread | Here it is at last. Soak the fruit overnight, the rest takes ten minutes. | Tuesday |
| 7 | | Island Library | A book is waiting for you | ‘The Weather at Sea’ is at the desk until Friday. | Monday |
| 8 | | Fenja Lorenzen | Choir practice moved | The hall is being painted, so we sing in the boathouse this week. | Sunday |
| 9 | | Lighthouse Society | Volunteers for the open day | We still need two people for the stairs and one for the lamp room. | Saturday |
| 10 | | Jorrit Feddersen | Photos from the regatta | Forty pictures, most of them sharp. Yours is the one with the red sail. | Friday |
| 11 | | Seal Station | Two pups back at sea | Both swam straight for the sandbank. The photos are on the notice board. | 12 Nov |
| 12 | | Hauke Detlefsen | Key for the boat shed | It hangs behind the barometer again. Please lock up when you leave. | 11 Nov |

German:

| # | Sender | Subject | Preview | Time |
|---|---|---|---|---|
| 1 | Hafenamt | Liegeplatz 12 ist wieder frei | Der Bagger ist heute Morgen abgezogen, du kannst das Boot nach Hochwasser zurückbringen. | 09:41 |
| 2 | Wiebke Tamsen | Wattwanderung am Samstag | Niedrigwasser ist um 14:20, wir gehen also mittags an der alten Brücke los. Stiefel mitbringen. | 09:12 |
| 3 | Inselfähre | Fahrplanänderung ab Montag | Die Fähre um 07:15 legt bis Monatsende zehn Minuten früher ab. | 08:30 |
| 4 | Okke Brodersen | Dein Fahrrad ist fertig | Neue Kette und beide Bremszüge. Hol es ab, wann immer der Laden offen ist. | Gestern |
| 5 | Vogelwarte | Beringungszahlen für Oktober | Wir haben im letzten Monat 212 Watvögel beringt, mehr als in jedem Oktober zuvor. | Gestern |
| 6 | Maren Ipsen | Rezept für das Teebrot | Hier ist es endlich. Die Früchte über Nacht einweichen, der Rest dauert zehn Minuten. | Dienstag |
| 7 | Inselbücherei | Ein Buch liegt für dich bereit | „Das Wetter auf See“ liegt bis Freitag an der Ausleihe. | Montag |
| 8 | Fenja Lorenzen | Chorprobe verlegt | Der Saal wird gestrichen, wir singen diese Woche im Bootshaus. | Sonntag |
| 9 | Leuchtturmverein | Freiwillige für den Tag der offenen Tür | Uns fehlen noch zwei Leute für die Treppe und jemand für den Lampenraum. | Samstag |
| 10 | Jorrit Feddersen | Fotos von der Regatta | Vierzig Bilder, die meisten scharf. Deins ist das mit dem roten Segel. | Freitag |
| 11 | Seehundstation | Zwei Heuler wieder im Meer | Beide sind direkt zur Sandbank geschwommen. Die Fotos hängen am Schwarzen Brett. | 12. Nov |
| 12 | Hauke Detlefsen | Schlüssel für den Bootsschuppen | Er hängt wieder hinter dem Barometer. Bitte schließ ab, wenn du gehst. | 11. Nov |

The avatar takes its colour and initials from the sender, so the German list has other colours.
That is `AdwAvatar`'s behaviour and stays.

## Scene 1: Long List

German "Lange Liste". Stock widgets only.

1,000 rows in a `GtkListView`. Rows 1 to 12 are the data set. Row 13 and every later row repeats
the data set in order, as read, with a date that goes back one day per row from 10 Nov 2026. Row
326 is 1 Jan 2026 and row 1,000 is 27 Feb 2024, so from row 327 on the year shows. A screenshot
taken anywhere in the list tells where it is.

Measures the platform: touch to present, frame pacing during a fling and its settle, and the
position jump when a finger catches the list in flight.

States: `rest`, `scrolled` (row 500 at the top of the view).

## Scene 2: Swipe Actions

German "Wischaktionen". Each row's content sits in a `PrielSwipeBin`.

| Side | Action | Role | Dismisses | Icon | Menu item | German |
|---|---|---|---|---|---|---|
| start | Mark as Read, or Mark as Unread on a read row | accent | no | `mail-read-symbolic`, `mail-unread-symbolic` | Mark as _Read, Mark as _Unread | Als _gelesen markieren, Als _ungelesen markieren |
| end | Delete | destructive | yes | `user-trash-symbolic` | _Delete | _Löschen |

Reasons:

- The two actions are the two paths the widget has. One springs back and changes the row in place,
  one lets the row leave. A demo with two dismissing actions would never show the first.
- The start side is the one a back swipe can take away (rule 1). It carries the action that costs
  nothing when a gesture is read wrong: a read flag flips back with the same swipe. The message
  that disappears sits on the side that is never in dispute.
- Delete is destructive in the HIG's sense and gets the destructive role and an Undo toast. Marking
  as read is neither good nor bad news, so it takes the accent role.
- There is no archive. Adwaita's icon theme has no archive symbol, and archiving is not destructive,
  so it would add a bundled icon and show nothing the two actions do not.

The start action shows the icon and title of what it will do, so an unread row offers Mark as Read.

The row's context menu holds the same actions with one more item, see scene 6. Every action a
swipe can trigger is in that menu, and Delete is also on the Delete key. How the swipe bin and the
menu holder nest is for P13 and P17 to say.

**Undo.** Deleting shows an `AdwToast` with high priority and the default timeout.

| | English | German |
|---|---|---|
| Title, one message | ‘%s’ deleted, with the subject | „%s“ gelöscht |
| Title, several, while the toast still shows | %d message deleted, %d messages deleted | %d Nachricht gelöscht, %d Nachrichten gelöscht |
| Button | _Undo | _Rückgängig |

This is libadwaita's own wording and its own counting pattern (`adw-toast.c:110`, the Toasts demo
page). Undo puts every message the toast counts back at its place. The subject is escaped before
it goes into the title, because a toast title is markup by default.

**Empty.** After the last message: `AdwStatusPage`, icon `mail-read-symbolic`, title "No Messages",
child a `GtkButton.pill` "Restore Messages" that loads the data set again. German "Keine
Nachrichten", "Nachrichten wiederherstellen". The HIG asks for a heading and allows one control on
a placeholder page.

Measures: tracking error, handoff continuity, decision agreement, frame pacing, touch to present.

States:

| State | Shows |
|---|---|
| `rest` | the list |
| `end-below` | row 4 held 48 px towards the start, below any threshold |
| `end-armed` | row 4 held at half its width towards the start, armed, Delete under it |
| `start-armed` | row 2 held at half its width towards the end, armed, Mark as Read under it |
| `deleted` | row 4 gone, the toast showing |
| `empty` | the status page |

Half the width is past the threshold of max(72 px, 35 %) at every size the demo has.

## Scene 3: Pull to Refresh

German "Aktualisieren". The list sits in a `PrielRefreshView`.

A refresh takes 1 s and then puts one new, unread message at the top, with "Now" in the time
column (German "Jetzt"). One second is long enough to see the spinner hold and short enough for
twenty repetitions in front of a camera. It is waiting time, so reduced motion and switched-off
animations do not shorten it.

Three messages wait, in this order:

| Sender | Subject | Preview |
|---|---|---|
| Island Ferry | 16:30 crossing cancelled | Strong wind from the north-west. The next ferry leaves at 18:00. |
| Wiebke Tamsen | Re: Mudflat walk on Saturday | One more thing. The creek by the jetty is deeper than it looks, so we cross further south. |
| Harbour Office | Storm warning for tonight | Please check your lines before dark. The office is open until 18:00. |

| Sender | Subject | Preview |
|---|---|---|
| Inselfähre | Fähre um 16:30 fällt aus | Starker Wind aus Nordwest. Die nächste Fähre legt um 18:00 ab. |
| Wiebke Tamsen | Re: Wattwanderung am Samstag | Noch etwas. Der Priel an der Brücke ist tiefer, als er aussieht, wir queren also weiter südlich. |
| Hafenamt | Sturmwarnung für heute Nacht | Bitte prüft vor Einbruch der Dunkelheit eure Leinen. Das Büro ist bis 18:00 besetzt. |

A fourth refresh finds nothing and shows a toast, "No new messages", German "Keine neuen
Nachrichten".

A new row alone is silent to a screen reader. A refresh that adds messages announces "%d new
message", plural "%d new messages", German "%d neue Nachricht", "%d neue Nachrichten", through
`ngettext`, at medium priority on the list. The toast is announced by its overlay.

The same action, `scene.refresh`, is on Ctrl+R, on F5 and on a button at the end of the header
bar: `view-refresh-symbolic`, tooltip "Refresh", German "Aktualisieren". The gesture is never the
only way. The button is in the scene's header bar because the action belongs to this view and the
primary menu belongs to the app.

Measures: tracking error under the rubber band, handoff continuity, decision agreement above and
below the threshold.

States:

| State | Shows |
|---|---|
| `rest` | the twelve messages |
| `pulling` | the list held 48 px down, not armed |
| `armed` | a pull of 96 px, the list 79 px down, armed |
| `refreshing` | the holding gap with the spinner, held for as long as the window is open |
| `refreshed` | the first waiting message at the top |

**After a no-go in P19** the scene keeps its list, the button and both keys, so the platform
numbers keep their slot. An `AdwBanner` at the top says "Pull to refresh is not part of this
version", German "Ziehen zum Aktualisieren ist in dieser Version nicht enthalten". A banner is the
HIG's pattern for a state that lasts.

## Scene 4: Back Swipe

German "Zurückwischen". Stock widgets only.

An `AdwNavigationView` in the content pane. Its root page is the list of twelve, with rows that
can be activated. Activating one pushes a page whose title is the sender.

```
AdwToolbarView.view, top bar AdwHeaderBar (the back button is automatic)
└ GtkScrolledWindow, no horizontal scrolling
  └ AdwClamp
    └ GtkBox, vertical, spacing 12, margins 24 top and bottom, 12 start and end
      ├ GtkLabel subject, .title-2, xalign 0, wrap
      ├ GtkBox, horizontal, spacing 12
      │ ├ AdwAvatar, size 32
      │ └ GtkBox, vertical, spacing 3, valign center
      │   ├ GtkLabel sender, .heading, xalign 0
      │   └ GtkLabel time, .caption .dimmed .numeric, xalign 0
      └ GtkLabel preview in full, .body, xalign 0, wrap
```

The margins are the preferences page's (`_preferences.scss:1`). The body is the preview text, not
cut off, so the data set needs no second text per message.

Measures the platform: frame pacing of the push, tracking while the finger drags the page back,
and the reversal in the middle of a swipe.

States: `rest`, `pushed` (row 4's page), `swiping-back` (that page held at half the width).

## Scene 5: Bottom Sheet

German "Unteres Blatt". Stock widgets only.

An `AdwBottomSheet` at its defaults (modal, full width, drag handle). Its content is the list of
twelve, with the scrolled window's bottom margin bound to `bottom-bar-height`, as libadwaita's
demo binds it.

| Part | Content | German |
|---|---|---|
| Bottom bar | `GtkCenterBox.toolbar`, `height-request` 46, a centred label "High water at 11:52", ellipsize end | Hochwasser um 11:52 |
| Sheet | `AdwToolbarView`, `AdwHeaderBar` with title "Tides Today" | Gezeiten heute |
| Sheet content | `AdwClamp` around a `GtkListBox.boxed-list`, selection none, margins 6 top, 12 elsewhere | |
| Three `AdwActionRow` | Low Water 05:41, High Water 11:52, Low Water 18:04. The time is a suffix label with `.numeric` | Niedrigwasser, Hochwasser |

The bar's height is libadwaita's demo's. The sheet is short on purpose: three rows are enough to
drag and flick, and the list stays visible behind it at every size.

Measures the platform: frame pacing while the sheet follows the finger, and the handoff when it is
flicked closed.

States: `rest`, `open`.

## Scene 6: Context Menu

German "Kontextmenü". Each row's content sits in the context menu holder that P17 decides on.

The menu, one model for scenes 2 and 6:

| Section | Item | German | Does |
|---|---|---|---|
| 1 | Mark as _Read, or Mark as _Unread | Als _gelesen markieren, Als _ungelesen markieren | flips the row's weight |
| 1 | _Copy Subject | Betreff _kopieren | copies the subject and shows a toast, "Subject copied", German "Betreff kopiert" |
| 2 | _Delete | _Löschen | as in scene 2, with the same toast |

The HIG puts a group of one at the bottom of a menu, and Delete is the item to keep apart. Copy
Subject is the third action that has no room on a row with two sides, which is why a context menu
exists beside swipe actions.

Measures: the time from the press to the presented menu, and that movement past the drag threshold
never opens it.

States: `rest`, `menu-open` (row 4's menu, opened as by a long press at the middle of the row).

## Probe and debug affordances

- The probe has one switch: "Record Measurements" in the primary menu. `--probe=<csv>` turns it on
  from the command line. There is no button for it in any header bar.
- While it records, every scene's `AdwWindowTitle` shows the subtitle "Recording", German
  "Aufzeichnung läuft". A frame from a camera run can be told from a normal one, and a screenshot
  taken by mistake during a run is caught on sight.
- Started from the menu, a recording goes to `recordings/probe-<YYYYMMDD-HHMMSS>.csv` under the
  user data directory. Switching it off shows a toast, "Recording saved" with the button "Show in
  _Files", German "Aufzeichnung gespeichert" and "In _Dateien anzeigen". The button calls
  `gtk_file_launcher_open_containing_folder`.
- Inspector and Adaptive Preview are the other two debug items, in the same menu section.
- No screenshot shows any of this. No state opens the primary menu, `dev/screenshot.sh` never
  passes `--probe`, and the subtitle is empty in every shot.

## Screenshots

Five screenshots, six files. Each comes from `dev/screenshot.sh` under `dev/headless-run --scale 2
--window-shot` on a monitor of 2560 × 1720, with default settings, the window with its shadow and
rounded corners on a transparent ground.

| File in `docs/screenshots/` | Scene, state | Size | Scheme | Language |
|---|---|---|---|---|
| `1-swipe-actions.png` | 2, `end-armed` | wide | light | English |
| `1-swipe-actions.de.png` | 2, `end-armed` | wide | light | German, an `xml:lang="de"` image of the first screenshot |
| `2-undo.png` | 2, `deleted` | compact | light | English |
| `3-pull-to-refresh.png` | 3, `refreshing` | compact | light | English |
| `4-context-menu.png` | 6, `menu-open` | compact | dark | English |
| `5-bottom-sheet.png` | 5, `open` | medium | light | English |

| # | Caption | German |
|---|---|---|
| 1 | Swipe a row to delete it or mark it as read | Eine Zeile wischen, um sie zu löschen oder als gelesen zu markieren |
| 2 | Every deletion can be undone | Jedes Löschen lässt sich rückgängig machen |
| 3 | Pull the list down to check for new messages | Die Liste nach unten ziehen, um nach neuen Nachrichten zu sehen |
| 4 | Press and hold a row to open its menu | Eine Zeile gedrückt halten, um ihr Menü zu öffnen |
| 5 | Three scenes use unchanged GNOME widgets for comparison | Drei Szenen nutzen unveränderte GNOME-Widgets zum Vergleich |

The first shot is the default window with the sidebar and a row in mid-swipe, which is the library
in one picture. Three shots are compact because a phone is what Priel is for. One is dark to show
that dark works, and it is not the first. After a no-go in P19 the third is dropped and not
replaced.

## App identity

| Field | Value | Reason |
|---|---|---|
| ID | `eu.jumplink.PrielDemo` | AGENTS.md |
| Name | Priel Demo (10 characters), the same in German | libadwaita's is "Adwaita Demo" |
| Summary | Swipe, pull and press (21) | three verbs for the three widgets, no article, no technical word |
| Summary, German | Wischen, ziehen, drücken (24) | |
| Developer | id `eu.jumplink`, the name Curlew's metainfo uses | one publisher for both apps |
| Licences | metadata CC0-1.0, project `LGPL-2.1-or-later AND MIT` | the Flatpak ships the library and the demo |
| Categories, keywords | `GTK;Development;` and `Priel;Adwaita;gesture;swipe;touch;` | libadwaita's demo. The technical words go here, as Flathub asks |
| Form factor | `display_length` at least 360, recommends pointing, keyboard and touch | libadwaita's demo |
| Brand colours | light `#99c1f1` (Blue 1), dark `#1a5fb4` (Blue 5) | the creek's blues behind a sand-coloured icon, checked again when the icon exists |

Description:

> Priel Demo shows the widgets of the Priel library in one window. Rows act when you swipe them,
> a list checks for news when you pull it down, and a menu opens when you press and hold. Each of
> them works with a finger, a pointer and the keyboard.
>
> Three more scenes use unchanged GNOME widgets, so both can be compared on the same device. The
> demo can also record how long every frame took, which is how the project measures itself.

> Priel Demo zeigt die Widgets der Priel-Bibliothek in einem Fenster. Zeilen reagieren, wenn man
> sie wischt, eine Liste sieht nach Neuem, wenn man sie nach unten zieht, und ein Menü öffnet
> sich, wenn man gedrückt hält. Alles funktioniert mit Finger, Zeiger und Tastatur.
>
> Drei weitere Szenen nutzen unveränderte GNOME-Widgets, damit sich beides auf demselben Gerät
> vergleichen lässt. Die Demo kann außerdem aufzeichnen, wie lange jedes Bild gebraucht hat. So
> misst sich das Projekt selbst.

## Icon concept

The demo's icon is also Priel's identity and the logo in the README, the way the Adwaita Demo icon
stands for libadwaita. It is drawn in-house as SVG with Fable and reviewed by Pascal, as Curlew's
icon was. It is not commissioned. This phase draws nothing; a later step does.

A Priel is a tidal creek, a channel the ebbing water cuts into the mudflat of the Wadden Sea. The
sibling app Curlew is named after the wading bird that feeds along it.

The rules every idea is held to, from the HIG's
[App Icons](https://developer.gnome.org/hig/guidelines/app-icons.html) page:

| Rule | What it means here |
|---|---|
| Metaphor: simple, recognisable, with a clear relationship to the app's name. No mascot, no logo that needs a visual style | the creek, not the bird |
| Size and shape: drawn in 128 × 128 without filling it, on the template's guides, bottom on the baseline, no extreme aspect ratio | template guides *measured* in `template-hig.svg`: square 103 × 103 at (12.5, 12.5) with radius 8, wide rectangle 111 × 87, tall rectangle 87 × 111, circle of radius 59.5 around the centre. The square and the wide rectangle end at y = 115.5, which is the baseline for a slab. The circle reaches down to 123.5 |
| Perspective: not flat. Top and front of the object together, the front profile darker, usually no taller than 4 px | one slab or disc seen from above and slightly in front |
| Material and lighting: the standard palette as the base, flat colour on straight surfaces, gradients only on curved ones, no shadow outside the silhouette | palette names and hex values below |
| Detail: seen at 64 px, scaled down to 32 px, on the 2 px grid | nothing thinner than 4 px carries meaning |
| Symbolic: the same metaphor, 16 × 16, no perspective, 2 px strokes, one colour, and it must survive inverted colours (UI Icons page) | each idea names its symbolic |

Flathub adds: no baked-in shadow or glow, good contrast on light and dark grounds, no dark colour
at the edges, and more than a flat one-colour symbol.

### Idea A: the creek in the flat (recommended)

- **Metaphor.** A piece of mudflat with one creek winding through it. The creek is the path water
  takes across the flat, and a gesture is the path a finger takes across the screen. The S of the
  channel is a swipe that changes direction, which is the reversal the library is built to follow.
- **Composition.** The square guide. A rounded slab seen from above and slightly in front: top
  face 104 × 100 with radius 8, under it a front profile 4 px tall that ends on the baseline. One
  channel crosses the top from the far edge, right of the middle, to the near edge, left of the
  middle, in a single S. It is 10 px wide at the far edge and 22 px at the near edge, as a creek
  widens towards the sea and as perspective asks. Where it reaches the near edge it cuts a notch
  into the front profile, so the slab has depth and the water has a bed. Two short ripple marks in
  the sand follow the outer bank of each bend.
- **Palette.** Sand top Brown 1 `#cdab8f`, ripple marks Brown 2 `#b5835a`, front profile Brown 3
  `#986a44`. Water Blue 3 `#3584e4`, a 2 px highlight along one bank Blue 1 `#99c1f1`, the notch in
  the profile Blue 5 `#1a5fb4`. Flat colours throughout, since every surface is straight.
- **At 128 px** slab, creek, highlight, ripple marks, notch. **At 32 px** a sand-coloured tile with
  a blue S, and the ripple marks are gone without loss. **Symbolic, 16 px:** a filled rounded
  square of 14 × 14 with the S left out as a 2 px gap. It reads the same inverted, because the
  shape is the gap.
- **Why it is the recommendation.** It is the name, drawn, which is the HIG's first wish for a
  metaphor. The silhouette is a calm square and the S inside it is the one thing to remember. It
  stands for all three widgets, because it shows motion and no control. Next to Curlew it makes a
  pair: the same sand and the same blues, the bird and the place it feeds.

### Idea B: the row at ebb

- **Metaphor.** The HIG allows a simplified version of a distinctive UI. Three list rows, the
  middle one slid aside, and under it water shows, the way the ebb uncovers the creek bed.
- **Composition.** The wide rectangle guide. A card of three rows, top face 112 × 84 with a 4 px
  front profile. The middle row is shifted 28 px to the right and overhangs the card's edge by
  8 px. The strip it uncovers is water with a small wave line.
- **Palette.** Rows Light 2 `#f6f5f4`, separators Light 3 `#deddda`, front profile Light 4
  `#c0bfbc`. Water Blue 3 `#3584e4`, wave line Blue 1 `#99c1f1`.
- **At 128 px** card, separators, the shifted row, the water with its wave line. **At 32 px** three
  pale bars, the middle one out of line, with a blue block. **Symbolic, 16 px:** three 2 px bars,
  the middle one shifted by 3 px.
- **Against it.** It shows one widget of three. A pale card of bars looks like many list and notes
  apps, and pale edges are weak on a light ground. The link to the name has to be explained.

### Idea C: the touch in the tide pool

- **Metaphor.** A round pool left on the flat at low water, and in it the rings of a single touch.
- **Composition.** The circle guide. A sand disc with a 4 px front profile, in it a pool, off
  centre a point with two rings that widen away from it.
- **Palette.** Sand Brown 1 `#cdab8f`, profile Brown 3 `#986a44`. Pool Blue 3 `#3584e4`, rings Blue
  1 `#99c1f1`, the point Light 1 `#ffffff`.
- **At 128 px** disc, pool, point and both rings. **At 32 px** a blue disc with one ring in a sand
  rim. **Symbolic, 16 px:** a dot with two arcs.
- **Against it.** Rings around a point already mean wireless, sonar, a location and a recording in
  other icons, so it is not unique, which the HIG asks for. A pool is not a creek, so the name is
  only near. At 32 px it comes close to the one-colour symbol Flathub calls too simple.

A nightly variant is not part of v0. When a development build gets its own ID, App Icon Preview
generates the variant from the same SVG.

Drawn: 2026-11-25, idea A, in-house with Fable. Review by Pascal is open.

- `demo/icons/hicolor/scalable/apps/eu.jumplink.PrielDemo.svg`, the app icon
- `demo/icons/hicolor/symbolic/apps/eu.jumplink.PrielDemo-symbolic.svg`, the symbolic
- `demo/meson.build` installs both into the hicolor theme. Both files are CC0-1.0, like the demo's
  other assets.

The drawing departs from the text of idea A in four places, each a judgement made on the rendered
previews at 16, 32, 64 and 128 px:

| Idea A says | Drawn | Why |
|---|---|---|
| ripple marks follow the outer bank of each bend | two straight marks in the lee of each bend, parallel to the near edge | arcs around the bends read as vibration lines or as brackets around a letter. Short level strokes are how a map marks a tidal flat, and they fill the two open corners of the tile |
| a 2 px Blue 1 highlight along one bank | the highlight lies along the bank nearer to the viewer, whichever side that is | it follows from the construction below and keeps one light direction |
| no bank wall | a Brown 3 wall, 2 px, along the bank farther from the viewer | the creek is cut into the flat. Without the wall the S lay on the tile like a printed letter |
| 10 px wide at the far edge | 9 px, and 22 px at the near edge | measured along the edges, which the creek crosses at an angle |

The wall and the highlight are one construction. The file holds the creek's outline twice, the
second time 2 px farther from the viewer, which is how the HIG's perspective shows a recess. The
symbolic is as specified, with a tile radius of 2 px.

## Follow-ups for other phases

These are outside this file and are in the P10 report:

- P11 needs the data set and the row from its first commit, since every scene shows the list at
  rest. The plan lists `demo/data/` under P22.
- P11's switch list gains `--size=<width>x<height>`.
- A compact shot with a shadow needs a monitor larger than the window. P11's gate takes its German
  shot on a 360 × 740 monitor, where the window fills the width.

## Decisions for sign-off

Pascal approves or changes these, then adds a line of the form `Signed off: <date>` at the end of
this file.

1. The shell is an overlay split view as in Files, not the navigation split view of libadwaita's
   demo, with the edge gesture off, so scene 2 keeps both actions on the phone under each rule.
2. Sizes: wide 1000 × 700, medium 800 × 600, compact 360 × 700, minimum 360 × 294, one breakpoint
   at 580sp.
3. The sidebar has no icons and two groups, Priel's scenes first and "Platform" second.
4. One three-line message row for all six scenes, with `.rich-list`'s padding moved onto the
   content by two rules of demo CSS.
5. The data set: an island in the Wadden Sea, these senders and texts, a clock fixed at 19 Nov
   2026, 24-hour times in both languages.
6. Scene 2: read and unread at the start in the accent role, Delete at the end in the destructive
   role, no archive, libadwaita's Undo wording.
7. Scene 3: a refresh takes 1 s and adds one unread message marked "Now". A header-bar button and
   Ctrl+R do the same.
8. The probe switch is in the primary menu, and a "Recording" subtitle shows while it runs.
9. The five screenshots, their sizes and their captions, with the German image for the first.
10. Name "Priel Demo", summary "Swipe, pull and press", the two brand colours, and the German
    scene titles "Aktualisieren" and "Unteres Blatt".
11. Icon idea A, the creek in the flat, drawn in-house with Fable.

Signed off: 2026-11-25 (Pascal, all eleven points as proposed; relayed in chat)
