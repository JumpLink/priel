# P02 — The commit decision as a pure function

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P01 · Unblocks: P04

**Goal.** `commit`, `cancel` and `armed` decided by a function of offset, velocity, extent, input
device and a preset — testable with no display and no GTK.

## Files

`behaviour/ebb-preset.h`, `behaviour/ebb-decision.{c,h}`, `behaviour/tests/decision.c`.

## Content

`EbbPreset` carries every threshold and **no values**: drag threshold; arm distance as
`MAX (abs_px, fraction × extent)`; flick velocity per device class (touchscreen, touchpad);
velocity estimator, window and idle gap; touchpad base distance and scroll-orientation factor.
There is no axis-lock angle and no settle duration: `AdwSwipeTracker` has neither, so the Adwaita
preset could not fill them.

- `ebb_is_armed (offset, extent, preset)` — distance only. This is what the eye sees while the
  finger is down.
- `ebb_decide (offset, velocity, extent, device, preset)` — at or above the flick velocity the
  **direction of the velocity** decides: along the offset commits, against it cancels. Below it,
  `ebb_is_armed` decides. This is `AdwSwipeTracker`'s rule for two snap points, with Priel's arm
  distance in place of the midpoint.

## Gate

```bash
./dev/gates.sh core
```

The tests define their own preset (72 px, 0.35, 300 px/s). Reminder's `swipeOutcome` vectors pass
verbatim: 72 px commits at width 100, **71 does not**; 140 commits at width 400, **139 does not**.
Flick cases: 20 px with +300 px/s commits, with +299 does not, with −300 cancels; 200 px of 400
with −300 px/s cancels although it is armed. Every case runs for both device classes.
`nm build/behaviour/libebb.a | grep -ci gtk` prints 0 for these objects.
