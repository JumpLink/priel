# P54 — Selection mode, built

Status: done 2026-11-28
Executor: `paid-sonnet` · Needs: P50, P53, P06, P09 · Unblocks: P65

**Goal.** Block A9, in the shape `docs/design/selection-mode.md` chose: the entry gesture and the
extending drag that contacts, files, settings and dictate each wrote by hand.

**Read first:** `docs/design/selection-mode.md` — the type, the API, the state table, the motion
table, the CSS nodes. It is complete by its gate; anything you would have to choose is a gap: stop
and report. `docs/design/touch-arbitration.md` for the rows this block owns.

## Files

`src/priel-selection-gesture.{c,h}` (or the type the spec chose),
`src/priel-selection-gesture-private.h` (the test seam: open the mode, drive the drag to any row,
read the anchor back), `src/priel.h`, `src/stylesheet/` as the spec lays out,
`tests/selection-mode.c`, `tests/selection-mode-motion.c`, `tests/a11y-selection-mode.c`,
`tests/reftests/selection-mode/<state>.ui`, `demo/prototypes/selection-demo.c` (MIT,
`-Dexamples=true`, not installed, with a `--self-test`).

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 8 lands in P65, after P64
has specified it.

## Fixed by rule, not by the spec

- The selection state stays in `GtkSelectionModel`. This block drives the model; it never keeps a
  second copy of who is selected.
- The long press uses `gtk-long-press-time` through GTK's own gesture, with no number written
  anywhere in Priel, as `priel-context-bin.c` already does.
- Settles, if the spec has any, are `AdwSpringAnimation` or the stock revealer the spec named.
  Never a fixed-duration ease invented here.
- Colours, opacities and radii come from CSS variables; no literal reaches C. The check button is
  a stock `GtkCheckButton` — no check mark is drawn.
- Haptics through P06 at the moments the spec names, at most one per threshold crossing per touch,
  per `docs/design/touch-arbitration.md`.
- No `Ebb*` type in public API. Anything the gesture needs from `behaviour/` is a Priel property.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-selection-demo --self-test
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|0\.55|[0-9]+px|500' src/priel-selection-*.c
! grep -rn 'Ebb' src/priel-selection-gesture.h src/priel-selection-check.h
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **visual:** every state equals its reference in light, dark, high contrast and high-contrast
  dark, and in RTL.
- **motion:** one test per row of the motion table through the seam, including the reduced-motion
  and animations-off columns.
- **display:** injected traces — a long press on a row opens the mode with that row selected; a
  press that moves past the drag threshold opens nothing and scrolls; a drag over rows selects the
  set the spec names; the release after the entering long press activates no row; a tap outside the
  mode still activates; Escape leaves.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name this
  block, as display tests — a long press on a row that also has a `PrielContextBin`, a long press
  on a control that also has `EbbLongPress` (P61, if it has landed; otherwise the row is listed in
  the report as deferred to P65), and an extending drag on a `PrielSwipeBin` row that drifts
  sideways.
- **a11y:** the selected state on each row, the announcements through `priel_announce ()` with the
  priority the spec gives, and the whole keyboard path asserted: enter, extend, select all, leave.
- gi-docgen builds the page with its CSS-nodes section.

Append to the report, for werkstatt's upstream log (A9): what this block needed that
`GtkSelectionModel` and `.selection-mode` do not offer, and whether the drag extension could live
inside `GtkListView` at all.
