# P52 — `PrielViewPager`

Status: done 2026-11-28
Executor: `paid-sonnet` · Needs: P50, P51, P06, P09, P12 · Unblocks: P65

**Goal.** Block A8, the widget that replaces the hand-written pager in five VibeOS apps.

**Read first:** `docs/design/view-pager.md` — the API, the state table, the motion table, the CSS
nodes. It is complete by its gate; anything you would have to choose is a gap: stop and report.
`docs/design/touch-arbitration.md` for the rows this widget owns.

## Files

`src/priel-view-pager.{c,h}`, `src/priel-view-pager-private.h` (the test seam: put the pager at
any fraction between two pages, and read the switcher fraction back), whatever switcher type the
spec decided on, `src/priel.h`, `src/stylesheet/` as the spec lays out, `tests/view-pager.c`,
`tests/view-pager-motion.c`, `tests/a11y-view-pager.c`, `tests/reftests/view-pager/<state>.ui`,
`demo/prototypes/view-pager-demo.c` (MIT, `-Dexamples=true`, not installed, with a `--self-test`).

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 7 lands in P65, after P64
has specified it. Five build phases run in parallel and one preset table cannot take five writers.

## Fixed by rule, not by the spec

- Settles are `AdwSpringAnimation`s started with the finger's release velocity, never a
  fixed-duration ease.
- The tracker is `EbbSwipeTracker` with the Adwaita preset from `src/priel-adwaita-preset.c`. No
  second tracker, no `Ebb*` type in public API.
- Colours, opacities and radii come from CSS variables; no literal reaches C.
- Haptics through P06 at the moments the spec names, and at most one per threshold crossing per
  touch, as `docs/design/touch-arbitration.md` rules.
- The switcher's buttons keep working with the gesture disabled and with no touchscreen at all.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-view-pager-demo --self-test
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-view-pager-demo \
    --probe=/tmp/vp.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/vp.csv --assert handoff=0.9..1.1
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|0\.55|[0-9]+px' src/priel-view-pager*.c
! grep -rn 'Ebb' src/priel-view-pager.h
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **visual:** every state of the state table equals its reference, in light, dark, high contrast
  and high-contrast dark, and in RTL.
- **motion:** one test per row of the motion table through the seam — the driver's parameters,
  the initial velocity, the clamp, the end value, the switcher fraction, the reduced-motion and
  animations-off columns.
- **display:** injected traces — a drag past the commit distance turns the page; one pixel short
  returns; a flick under the distance with enough velocity commits; a drag at the first page
  moves nothing and the pager steps out (P50 decision 16, `view-pager.md` decision 5); a vertical drag inside a page scrolls and the pager claims nothing;
  a page hidden mid-drag behaves as the spec says.
- **arbitration:** the rows of `docs/design/touch-arbitration.md`'s vector table that name this
  widget, as display tests — including a horizontal drag on a `PrielSwipeBin` row inside a paged
  view, and a diagonal drag.
- **a11y:** role and name, the page-change announcement through `priel_announce ()`, every page
  reachable from the switcher by key with the gesture disabled.
- gi-docgen builds the pages with their CSS-nodes sections.

Append to the report, for werkstatt's upstream log (A8): every public libadwaita API this widget
had to work around, and what `AdwViewSwitcher` would need for the indicator to follow a drag.

## Report (upstream log A8)

**libadwaita APIs worked around**
- `AdwViewStack` has no way to show two pages at once during a drag. The pager makes the neighbour child-visible itself and allocates it beside the start page. It turns the stack only at slide end (M7).
- `AdwViewSwitcher` has no public selection-progress property. The indicator is therefore drawn by `PrielViewSwitcherBin` over the stock switcher, at the bounds of the buttons.
- `AdwSwipeTracker` is not reused (the pager uses `EbbSwipeTracker`), because `AdwSwipeable` does not expose a release velocity or a settle direction.

**What `AdwViewSwitcher` would need for the indicator to follow a drag:** a settable fractional position, or `AdwSwipeable` support on the switcher, so that its own indicator can sit between two buttons. It would also need public button bounds.
