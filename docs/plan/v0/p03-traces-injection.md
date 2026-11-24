# P03 — Trace corpus and touch injection

Status: done 2026-11-24
Executor: `paid-sonnet` · Needs: P00 · Unblocks: P04, P12, P24

**Goal.** Synthetic fingers that provably arrive as touch events. Every `display` test of a
gesture rests on this; if injection is hollow, so is each gate after it.

**Read first:** `projects/vibeos/tools/vibeos-headless-input` (werkstatt, the method: a mutter
RemoteDesktop session with a ScreenCast stream, `NotifyTouchDown`, 8 ms steps) and the header of
`dev/lib/headless-input.js`, which records that mutter 50 dropped touch events on a seat without
a touch device. mutter is 51.1 now; this phase settles which is true.

## Files

- `bench/traces/*.trace` — plain text, `t_ms x y [touch_id]`, a comment header naming the surface
  size and the intent. CC0.
- `bench/gen-trace.py` — parametric traces to the exact pixel, so boundary cases are generated,
  not drawn by hand.
- `bench/inject` — replays a trace as touch on the private compositor of `dev/headless-run`.
- `tests/touch-receiver.c` — a bare GTK window that counts `GDK_TOUCH_BEGIN/UPDATE/END`, records
  the source device, position and timestamps, and prints a summary.
- `bench/replay.c` — feeds a trace into the decision function, no compositor (suite `core`).
- `bench/stats.c` — p50, p95, max, frames over 1.5 refresh periods (the burst statistics of
  VibeOS's `extension/framelog.js`).
- `docs/results/README.md`, `docs/results/template.md` — one row per run: date, device,
  configuration (R, A, B, C, D), versions, the seven metrics of concept §3.4, and a subjective
  rating per scene **kept apart from the numbers**. Failed runs stay.

## Traces

Slow drag, flick, hesitation, diagonal, reversal mid-drag, vertical scroll, a second touch during
a settle, and generated boundary pairs (71 and 72 px at width 100; 139 and 140 at width 400;
299 and 300 px/s).

## Gate

```bash
./dev/gates.sh core                                  # replay over the corpus
./dev/headless-run --size 360x740 -- bench/inject --self-test bench/traces/slow-drag.trace
```

The self-test starts the receiver, injects, and passes only when: the receiver saw **touch**
events from a `GDK_SOURCE_TOUCHSCREEN` device (pointer emulation fails the test); at least 95 %
of the injected motion events arrived; position error at most 1 px; median interval 8 ± 2 ms.
It also tries a two-finger scroll and reports whether it arrives as a touchpad scroll — recorded,
not gated.

**Stop and report** if touch cannot be injected. Pointer events prove nothing about who claims a
touch sequence, so there is no silent fallback; Pascal decides what replaces it.
