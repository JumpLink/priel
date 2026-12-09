# P60 — `PrielSidebarGesture`

Status: resumed 2026-12-09 by [the remaining-work plan](../README.md); the widget lands in the app P59 names, not in a preset
Executor: `paid-sonnet` · Needs: P50, P59 with a feasible mechanism, P06, P09 · Unblocks: P65

**Goal.** Block A7: the swipe `AdwOverlaySplitView` does not have, in the shape
`docs/design/sidebar-gesture.md` chose. VibeOS Files is the named consumer.

**Read first:** `docs/design/sidebar-gesture.md` — the type, the API, the state table, the motion
table, the CSS nodes. It is complete by its gate; anything you would have to choose is a gap: stop
and report. `docs/design/touch-arbitration.md` for the edge rule and the rows this block owns.

## Files

`src/priel-sidebar-gesture.{c,h}`, `src/priel-sidebar-gesture-private.h` (the test seam: drive the
open fraction and read it back, and force the platform detection either way),
`src/priel.h`, `src/stylesheet/` if the spec needs anything at all,
`tests/sidebar-gesture.c`, `tests/sidebar-gesture-motion.c`, `tests/a11y-sidebar-gesture.c`,
`tests/reftests/sidebar-gesture/<state>.ui`, `demo/prototypes/sidebar-demo.c` (MIT,
`-Dexamples=true`, not installed, with a `--self-test`).

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 11 lands in P65, after P64
has specified it.

## Fixed by rule, not by the spec

- Settles are `AdwSpringAnimation`s started with the finger's release velocity, with the same
  spring the split view's own show and hide use.
- The tracker is `EbbSwipeTracker` with the Adwaita preset. No second tracker.
- **Public API only.** The sidebar belongs to `AdwOverlaySplitView`; this block never reaches into
  it. A behaviour that needs a private symbol is a stop-and-report, and the finding goes to
  werkstatt's A7 row.
- The platform difference is detected at runtime, never by a build option: one binary is correct
  on stock GNOME and correct on VibeOS.
- No colour, opacity or radius literal in C. No `Ebb*` type in public API.
- Haptics through P06 at the moments the spec names, at most one per threshold crossing per touch.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-sidebar-demo --self-test
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-sidebar-demo \
    --probe=/tmp/sg.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/sg.csv --assert handoff=0.9..1.1
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|[0-9]+px' src/priel-sidebar-gesture.c
! grep -rn 'Ebb' src/priel-sidebar-gesture.h
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **visual:** every state equals its reference in light, dark, high contrast and high-contrast
  dark, and in RTL — closed, half open, open, and whatever the spec's breakpoint states are.
- **motion:** one test per row of the motion table through the seam, including the breakpoint
  change mid-drag, the second touch on a running settle, and the reduced-motion and
  animations-off columns.
- **display:** injected traces — an edge drag past the commit distance opens; one pixel short
  returns; a flick commits early; a drag on the open sidebar closes it; a drag while docked moves
  nothing and claims nothing; a reversal ends where the finger ends.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name this
  block, as display tests — an edge drag on a page that `AdwNavigationView` can pop, an edge drag
  that starts on a `PrielSwipeBin` row, and the same two with the platform detection forced to
  VibeOS through the seam.
- **a11y:** the sidebar's existing button and key path still work with the gesture attached and
  with it disabled; nothing is announced twice; the whole suite passes with no touchscreen.
- gi-docgen builds the page.

Append to the report, for werkstatt's upstream log (A7): every public API this block leaned on,
and the one line libadwaita would need so that an app could delete it.
