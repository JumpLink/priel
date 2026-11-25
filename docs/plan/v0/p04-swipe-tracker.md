# P04 — `EbbSwipeTracker` and the Adwaita preset

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P02, P03 · Unblocks: P05, P07, P19

**Goal.** A `GObject` that owns gestures on a widget and reports begin, update and end — with the
Adwaita preset living in Priel, filled from `AdwSwipeTracker`'s source and nothing else.

**Read first:** `docs/design/adwaita-vocabulary.md` (swipe tracker); libadwaita's
`src/adw-swipe-tracker.c` as the shape to follow.

## Files

`behaviour/ebb-swipe-tracker.{c,h}`, `behaviour/ebb-swipe-tracker-private.h` (the test seam),
`src/priel-adwaita-preset.{c,h}` (internal), `behaviour/tests/tracker.c`,
`tests/tracker-display.c`.

## Content

- Composes stock `GtkGestureDrag` and `GtkEventControllerScroll`; gestures cannot be subclassed
  (`gtkgesture.h:38`). Touch drags in the **bubble** phase, as `AdwSwipeTracker`.
- One axis. Claims only after the drag threshold, and only when the first movement's dominant
  axis is its own. Each direction can be switched off; **a disabled direction is never claimed**,
  so an ancestor's gesture (the back swipe) gets the sequence untouched.
- `reversed` for RTL. Mouse drag off unless enabled. Reports the input device per event and never
  infers touch from width.
- A second touch on a running settle hands back the current value and velocity.
- Test seam: `ebb_swipe_tracker_feed_{begin,update,end}` with explicit timestamps, so widget
  tests are deterministic without a compositor. Injection covers what the seam cannot: claiming.
- **Adwaita preset:** drag threshold 16 px; mean velocity over 150 ms; flick 0.3 (touch) and 0.6
  (touchpad) in the tracker's own unit; touchpad base distance 400 and 300 px; scroll-orientation
  factor 1.2; arm distance `MAX (72 px, 0.35 × extent)`. **Measure the velocity unit first:** the
  source computes px/ms, the documentation says px/s. Feed a constant 1000 px/s trace into a real
  `AdwSwipeTracker`, print what `end-swipe` reports, and write the answer into
  `docs/results/conformance.md`. The preset follows the measurement.

## Gate

```bash
./dev/gates.sh core display
meson setup build-asan -Db_sanitize=address,undefined -Db_lundef=false -Dtests=true
./dev/gates.sh --builddir build-asan core display    # no leak, no error report
```

- Seam: the begin, update, end sequence and the release velocity for each corpus trace.
- Injected: a horizontal trace begins after 16 px; a vertical trace on a horizontal tracker
  reports nothing **and** the surrounding `GtkScrolledWindow`'s adjustment moved; a trace into a
  disabled direction reports nothing and a parent `AdwNavigationView` pops.
- `g_object_run_dispose` during a gesture is clean under ASan.
