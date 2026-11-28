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
| `list` is set to NULL, or the list is disposed | yes. S8 for whatever is still mapped | nothing is left to hold the mode |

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
| Leaving | `gtk_selection_model_unselect_all` | `gtk_list_box_set_selection_mode (none)`, which unselects (`gtklistbox.c:1203-1216`) |
| The count, `n-selected` | the size of `gtk_selection_model_get_selection`, read again on `selection-changed`, `items-changed` and `notify::model` | the length of `gtk_list_box_get_selected_rows`, read again on `selected-rows-changed` |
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

## Motion

Nothing here is a settle of Priel's. The checks move on the stock revealer, the colours on the
stylesheet's transitions, and the one motion the gesture drives itself, S7, is the stock edge
scroll of a list view's rubberband. The mode is state and never waits for a transition: `active`,
the selection and `n-selected` are final in the handler that changes them.

"Reduced" is `gtk-interface-reduced-motion`. "Off" is `gtk-enable-animations` FALSE. A check is
46 px wide when open, 34 px of button and 12 px of gap, in both layouts.

| # | Trigger | Changes | From, to | Driver | Reduced | Off | A second touch |
|---|---|---|---|---|---|---|---|
| S1 | the long press fires on a row, the mode off | `active` TRUE. The row is selected, the anchor and focused. Every mapped check opens. The row goes from pressed to selected and pressed, and its mark appears | check width 0 to 46 px. Row colour 8 % of `currentColor` to 39 % of the accent | the revealer, 250 ms, eased out cubic. Colour and mark: the stylesheet, 200 ms | the checks open at once (`gtkrevealer.c:296`). Colour and mark as stock | all at once | ignored until the first finger lifts, see "The extending drag" |
| S2 | the mode is turned on by any other path | `active` TRUE. Every mapped check opens. Rows selected by that path take the selected colour | check width 0 to 46 px. Row colour none to 25 % of the accent | as S1 | as S1 | all at once | a tap toggles its row at once. The checks go on opening |
| S3 | a tap, a click or a key toggles a row in the mode | that row's colour and its mark | none to 25 % of the accent, or back | the stylesheet, 200 ms | same | at once | each tap is its own touch and toggles its own row |
| S4 | the extending drag reaches a row | every row between the anchor and that row takes the anchor's state: colour and mark | as S3 | the finger for which rows. The stylesheet for each row, 200 ms | same | at once | ignored |
| S5 | `active` changes, in the app's header bar and action bar | the title crossfades. Buttons appear and disappear. The action bar slides | | the app's `GtkStack`, 200 ms. No driver for the buttons. The action bar's revealer, 250 ms | the title still crossfades (`gtkstack.c:1333`). The action bar jumps | all at once | not the gesture's |
| S6 | a row's selected state changes | the mark in its check | unchecked ring to filled disc with the mark, or back | the stock `check`, 200 ms (`_checks.scss:20-27`) | same | at once | |
| S7 | during the extending drag the finger is within 30 px of the top or the bottom edge of the scrolling ancestor, and has moved more than the drag threshold since it rested | the ancestor's vertical adjustment, every frame. Rows that come under the finger join the range | by (30 − d) / 3 px a frame towards that edge, where d is the finger's distance from the edge and not less than 0. So at most 10 px a frame | a tick callback on the list that sets the adjustment, as `gtklistbase.c:1381-1396` | same | same | ignored |
| S8 | the mode is left | every row is unselected. `active` FALSE. Every mapped check closes | check width 46 px to 0. Row colour to none | the revealer, 250 ms. Colour and mark: the stylesheet, 200 ms | the checks close at once | all at once | a tap activates its row, because the mode is off. The checks go on closing |
| S9 | a row is created, bound or mapped while the mode is on | its check is open in its first frame | | none: a revealer that is not mapped jumps (`gtkrevealer.c:293`) | same | same | |
| S10 | `active` changes again before the checks have arrived | each check turns round where it is | from the current width | the revealer (`gtkrevealer.c:305`) | at once | at once | |

In S7 the scrolling ancestor is the nearest ancestor of the list that is a `PrielScrollView` or a
`GtkScrolledWindow`, and the adjustment is `priel_scroll_view_get_vadjustment`
(`src/priel-scroll-view.h:30`) or `gtk_scrolled_window_get_vadjustment`. Without such an ancestor
there is no S7. S7 ends when the finger leaves the strip, lifts or is cancelled, and when the
adjustment is at its end. The adjustment clamps the value, so the list never goes past its first
or last row and nothing springs back.

### Reasons, by row

- **S1.** The checks open when the long press fires and not when the finger lifts. The mode is
  what the long press did, and the hand has to see it while it can still drag on. The pressed
  row does not let go of `:active` at that moment, because stock keeps it until the lift, so the
  stock selected and pressed colour is what shows. No rule of Priel's fights that.
- **S1, S8, the revealer.** A check takes width, and the row's content has to make room over
  time. `GtkRevealer` is how stock gives and takes room, and 250 ms eased out cubic is its
  default. A spring is for something a finger let go of. Nothing is let go of here.
- **S2.** One picture for every way in. Only the haptic and the pressed row tell S1 apart.
- **S3, S4, S6.** A row that becomes selected is stock twice over, in the row and in the check.
  Both transitions exist in libadwaita and are the same 200 ms.
- **S4.** A range and not "every row the finger passed": a fast finger skips rows between two
  events, and a range has no holes. It is also what Shift+click and Shift+arrow give.
- **S5.** The header bar is the app's. The recipe names stock transitions so that no app has to
  pick one.
- **S7.** The stock edge scroll of the rubberband, with its strip and its speed. Two things
  differ. The speed stops growing at the edge, at 10 px a frame: a finger on a phone slides on
  over the header bar or the action bar, and a speed that grows with that distance cannot be
  held. And it waits for the drag threshold, so that a long press on a row at the edge does not
  scroll before the finger has moved. Stock counts in frames and not in time, so the speed
  follows the display's refresh rate. That is finding 6.
- **S7, reduced motion and animations off.** The list scrolls because a finger holds it at the
  edge. That is scrolling and not a transition, and stock reads neither setting there.
- **S8.** The selection goes at once and the checks close after it, so each check loses its mark
  while it slides out. Holding the selection until the checks are closed would make the model
  lie for a quarter of a second.
- **S9.** A list view makes rows as they scroll in. A check that opened with a transition in
  each of them would flicker down the list.
- **The second touch.** No transition here can be caught, because none follows a finger. So a
  second touch never meets a moving thing it could hold. It meets the state, which is final.

## Haptics

P50 fixes who fires and when (`touch-arbitration.md` § 8, `:373-374`). This table adds the rule
for a fast drag, which the client does not have (`docs/haptics.md:9`).

| Moment | Event | Rule |
|---|---|---|
| the long press enters the mode | `long-press`, once | when `active` has turned TRUE and the row is selected. No `selection` for that row |
| a long press in the mode toggles a row | `long-press`, once | the same crossing, the long-press time |
| the extending drag changes at least one row, in one event or in one frame of S7 | `selection`, once, however many rows that event changed | not if the last haptic of this touch began less than 100 ms before. Then the rows change silently, and no tick is made up for later |
| the drag passes rows that are already in the range | none | nothing changed |
| a tap, a click, a key, a header-bar button, a pointer | none | P50: no haptic without a threshold crossed by touch |
| leaving, a cancel | none | |

**Why 100 ms.** It is the length of the `long-press` effect that began this touch's selection,
and no effect in the map is longer. No tick starts inside another effect, and a drag at any speed
gives at most ten ticks a second, which a hand feels as ticks. Without the rule a drag at 600 px a
second over plain rows of 38 px asks for sixteen ticks of 7 ms a second, and S7 at its top speed
on a 60 Hz display for as many. The time is that of the events, and in S7 that of the frame.

P50 says "once per row" (`:374`). This rule makes it "at most once per row". P50's own vector
holds: V40 moves 200 px in 600 ms, so a row of 34 px or more is reached more than 100 ms after
the one before, and no row with a check is lower than 38 px. The count is read from the seam, as
`haptic_count` is in `src/priel-swipe-bin.c:226`.

## Pointer and keyboard

Every gesture has a key. The keys act while the focus is inside the list, from a key controller
of the gesture's in the capture phase on the list.

| Input | Outside the mode | In the mode |
|---|---|---|
| Tap or click on a row | activates it, stock | toggles it and makes it the anchor. Activates nothing |
| Ctrl+click | enters with that row selected | toggles it and makes it the anchor |
| Shift+click | enters with that row selected | every row between the anchor and it takes the anchor's state. With no anchor it toggles the row |
| Long press by touch | S1 | toggles the row and makes it the anchor, and the drag can follow |
| Long press or drag by pointer | nothing | nothing. The gesture's drag is touch only, and it does not turn on `enable-rubberband` |
| Secondary click, the Menu key, Shift+F10 | the row's menu, if it has a `PrielContextBin` | the same |
| Up, Down, Home, End, Page Up, Page Down | move the focus | move the focus and select nothing |
| Space | `GtkListView`: enters with the focused row selected. `GtkListBox`: activates the row, stock | toggles the focused row and makes it the anchor |
| Ctrl+Space | enters with the focused row selected | as Space |
| Return, Enter | activates the row, stock | as Space. Nothing is activated in the mode |
| Shift with a movement key | enters, selects the focused row as the anchor, moves the focus and selects up to it | moves the focus. Every row between the anchor and the focus takes the anchor's state. With no anchor the row that had the focus is selected first and is the anchor |
| Ctrl+A, Ctrl+/ | enters with every row selected | selects every row |
| Ctrl+Shift+A, Ctrl+\ | nothing | unselects every row. The mode stays on |
| Escape, the Back key | not handled, the key goes on | leaves the mode |

*Measured* on both lists with injected keys: the movement keys move the focus without a change
of the selection, Space and Return toggle, Shift+Down and Shift+Up add from the anchor and take
nothing away, Ctrl+A selects all thirty rows, Ctrl+Shift+A none of them, and Escape arrives.

Space differs between the two lists outside the mode because stock differs: a list view binds
Space to the row's selection (`gtklistfactorywidget.c:384-397`), a list box to its activation.
Ctrl+Space is the one key that enters on both.

Ctrl+/ and Ctrl+\ are the list view's second pair for all and none (`gtklistbase.c:1374`,
`:1376`). A list box binds only the pair with A (`gtklistbox.c:767-774`), and in `none` its
`select-all` does nothing. The gesture's controller handles all four keys on both lists, so the
two lists answer alike.

## Meeting the others

Who gets a touch is decided in [touch-arbitration.md](touch-arbitration.md). This table says what
the block does beside each neighbour.

| With | What happens |
|---|---|
| a row inside a `PrielContextBin` | the long press opens the menu, in the mode and out of it (P50, C16). The app enters the mode from a "Select" item in that menu and from the header-bar button. In the mode a tap on the row toggles it. The check goes into the bin's child, with the row's content |
| a row inside a `PrielSwipeBin` | a touch that rests is the long press, and its drag is the extending drag: the row's tracker was denied by the claim, so a sideways drift moves nothing (P50, C18). A touch that moves at once is the row's swipe or the list's scroll, as P50 ranks them, in the mode too. This file adds no rule. The check goes into the bin's child and travels with the row |
| a control in a row that has an `EbbLongPress` | the control's long press wins on the control, the mode is entered elsewhere on the row (P50, C15) |
| a button or a switch inside a row | outside the mode it works. In the mode a tap on it toggles the row, because the gesture's click claims at the release (HIG `:26`) |
| the scroll view | a drag that did not rest scrolls (C19). S7 sets its adjustment and nothing else of it |
| `AdwNavigationView` | the list sees Escape and the Back key first. The recipe in "API" binds the page's `can-pop` |

## Variants

| Variant | What changes | Reason |
|---|---|---|
| Dark | nothing of the block's. Every colour is a stock variable or a share of `currentColor` | |
| High contrast | the row gets nothing beyond its tint: no rule adds to a selected list row under `prefers-contrast: more`. The check carries the cue. Unchecked it is a ring in the border colour, checked a filled disc with a mark (`_checks.scss:29-31`, `:52-56`) | the selected row's cue must not rest on the accent alone, and with the check it does not: ring against disc is a difference of shape. That is why a row in the mode always shows its check |
| RTL | the check is at the right, which is the start. The revealer slides the other way, stock (`gtkrevealer.c:122-138`). The stylesheet's rules are written in pairs. *Measured:* the positions mirror exactly | |
| Large text, 200 % | the check stays 34 × 34 px and the gap 12 px. The rows grow with their text: a three-line row from 75 to 128 px, an `AdwActionRow` with a subtitle from 50 to 81 px inside its padding, a plain row from 38 to 40 px. The check stays centred | *measured.* The check is drawn in px, and the hand's target is the row |
| Large text, S7 | the strip stays 30 px and the speed the same | a distance for the finger does not depend on the font |
| Narrow and wide | nothing of the block's. The app may put the actions into the header bar on a wide window | |
| Reduced motion | the checks and the action bar jump. Colours, marks and the title's crossfade stay | see "Motion" |
| Animations off | everything jumps except S7 | |

The gate renders `selected` in every variant with `dev/variants.sh all`.

## Accessibility

| Decision | Value | Reason |
|---|---|---|
| The gesture | no role. It is an object and not a widget | |
| Role of the check | `PrielSelectionCheck` is `GTK_ACCESSIBLE_ROLE_PRESENTATION`. Neither it nor the check button below it is presented (`gtkaccessible.c:1413-1432`, `a11y/gtkatspicontext.c:677-688`) | it repeats the row's `selected` state. A check box that takes no input would be a control that does nothing |
| The selected state of a row | stock, and nothing is written by Priel. In the mode every row of either list says `selected` TRUE or FALSE (`gtklistitembase.c:104`, `gtklistbox.c:1677-1679`) | the selection is the list's real one |
| Outside the mode | a row of a `GtkListBox` has no `selected` state (`gtklistbox.c:3617-3623`). A row of a `GtkListView` says `selected` FALSE | stock for each list. The second is finding 3 |
| `multi-selectable` on the list | stock. A `GtkListBox` has it exactly while the mode is on (`gtklistbox.c:1218-1220`). A `GtkListView` has it whenever its model is a `GtkMultiSelection` (`gtklistview.c:1102`), so in the mode and out of it | finding 3 |
| The mode opens | one announcement that names the mode and the count, the first string below. Through `priel_announce ()` on the list at `GTK_ACCESSIBLE_ANNOUNCEMENT_PRIORITY_MEDIUM` | medium is polite, and it is what `src/priel-swipe-bin.c:340` and `src/priel-refresh-view.c:223` use. The checks and the changed header bar are seen and not spoken |
| The count changes in the mode | the second string, same accessible, same priority. At most once per turn of the main loop, from an idle, with the count as it then is. During an extending drag not before the finger lifts | a range and Ctrl+A change many rows and are one change to the person. The header bar's title shows the count and is not spoken by itself |
| A single row | not announced by Priel. The row has the focus, and its own `selected` state changes | stock speaks the state of the focused row. The count follows as above |
| The mode ends | the third string, same accessible, same priority. No count | the rows lose their state without a key on any of them |
| Who caused it | makes no difference. A change of `active` or of the count by the app's own call is announced like one by a touch | the header-bar buttons are the app's call and the person's doing. The gesture cannot tell them from other calls |
| Not announced | a change of the selection that leaves the count as it was. A cancel. A long press that was not claimed | nothing changed that the count does not say |
| By keyboard, in full | enter with Ctrl+Space on a row, extend with Shift and a movement key, all with Ctrl+A, none with Ctrl+Shift+A, toggle with Space, leave with Escape. Every key is in "Pointer and keyboard" | a gesture with no key is a defect. All of them were *measured* on both lists |
| By pointer | Ctrl+click and Shift+click, and the app's header-bar button | |
| Accessible actions | none of Priel's, because the gesture is no widget. The list view's `list.select-all` and `list.unselect-all` are exported by GTK as stock | |
| Focus | follows the hand, see "Driving the two lists". Entering and leaving do not move it. Neither the check nor its revealer takes the focus or is a tab stop | |
| Touch targets | the row. The check is none, at any size | HIG `:26` |
| Reduced motion, animations off | the two columns of the motion table | |
| High contrast, RTL, large text | see "Variants" | |

Strings, gettext domain `priel`. The first two are plural strings.

| msgid | German | Translator comment |
|---|---|---|
| Selection mode, %u item selected · plural: Selection mode, %u items selected | Auswahlmodus, %u Element ausgewählt · Auswahlmodus, %u Elemente ausgewählt | Read by screen readers when a list enters selection mode. %u is the number of selected items and can be 0 |
| %u item selected · plural: %u items selected | %u Element ausgewählt · %u Elemente ausgewählt | Read by screen readers when the number of selected items changes while a list is in selection mode. %u can be 0 |
| Selection mode ended | Auswahlmodus beendet | Read by screen readers when a list leaves selection mode |

The library has no other string. "Select", "Cancel", "Select All" and the title with the count
are in the app's header bar, so they are the app's strings and in the app's catalogue.

P54's a11y tests assert: the `selected` state of each row in `selected`, `range` and `all` on both
lists, and its absence on a `GtkListBox` outside the mode. That the check is not presented. The
text and priority of the announcement for S1, for S2 with no row and with all rows, for a toggle,
for a range of three rows as one announcement after the lift, and for S8. The absence of one for
a cancelled press. And the whole keyboard path on both lists: enter, toggle, extend, all, none,
leave.

## Where it may appear

The API cannot check any of this, so the class description says it.

- **Use it** on a list whose items have at least three actions that are worth doing to several
  items at once, in an app where that is common (HIG `:15-17`). Messages, files, contacts.
- **Do not use it** for one or two actions. A `PrielSwipeBin` row or a menu does those.
- **Not on a list whose rows are controls:** a boxed list of switch rows, entry rows or rows with
  buttons. In the mode a tap anywhere on a row toggles it and the control inside does not act.
- **Not on a navigation list** that keeps one row selected to show where the person is. That
  list needs `single`, and this one is `none` outside the mode.
- **Only a `GtkListView` or a `GtkListBox`.** A `GtkGridView`, a `GtkColumnView` and a
  `GtkFlowBox` are refused. A grid's drag has two directions and its check lies over the item,
  and neither is specified here. See "Follow-ups for other phases".
- **Every row gets a check, or none does.** A row without one is selected by colour alone, which
  high contrast does not allow.
- **The app owes the pointer and the keyboard a visible way in:** a header-bar button, and for
  rows inside a `PrielContextBin` a "Select" item in the row's menu, because there the long press
  opens the menu (P50, C16).
- **The app owes the way out and the count:** Cancel and the number of selected items in the
  header bar, and the actions in a bar at the bottom (HIG `:27-28`). Actions that need a row are
  disabled while `n-selected` is 0.
- **Put the list into a scroll view.** Without one the drag selects only what is on screen.

## API

Two public classes. Both are final and buildable, and no version macro is added before decision
0001. GTK's types are named in the headers.

`PrielSelectionGesture`, a `GObject`. It is not a `GtkEventController`, because that class cannot
be derived outside GTK (`gtkeventcontrollerprivate.h:90`). It adds stock controllers to the list
and takes them away again.

| Member | Type | Default | Meaning |
|---|---|---|---|
| property **list** | `GtkWidget`, nullable | none | the `GtkListView` or `GtkListBox` the gesture works on. Any other widget is refused with a warning, and so is a list that already has a gesture. The property then stays as it was |
| property **active** | `gboolean` | FALSE | whether the list is in selection mode. TRUE enters with the selection as it is (S2). FALSE leaves and unselects every row (S8). It stays FALSE without a list and on a list that cannot select more than one item |
| property **n-selected** | `guint`, read-only | 0 | the number of selected items of the list. 0 while `active` is FALSE |
| property **key-capture-widget** | `GtkWidget`, nullable | none | a widget of the app's around the list and its bars. While the mode is on, an Escape or a Back key that arrives there unhandled leaves the mode. Named as `GtkSearchBar:key-capture-widget` (`gtksearchbar.c:359-364`) |

```c
#define PRIEL_TYPE_SELECTION_GESTURE (priel_selection_gesture_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielSelectionGesture, priel_selection_gesture, PRIEL, SELECTION_GESTURE, GObject)

PRIEL_API PrielSelectionGesture *priel_selection_gesture_new                    (void);
PRIEL_API GtkWidget             *priel_selection_gesture_get_list               (PrielSelectionGesture *self);
PRIEL_API void                   priel_selection_gesture_set_list               (PrielSelectionGesture *self, GtkWidget *list);
PRIEL_API gboolean               priel_selection_gesture_get_active             (PrielSelectionGesture *self);
PRIEL_API void                   priel_selection_gesture_set_active             (PrielSelectionGesture *self, gboolean active);
PRIEL_API guint                  priel_selection_gesture_get_n_selected         (PrielSelectionGesture *self);
PRIEL_API GtkWidget             *priel_selection_gesture_get_key_capture_widget (PrielSelectionGesture *self);
PRIEL_API void                   priel_selection_gesture_set_key_capture_widget (PrielSelectionGesture *self, GtkWidget *widget);
```

`PrielSelectionCheck`, a `GtkWidget`, CSS name `selection-check`. It has no property and takes no
child. It centres its check vertically by itself.

```c
#define PRIEL_TYPE_SELECTION_CHECK (priel_selection_check_get_type ())

PRIEL_API
G_DECLARE_FINAL_TYPE (PrielSelectionCheck, priel_selection_check, PRIEL, SELECTION_CHECK, GtkWidget)

PRIEL_API GtkWidget *priel_selection_check_new (void);
```

In a `.ui` file, a row the app builds and the gesture beside the list:

```xml
<object class="GtkListBox" id="list">
  <property name="selection-mode">none</property>
  <style><class name="rich-list"/></style>
  <child>
    <object class="GtkListBoxRow">
      <property name="child">
        <object class="GtkGrid">
          <child>
            <object class="PrielSelectionCheck">
              <layout><property name="column">0</property></layout>
            </object>
          </child>
          <child>
            <object class="GtkBox">
              <property name="spacing">12</property>
              <property name="hexpand">true</property>
              <layout><property name="column">1</property></layout>
              <!-- the row's content -->
            </object>
          </child>
        </object>
      </property>
    </object>
  </child>
</object>
<object class="PrielSelectionGesture" id="selection">
  <property name="list">list</property>
  <property name="key-capture-widget">toolbar_view</property>
</object>
```

In an `AdwActionRow` the check is the last `<child type="prefix">`.

The recipe for the app's bars, as the class description gives it. Every line is a property
binding to the gesture or one call:

| The app's widget | Bound to | Meaning |
|---|---|---|
| the Select button of the header bar | `visible` to `active`, inverted. Clicked: `active` TRUE | the visible way in |
| the Cancel button | `visible` to `active`. Clicked: `active` FALSE | the way out |
| the title's `GtkStack` | its visible child follows `active`. The second child shows `n-selected` in a plural string of the app's | "The transition into the mode" |
| the `GtkActionBar` | `revealed` to `active`. Its actions are enabled while `n-selected` is not 0 | |
| the `AdwNavigationPage` | `can-pop` to `active`, inverted | in the mode the back button, the back swipe and the back shortcuts are off (`adw-navigation-view.c:666-676`), and Cancel stands where the back button stood |
| the page's `AdwToolbarView` | it is the gesture's `key-capture-widget` | with `can-pop` FALSE the view stops Escape and the Back key without doing anything (`adw-navigation-view.c:1150-1152`). The toolbar view is below the view, so the gesture hears them first and leaves the mode |

What the table does not say:

- **The lifetime.** While it is attached the list holds a reference to the gesture, as a widget
  holds its controllers (`gtkwidget.c:12035`), and the gesture holds a weak pointer to the list.
  So a gesture that a `.ui` file creates lives as long as its list, and the app keeps no
  reference it does not want.
- **No model and no list of items.** Who is selected is read where the app read it before:
  `gtk_selection_model_get_selection` on its model, or `gtk_list_box_get_selected_rows`.
- **No signal.** The mode is `notify::active`, the count `notify::n-selected`, and a change of
  the selection the list's own `selection-changed` or `selected-rows-changed`. In every change
  the gesture makes, both properties have their final value before either notifies.
- **No action.** The gesture is no widget and installs none. An app that wants one makes a
  `GPropertyAction` on `active`.
- **Select all and none** are the list's: `gtk_selection_model_select_all` or
  `gtk_list_box_select_all`, and their counterparts. On a `GtkListView` outside the mode the
  first also enters, by the rule in "Entering". On a `GtkListBox` it does nothing outside the
  mode (`gtklistbox.c:963`), so the app sets `active` first.
- **What the gesture does to the list.** It adds four controllers: the long press, the drag
  grouped with it, a click in the capture phase and a key controller in the capture phase. On a
  `GtkListView` it disables `list.select-item` for as long as it is attached. On a `GtkListBox` it
  sets `selection-mode`, connects to `move-cursor`, and sets `selectable` on one row for one idle
  in the focus guard. Setting `list` to NULL or to another list undoes all of it.
- **What the app may do to the list at any time:** everything. It may change the model, the
  selection and, on a `GtkListBox`, the `selection-mode`. `multiple` is the mode on and `none`
  the mode off, whoever set it. In `single` and `browse` the gesture does nothing and `active` is
  FALSE, as on a list view whose model selects one item.
- **`active` set to FALSE during the extending drag** ends the drag. The touch stays claimed
  until it lifts and does nothing more.
- **`list` changed, or the list made insensitive or unmapped, during a touch** cancels the
  gesture's controllers by GTK's own rules. The rows changed so far stay changed.
- **`key-capture-widget`** gets one key controller in the bubble phase, so a popover or a search
  entry inside it that handles Escape keeps it. It acts only while the mode is on. The widget is
  held by a weak pointer.
- **No switch for the long press.** A list that should not enter by touch has no gesture.
- **No `Ebb*` type, no distance and no time is public.**

The seam. `src/priel-selection-gesture-private.h` drives the gesture without a touch: a long press
that fires on a given row at a given time, a move of that touch to a row or to a height in the
list's coordinates at a given time, one frame of S7, a lift and a cancel. It reports the anchor,
the row reached last, whether a touch is owned, whether S7's tick runs and how far its last frame
went, and the count of haptic events by kind, as `haptic_count` in `src/priel-swipe-bin.c:226`.
`src/priel-selection-check-private.h` hands out the check's revealer and check button. A reftest
sets `GTK_STATE_FLAG_ACTIVE` on a row itself for `pressed` and `entered`. Tests read the
announcements through the hook of `priel_announce ()`. How a test file reaches the seam is P54's
code.

## Retirement

A9 asks libadwaita for this block. Part of it may come from GTK, because the lists are GTK's.

**What Priel deletes.** `src/priel-selection-gesture.{c,h}`, `src/priel-selection-check.{c,h}`,
their two private headers, `src/stylesheet/selection-mode.css` and its line in
`src/priel.gresource.xml`, the three strings, the three test files,
`tests/reftests/selection-mode/`, `demo/prototypes/selection-demo.c` and this spec. Nothing in
`behaviour/` goes, because the block uses only the haptics client from there. The preset is not
touched.

**What an app changes.** It replaces the `PrielSelectionGesture` object by stock's and the
`PrielSelectionCheck` in each row by stock's check, and renames the two properties its bars are
bound to. Nothing else. Its model was its own `GtkSelectionModel` or its own list box all along,
so every handler on the selection, every action that reads it, the header bar, the action bar
and the rows stay as they are. That is a change of type names and no change of model handling.

**Alias or deprecation cycle.** A type alias cannot carry an app across. A `.ui` file names the
class, a `GType` is registered under one name, and stock's properties will not be called `active`
and `n-selected` by luck. A deprecation cycle does it, for one release:

1. Built against the stock that has the mode, `PrielSelectionGesture` keeps its four properties
   and adds no controller. It forwards `active` to stock's mode and reads `n-selected` from the
   list as before. `PrielSelectionCheck` stays as it is where stock draws no check, and is an
   empty widget of no width where stock draws one.
2. Both classes and their functions are marked deprecated in that release, with the paragraph
   above as the replacement. Priel has no deprecation macro today (`src/priel-macros.h` holds
   `PRIEL_API` only). The first block that retires adds one.
3. The release after removes them.

An app therefore compiles and runs unchanged on the day stock ships it.

**If stock ships less.**

| Stock ships | Priel keeps | An app changes |
|---|---|---|
| a mode on `GtkListView`: a property that stops a click from selecting | both classes. The gesture gives up its boolean and the handling of `list.select-item`, and finding 7 is gone | nothing |
| a `GtkListBox` that keeps a multiple selection when the focus comes in | both classes. The focus guard and finding 2 are gone | nothing |
| the long press and the extending drag inside the lists, and no check | the check. The gesture goes through the cycle above | the gesture object goes, and the bindings name the list's property |
| a row with a selection check of its own, such as a property on `AdwActionRow`, and no gesture | the gesture, and the check for rows the app builds | its action rows lose their `PrielSelectionCheck` prefix |

What in this API keeps the answer that small, and must stay so in P54: the gesture owns no model,
no item and no list of selected items. On a `GtkListBox` the mode is the stock property and not a
copy of it. The check is the stock `.selection-mode` button and draws nothing. The gesture never
touches a header bar. And the two properties an app binds to are one boolean and one number.

The four VibeOS apps do not get there by a rename. `apps/contacts/src/ct-list.c:882` and
`apps/files/src/fm-list.c` keep their own record of who is selected. Moving them onto this block
means giving that record up for the list's selection, once, and that is the rewrite retirement
then does not ask for again.

## Follow-ups for other phases

These are outside this file and are in the P53 report:

- **P54, the files.** There are two types: `src/priel-selection-check.{c,h}` and
  `src/priel-selection-check-private.h` beside the gesture's three. P54's gate greps
  `src/priel-selection-gesture.h` for `Ebb`. The grep takes `src/priel-selection-check.h` as well.
  Its grep for literals in `src/priel-selection-*.c` already covers both.
- **P54, the stylesheet.** `src/stylesheet/selection-mode.css` as in "CSS nodes and stylesheet",
  listed in `src/priel.gresource.xml`. Its lengths are in the CSS file, so no `px` reaches C. The
  strip of S7, its divisor and the 100 ms of "Haptics" are named constants with the source line
  beside them, as `SCROLL_EDGE_SIZE` is in GTK. The gate's grep for `[0-9]+px` and `500` passes
  with them.
- **P54, the reftests.** The test files `tests/reftests/selection-mode/<state>.ui` sit beside the
  references and get a `selection_mode_dir` in `tests/meson.build`, wired as the swipe bin's are
  (`tests/meson.build:289-303`), per state, `ltr` and `rtl`, at 360 × 320. A change to a
  reference is a change to `gen-ref.py`. The test program puts the block into each state as
  "States" says how to reach it, and sets the row's `:active` flag for `pressed` and `entered`.
- **P54, the strings.** `src/priel-selection-gesture.c` goes into `po/POTFILES.in` and the three
  strings into `po/de.po`. Two of them are the first plural strings under `src/`, so the file
  adds `g_dngettext ("priel", …)` beside the `_()` of `src/priel-refresh-view.c:19`.
- **P54, haptics.** Its rule "at most one per threshold crossing per touch" holds. The 100 ms
  rule of "Haptics" is what a test counts: a drag that reaches three rows inside 100 ms gives one
  `selection`, and V40 gives one per row.
- **P54, the vectors.** V39 to V42, and three display tests this file adds: the extending drag
  held in the bottom strip scrolls the list and selects the rows that come in (S7), a second
  finger's tap during the drag changes nothing, and a tap on a button inside a row in the mode
  toggles the row and does not press the button.
- **P54, the keyboard on both lists.** The a11y gate's path runs once on a `GtkListView` and once
  on a `GtkListBox`, with the Tab into the list of finding 2 on the second.
- **P54, the demo prototype.** One page with a `GtkListView` and one with a boxed list of
  `AdwActionRow`, each with the recipe of "API", so the self-test covers both columns of "Driving
  the two lists".
- **P54, the report for A9.** What stock would have to offer is the table "If stock ships less".
  The extending drag could live inside `GtkListView`: `gtklistbase.c` already has the range, the
  anchor and the edge scroll for its rubberband, and lacks only a touch that starts them.
- **P50.** § 8 says `selection` "once per row" (`touch-arbitration.md:374`). With "Haptics" it
  reads "at most once per row, and not within 100 ms of the touch's last haptic". V40 is not
  changed. Pascal signs that wording with this file, see decision 9.
- **P61.** Nothing. A control with an `EbbLongPress` inside a selection row is C15 as written.
- **P64, P65.** Preset 8 of `demo.md` needs a list with a selection, which the message list does
  not have today (`demo.md:189`, `GtkNoSelection`). It can take the four rows of the references.
- **P66, on the device.** The 100 ms between ticks on a fast drag, the speed of S7 under a
  finger, the pressed row turning to the selected colour under the finger at the long press, and
  the checks sliding in while the finger is still down.
- **A grid.** `GtkGridView` and `GtkFlowBox` are refused. The files app has a grid. A check over
  an item and a drag in two directions are a spec of their own, when an app needs it.
- **The brief of P53.** Point 5 says "after the mode is open, a drag over rows extends". By C19 a
  drag that did not rest scrolls, in the mode too, and only the touch that made the long press
  extends. Point 4 names "`AdwHeaderBar`'s own swap", and `adw-header-bar.c` has no transition.
  The brief sends the reader to `swipe-bin.md` for a row that both swipes and selects, and that
  file says nothing about it. P50 does. The gate renders at `tests/render`'s default of
  320 × 120, and the references are measured at 360 × 320. The deliverables say
  `<state>.ref.ui (+ .css)`, and the file beside it is `<state>.ref.css`.
- **Concept §8.2, row 2, and the A9 row.** Both say "the header bar swaps". The block swaps
  nothing: the app's bars follow two properties. The A9 row says the drag has to be arbitrated
  against scrolling by the list's own tracker. By P50 it needs no arbitration, because the touch
  is owned from the long press on.

## Findings

1. The block is two types and neither is a list. The gesture is a plain object that adds stock
   controllers, because a controller cannot be derived outside GTK. The check is a widget,
   because that object cannot draw into a row ("What the block is", "API").
2. On a `GtkListBox` in the mode the gesture takes `selectable` from a row for one idle when the
   focus comes into the list, and emits `move-cursor` again with `modify`. Both undo a stock rule,
   that the focus selects ("Driving the two lists").
3. Outside the mode a `GtkListView` tells assistive technology that it is `multi-selectable` and
   that each row is not selected. A `GtkListBox` says neither. Both are stock, and the gesture
   writes no accessible state ("Accessibility").
4. No check appears on hover outside the mode, and a secondary click does not select, against
   the HIG's `:23`. A secondary click opens the row's menu ("Entering").
5. Unselecting the last row does not leave the mode, against one direction of the HIG's `:24`
   ("Leaving").
6. S7 moves by pixels per frame, as stock does. At its top it is 600 px a second on a 60 Hz
   display and 900 on a 90 Hz one ("Motion").
7. On a `GtkListView` the gesture disables the list's own `list.select-item` while it is
   attached and enables it only inside its own calls. An app that activates that action itself
   gets nothing ("Driving the two lists").
8. A fast drag gives fewer ticks than rows: at most one `selection` in 100 ms. P50 says "once
   per row" ("Haptics").
9. Two lengths of the stylesheet are SCSS values in libadwaita and not CSS variables: 12 px and
   6 px. The stylesheet repeats them and the reftests watch them. No colour, radius, opacity or
   duration is new ("CSS nodes and stylesheet").
10. The rules for an `AdwActionRow` name libadwaita's nodes `box.header` and `.prefixes`. If
    libadwaita changes them, a closed check costs 12 px again, and `boxed-rest` fails ("CSS nodes
    and stylesheet").
11. In the mode nothing inside a row acts. A tap toggles, Return toggles, and a button in the
    row is not pressed ("Pointer and keyboard", "Meeting the others").
12. A row with a check is at least 34 px high inside its padding, in the mode and out of it. A
    plain row of one label is higher with a check than without ("The check button").
13. Only the touch that made the long press extends the selection. A drag that starts in the
    mode without a rest scrolls, with C19 and against the wording of the brief's point 5 ("The
    extending drag").
14. The header bar is the app's. The block gives two properties and a recipe, and the brief's
    "`AdwHeaderBar`'s own swap" does not exist ("The transition into the mode").
15. Outside the mode plain Space enters on a `GtkListView` and activates on a `GtkListBox`,
    because stock binds it differently. Ctrl+Space enters on both ("Pointer and keyboard").
16. From the long press until the lift the pressed row shows the stock selected and pressed
    colour, 39 % of the accent, and no rule of Priel's changes that ("Entering").
17. With `can-pop` FALSE an `AdwNavigationView` swallows Escape. That is why the gesture has
    `key-capture-widget` ("API").

## Decisions for sign-off

1. **An object on the app's list and a check in each row.** `PrielSelectionGesture` and
   `PrielSelectionCheck`. No wrapper, no model of Priel's, no header bar of Priel's. Finding 1 is
   the price.
2. **The selection stays the list's.** On a `GtkListBox` the mode is the stock `selection-mode`.
   On a `GtkListView` it is one boolean and a disabled `list.select-item`. Findings 2 and 7 are
   the price.
3. **Entering** by a long press at `gtk-long-press-time`, by the app's button with no row
   selected, by Ctrl+click, Shift+click, Ctrl+Space, Shift with a movement key and Ctrl+A. On a
   `GtkListView` any selection that becomes non-empty enters.
4. **Unselecting the last row does not leave.** Escape, the Back key and the app's Cancel do.
   Recommended, because the alternative swaps the header bar under a finger that is still
   choosing. The alternative is the HIG's sentence taken both ways.
5. **No check on hover.** Recommended for a library that starts from the phone. The alternative
   is a second, overlaid check for pointers, which is a new layout.
6. **The check** is the stock `.selection-mode` button at the start of the row, 34 px with a
   12 px gap, on a stock revealer that slides over 250 ms. A closed check costs no width, and a
   row with a check keeps its height when the mode opens.
7. **The header bar is the app's,** with the recipe of "API": a crossfading title, Cancel, an
   action bar, and `can-pop` bound to the mode.
8. **The drag selects a range,** from the anchor to the row under the finger. It never gives a
   row back and it takes the anchor's state, so a long press that unselected drags an unselect.
   At the edge the list scrolls at up to 10 px a frame inside a 30 px strip.
9. **Haptics:** `long-press` on entering and on a long press in the mode, `selection` when the
   drag changes rows, and never two haptics of one touch within 100 ms. This changes the wording
   of P50's § 8 from "once per row" to "at most once per row". Recommended. The alternative with
   no change to P50 is a tick for every row, which buzzes on plain rows.
10. **In the mode nothing in a row acts.** A tap, a click, Space and Return toggle the row.
11. **Announcements:** three strings at medium priority, when the mode opens, when the count has
    changed and when the mode ends. Single rows are spoken by their own stock state.
12. **The API:** `list`, `active`, `n-selected` and `key-capture-widget` on the gesture, nothing
    on the check. No signal, no action, no list of items.
13. **Only `GtkListView` and `GtkListBox`.** A grid is a later spec.
14. **Retirement by a deprecation cycle of one release,** in which the gesture forwards to
    stock. An app then renames two types and two properties and changes nothing in its model.

The device review of P66 checks 8 and 9 by feel on the 6T, and the look of decision 6 under a
finger that is still down. A change of the 100 ms or of the 10 px a frame is one constant each.

Signed off: 2026-11-28 Pascal, in chat: "P51 und P53 unterschrieben, alles wie empfohlen" (decisions 1 to 14 as recommended)
