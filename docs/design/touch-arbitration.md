# Touch arbitration, specified

Which gesture gets a touch when more than one wants it. Written 2026-11-27 by `paid-opus` with
Fable (plan phase P50), against Priel at `5338ce8` with P33 on main, GTK 4.24.1 and libadwaita
1.10.0. This file fixes no look, no value and no API. Every distance and time in it belongs to a
setting or to a widget's own spec, and is cited from there.

Line numbers in `gtk*.c` are those of the reference checkout `scroll-view.md` cites. Line numbers
in `src/` and `behaviour/` are Priel's at `5338ce8`.

## The rule

**One touch has one owner. The owner is the first gesture that claims the touch, and it keeps the
touch until the finger lifts or the system cancels it. A gesture claims only what it can act on,
and it decides once.**

This is the rule of `scroll-view.md` § "Meeting the others" ("a touch belongs to the first gesture
that claims it, ancestors decide before descendants on the same event, and each gesture decides by
direction at its own threshold"), with two halves written out that its table did not need. A
gesture that has nothing to do in a direction stays out of it, so the touch reaches the next one.
A gesture that has decided never decides again, so content that follows a finger never changes
hands under it.

Three things can make a gesture the first one. They arrive in this order.

1. **Place, at touch-down.** The system takes its edge strip before the app sees the touch. Inside
   the app, a touch that lands on content in motion belongs to what moves it.
2. **Distance.** The scrolling family decides at the drag threshold, the tracker family at the
   larger tracker threshold. A drag passes the smaller one first, so scrolling is asked before
   swiping.
3. **Time.** A finger that has stayed inside the drag threshold for the long-press time belongs to
   the long-press family.

A touch that nobody claimed is a tap when it lifts.

**Kind ranks, depth only breaks ties.** The family a gesture belongs to sets when it is asked.
Inside a family, GTK's own delivery order decides. The scrolling family listens in the capture
phase, so the outer one is asked first. The tracker family and the long-press family listen in the
bubble phase, so the inner one is asked first. Neither order is Priel's choice, and no Priel
gesture works against it.

Four things follow, and the rest of this file applies them.

- **No claim is revised.** A finger that turns after the claim stays with the owner.
- **A loser shows nothing.** A gesture that never claimed has moved nothing, so there is nothing
  to take back.
- **A cancelled owner shows the way back.** Content it moved returns on the owner's own cancel
  motion and commits nothing.
- **Only the owner fires a haptic.**

## Terms

| Term | Meaning | Owned by |
|---|---|---|
| Touch | one finger from touch-down to its lift or cancel, one `GdkEventSequence` | GTK |
| Claim | `GTK_EVENT_SEQUENCE_CLAIMED`. GTK then cancels the touch for every descendant in the pick stack and denies or cancels it for every ancestor (`gtkwidget.c:12020-12032`, `:2360`, `:2382`, `:2405-2432`) | GTK |
| Step out | `GTK_EVENT_SEQUENCE_DENIED`. The gesture is done with this touch and the others go on | GTK |
| Owner | the gesture whose claim stands | this file |
| Pick stack | the widget under the finger at touch-down and its ancestors | GTK |
| Can act | the gesture has something to do in that direction for this touch. It answers at touch-down and the answer holds for the touch | each widget's spec |
| Drag threshold | `GtkSettings:gtk-dnd-drag-threshold` | `adwaita-vocabulary.md:193` |
| Tracker threshold | the swipe tracker's drag threshold, twice the drag threshold by default | `adwaita-vocabulary.md` § "Swipe tracker", Ebb's preset |
| Long-press time | `GtkSettings:gtk-long-press-time` | `context-bin.md` § "Input" |
| Scrolling family | gestures in the capture phase that decide at the drag threshold. `PrielScrollView`, `GtkScrolledWindow`, `PrielRefreshView` | `scroll-view.md`, `refresh-view.md` |
| Tracker family | swipe trackers in the bubble phase that decide at the tracker threshold. `PrielSwipeBin`, `PrielViewPager`, `PrielMediaViewer`, `PrielSidebarGesture`, `AdwNavigationView` | `swipe-bin.md`, `behaviour/ebb-swipe-tracker.c:133-141`, `:371-372` |
| Long-press family | `EbbLongPress`, `PrielContextBin`, `PrielSelectionGesture` | `context-bin.md`, P53, P61 |
| Start side, end side | left and right in a left-to-right layout, mirrored in a right-to-left one. Every rule here is written in these terms and holds mirrored | `swipe-bin.md` |
| System strip | the compositor's edge strip on VibeOS | decision 0001, "The system back gesture" |
| The four rules | rule 1 automatic, rule 1 explicit, rule 2 and rule 3 of decision 0001 | `docs/decisions/0001-back-swipe-vs-row-swipe.md` |

## The claimants

One row per touch that two or more gestures can want. "0001" in the last column points at the row
of "The 0001 clause" that says what the row becomes under the other rules. A row without it reads
the same under all four.

| # | The finger | Claims | When | Gives up | The loser's other path |
|---|---|---|---|---|---|
| C1 | swipes across, starting in the system strip (VibeOS, portrait, shade closed) | the compositor | at its own slop, before any app threshold | every gesture of the app. The app receives `wl_touch.cancel` | the row's menu, the sidebar's button, the pager's switcher. Back itself has the Back button, Alt+Left and Escape |
| C2 | rests in the system strip for the compositor's rest time, then moves | whoever the rows below name. The compositor hands the touch to the app | as below | the compositor | none needed |
| C3 | lands on a list that is still moving: a fling, a bounce, a spring back | `PrielScrollView` | at touch-down (`src/priel-scroll-view.c:784-787`) | the refresh view, the row's swipe, every long press, the row's click. The touch stops the list and does nothing else | a second tap. On stock `GtkScrolledWindow` see finding 2 |
| C4 | lands on a scrollbar | the scrollbar | at touch-down. The scroll view steps out (`src/priel-scroll-view.c:754-757`, stock `gtkscrolledwindow.c:939-957`) | every gesture of the list | keys, the wheel |
| C5 | pulls down at the top of a list inside an eligible `PrielRefreshView` | `PrielRefreshView` | drag threshold, at least as much down as sideways (`src/priel-refresh-view.c:622-640`) | the scroll view (its drag is cancelled), the row's click and long press | the app's refresh action, which `refresh-view.md` § "Accessibility" requires |
| C6 | drags along an axis that scrolls, anywhere else | the scroll view, the outer one first when two scroll the same axis | drag threshold on the larger axis (`src/priel-scroll-view.c:816-830`) | the refresh view (stepped out), every tracker, every long press, the row's click | arrow keys, Page Up and Down, Home and End, the scrollbar, the wheel |
| C7 | drags sideways on a strip that scrolls sideways inside a vertical list or a pager page | the inner scroll view. The outer one steps out on the same event | drag threshold | the row's swipe, the pager, the back swipe. A scroll view asks whether the axis has range, never whether there is distance left (`axis_may_scroll`, `src/priel-scroll-view.c:231`) | the pager's switcher and keys |
| C8 | swipes a row towards a side that has an enabled action | `PrielSwipeBin` | tracker threshold, at least as much sideways as up or down | the pager, the sidebar gesture, the back swipe, the row's click and long press. The scroll view stepped out at the drag threshold (`src/priel-scroll-view.c:821-825`) | the row's menu (`menu-model`), `swipe.start` and `swipe.end`, the app's shortcut |
| C9 | swipes a row of a pushed page towards the end, the direction that pops | `AdwNavigationView`'s back swipe | tracker threshold | the row's start action, which does not open for this touch (`back_swipe_claims`, `src/priel-swipe-bin.c:355-364`). 0001 row R1 | the row's menu for the start action. Back has the Back button, Alt+Left, the Back key |
| C10 | swipes sideways on a pager page, on a row with no action that way or off any row | `PrielViewPager` | tracker threshold | the back swipe and the sidebar gesture, for as long as the pager has a page that way | the pager's switcher and keys, which P51 point 10 guarantees |
| C11 | swipes towards the end on the pager's first page | the back swipe on a pushed page, the sidebar gesture from its strip on a root page, else nobody | tracker threshold | the pager, which has no page that way and steps out | as C9 and C12 |
| C12 | swipes in from the start edge, sidebar collapsed and closed, root page | `PrielSidebarGesture` | tracker threshold, the touch started inside the gesture's swipe area | a row's start action, which does not open for a touch that starts there. 0001 row R2 | the sidebar's toggle button and the app's key for it. The row's menu for the start action |
| C13 | swipes in from the start edge, same tree, pushed page | the back swipe. It is the deeper tracker | tracker threshold | the sidebar gesture, the row's start action (0001 row R1) | the sidebar's toggle button |
| C14 | drags the open sidebar back towards its edge, or taps the dimmed content | the sidebar gesture, or `AdwOverlaySplitView`'s own click | tracker threshold, or the release | everything under the dim layer | Escape, the toggle button |
| C15 | rests on a control that has an `EbbLongPress` | `EbbLongPress` | long-press time | the context bin and the selection gesture above it, the control's own click | the second action as a menu item or a key, which the app owes |
| C16 | rests on a row inside a `PrielContextBin` | `PrielContextBin` | long-press time | the selection gesture above it, the row's click (the release activates nothing, `context-bin.md` § "Input"), the scroll view | secondary click, the Menu key, Shift+F10, `menu.popup`. Selection mode has its header-bar button and a "Select" item in this menu |
| C17 | rests on a row of a selection list with no context bin in between | `PrielSelectionGesture` | long-press time | the row's click, the scroll view | the header-bar button, Ctrl+click, Shift+click and the keys P53 names |
| C18 | rests until C17 claims, then drags without lifting | `PrielSelectionGesture`, the extending drag | it already owns the touch | nobody is left. The scroll view stepped out when the long press fired (`src/priel-scroll-view.c:926-933`, stock `gtkscrolledwindow.c:1058-1063`), and the trackers were denied by the claim | a tap on each row, Shift+click, Shift+arrow |
| C19 | drags in a list that is in selection mode, without resting first | the scroll view, as C6 | drag threshold | the selection gesture | as C6 |
| C20 | touches selectable text under an `EbbTextGuard` | whoever the rows above name for that drag, rest or tap. The guard never claims | as above | the label's own selection | on touch, "Select all" and "Copy" in the menu. A mouse drag, Shift+arrow, Ctrl+A and Ctrl+C work as before |
| C21 | touches a pinned header | for a drag, the scroll view or the refresh view as C5 and C6. For a tap, the header's own control or nobody | as above | the row hidden under the header, which is never picked | none lost |
| C22 | swipes sideways in `PrielMediaViewer`, picture at fit size | the viewer's paging | tracker threshold, more sideways than down | the viewer's dismiss | the dismiss has the close button, Escape and Back |
| C23 | drags down in the viewer, picture at fit size | the viewer's dismiss | tracker threshold, at least as much down as sideways | the viewer's paging | previous and next buttons, arrow keys |
| C24 | drags in the viewer, picture zoomed in | the viewer's pan, which is scrolling | drag threshold | paging and dismiss | the buttons and keys of C22 and C23, a double tap to zoom out |
| C25 | puts two fingers on the picture before either has claimed | the viewer's pinch | when the second finger lands | paging, dismiss, pan | a double tap, and a zoom path without a gesture that P57 owes (defect D3) |
| C26 | lifts within the click's own limits, no owner | the row's own click | at the lift | nobody | Enter or Space on the focused row |

## Precedence

Ranks 1 to 4 are decided by place and by the smaller threshold. Ranks 5 to 7 share one threshold
and one event. Rank 8 runs on the clock, so it comes before 3 to 7 for a finger that rests and
after them for a finger that moves. The two cannot meet, because a long press gives up at the same
drag threshold at which the scrolling family decides (`gtkgesturelongpress.c:167`).

1. **The compositor's edge strip.** It sees the touch before the app does and cancels the app's
   sequence. Nothing in a toolkit can outrank it, so every rule below is written to be right
   whether or not it exists.
2. **What claims at touch-down.** A scroll view whose content is moving, and a scrollbar. A finger
   on moving content means stop. If the stop waited for a threshold, the list would run on under a
   resting finger and the tap would hit a row the person never chose.
3. **`PrielRefreshView`.** It is the scroll view's ancestor in the capture phase and asks for a
   strictly narrower thing: down, at the top, eligible. Asked first, it costs scrolling nothing.
   Asked second, it could never happen, because the scroll view claims every vertical drag.
4. **Scroll views, the outer one first.** Scrolling is the most frequent gesture, so it has the
   smallest threshold and no condition a row can change. A list scrolls from anywhere on it,
   whatever its rows carry.
5. **`PrielSwipeBin`, where it can act and decision 0001 lets it.** It is the innermost tracker,
   and its second path, a menu, is the least visible of all. Whoever sits above it has a button.
6. **`PrielViewPager`, where it has a page that way.** It takes what the row did not want. Its
   second path is a switcher that is always on screen, so losing the drag on a row costs little.
7. **`AdwNavigationView`'s back swipe and `PrielSidebarGesture`, the deeper one first.** They take
   what the page's content left over. Both have a visible button.
8. **The long-press family, the innermost first.** `EbbLongPress` on a control, then
   `PrielContextBin` on the row, then `PrielSelectionGesture` on the list. The smaller the thing
   under the finger, the more specific the person's aim.
9. **The click.** It is what remains when nobody claimed. A claimed touch never activates.

`EbbTextGuard` and the pinned header have no rank. Neither ever claims.

## The decision procedure

A build phase implements its own line of this list and nothing else. Each line is an existing GTK
mechanism: the capture phase gives the order of step 3a and 3b, the bubble phase that of 3c and 4.

| Input | Read | What it is |
|---|---|---|
| `stack` | at touch-down | the pick stack, innermost first |
| `moving` | at touch-down | a scroll view in `stack` has a fling, a bounce or a spring back running (`anything_moving`, `src/priel-scroll-view.c:531`) |
| `can` | at touch-down, per gesture, then fixed | scroll view: the axes that have range. Refresh view: eligible, as `refresh-view.md` § "The gesture" lists it (`src/priel-refresh-view.c:588-597`). Row: the sides whose action is enabled, after the 0001 clause (`prepare_directions`, `src/priel-swipe-bin.c:855`). Pager: the directions that have a page. Back swipe: the page can pop. Sidebar gesture: collapsed, enabled, and the touch started inside its swipe area. Long-press family: it has a second action, a menu, or a list that can enter selection mode |
| `dx`, `dy` | at every motion | the displacement from the touch-down point, never from the previous event |
| `t` | on a timer | the time since touch-down |
| `T_drag`, `T_swipe`, `T_long` | at touch-down | the drag threshold, the tracker threshold and the long-press time of "Terms" |

1. **Touch-down.** If `moving`, the outermost moving scroll view claims. Stop.
2. **Touch-down.** If the innermost widget claims on press, as a scrollbar does and selectable
   text without a guard does, it owns the touch. Stop.
3. **Every motion event, until one gesture claims.** Ask in this order. A gesture that steps out
   is not asked again for this touch.
   1. The refresh view, if `can`. Once `hypot (dx, dy) ≥ T_drag` it claims if `dy > 0` and
      `dy ≥ |dx|`, and steps out otherwise.
   2. Each scroll view, the outermost first. Once `max (|dx|, |dy|) ≥ T_drag` its axis is the
      vertical one if `|dy| ≥ |dx|`, else the horizontal one. It claims if `can` has that axis,
      and steps out otherwise.
   3. Each tracker, the innermost first. Once `hypot (dx, dy) ≥ T_swipe` it claims if the travel
      along its axis is at least the travel across it and `can` has that direction, and steps out
      otherwise. When a vertical and a horizontal tracker of one widget both pass on an exact tie,
      the vertical one claims.
4. **The timer at `T_long`,** if nobody has claimed and neither `|dx|` nor `|dy|` ever passed
   `T_drag`. The innermost member of the long-press family with `can` claims. Every scroll view in
   `stack` steps out at this moment, whether or not anybody claims.
5. **The lift with no owner.** The innermost activatable widget's click, as stock.
6. **A cancel at any step.** See point 7 of "The ten points".

The output is one owner or nobody. Two owners for one touch is a defect of the phase that
produced the second one.

## The ten points

The brief's ten points, each with its rule and its reason.

### 1. The axis lock, once

**Rule.** A gesture measures the displacement from the touch-down point at the moment its own
threshold is first reached. It takes the touch if the travel along its axis is at least the travel
across it. The boundary is the diagonal, 45 degrees, with no dead zone and no second angle. An
exact tie is vertical. The distance is the gesture's own threshold, so the drag threshold for the
scrolling family and the tracker threshold for the tracker family. The claim is never revised. A
finger that turns after the claim moves the owner along whatever axes the owner can move, and
moves nothing else. The lock is on who owns the touch, not on what the owner may do with it, so a
view that scrolls both ways still pans freely once it has claimed (`apply_drag`,
`src/priel-scroll-view.c:700-717`).

`PrielMediaViewer` is this rule inside one widget and not a second rule. Its paging is a
horizontal tracker and its dismiss a vertical tracker with only the downward direction enabled.
Both decide at the tracker threshold, on the same diagonal, once. An upward drag at fit size
therefore belongs to nobody. A zoomed picture is a scroll view with range on both axes, so its pan
claims at the drag threshold in every direction and neither paging nor dismiss is asked, exactly
as in row C7. Paging returns when the picture is back at fit size.

**Reason.** The code already draws this boundary three times with the same test
(`src/priel-scroll-view.c:816`, `src/priel-refresh-view.c:625`,
`behaviour/ebb-swipe-tracker.c:133-141`), and `AdwSwipeTracker` has no angle parameter
(`adwaita-vocabulary.md` § "Swipe tracker"). A second angle would be a new value. No revision,
because GTK has no handover of a claimed touch: a claim cancels every other gesture in the pick
stack, and a cancelled gesture cannot get the touch back (`gtkwidget.c:12020-12032`). The refresh
view pins its gap at 0 on a reversal for the same reason. It is also the better behaviour. Content
that follows a finger must not change hands under it, and the correction for a wrong lock, lifting
the finger, costs less than content that jumps between two motions.

Stock `GtkScrolledWindow` draws a different boundary. See finding 1.

### 2. Nesting depth against gesture kind

**Rule.** Kind ranks first and depth second, as "The rule" has it. With a pager above a list above
a swipe row, a vertical drag is the list's, because the scrolling family is asked first. A
sideways drag is the row's on a side that has an enabled action. Every other sideways drag is the
pager's: a side without an action, a row without a swipe bin, a header, empty space. So the pager
reaches the page change on a row **only where the row has no action on that side**. It gets no
edge strip, no longer distance and no velocity.

Against the trackers above it, the pager claims for as long as it has a page that way. On its
first or last page it steps out in that direction and does not overshoot while a tracker above it
can act, so a back swipe works from the pager's first page (C11).

**Reason.** This is what the bubble phase does unaided. The row is asked first, a side without an
action is denied (`swipe-bin.md` M14, `/swipe-bin-motion/m14-openable`), and the pager is asked on
the same event. The rule therefore needs no new mechanism and holds on stock GTK. An edge strip
for the pager would sit in the strip the system owns on VibeOS. A longer distance or a velocity
would give one drag two possible results, decided by how fast the finger happened to be, and would
be a new value. Android's `ViewPager` works the same way: it asks its children whether they can
move that way before it takes the drag (`ViewPager.canScroll`). The losers' other paths settle the
rest. The pager's switcher is always on screen, and the row's menu is behind a long press, so the
row is the one that must not lose its gesture.

The cost is real and is the app's choice. A page whose rows carry actions on both sides cannot be
paged by a drag on a row. P51's documentation paragraph says so.

### 3. The long press

**Rule.** One long press per touch, and the innermost member of the family that has something to
do gets it. In every tree that makes sense this reads `EbbLongPress` on a control, then
`PrielContextBin` on the row, then `PrielSelectionGesture` on the list. A member with nothing to
do does not claim, and the next one outward is asked. One widget carries at most one member.

The menu is the second path for all three, so an app that wants two of them on one widget does
this.

| The app wants | It does | The long press then |
|---|---|---|
| a menu and selection mode on a row | keeps the row in its context bin and adds a "Select" item that enters the mode with that row selected. The header-bar button enters it without any gesture | opens the menu |
| selection on the long press, and a menu too | leaves the row out of a context bin and gives it a visible menu button | enters selection mode |
| a second action and a menu on one control | puts the `EbbLongPress` on the control inside the bin, and lists the second action in the menu as well | fires the second action. The menu stays on secondary click, the Menu key and Shift+F10, and on a touch-only device its other items belong in the row's menu |
| a second action on a control inside a selection list | nothing special | fires the second action on the control, enters the mode elsewhere on the row |

**Reason.** It is the tracker family's order again, so there is one ordering principle and not
two. The smaller the thing under a resting finger, the more specific the aim. A menu can carry
the other two as items, while a mode or an action cannot carry a menu, so the menu is the one
that must be reachable. A menu is also the cheapest wrong guess: one tap outside closes it and
nothing has changed, while a second action has already happened. Android gives the long press on
a list row to selection. GNOME gives it to the secondary click (`context-bin.md` § "Input"), and
Priel is a GNOME library.

### 4. The top of a list

**Rule.** A pinned header is part of the scroll view's pane.

| When | The pinned header |
|---|---|
| the refresh gap opens | travels down with the list by the whole gap. It does not stay and it does not fade |
| the scroll view displaces the content past the top | travels with it |
| the scroll view displaces the content past the end | travels with it, as the scrollbar does |
| a finger drags on it | behaves as the list under it: the drag scrolls (C6), and at the top it pulls (C5) |
| a finger taps it | activates the header's own control if it has one, else nothing. The row hidden under it is never picked |
| a finger rests on it or swipes it sideways | reaches no row. A sideways swipe goes to the pager or the back swipe, if there is one |

For this the header must be a descendant of the scroll view, and of the `GtkScrolledWindow` that
the refresh view walks to. Finding 6 says what goes wrong otherwise.

**Reason.** The refresh view lays out its whole child lower (`refresh-view.md:29`), and the
indicator lies still beneath the list's upper edge. A header that stayed would cover the
indicator. For the displacement, `scroll-view.md` decision 2 already says that the whole pane
moves, scrollbar included, by one translation. A header that stayed while its pane moved would
tear away from the section it names. At the top of a list the first header's pinned place is its
natural place, so "travels" is also what an unpinned header does there, and the two cannot be told
apart. For the touch, a header that swallowed drags would be a dead strip exactly where a pull
starts, and a header that let taps through would activate a row the person cannot see. On stock
`GtkScrolledWindow` there is no displacement, and the gap is outside the scrolled window, so the
table holds there with its second and third row empty.

### 5. The edge

**Rule.** `PrielSidebarGesture` behaves the same on every platform and detects none. Its strip is
`AdwOverlaySplitView`'s own swipe area (`adwaita-vocabulary.md:168`). It claims as a tracker, at
the tracker threshold, a touch that started inside that area. It never widens the strip, never
moves it inward and never reads the platform.

| Platform | A quick swipe in from the edge | A finger that rests on the edge, then swipes | The toggle button |
|---|---|---|---|
| stock GNOME, Phosh | opens the sidebar on a root page (C12), goes back on a pushed page (C13) | the same | works |
| VibeOS | is the system's back (C1). The app's touch is cancelled before the tracker threshold, so the sidebar has not moved | is handed to the app after the compositor's rest time (C2), and then opens the sidebar or goes back as on GNOME | works |

The runtime signal is the cancel itself. The widget needs no other.

**Reason.** VibeOS offers no signal to read. Its session reports `XDG_CURRENT_DESKTOP=GNOME` and
owns no D-Bus name (finding 5), and a guess would break with the next change of the compositor. A
second strip just inside the system's would be invisible, could not be learned, and would be right
for one version of one compositor. It would also be a new value. Decision 0001 records that
Android and iOS split the same way, by where the finger lands, and VibeOS's rest time gives an app
the edge back in the one case where the person means it. Stock libadwaita already has the gesture
(finding 4), so "one widget, two platforms" is the stock behaviour and costs nothing.

### 6. Pointer and wheel are a separate map

**Rule.** A pointer input takes part only where a widget's spec turns it on. It is then arbitrated
as the touch it stands for, at the pointer's position, in the order of "Precedence". The map is
the next section.

A scroll can arm a refresh **only if the list was at its top when the scroll began**. A touchpad
scroll begins at `scroll-begin`. A wheel has no begin, so a wheel run begins with the first step
after a pause and ends, which is its release, at the next pause. A scroll that began on a scrolled
list never arms, however long it goes on at the top. Neither does the kinetic tail after the
fingers have left the touchpad.

**Reason.** It is the touch's own test. The refresh view asks `at_top` once, at `drag-begin`
(`src/priel-refresh-view.c:588-597`), and a touch that scrolled the list to its top never arms.
"Scrolls up to the top and stops" began on a scrolled list, so it is out, and arming takes two
motions: arrive, then pull. That is deliberate enough without a longer distance. The pause is not
a new value. It is the one libadwaita's carousel uses to end a wheel gesture
(`SCROLL_TIMEOUT_DURATION`, `adw-carousel.c`), which P63 measures into the vocabulary file and
cites.

### 7. Cancellation is a state

**Rule.** Two cases, told apart by whether the gesture had claimed.

| The gesture | When it loses the touch | What shows |
|---|---|---|
| had not claimed | another gesture claims, or the system cancels | **nothing.** No motion, no haptic, no activation, and no pressed row left behind (`press_cancel`, `src/priel-scroll-view.c:629-634`) |
| owned the touch and had moved content | the system cancels, the widget is disabled or unmapped, its action goes away | **the way back.** The content returns to where the gesture began, on the owner's own cancel row, with release velocity 0. It commits nothing, whatever distance it had reached, and fires no haptic and no announcement |
| owned the touch and had moved nothing | the same | nothing |

| Owner | Its cancel row |
|---|---|
| `PrielScrollView` | M4 of `scroll-view.md`, by `drag_cancel_cb` (`src/priel-scroll-view.c:898-910`). Velocity 0 at `:845`, no fling at `:860` |
| `PrielSwipeBin` | M12 of `swipe-bin.md` (`/swipe-bin-motion/m12-cancel`) |
| `PrielRefreshView` | M15 of `refresh-view.md` |
| `PrielViewPager`, `PrielSidebarGesture`, `PrielMediaViewer` | the row their spec names for it, back to the page, the state or the fit position the touch began with. The navigation spring and its clamp, no other driver |
| `PrielSelectionGesture`, extending drag | the rows selected so far stay selected. Selection is state, not motion, and each row already showed its check |
| the long-press family | before the time is up, nothing. After it, the menu or the mode stays. It no longer follows a finger |

**The cancel that must be visible** is the owner's. A gap that is open, a row that is offset, a
page half turned must travel back. A jump would look like a fault, and content left where the
finger dropped it is a broken state.

**The cancel that must not be visible** is the loser's. The case to check is the system's back
swipe on VibeOS (C1). The compositor recognizes it before any app threshold, so no row is offset,
no row looks pressed and no haptic fires. Anything the app showed would read as the app reacting
to a gesture that was never its own.

**Reason.** Every spec already has the row, so this adds no driver and no constant. The velocity
is 0 because a cancelled finger has no release. Nothing commits because the person did not lift.
Under reduced motion and with animations off, the two columns of each spec's motion table apply.

### 8. Haptics may not double

**Rule.** Only the owner fires, and only once its claim stands. At most one event per threshold
crossing per touch.

| Crossing | Event | Fired by | Never by |
|---|---|---|---|
| the long-press time | `long-press` | the member of the family that claimed, when its effect shows (`src/priel-context-bin.c:194`) | the members its claim cancelled, or any member on the timer alone |
| entering selection mode on a row, which also selects it | `long-press`, once | `PrielSelectionGesture` | no `selection` for that first row |
| the extending drag reaches a further row | `selection`, once per row | `PrielSelectionGesture` | |
| the arm distance, the first time in this touch | `armed` | the owner (`src/priel-swipe-bin.c:676`, `src/priel-refresh-view.c:411`) | a second crossing in the same touch |
| a committing release | `commit` | the owner (`src/priel-swipe-bin.c:750`, `src/priel-refresh-view.c:473`) | a cancel |
| a zoom limit, if P57 takes it | `limit`, once per touch and limit | `PrielMediaViewer` | |
| two thresholds of one owner on one event | the event of the state it ends in | the owner | the event it passed through |
| any of these by pointer, touchpad or key | none | | |
| the system's back on VibeOS | the system's own, if any | the compositor | the app, which was cancelled |

**Reason.** A haptic tells the hand which gesture has it. A tick from a gesture that then loses
says something false. Two `armed` at once cannot happen, because two owners cannot. The one real
collision is the long press, where three timers end together, and there the claim decides. The
rule can be checked by counting events per touch (`haptic_count`, `src/priel-swipe-bin.c:226`,
`src/priel-refresh-view.c:107`).

### 9. Accessibility

**Rule.** Every row of the claimant table names the loser's other path in its last column. A
gesture whose other path does not exist by construction is listed as a defect in "Accessibility"
below, with the phase that owes the fix.

**Reason.** The HIG rule in the brief. A gesture is a shortcut for a thing that can also be done
with a button, a menu item or a key.

### 10. What this document is not

See the section of that name.

## Pointer, wheel and touchpad

"As a touch" means the row of the claimant table for the same movement, with the same thresholds
and the same decision at release, and no haptic.

| Input | Scrolls | Arms a refresh | Pages | Swipes a row | Goes back | Moves the sidebar |
|---|---|---|---|---|---|---|
| Wheel, discrete steps | yes, by the stock path. Any step stops a fling and zeroes the displacement (`src/priel-scroll-view.c:936-944`) | yes, a run that began at the top (point 6) | only where nothing under the pointer scrolls along the wheel's axis, and only if P51 gives the pager a property for it, as `AdwCarousel:allow-scroll-wheel` | never | never | never |
| Two-finger scroll, mostly vertical | yes | yes, if it began at the top | never | never | never | never |
| Two-finger scroll, sideways by the tracker's own ratio (`adwaita-vocabulary.md` § "Swipe tracker") | a sideways scroller under the pointer first (C7) | never | as a touch | as a touch (`swipe-bin.md` § "The gesture") | as a touch, stock | never opens it, because the stock show gesture is touch only (`adwaita-vocabulary.md:168`). Closing is as stock does it, which P59 measures |
| The kinetic tail of a touchpad scroll | yes | never | never | never | never | never |
| Primary-button drag, `allow-mouse-drag` FALSE, the default | never | never | never | never | never | never |
| Primary-button drag, `allow-mouse-drag` TRUE on that widget | as a touch (`src/priel-scroll-view.c:1676-1677`) | as a touch (`src/priel-refresh-view.c:1233`) | as a touch, if P51 gives the pager the property | as a touch (`src/priel-swipe-bin.c:1419`) | `AdwNavigationView`'s own setting | as a touch, if P59 gives the gesture the property |
| Middle-button drag | never | never | never | never | never | never |
| Secondary click | no | no | no | no | no | no. It opens the context menu on the press (`context-bin.md` § "Input") |
| Primary button held still | nothing. The long-press family is touch only | | | | | |
| Pen | as a pointer, with its secondary button for the menu | | | | | |

| Input | Why it stands where it does |
|---|---|
| Wheel | It scrolls, and at the top of a list an upward step can scroll nothing, so arming takes nothing from scrolling. It never swipes or goes back, because swipe trackers read touchpad scrolling only and a wheel step has no sideways intent |
| Two-finger scroll | It has a begin and an end, so it can be arbitrated like a touch that starts at the pointer |
| Kinetic tail | The fingers have left. Nothing that happens after that is deliberate |
| Primary-button drag | With a pointer, a drag selects text, starts drag and drop or draws a rubber band, and the scrollbar and every button are in reach. The property is per widget, so in a mixed tree only the widgets that set it take part |
| Middle-button drag | No Priel gesture listens to that button. A middle click pastes the primary selection in text, and a drag that claimed the button would take that away |

## The 0001 clause

Decision 0001 is provisional: rule 1 in its automatic form, until the device review in P16. Four
rows of this file depend on it. Each is written under rule 1 automatic and says here what it
becomes under the other three. Every other row reads the same under all four.

| # | Case | Rule 1 automatic, as written | Rule 1 explicit | Rule 2 | Rule 3 |
|---|---|---|---|---|---|
| R1 | a row of a pushed page, swiped towards the end, the row has a start action (C9, C13) | the back swipe claims anywhere on the row. The start action does not open for this touch | the same result if the app built the row without the start action, through C8's side without an action. If the app left it set, the row claims as the deeper tracker and the back swipe is lost on rows, which is the app's error under this rule | a touch that starts in the leading strip goes back. Any other touch is the row's | the row claims everywhere. The back swipe works only off rows |
| R2 | a root page, sidebar collapsed and closed, the touch starts inside the sidebar gesture's swipe area on a row with a start action (C12) | the sidebar gesture claims. The row's automatic check asks a second navigation gesture: it also leaves the start side alone for a touch that starts in that area | an app cannot build a row per touch position. The row keeps its action and claims as the deeper tracker, and the edge swipe opens the sidebar only off such rows | the sidebar gesture claims. The row leaves the leading strip, and on a root page the sidebar gesture is the navigation there | the row claims, as under rule 1 explicit |
| R3 | a root page without a sidebar, the touch starts in rule 2's leading strip on a row with a start action | the row claims | the row claims | nobody claims, or the pager if it has a page that way. The row leaves the strip whether or not navigation wants it (`demo/prototypes/arbitration.c:138`) | the row claims |
| R4 | a pager on a pushed page, a row with a start action swiped towards the end, the pager has a page that way (C10) | the pager claims. The row stays out because the page can pop, and the pager is the next tracker. The back swipe gets the touch only on the pager's first page (C11) | the same if the app left the start action off, else the row | from the leading strip the pager, elsewhere the row | the row |

On VibeOS a quick swipe that starts in the system strip is C1 under all four rules, which is what
decision 0001 means by "rule 2 holds whatever Priel does". R1 to R4 then describe a touch that
starts further in, or a finger that rested first.

Every vector that depends on one of these rows carries the row's number, so a change in P16
touches four rows here and the vectors that name them, and nothing else.

## The arbitration vectors

## Accessibility

## What this document is not

## Follow-ups for other phases

## Findings

## Decisions for sign-off
