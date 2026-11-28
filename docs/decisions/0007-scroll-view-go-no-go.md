Status: go

# 0007 — Scroll view: go for the fling and the end of the content

Date: 2026-11-27 · Written by the orchestrating session from Pascal's device feedback · Affects
P31, P32, P33

## Question

P31 asks which factor makes the demo's long list feel worse than VibeOS's own lists on the
OnePlus 6T: the physics of the scroll view, the app's per-frame cost or the GPU clock. Only a gap
in the physics justifies a Priel scroll view.

## Evidence

Pascal used the demo (preset 0, configuration **C**) on 2026-11-26 and 2026-11-27,
`docs/results/2026-11-26-device-notes.md`. Three separate complaints came out of it:

1. **"Zu träge."** He cannot wind up a fling, and the list stops too soon after he lets go.
2. **No feedback at the end of the list**, neither a stretch as on Android nor a spring as on iOS.
3. **"Hakelig, ruckelig"**, stutter while the finger is down and during the coast.

Complaints 1 and 2 are about the curve and the end of the content, not about frame timing:

- Touch scrolling in the demo is stock `GtkScrolledWindow`. Its kinetic deceleration is
  `DECELERATION_FRICTION 4` (`gtkscrolledwindow.c:169`, GTK 4.24) and its overshoot is a drawn
  glow capped at `MAX_OVERSHOOT_DISTANCE 100` (`:168`). No public API changes either.
- A faster clock makes the same curve smoother. It does not make the curve longer. Input-boost
  cannot answer complaint 1 or 2.

Complaint 3 matches the clock. A 100 Hz sampler read the lowest GPU step (257 MHz) in 8,830 of
8,845 samples while `input-boost.service` was disabled.

## Decision

**Go for P32 and P33, limited to the fling curve and the end of the content.** This is P31's first
rule ("the fling or end-of-list behaviour differs: go"), drawn from the device before the 2×2
measurement. The reason for drawing it early: no measurement result can make a hard-coded friction
constant reachable through public API, so the 2×2 cannot turn this into a no-go.

**Stutter stays with P31.** The 2×2 (scroll view × input-boost) still runs. Its outcome becomes
a VibeOS action (input-boost with a 6T step, research option d) or a defect for P14, P21 and P22.
It does not become a reason to change P32's scope. P32 and P33 must not try to fix frame pacing.

## What changes in the plan

- P32 starts now, P33 after P32's sign-off. Neither waits for P31's measurement.
- P31 keeps its steps. Its gate line for this file is satisfied. Step 7 now writes the stutter
  verdict into this file under "Stutter" instead of a new status.
- P32 gets one acceptance criterion from the device. On `flick.trace`, the distance travelled
  500 ms, 1 s and 2 s after release must be at least that of AOSP's `OverScroller` with the same
  release velocity. The test is in `bench/analyse.py`, and stock GTK is the lower reference.

## Stutter

Open: written by P31 step 7.

Signed off: 2026-11-28 (orchestrating session, by delegation per 0008: go, as Pascal decided on 2026-11-27; the stutter stays with P31)
