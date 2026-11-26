# P21 — `PrielRefreshView`

Status: done 2026-11-26
Executor: `paid-sonnet` · Needs: P06, P09, P12, P20 · Unblocks: P22

**Goal.** v0 block 4, built on the approach P19 proved and the look P20 fixed.

**Read first:** `docs/design/refresh-view.md` and `docs/decisions/0002-refresh-feasibility.md`.
The spec is complete by its gate; anything you would have to choose is a gap: stop and report.
`demo/prototypes/refresh-spike.c` shows the mechanism; do not copy its lack of structure.

## Files

`src/priel-refresh-view.{c,h}`, `src/priel-refresh-view-private.h` (the seam),
`tests/refresh-view.c`, `tests/refresh-view-motion.c`, `tests/a11y-refresh-view.c`,
`tests/reftests/refresh-view/<state>.ui`, `demo/scenes/` scene 3 as `demo.md` describes it.

## Fixed by rule

- Touch only. Touchpad overscroll is the concept's P1 and out of scope.
- `AdwSpinner` for progress, `AdwSpringAnimation` for every settle, started with the release
  velocity. No colour, opacity or radius literal in C.
- Announcements through `priel_announce ()`; haptics through P06.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-refresh-spike --self-test   # still green
./dev/headless-run --size 360x740 -- build/demo/priel-demo --scene=3 \
    --probe=/tmp/r.csv --replay=bench/traces/pull-release-early.trace
python3 -I bench/analyse.py /tmp/r.csv --assert handoff=0.9..1.1
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|0\.55' src/priel-refresh-view.c
./dev/check-symbols.sh && ./dev/girs-check.sh
```

The handoff is measured from the velocity the widget hands to its spring (probe column `handed`), not from the first settle frame. A critically damped spring changes velocity within one 16.7 ms frame and the probe rounds to whole pixels, so a frame difference scatters between 0 and 2 on the same trace. The real continuity check is the fine-stepped M-test in `tests/refresh-view-motion.c`.

- **display:** every row of P19's trace table, now on the real widget. A pull to the arm
  distance and release emits `refresh-requested` exactly once; one pixel short emits nothing.
- **motion:** one test per row of the motion table, including `refreshing` flipped before the
  gap has opened and `refreshing` set by the app.
- **visual:** every state equals its reference in all four colour variants and in RTL.
- **a11y:** busy state while refreshing; the announcement text and priority through the seam;
  large text.

Append what the widget had to do around `GtkScrolledWindow` to
`docs/decisions/0002-refresh-feasibility.md`, and list it in the report for werkstatt's G1.
