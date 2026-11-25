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

## Ebb's tracker against AdwSwipeTracker (P05)

`tests/conformance-tracker.c` drives a real `AdwSwipeTracker` on an `AdwSwipeable` fixture
(`tests/adw-swipeable-fixture.c`, snap points -20..20, long swipes, distance = 2 x arm, so the
midpoint sits on Priel's arm distance) and feeds the same injected touch events to an Ebb tracker
through its test seam. 13 traces x widths 100, 360, 400 = 39 cases, touch only. Both trackers see
identical events in one pass, so every row of one case comes from one injection.

| Row | Compared | Tolerance |
|---|---|---|
| begin | whether, and on which touch update | exact |
| offset | per update | 0.5 px |
| velocity | at release, px/s (Adw reports px/ms, x1000) | 4 % |
| outcome | snap point Adw ends on against `ebb_settle_direction` | exact |

**Mapping.** `AdwSwipeTracker` counts progress from its claim (16 px into the touch); Ebb counts
from touch-down. The test shifts Ebb's offset by the touch offset just before the claiming event.
Changing Ebb instead broke P04's "begins after the threshold" decision.

**Velocity tolerance 4 %.** Five identical replays of every case through `AdwSwipeTracker` alone
spread its velocity by up to 3.5 % (slow-drag w360), 2.8 % (flick w360), 2.2 % (reversal w400):
compositor event coalescing, not the tracker. A 2 % tolerance cannot be met by any implementation;
Pascal set 4 % on 2026-11-25. Ebb's own spread was up to 2.0 %.

**Outcome not compared on two named cases.** `boundary-299-pxs` and `boundary-300-pxs` at width
400 sit on Adw's 300 px/s threshold and Adw itself ends on a different snap point between
identical runs. Their velocity is still compared. No other case is exempt.

## What differed, and what was fixed

1. **Reversal.** A swipe reversed past the start commits the opposite snap point in Adw, Ebb
   cancelled. `get_end_progress` (`adw-swipe-tracker.c:441`) projects the release along the
   velocity and `find_point_for_projection` (`:380`) picks the neighbouring point. Fix:
   `ebb_settle_direction` (`behaviour/ebb-decision.c`), switched on by the preset field
   `flick_reverses`, set only by the Adwaita preset. `ebb_decide` is untouched. The projection
   counts from the claim, like the offset mapping above. Whether swipe rows with actions cancel
   instead is decided in P13 after the P08 thumb test.
2. **Velocity window.** Ebb added a sample at touch-down (`ebb_swipe_tracker_feed_begin`);
   `AdwSwipeTracker` records motion updates only (`drag_update_cb`, `:670`), and
   `calculate_velocity` (`:315`) drops the first record's delta. Adw trims its history from the
   release time (`gesture_end` `:504` calls `trim_history` `:281`, keeping `time >= release - 150`);
   Ebb trimmed from the newest sample. This caused the gaps up to 5.5 % on
   `boundary-300-pxs/w400`, visible under ASan timing. Fix: preset field `velocity_from_release`
   (Adwaita preset only). Unit test `/ebb/velocity/from-release-edge` covers a sample exactly on
   the window edge.

## Result

All 39 cases agree. `boundary-300-pxs/w400`, 6 runs each: normal build 300.0/300.0 every run;
ASan/UBSan build 297.2 to 302.9, Adw and Ebb identical every run.

Follow-up for werkstatt: upstream candidate G2 (`AdwSwipeTracker` documents velocity as px/s but
reports px/ms; its outcome flips between identical runs near the velocity threshold).
