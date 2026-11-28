# `PrielSelectionGesture`, specified

The spec for selection mode on a list: a long press on a row enters the mode with that row
selected, the same touch dragged on selects the rows it reaches, and every row shows a check
button for as long as the mode is on. P54 builds the block from it and chooses nothing: no delay,
no transition, no string. A gap here means stop and report.

Written 2026-11-28 by `paid-opus` with Fable (plan phase P53). Values come from
[adwaita-vocabulary.md](adwaita-vocabulary.md), § "Selection (read for P53)". Who gets a touch
comes from [touch-arbitration.md](touch-arbitration.md) (P50, signed 2026-11-27), which this file
cites and does not restate. Numbers marked *measured* come from the references below and from
prototypes built on stock widgets, run under `dev/headless-run` at 360 px wide on 2026-11-28 with
libadwaita 1.10.0 and GTK 4.24.1. Source lines are libadwaita `42f647ff`, GTK `d706775788`
(4.23.2-118) and the HIG at `97028ea`. Priel lines are `4b7c0ea`. No widget exists yet, so nothing
here was measured on one.

## The block in one paragraph

GNOME's selection mode is a pattern and no widget (HIG `selection-mode.rst:23-28`): the list's
own selection holds the state, a `.selection-mode` check button shows it, and the app's header
bar and action bar change. What stock lacks is small. A `GtkListView` has no place to keep the
mode, and it selects on every click. Neither list has a touch gesture that enters the mode or one
that selects a run of rows. Priel adds exactly that, in two types. `PrielSelectionGesture` is an
object the app attaches to its `GtkListView` or `GtkListBox`. It holds the mode in one boolean and
turns the long press, the drag, the tap and the keys into changes of the list's own selection.
`PrielSelectionCheck` is a small widget the app puts at the start of each row. It shows a stock
check button while the mode is on. The app keeps its model, its header bar and its actions, and
binds them to two properties, `active` and `n-selected`.

## What the block is

Three shapes were possible. The smallest one that closes the gap wins.

| Option | What it would be | What it cannot reach, or what it costs |
|---|---|---|
| **A gesture object on the app's list.** Chosen | `PrielSelectionGesture`, a `GObject` that adds its controllers to a list the app built, and drives that list's selection through the list's own actions and functions | nothing that the pattern needs. It cannot draw into a row, which is why the check is a widget of its own |
| A controller that owns the model | an object that creates the `GtkMultiSelection`, or keeps its own set of selected items, and hands the app a list of them | the app's model. `GtkMultiSelection` is final (`gtkmultiselection.h:30`), so a Priel model would be a second copy of who is selected, and every app that already has a selection model would have to give it up. The two VibeOS precedents each keep such a copy (`apps/files/src/fm-list.c`, `apps/contacts/src/ct-list.c:882`), and that is the thing to retire |
| A list wrapper | a widget around the list, the header bar and the action bar, which swaps the bars itself | the app's header bar. Its title, its other buttons, its place in an `AdwToolbarView` or a split view and the actions in the bar are the app's, and a wrapper would need an API for each. It would also own navigation keys of a page it does not know. And if libadwaita ships the pattern, a wrapper is a rewrite where an object is a rename |

The gesture object holds one thing besides gestures: the mode. On a `GtkListBox` the mode is the
stock `selection-mode` property, `none` or `multiple`. A `GtkListView` has no such property, so
the boolean lives in the gesture.

`PrielSelectionCheck` exists because the check has to sit inside the row, where the gesture
cannot put it, and because a check that costs no width while it is closed needs the two layouts
measured in "The check button". Without it each app writes a revealer, a check button, two
bindings and those rules again, which is what the four VibeOS apps did.

**Built on.** The long press is a `GtkGestureLongPress`, touch only and in the bubble phase,
set up as `behaviour/ebb-long-press.c:201-203` sets up its own, and it claims as `:54` does. It is
not an `EbbLongPress`: that one claims and fires its haptic whenever its timer ends (`:44-59`),
and this gesture has to decline when no row is under the finger and has to group a drag with the
press. The haptic goes out as `fire_haptic` does in `src/priel-context-bin.c:184-194`, the
announcements through `priel_announce ()` (`src/priel-announce-private.h`). Inside a
`PrielContextBin` the bin's long press wins, by P50.

## Entering

| What | Value | Source and reason |
|---|---|---|
| The gesture | a long press by touch on a row of the list. It enters the mode, selects that row and makes it the anchor | HIG `:23`. P50, C17 (`touch-arbitration.md:95`) |
| Delay | `gtk-long-press-time`, with the gesture's `delay-factor` left at 1 | P50's long-press rule and `context-bin.md` § "Input". No number is written in Priel |
| What cancels it | movement past the drag threshold, and a lift before the time. Then the touch is a scroll or a tap, as without the gesture | P50, C6 and C19. `gtk-dnd-drag-threshold` is 8 px by default |
| The pressed row | is `:active` from the press on, 8 % of `currentColor`. It stays `:active` when the mode opens and until the finger lifts, so from the long press on it is the stock selected and pressed row, 39 % of the accent | `:active` belongs to the implicit grab and no claim touches it (`gtkwindow.c:6721-6733`, `:6889-6894`). Colours `_colors.scss:274-278`, `_lists.scss:83-94` |
| No row under the finger | the long press does nothing and claims nothing: on a header, a separator, a row that is not sensitive, a `GtkListBoxRow` that is not selectable, or below the last row | the scroll view keeps the touch |
| The release | activates nothing | the claim cancels the row's click. *Measured* on both lists |
| A long press in the mode | toggles the row, as a tap there does, and makes it the anchor. The same touch can go on into the extending drag | one meaning for one gesture, in and out of the mode |
| Device | touch only. A pointer's long press does nothing | P50. A pointer has Ctrl+click |

The second paths, which P50 obliges this file to name (`touch-arbitration.md:95-96`, `:579`):

| Path | What it does |
|---|---|
| A button in the header bar | the app's. It sets `active` to TRUE. The mode opens with no row selected. Icon `selection-mode-symbolic`, tooltip and accessible label "Select" |
| A "Select" item in the row's menu | the app's, for rows inside a `PrielContextBin` (P50, C16). It sets `active` to TRUE and selects that row through the list |
| Ctrl+click or Shift+click on a row, outside the mode | enters the mode with that row selected. The click activates nothing |
| Ctrl+Space with the focus on a row, outside the mode | enters the mode with that row selected. On a `GtkListView` plain Space and Shift+Space do the same, because stock binds all of them to the row's selection there (`gtklistfactorywidget.c:384-397`). On a `GtkListBox` plain Space activates the row, as stock |
| Shift+Up or Shift+Down, outside the mode | enters the mode, selects the focused row and the one the focus moves to |
| Ctrl+A | enters the mode with every row selected |

**Entering with no row selected is allowed.** The header-bar button does it. The HIG says the
mode is active when one or more items are selected (`:24`), and that direction holds here: on a
`GtkListView` a selection that becomes non-empty by any path, the app's own code included, turns
`active` on. The other direction does not hold, see "Leaving".

**No check on hover.** The HIG also asks for a check box over each item on hover outside the mode
(`:23`). This block does not show one. A touchscreen has no hover, a revealer that opens under a
pointer moves the row's content under that pointer, and Ctrl+click is the pointer's path. It is
finding 4.

## The check button

A selected row shows two stock things at once: the list's own selected colour, and a
`GtkCheckButton` with `.selection-mode` at the start of the row. The colour comes for free,
because the selection is the list's real one. The check is the cue that does not depend on
colour, and the only one that tells an unselected row in the mode from a row outside it.

| What | Value | Source and reason |
|---|---|---|
| The check | a stock `GtkCheckButton` with `.selection-mode`, no label, 34 × 34 px | `_checks.scss:83-95`, *measured* |
| Its side | the start edge of the row, before an avatar or an icon | where `AdwActionRow` puts a prefix. The end of a row holds times, chevrons and suffix widgets |
| Vertically | centred in the row | as a prefix is |
| Its gap | 12 px to what follows | the stock gap between a `.selection-mode` prefix and the title, *measured* |
| What it displaces | the row's content moves 46 px towards the end, 34 px of check and 12 px of gap. The row does not widen. Labels ellipsize or wrap in 46 px less | |
| Closed | the check costs 0 px. Every other part of the row is where it is without one | *measured*, both layouts below |
| The row's height | at least 34 px inside its padding from the moment the row has a check, in the mode or out of it. A plain row is 38 px high, a one-line `.rich-list` row 50 px, a three-line one 75 px as before, an `AdwActionRow` 50 px or more as before | a revealer that slides sideways keeps its child's height, *measured*. So entering never changes a row's height |
| Input | none. The check is not a target and not focusable. The row is the target | HIG `:26`: a click anywhere on the item toggles it |
| Checked | exactly when its row has `GTK_STATE_FLAG_SELECTED` | `gtklistitembase.c:97-104`. A `GtkListBoxRow` emits `state-flags-changed` with it, *measured* |
| Open | exactly when the gesture's `active` is TRUE | |

The two layouts. Both were measured closed, half open and open, left to right and right to left.

| Layout | Where the check goes | Result |
|---|---|---|
| A row the app builds: a plain list, a `.rich-list`, a `GtkListView` item | the row's child is a `GtkGrid`. The check is in column 0, the content in column 1 with `hexpand`. A `GtkBox` that has spacing must not hold the check: a closed check would still cost one slot of that spacing, 12 px in a `.rich-list` | closed, the content starts where the row's padding ends. Open, the check starts there and the content 46 px further |
| An `AdwActionRow`, in a boxed list or not | `adw_action_row_add_prefix (row, check)`, called after every other prefix, because it prepends (`adw-action-row.c:474`) | closed, the title or the first prefix starts at 12 px, as in a row with no check. Open, the check spans 12 to 46 px and the title or the next prefix starts at 58 px. The stylesheet below undoes the 12 px a prefix box costs as soon as it exists |

A content box that moves from the row into column 1 of the grid is no longer `row > box`, so it
loses the 12 px of `border-spacing` a `.rich-list` gives that node (`_lists.scss:108-110`). The app
sets `spacing` 12 on it. The references do.

A boxed list is documented with `selection-mode` `none` (`doc/style-classes.md:387-399`). It is
`none` outside the mode here too. Inside the mode the selected row has the stock list colour,
which a boxed list keeps (`_lists.scss:352`, `:592`).

## The transition into the mode

One stock driver per element, and no new duration.

| Element | Driver | Reason |
|---|---|---|
| The check of every mapped row | the `GtkRevealer` inside `PrielSelectionCheck`, `transition-type` `slide-right`, its duration left at the default of 250 ms, eased out cubic | the check takes width, and a revealer is the stock way to give and take width (`gtkrevealer.c:770`, `:261`). Stock mirrors `slide-right` right to left (`:122-138`). A row that is not mapped opens at once (`:293`), so rows scrolled in later are already open |
| The row's colour and the check mark | the stylesheet's own transitions, 200 ms | `_lists.scss:1`, `_checks.scss:20-27`. Nothing is added |
| The header bar | the app's. See below | `adw-header-bar.c` has no transition of its own |

The gesture never touches a header bar. The documentation gives the app this recipe, all stock,
all bound to `active` and `n-selected`:

- **The title** is a `GtkStack` with `transition-type` `crossfade` and the default duration of
  200 ms (`gtkstack.c:2953`) as the header bar's title widget: the page's title on one side, the
  number of selected items on the other. A crossfade is how libadwaita changes a header bar's
  title (`adw-view-switcher-title.ui:7`).
- **The buttons** change with `visible` and no animation, as every stock header bar does: Cancel
  at the start, Select all beside it or in a menu, and the Select button gone.
- **The actions** are a `GtkActionBar` as the bottom bar of the page, with `revealed` bound to
  `active`. It slides up over 250 ms through its own revealer (`gtkactionbar.c:178-202`). HIG
  `:28`.

## The extending drag

P50 gives the touch to the gesture: the drag is the same touch that made the long press, the
scroll view stepped out when the long press fired, and the trackers were denied by the claim
(C18, `touch-arbitration.md:96`). A drag that begins without a rest scrolls the list, in the mode
too (C19, `:97`). This section says what the person sees.

| What | Value | Reason |
|---|---|---|
| Which rows | every row between the anchor and the row under the finger, and every row the finger has reached before in this touch. Moving back gives nothing back | it is what the stock `modify` and `extend` of a list view does: it adds and never takes away, *measured* (`gtklistbase.c:389-416`). The selection never needs a second copy to be restored from |
| What they become | the anchor's state. After a long press that selected its row the drag selects. After a long press in the mode that unselected its row the drag unselects | stock again: the range takes the anchor's state (`gtklistbase.c:399-411`). One touch never mixes the two |
| Which row is under the finger | the row at the finger's height, at the x of the press. Sideways movement changes nothing. Above the first visible row it is that row, below the last visible row that one. Over a header or a separator it is the row reached last | a row is as wide as the list. On a `PrielSwipeBin` row the drift moves nothing, because the row's tracker was denied when the long press claimed (P50, C18) |
| Rows passed in one event | all of them change together | the range covers them |
| At the top or bottom edge | the list scrolls by itself, see S7 in "Motion" | a range is the reason to drag, and most ranges are longer than the screen |
| The lift | ends the drag. Nothing else happens, and no row is activated | |
| A cancel | the rows changed so far stay changed | P50's cancel table (`touch-arbitration.md:349`) |
| A second finger | changes nothing while the drag lasts. The gesture claims its tap and drops it | otherwise the row's own click would act under a finger the person is not watching |

## Leaving

| What | Leaves the mode | Reason |
|---|---|---|
| Escape or the Back key, with the focus inside the list | yes | `AdwNavigationView` goes back on these two keys (`adw-navigation-view.c:2120-2122`), and the mode is the nearest thing to go back from. The list sees the key before the view does |
| Escape or the Back key, with the focus elsewhere inside `key-capture-widget` | yes | after a tap on a header-bar button the focus is in the header bar. See "API" |
| The header bar's Cancel | yes. The app sets `active` to FALSE | HIG `:27` |
| An action from the action bar | the app's choice. After an action that used the selection it sets `active` to FALSE | the rows it acted on are done or gone |
| Unselecting the last row | **no.** The mode stays on with no row selected | a person who takes back a wrong row is still choosing. Leaving there would close every check and swap the header bar under the finger, and the next tap would open a row where it was meant to select one |
| Ctrl+Shift+A | no | it is "none of these", said inside the mode |
| The model is replaced or emptied | no. `n-selected` follows | the mode belongs to the list, not to its items |
| The list is unmapped | no | a page that comes back shows what it showed |
| `list` is set to NULL, or the list is disposed | yes, without a transition | nothing is left to show it on |

Leaving unselects every row, turns `active` off and closes the checks, in that order and in one
handler. The list does not scroll, the focus stays where it is, and no haptic fires. Nothing is
animated that stock does not animate: the revealers close, and the rows lose their colour on the
stylesheet's transition.

The HIG says the mode is active when one or more items are selected (`:24`). This file keeps one
direction of that sentence, see "Entering", and not the other. It is finding 5.

## Driving the two lists

The selection is never copied. The gesture changes it through what each list already offers, and
reads it back from the list.

| What | `GtkListView` | `GtkListBox` |
|---|---|---|
| Where the selection is | the app's `GtkSelectionModel`, which the list view holds. A `GtkMultiSelection` in practice | the list box's own selected rows. `GtkListBox` does not implement `GtkSelectionModel` |
| Where the mode is | a boolean in the gesture | the stock `selection-mode`: `multiple` is on, `none` is off. The gesture sets it and follows `notify::selection-mode`, so an app that sets it gets the same result |
| What the app must set | a model that can select more than one item. While the model is NULL, a `GtkNoSelection` or a `GtkSingleSelection` the gesture does nothing and `active` stays FALSE | `selection-mode` `none`. A list that needs `single` outside the mode is not a selection list |
| Outside the mode | `list.select-item` is disabled, so no click, key or pointer selects. Activation is untouched. *Measured:* a tap activates and selects nothing | stock for `none` |
| In the mode | `list.select-item` stays disabled. The gesture enables it for the length of each call of its own and disables it again. Enabled for longer, a pointer over a row would select it in a list with `single-click-activate` (`gtklistfactorywidget.c:482-498`) | stock for `multiple`, except the three rows marked below |
| Toggle a row | `listitem.select (TRUE, FALSE)` on the row widget. It also makes the row the list's anchor | `gtk_list_box_select_row` or `gtk_list_box_unselect_row` |
| A range | `listitem.select (TRUE, TRUE)` on the far row. Every item between the anchor and it takes the anchor's state | the same result with one `select_row` or `unselect_row` per row, because the stock extend unselects everything first (`gtklistbox.c:1832-1848`) |
| The anchor | the list's own, tracked by the list view | the row toggled last, as a weak pointer in the gesture. It says where a range starts and not who is selected |
| The row under a point | `gtk_widget_pick`, then up to the list's direct child | `gtk_list_box_get_row_at_y` |
| A row that cannot be selected | an item whose `GtkListItem:selectable` is FALSE is skipped | a row that is not selectable or not sensitive is skipped |
| All, none | `list.select-all`, `list.unselect-all` | `gtk_list_box_select_all`, `gtk_list_box_unselect_all` |
| Leaving | `gtk_selection_model_unselect_all` | `gtk_list_box_set_selection_mode (none)`, which unselects (`gtklistbox.c:1195-1224`) |
| `n-selected` | the size of `gtk_selection_model_get_selection`, read again on `selection-changed`, `items-changed` and `notify::model` | the length of `gtk_list_box_get_selected_rows`, read again on `selected-rows-changed` |
| The selection changed by the app | a selection that becomes non-empty turns `active` on | cannot happen in `none` |
| A plain tap or click in the mode | the gesture's click toggles and claims, so the row's own click does nothing | the same. The stock click would replace the selection for a pointer |
| Movement keys in the mode | stock, and with the action disabled they move the focus and select nothing, *measured* | a handler on `move-cursor` stops the emission and emits it again with `modify` TRUE. Then every movement key moves the focus and nothing else, *measured* |
| The focus coming into the list | nothing to do. *Measured:* Tab into the list changes no selection | stock replaces the selection by the row the focus lands on (`gtklistbox.c:3360-3411`). The guard below prevents it |

**The list-box focus guard.** While the mode is on, the gesture follows `notify::focus-widget` of
the list's root. When the focus was outside the list and is now on a row or inside one, it calls
`gtk_list_box_row_set_selectable (row, FALSE)` at once and, from an idle at `G_PRIORITY_HIGH`,
sets it TRUE again and selects the row if it had been selected. *Measured:* with rows 1 and 3
selected, Tab from a button above the list leaves 1 and 3 selected, where stock leaves 3 alone.
`selected-rows-changed` is emitted once with the selection unchanged. The gesture's own
`gtk_widget_grab_focus` on a row needs no guard, because that call selects nothing. It is
finding 2.

**The focus follows the hand.** The long press and every tap, click or key that toggles a row put
the keyboard focus on that row with `gtk_widget_grab_focus`. On either list that selects nothing,
*measured*. So Escape and the Back key reach the list after any touch on a row.

## States

Every row has a reference built from stock widgets in `tests/reftests/selection-mode/`, written
by `gen-ref.py` in that directory. P54 puts the block into each state through the seam, renders at
360 × 320 and compares, in light, dark, `hc`, `hc-dark` and RTL. The gate of the P53 brief renders
each reference at the default size of `tests/render`, 320 × 120 (`tests/render.c:15`), which shows
that it loads and nothing more. The sizes in this file are those of 360 px.

The sample is four rows: Harbour Office, Wiebke Tamsen, Island Ferry and Okke Brodersen. Unless a
row says otherwise the list is a `GtkListBox` with `.rich-list` in a scrolled window, and each row
is a 32 px avatar beside three lines.

| State | How to reach it | Shows |
|---|---|---|
| `rest` | the gesture is attached, every row has a check, `active` is FALSE | four rows exactly as without checks. Each avatar starts at 12 px. No check has a pixel |
| `pressed` | a finger is down on the second row and the long-press time has not passed | the second row is the stock pressed row, 8 % of `currentColor`. No check |
| `entered` | the long press on the second row has fired and the finger is still down | every check is open, from 12 to 46 px, and every avatar starts at 58 px. The second check is checked. The second row is the stock selected and pressed row, 39 % of the accent |
| `selected` | the mode is on, the second row is selected, no finger is down | as `entered`, with the second row at the stock selected colour, 25 % of the accent |
| `empty` | `active` set to TRUE with no row selected, or the last row unselected | every check open, none checked, no row coloured |
| `range` | long press on the second row, drag to the fourth, lift | the second, third and fourth row selected and checked |
| `all` | Ctrl+A | all four rows selected and checked |
| `boxed-rest` | a boxed list of `AdwActionRow`, each with an avatar as a prefix and a check added after it. `active` is FALSE | each avatar starts 12 px into the row and each title 56 px, as in a row without a check |
| `boxed-selected` | the same list, the mode on, the second row selected | each check from 12 to 46 px, each avatar from 58 px, each title from 102 px. The second row checked and at 25 % of the accent, inside the card |
| `plain-rest` | a plain list, each row a check and one label. `active` is FALSE | four rows of 38 px with their labels at the start edge |
| `plain-selected` | the same list, the mode on, the second row selected | each check open at the start edge, each label 46 px further in. The second row checked and coloured |
| `list-view-selected` | a `GtkListView` with `.rich-list`, each item a check, an avatar and one line. The mode on, the second item selected | as `selected` for rows of one line, 50 px high |

Notes on the references:

- A `GtkRevealer` with a `GtkCheckButton.selection-mode` stands for `PrielSelectionCheck`, and
  each `.ref.css` repeats the rules of "CSS nodes and stylesheet" with `revealer` where the
  stylesheet has `selection-check > revealer`.
- A `.ui` file cannot set `GTK_STATE_FLAG_SELECTED` or `GTK_STATE_FLAG_ACTIVE` on a row of a
  `GtkListBox`. The references give the row the class `selected` or `pressed`, and the `.ref.css`
  gives those classes the three stock colours (`_colors.scss:274-278`).
- A `.ui` file cannot select an item of a `GtkMultiSelection` either. `list-view-selected` uses a
  `GtkSingleSelection`, whose selected item is the same flag on the same node.
- The pointer's hover is stock on both lists, 4 % on a row and 32 % on a selected one, and has no
  reference.

## CSS nodes and stylesheet

```
selection-check                      PrielSelectionCheck, at the start of a row
╰── revealer                         slide-right, open while the mode is on
    ╰── checkbutton.selection-mode   stock. :checked while the row is :selected
        ╰── check

row.has-selection-check              the row that holds a check. The check sets the class
```

The list gets no class and no node. Nothing in the stylesheet depends on the mode: an open check
is a revealer that is open, and a selected row is the stock `row:selected`.

`src/stylesheet/selection-mode.css`:

```css
selection-check > revealer > checkbutton:dir(ltr) { margin-right: 12px; }
selection-check > revealer > checkbutton:dir(rtl) { margin-left: 12px; }

row.has-selection-check > box.header:dir(ltr) { margin-left: 0; }
row.has-selection-check > box.header:dir(rtl) { margin-right: 0; }

row.has-selection-check > box.header > .prefixes > selection-check > revealer > checkbutton:dir(ltr) {
  margin-left: 12px;
  margin-right: 0;
}
row.has-selection-check > box.header > .prefixes > selection-check > revealer > checkbutton:dir(rtl) {
  margin-right: 12px;
  margin-left: 0;
}

row.has-selection-check > box.header > .prefixes > selection-check + *:dir(ltr) { margin-left: 6px; }
row.has-selection-check > box.header > .prefixes > selection-check + *:dir(rtl) { margin-right: 6px; }
```

The first pair is the gap of a check in a row the app builds. The rest is the `AdwActionRow`
layout. A prefix box costs 12 px as soon as it exists: 6 px of spacing in the header and 6 px of
its own margin (`_lists.scss:129-133`, `:156-165`). So the header gives up its 12 px at the start,
the check carries them inside the revealer, where they close with it, and the prefix after the
check gets the 6 px that the spacing before it no longer adds up to. *Measured,* closed, half open
and open, left to right and right to left: see "The check button".

No colour, no radius, no opacity and no transition is written. The three lengths are stock ones:
12 px is the header's margin and the gap after a `.selection-mode` prefix, 6 px the prefix
spacing. They are SCSS values in libadwaita and not CSS variables, which is finding 9.

The library has one loader for the stylesheets of all its widgets: one provider per display at
`GTK_STYLE_PROVIDER_PRIORITY_THEME`, where libadwaita adds its own, so an app's and a user's CSS
still win. P54 adds its file to `src/priel.gresource.xml`. The wording is the same in
[context-bin.md](context-bin.md).

A check finds its row and its list when it is rooted: the row is the nearest ancestor that is a
direct child of a `GtkListView` or a `GtkListBox`. It sets `has-selection-check` on that row and
takes it away when it is unrooted. It opens with the gesture of that list, and a gesture that is
attached to a list which already has rows tells the checks below it. A check in a list without a
gesture stays closed. A row holds one check.
