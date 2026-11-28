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
