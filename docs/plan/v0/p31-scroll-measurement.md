# P31 — Scroll feel: VibeOS Software against the Priel demo

Status: done 2026-12-05: 0007 went go for the fling and the end on 2026-11-27; the stutter half was answered by P72/P74 and Pascal's verdict
Executor: **Pascal** (sudo for input-boost, the phone, the rating) and `paid-sonnet` (the A/B
build, the analysis) · Needs: P22 · Unblocks: nothing since 0007 · Does not block P23

**Since 2026-11-27.** Decision 0007 is go for the fling curve and the end of the content, drawn
from Pascal's device feedback, because no measurement can make GTK's hard-coded friction
reachable. This phase still runs the 2×2 for the stutter. Step 7 writes its verdict into 0007's
"Stutter" section, and the status line stays as it is.

**Goal.** Find out which factor makes VibeOS's Software list feel better than the Priel demo's
long list on the OnePlus 6T: the physics of the scroll view, the app's per-frame cost, or the GPU
clock. The answer decides whether Priel builds its own scroll view (P32, P33) or leaves scrolling
to `GtkScrolledWindow`. The plan is section 7 of the research note; this phase executes it.

**Read first:** `docs/research/vibeos-smoothness.md` (sections 1, 2, 7), `dev/device.md`,
`docs/results/template.md`, `bench/analyse.py --help`.

## Steps

1. **A/B build (S).** In the demo's preset 1 (the stock long list), a development-only way to
   put the same rows in a `GtkScrolledWindow` and in VibeOS's `SpongyScrollView`. A build option,
   off by default, VibeOS only, `demo/` only, never in `src/`, not installed. No Priel widget in
   either arm. If Spongy cannot be linked from the demo, say so and use the proxy of step 5.
2. **Same input (S).** `bench/inject` with `vertical-scroll`, `flick`, `slow-drag` and
   `catch-settle`: one run per trace and configuration, five repeats, the display at its native
   refresh.
3. **Four configurations (P, S).** Scroll view (GTK, Spongy) × input-boost (off, on at a 6T GPU
   step). **Pascal-owned:** enabling the service needs `sudo` on the phone, and so does picking
   the step (`INPUT_BOOST_GPU_HZ`, `input-boost.c:11-18`). The 6T switches state slowly
   (werkstatt `docs/workstation/oneplus-vibeos.md`); run one input-boost state per session.
4. **Record per run (S).** The probe CSV (`--probe`), the GPU frequency
   (`/sys/class/devfreq/*gpu/cur_freq`, 100 Hz sampler), the CPU frequencies, the row count, and
   which widgets are in the row. Rows go to `docs/results/` with configuration **C** for Priel
   on VibeOS and **D** for VibeOS's own widget.
5. **Read (S).** `analyse.py`: `touch_to_present` p50/p95 and `frame_interval` p95/max for
   latency and jank, `tracking_error` for finger tracking, `handoff` and the distance travelled
   500 ms, 1 s and 2 s after release on `flick.trace` for the fling curve. One run of stock
   Software under `sysprof` frame markers on the same trace confirms the proxy.
6. **Subjective column (P).** Pascal rates each configuration blind, A/B order randomised, by
   hand on the same trace. Kept apart from the numbers.
7. **Decide (S writes, P reads).** Apply the research note's decision rule and write
   `docs/decisions/0007-scroll-view-go-no-go.md` with `Status: go`, `Status: no-go` or
   `Status: fix-elsewhere`:
   - `tracking_error` and `touch_to_present` equal in the 2×2, and the fling or end-of-list
     behaviour differs: **go** (P32, P33).
   - `frame_interval` p95 worse with input-boost off and equal with it on: the clock. Do the
     VibeOS-side fix first (research option d), record **no-go** unless a gap remains with
     boost on.
   - the demo's p95 worse than the plain GTK list: the cost is in Priel's widgets
     (capture-phase hooks). **no-go**, with a defect for P14, P21 and P22.

## The condition for P32 and P33

**P32 and P33 start only on `Status: go`.** A go means a gap in the measurement that
`GtkScrolledWindow`'s own scrolling cannot close: the difference is in the fling curve or the
end-of-list behaviour, not in the clock and not in Priel's widgets. On no-go or fix-elsewhere,
P32 and P33 are skipped as P20 and P21 would have been, Curlew scrolls as stock, and the evidence
goes into the report as a follow-up for werkstatt's upstream log (an `Upstream (GTK, file by
hand)` issue, research option c). Pascal acknowledges a no-go.

## Gate

```bash
./dev/gates.sh core
grep -cE '^\| .* \| (C|D) \|' docs/results/*.md                          # ≥ 4 each, the 2×2
grep -cE '^Status: (go|no-go|fix-elsewhere)$' docs/decisions/0007-scroll-view-go-no-go.md   # 1
grep -c '^Signed off: ' docs/decisions/0007-scroll-view-go-no-go.md      # 1, by delegation (0008)
! grep -rn 'spongy' src/ behaviour/ meson.build | grep -v '^demo/'      # the A/B stays in demo/
```
