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

## Pointer, wheel and touchpad

## The 0001 clause

## The arbitration vectors

## Accessibility

## What this document is not

## Follow-ups for other phases

## Findings

## Decisions for sign-off
