# Preset 1 platform baseline (P22)

Stock widgets only (`--scene=1`: Long List on, no Priel widget), the 1,000-row list, headless
mutter at 360x740, 60 Hz. Taken with `priel-demo --probe` and `bench/analyse.py`.
Commit: the P22 branch after `fix(demo): build the first store from the long list switch`.

| Trace | Frames | frame_interval p50 / p95 / max (ms) | touch_to_present p50 / p95 / max (ms) | tracking_error p50 / max (px) | handoff |
|---|---|---|---|---|---|
| vertical-scroll | 117 | 16.67 / 16.67 / 116.67 | 29.7 / 32.7 / 33.1 | 0 / 0 | 0.61 |
| flick | 100 | 16.67 / 16.98 / 116.67 | 30.5 / 30.5 / 30.5 | 26.7 / 40.0 | 0.00 |

The 116.67 ms maximum is the first frame of each run (window mapping), not a stall in the scroll.

No earlier preset-1 baseline is logged in `docs/results/`, so there is nothing to compare
against here. These numbers are the reference for P25. The headless run measures the compositor
path only; touch to photon needs the camera (P25).
