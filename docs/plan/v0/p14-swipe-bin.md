# P14 — `PrielSwipeBin`

Status: done 2026-11-26
Executor: `paid-sonnet` · Needs: P06, P09, P12, P13 · Unblocks: P15

**Goal.** v0 block 3, the widget Curlew's conversation list will use.

**Read first:** `docs/design/swipe-bin.md` — the API, the state table, the motion table, the CSS
nodes. It is complete by its gate; anything you would have to choose is a gap: stop and report.

## Files

`src/priel-swipe-bin.{c,h}`, `src/priel-swipe-action.{c,h}`, `src/priel-swipe-bin-private.h`
(the test seam: put the widget into any state of the state table), `src/priel.h`,
`src/stylesheet/` as the spec lays out, `tests/swipe-bin.c`, `tests/swipe-bin-motion.c`,
`tests/reftests/swipe-bin/<state>.ui`, `demo/scenes/` scene 2 as `demo.md` describes it.

## Fixed by rule, not by the spec

- Settles are `AdwSpringAnimation`s that start with the finger's release velocity. Never a
  fixed-duration ease: throwing the velocity away is the defect of the TypeScript widget this
  replaces.
- Every action is a `GAction` name with a target. `GtkBuildable` works; types are final.
- Colours, opacities and radii come from CSS variables. `grep` finds no colour literal, no
  `0.55` and no radius in `src/priel-swipe-*.c`.
- Haptics through P06 at the moments the spec names.

## Gate

```bash
./dev/gates.sh core display visual
./dev/variants.sh all -- ./dev/gates.sh visual
./dev/headless-run --size 360x740 -- build/demo/priel-demo --scene=2 \
    --probe=/tmp/p.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/p.csv --assert handoff=0.9..1.1
./dev/headless-run --size 360x740 -- build/demo/priel-demo --scene=2 \
    --probe=/tmp/p.csv --replay=bench/traces/catch-settle.trace
python3 -I bench/analyse.py /tmp/p.csv --assert catch_jump=..1
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|0\.55|[0-9]+px' src/priel-swipe-*.c
./dev/check-symbols.sh && ./dev/girs-check.sh
```

`catch_jump` measures the handover at claim; the spring moving between touch-down and claim is intended (M10).

- **visual:** every state of the state table equals its reference, in light, dark, high contrast
  and high-contrast dark, and in RTL.
- **motion:** one test per row of the motion table, through the seam: the driver's parameters,
  the initial velocity, the clamp, the end value; the reduced-motion and animations-off columns.
- **display:** injected traces — a slow drag past the arm distance commits; one pixel short
  cancels; a reversal ends where the finger ends; a vertical drag scrolls the list; a drag
  towards a side without an action moves nothing.
- Handoff continuity 0.9 to 1.1 on the flick trace: the number that separates this widget from
  the one it replaces.
- gi-docgen builds both pages with their CSS-nodes sections.
