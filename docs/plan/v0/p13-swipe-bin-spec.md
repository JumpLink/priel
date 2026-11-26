# P13 — `PrielSwipeBin`: look and motion, specified

Status: done 2026-11-25 (signed off provisionally by delegation)
Executor: `paid-opus` + Fable · Needs: P05, P08 · Unblocks: P14

**Goal.** `docs/design/swipe-bin.md`, precise enough that P14 writes code without one aesthetic
choice left open — and a widget that reads as if libadwaita had shipped it.

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/decisions/0001-…` (cite its *API
consequence*); `docs/results/conformance.md`; concept §8.1 "Swipe actions on rows".

## Deliverables

`docs/design/swipe-bin.md` with a **state table**, a **motion table**, the CSS nodes, the API and
the accessibility section; `tests/reftests/swipe-bin/<state>.ref.ui` (+ `.css`) for every row of
the state table, built from stock widgets only and rendered with `build/tests/render`. State
names are the first column, in backticks; no other table row in the file starts that way.

## Must decide — the measured input is given, the answer needs a reason

1. **The backdrop cannot rely on opaque content.** `--card-bg-color` is translucent in dark, so
   "content slides over a coloured layer" shows the colour through the row at rest. Recommended:
   the backdrop is drawn only in the strip the content has vacated. Confirm or replace.
2. **Reaching the row's edge.** `list > row` has 2 px padding, so a bin inside a row leaves a rim.
   libadwaita's own answer for a wrapper in a row is `.navigation-sidebar > row { padding: 0 }`
   with the padding returned on the child. Define the host pattern for a boxed list, a plain
   list, `.rich-list` and a `GtkListView` item.
3. **Corners.** A boxed list rounds the *row*, first and last only. Name a mechanism from public
   API that clips the backdrop to it (candidates: `overflow: hidden` on the row; `border-radius:
   inherit` on the bin) and prove it with references for first, middle, last and only row, and
   for `.boxed-list-separate`. The separator and the focus ring stay intact.
4. **Roles.** The exact enum (the concept names destructive, success, warning, accent), the
   default, `--<role>-bg-color` under `--<role>-fg-color`.
5. **Icon.** 16 px symbolic. Inset: the concept's 18 px comes from the TypeScript widget; an
   `AdwActionRow` prefix starts at **14 px**, and the row's neighbours win. Fixed to the edge or
   travelling with the content; what shows while the strip is narrower than inset plus icon.
6. **Armed.** Icon from `--dim-opacity` to full over 200 ms. The concept says "ease-out"; rows
   and buttons use `cubic-bezier(0.25, 0.46, 0.45, 0.94)` — pick one. It must be a CSS class the
   widget toggles, so the value never enters C. **Under high contrast the step is 90 % to 100 %:**
   say whether that reads, and if not, which existing Adwaita cue carries "armed".
7. **Motion table.** Follow 1:1. A side without an action is never claimed and nothing moves.
   Cancel and the non-dismissing commit: navigation spring, release velocity, and the clamp
   (an overshoot past rest would flash the other side). Dismiss: exit, then the height collapse —
   the nearest precedent is a closing tab, 200 ms `ADW_EASE`. A flick that commits before the arm
   distance: what the icon does. A second touch during each transition.
8. **When the action fires.** A row bound to a list model is destroyed the moment its item is
   removed. Decide whether the action fires at release or after the collapse, hence when the
   app's Undo toast appears, and what a re-inserted row does (stock: it simply appears).
9. **The same action from the menu or keyboard** removes the row with no gesture: say that
   nothing is animated, or what is.
10. **Reduced motion.** The navigation spring is already critically damped, so no parameter
    changes; a finger still moves the content, as in `AdwNavigationView`. Name what does change
    (the collapse), and the behaviour with animations off.
11. **Touchpad and mouse.** Two-finger scrolling drives the same tracker; mouse drag on or off.
12. **Haptics.** Recommended: `armed` once per gesture, on the first arming; `commit` at
    release; nothing on cancel. Jitter around the threshold must not buzz.
13. **Variants.** RTL mirrors start and end; at 200 % text the icon stays 16 px and centred.
14. **Accessibility, with the strings.** Role and name of the bin, the announcement on commit
    (English msgid, priority), and whether the bin exposes its two actions as a `GMenuModel` so
    the keyboard and pointer path exists by construction instead of by convention.
15. **API**, final: properties of `PrielSwipeBin` and `PrielSwipeAction`, per decision 0001.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/swipe-bin.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/swipe-bin.md); do   # one reference per state row
  ./dev/headless-run -- build/tests/render tests/reftests/swipe-bin/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/swipe-bin/armed-end.ref.ui /tmp/armed-%s.png
grep -c '^Signed off: ' docs/design/swipe-bin.md     # 1, written by Pascal
```

All fifteen points are answered with a value and a reason; no value is missing from the
vocabulary file. If the widget cannot be drawn from the vocabulary, say so and stop.
