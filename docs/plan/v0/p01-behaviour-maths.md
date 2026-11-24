# P01 — Behaviour maths: spring, velocity, rubber band

Status: done 2026-11-24
Executor: `paid-sonnet` · Needs: P00 · Unblocks: P02

**Goal.** The plain-C maths of the behaviour layer, each piece proven against libadwaita's.

**Read first:** `docs/design/adwaita-vocabulary.md` (springs, swipe tracker).

## Files

`behaviour/ebb-spring.{c,h}`, `ebb-velocity.{c,h}`, `ebb-rubber-band.{c,h}`,
`behaviour/tests/{spring,velocity,rubber-band}.c` (suite `core`),
`behaviour/tests/spring-conformance.c` (suite `display`: `AdwSpringAnimation` needs a widget).

## Content

- **Spring.** Closed form, underdamped and critically damped branches, with an optional clamp.
  It **retargets while running and keeps its velocity**. libspongy's `SpongySpring` is a
  reference to read, not to copy: own SPDX-MIT headers, no Android-derived code. Priel's widgets
  never call it — they settle with `AdwSpringAnimation`. It exists so the layer is complete for a
  consumer without libadwaita, and its conformance test is the evidence that sharing it is safe.
- **Velocity.** Two estimators over a time window, selected by a parameter:
  `EBB_VELOCITY_MEAN` (`AdwSwipeTracker`'s: sum of the deltas after the first sample over the
  time span) and `EBB_VELOCITY_LEAST_SQUARES` (libspongy's). Window length and idle gap are
  parameters; no default lives here.
- **Rubber band.** `ebb_rubber_band (amount, d)` is exactly libadwaita's
  `(1 − 1/(1 + amount·d)) / d`. No second formula.
- No allocation, no global state, no process-wide density.

## Gate

```bash
./dev/gates.sh core display
```

- **Spring conformance** against `adw_spring_animation_calculate_value` and
  `_calculate_velocity`: params (1, 1, 1000), (0.8, 1, 400), (1, 0.5, 500); initial velocities
  0, ±500, ±3000 px/s; extent 360 px; sampled every 1 ms until both rest. Position within 0.5 px,
  velocity within 1 %, with and without clamp. A failure is a **stop**: report it, do not widen.
- Retargeting mid-flight leaves position and velocity continuous (difference below 1e-6).
- Velocity: a constant-velocity trace is recovered within 1 % by both estimators; a trace that
  stops reports zero after the idle gap; on a decelerating trace the two estimators differ, and
  the test pins both values so nobody swaps them unnoticed.
- Rubber band: with `d = 0.1 × 72` the output stays below 10 px for any input and matches five
  hand-computed values.
