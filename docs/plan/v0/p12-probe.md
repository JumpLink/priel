# P12 — The measurement probe

Status: done 2026-11-25
Executor: `paid-sonnet` · Needs: P03, P11 · Unblocks: P14, P21, P25

**Goal.** A per-frame CSV of event time, frame time, presentation time and the animated value —
the in-app half of concept §3.4.

## Files

`demo/priel-probe.{c,h}`, `demo/priel-demo-window.c` (the switch, placed where `demo.md` says),
`bench/analyse.py`.

## Content

- `gdk_event_get_time` against `GdkFrameTimings` presentation time for touch-to-present; frame
  intervals during a gesture and its settle; content position per frame for tracking error;
  content velocity at release over finger velocity at release for handoff continuity (the
  scene logs the velocity it hands to a spring in a `handed` column; without it, the content
  velocity in the first settle frame, as for a coasting swipe); the position jump when a second touch catches a settle for interruptibility.
- `--probe=<csv>` and `--replay=<trace>` on the demo; `--replay` uses `bench/inject`.
- `bench/analyse.py <csv>` prints each metric with p50, p95 and max, and takes
  `--assert <metric>=<lo>..<hi>` so a gate is one command with an exit code.
- **It ships in the demo, never in a library** (concept §3.5).

## Gate

```bash
./dev/gates.sh
./dev/headless-run --size 360x740 -- build/demo/priel-demo --scene=1 \
    --probe=/tmp/probe.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/probe.csv            # prints all metrics; scene 1 is stock widgets
python3 -I bench/analyse.py /tmp/probe.csv --assert frames=1..    # at least one frame was logged
[ "$(nm -D build/src/libpriel-0.so | grep -ci probe)" = 0 ]
```
