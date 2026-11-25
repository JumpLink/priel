# Conformance measurements

Where Priel's behaviour was compared with libadwaita's, and what the comparison showed.

## AdwSwipeTracker: velocity unit (P04)

**Question.** `adw-swipe-tracker.c` documents `end-swipe` velocity as px/s, but its code divides a
summed delta by a time difference in ms.

**Source reading.** `calculate_velocity` sums the `delta` of the history records after the first and
divides by `last_time - first_time`. `append_to_history` receives `offset` deltas in px from
`drag_update_cb`; only `gesture_update` divides by the swipeable's distance. Times are GDK event
times in ms. The reported velocity is therefore **px/ms**, and the thresholds `0.3` (touch) and
`0.6` (touchpad) are px/ms: 300 and 600 px/s.

**Measurement.** A real `AdwSwipeTracker` on a probe widget (distance 1000, snap points -1, 0, 1,
long swipes allowed), fed a constant 1000 px/s horizontal trace (8 ms steps) injected as touch
through `bench/inject`. `end-swipe` reported `velocity = -1.0`: 1 px/ms, sign negative for a
rightward drag with `reversed` off.

A second run with distance 500 reported 0. That is the overshoot clamp (`calculate_velocity` zeroes
a velocity that points past the last snap point), not a unit effect; the first run is the
measurement.

**Consequence.** `priel_adwaita_preset ()` states the flick velocity in px/s (300 and 600), the unit
of `EbbVelocity`. The touchpad value stays in scroll units per second, as the tracker reports it,
because `AdwSwipeTracker` feeds the touchpad velocity in scroll units too.
