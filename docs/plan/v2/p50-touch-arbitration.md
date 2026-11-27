# P50 — The touch arbitration map

Status: written 2026-11-27, waiting for sign-off (`docs/design/touch-arbitration.md`)
Executor: `paid-opus` + Fable · Needs: — · Unblocks: P51, P53, P55, P57, P59, P61, P62, P63

**Goal.** `docs/design/touch-arbitration.md`: one document that says, for every touch a Priel
widget can see, which widget claims it and which one gives it up. Six of the eight P1 blocks want
a touch a v0 widget may also want. Settled once here, each later phase only tests its own rows.
Settled per widget instead, Priel ends up with five private answers that disagree on the phone.

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/decisions/0001-back-swipe-vs-row-swipe.md`
in full, including "The system back gesture (2026-11-26)"; `docs/design/swipe-bin.md` (the
tracker's claim at 16 px, the arm distance, rule 1's automatic check);
`docs/design/refresh-view.md` (the capture-phase claim at the top of a list);
`docs/design/context-bin.md` (the long press, `gtk-long-press-time`, what cancels it);
`behaviour/ebb-swipe-tracker.h` and `behaviour/ebb-swipe-tracker-private.h` (what a tracker can
already be told); concept §8.2 (all eight rows); [the v2 README](README.md) § "Where the blocks
meet v0's widgets". `docs/plan/v0/p32-scroll-view-spec.md` decision 8 is the scroll view's side of
this question — read it and do not contradict it.

## Deliverables

`docs/design/touch-arbitration.md` with:

1. **The claimant table.** One row per (gesture, host) pair that two or more of these can want:
   the VibeOS compositor's edge strip, `AdwNavigationView`, `PrielSidebarGesture`,
   `PrielViewPager`, `PrielScrollView`/`GtkScrolledWindow`, `PrielRefreshView`,
   `PrielSwipeBin`, the selection gesture, `PrielContextBin`, `EbbLongPress`, `EbbTextGuard`,
   `PrielMediaViewer`, and the row's own click. Columns: what the finger does, who claims, at
   which distance or time, who gives up, and what the loser's keyboard and pointer path is.
2. **The precedence list** as an ordered list, with the reason each step sits where it does.
3. **A decision procedure** a build phase can implement without reading the prose: inputs
   (first-movement angle, distance, elapsed time, which ancestors exist), output (one claimant).
4. **The arbitration vectors** as a table — one row per case, with the injected trace and the
   expected claimant — so each build phase can lift its rows into a display test, and P65 can
   run all of them in one demo.
5. **The 0001 clause.** P16 may still change decision 0001 from rule 1 automatic to rule 2 or 3.
   Every row that depends on it says which of the four rules it was written under and what it
   becomes under the other three. A row that only holds under one rule is a defect of this
   document.

No code, no CSS, no new value. This phase decides who gets a touch, never what the touch looks
like; each widget's own look stays in its own spec.

## Must decide

1. **The axis lock, once.** Horizontal against vertical for a drag that starts diagonally. A
   tracker already claims at 16 px when the movement is mostly along its axis — give the angle,
   the distance, and whether a claim can be revised when the finger turns. The media viewer's
   drag-down dismiss against its own paging is the same rule applied inside one widget: say so,
   or say why it differs.
2. **Nesting depth against gesture kind.** Decision 0001's rule 3 says the deepest claims first.
   With a pager above a list above a swipe row, that gives the row everything horizontal and the
   pager nothing. Decide whether depth or kind ranks, and what the pager does to reach the page
   change: the edge, a longer distance, a velocity, or only where the row has no action on that
   side.
3. **The long press has two new claimants.** `PrielContextBin` opens a menu,
   `PrielSelectionGesture` enters selection mode, and `EbbLongPress` fires a control's second
   action. On one row all three are plausible. Rank them, and name what an app does when it wants
   two of them on the same widget. The HIG rule stands: a long press is never the only path, so
   each loser still needs its menu or key.
4. **The top of a list is crowded.** `PrielRefreshView` claims a downward pull in the capture
   phase when the adjustment is at its lower bound. A pinned header sits there, and the scroll
   view displaces content past the end. Say what the pinned header does while the refresh gap
   opens (travels, stays, fades) and what it does during an overscroll displacement; whether the
   header can be touched at all, and what a touch on it does.
5. **The edge belongs to the system.** VibeOS's compositor takes a 30 px strip on either edge
   above the gesture bar and cancels the app's sequence. `PrielSidebarGesture` wants exactly that
   strip. Decide what the sidebar gesture does on VibeOS (a wider inner strip, a different
   trigger, or nothing) and what it does on stock GNOME and Phosh, where no compositor gesture
   exists — one widget, two platforms, detected at runtime, never by a build option.
6. **Pointer and wheel are a separate map.** A wheel at the top of a list, a two-finger touchpad
   scroll, a middle-drag, a primary-button drag with `allow-mouse-drag`. Say which of them can
   arm a refresh (P63's subject), which can page, and which can never claim, with the reason.
7. **Cancellation is a state, not an event.** When a claimant loses after it has already moved
   content, what the content does. Reuse the navigation spring and the existing clamps; no new
   constant. Name the case where a cancel must be visible and the case where it must not be.
8. **Haptics may not double.** Three of these blocks fire `long-press` or `armed`. Give the rule:
   at most one haptic per threshold crossing per touch, and which claimant owns the event when
   two cross at once.
9. **Accessibility.** For every row of the claimant table, the loser's path: a menu item, a key,
   a button. A gesture with no second path is a defect to report here, not a thing to ship.
10. **What this document is not.** It fixes no look, no distance that a widget's own spec owns,
    and no API. Where a value belongs to a widget's spec, cite the spec instead of repeating it:
    two copies of 72 px is one too many.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/touch-arbitration.md
grep -c '^| ' docs/design/touch-arbitration.md                   # the tables are non-empty
grep -qE 'PrielScrollView' docs/design/touch-arbitration.md      # the P33 case is written, not deferred
grep -c '^Signed off: ' docs/design/touch-arbitration.md         # 1, written by Pascal
```

All ten points are answered with a rule and a reason. Every row of the vector table names an
injected trace that `bench/inject` can produce today. A rule that needs `PrielScrollView` to exist
before it can be stated is written down as a finding, with the date it becomes checkable — it does
not turn this phase into a phase that waits.
