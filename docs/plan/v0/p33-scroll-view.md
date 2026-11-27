# P33 — `PrielScrollView`

Status: running since 2026-11-27 (P32 signed off the same day)
Executor: `paid-sonnet` · Needs: P32, P09, P12 · Unblocks: P26 · Does not block P23

**Goal.** `PrielScrollView` as `docs/design/scroll-view.md` specifies it, with the Ebb physics in
`behaviour/`, and the measurement of P31 repeated on it to see whether the gap closed.

**Read first:** `docs/design/scroll-view.md` — nothing here is yours to choose; a gap there means
stop and report. `docs/research/vibeos-smoothness.md` sections 3 and 4 for the licence rules.

## Files

`behaviour/ebb-fling.{c,h}` (the spline, MIT, with the AOSP attribution and NOTICE the research
note's licence section requires), `behaviour/ebb-fling-accumulate.{c,h}` or the same file,
`behaviour/tests/`, `src/priel-scroll-view.{c,h}` and its stylesheet file, `tests/` and
`tests/reftests/scroll-view/`, `demo/` (a `GtkListView` in the long list preset wrapped in it
behind a switch, nothing else), `po/`, `docs/results/`.

## Content

- The physics in `behaviour/` carry no visual, string or CSS name. Every threshold is a parameter,
  the Adwaita preset lives in `src/`.
- Fling vectors against AOSP `OverScroller` (and Spongy as oracle) as a core test: distance and
  duration at fixed velocities, the minimum and maximum, a stopped finger.
- Accumulation vectors for Android's flywheel, from the spec's "Accumulation" section
  (`OverScroller.java:425-431`, `AbsListView.java:4899-4924`): same direction while the old fling
  runs adds, opposite direction or a finished fling does not, a finger below 50 px/s drops it, the
  ±8000 px/s cap holds.
- Rubber band: `ebb_rubber_band` with the iOS multiplier; displacement is a translation of one
  node; a settle by `AdwSpringAnimation`.
- `GtkListView` with 1,000 rows, a `GtkListBox`, a `GtkTextView` and a viewport scroll, focus
  and keyboard scroll as stock.
- `PrielSwipeBin` rows and `PrielRefreshView` work inside and around it per the spec's rule.
  The tests are display-suite touches.
- Accessibility per the spec, in the `a11y` suite.
- **The measurement again.** The P31 runs with the demo's long list in `PrielScrollView`, on the
  6T by Pascal, logged beside the P31 rows. Whether the gap closed is stated in the report, not
  assumed.

## Gate

```bash
./dev/gates.sh
meson test -C build --suite core 'ebb fling' 'ebb fling accumulate' --print-errorlogs
./dev/headless-run -- meson test -C build 'scroll view' 'scroll view touches' --print-errorlogs
./dev/headless-run -- meson test -C build --suite visual --print-errorlogs   # scroll-view references
! grep -rnE 'css|snapshot|g_strdup|_\(' behaviour/ebb-fling*.c behaviour/ebb-fling*.h
grep -rn 'OverScroller' behaviour/ebb-fling.c | head -1       # the attribution is there
./dev/headless-run -- build/demo/priel-demo --scene=1 --quit-after=1
```

`./dev/gates.sh` includes `reuse lint`, which checks the AOSP and MIT notices.
