# P72 — Why Priel's scroll engine had no momentum

Status: fix in, device re-measurement open
Executor: `paid-opus` · Needs: P70 · Unblocks: P66

**Goal.** Pascal, 2026-11-28, on the 6T: Priel "hakt", GTK is smoother but sluggish, libspongy has
the most momentum and he likes it best (P70's report). Find the cause with a measurement, not a
guess, and fix it our own way. The shared fling spline was not a candidate: Priel and Spongy use
the same curve with the same constants, so the curve alone cannot explain less momentum.

## What the device said

Scene 1 (the bare long list), 360x740, `--replay` under a private headless compositor on the
phone, three repeats per cell, medians. `bench/traces/fling.trace` is one drag and a flick,
`vertical-scroll.trace` a slow drag; `travel` is the total content movement of the run, `coast_N`
the distance covered N ms after the release.

| trace | engine | fi p50 | fi p95 | fi max | dropped | ttp p50 | track p50 | travel | coast 500 | coast 2000 |
|---|---|---|---|---|---|---|---|---|---|---|
| fling | priel | 16.7 | 16.7 | 300.0 | 5 | 33.1 | 1.0 | **252** | **77** | **77** |
| fling | spongy | 16.7 | 16.7 | 300.0 | 5 | 33.2 | 1.7 | 611 | 417 | 438 |
| fling | gtk | 16.7 | 16.7 | 300.0 | 5 | 51.8 | 0.0 | 579 | 342 | 392 |
| vertical-scroll | priel | 16.7 | 16.8 | 300.0 | 5 | 31.6 | 0.0 | **346** | **69** | **69** |
| vertical-scroll | spongy | 16.7 | 16.7 | 300.0 | 6 | 31.3 | 0.0 | 378 | 101 | 101 |
| vertical-scroll | gtk | 16.7 | 16.7 | 300.0 | 6 | 29.7 | 0.0 | 471 | 156 | 177 |

Release velocity, read from the probe's `handed` column in the frame of the release: Priel handed
its spring **1610 px/s** on the fling trace and 750 px/s on the slow drag. Spongy and GTK do not
log a handed velocity, so the comparison is the distance, not the number.

**The frame times are identical.** Every engine sits at a 16.7 ms p50 and a 16.7–16.8 ms p95, with
the same five or six intervals above 1.5 periods — those are the compositor's, not the engine's.
Priel is not slower per frame and it is not dropping frames. What Pascal feels as "hakt" is the
coast: 77 px where Spongy coasts 438 and GTK 392, from a release the engine itself valued at
1610 px/s, which the AOSP curve turns into 444 px.

The shape per frame after the release (every 5th frame, ~83 ms apart, px):

```
priel    0  78  78  78  78  78  78  78 ...     dead after ~83 ms
spongy   0 151 246 316 362 395 417 430 437 438 ...
gtk      0 112 192 249 290 319 340 355 365 373 ...
```

So the fling starts correctly and is killed two frames later.

## The cause

`PrielScrollView` drives the adjustment and reads it back, so that a scroll from outside (keyboard,
focus, the scrollbar, an assistive tool) wins over a coast — the spec's row "Someone else writes
the adjustment". It told its own writes apart from a foreign one **by distance**: a value within
1 px of what it last wrote was the child rounding, anything further was someone else.

A `GtkListView` re-derives the scroll value from its anchor item in every allocation. The captured
backtrace of the write, on the device:

```
gtk_adjustment_configure
  <gtklistbase.c>
  gtk_widget_allocate            <- the child's own layout
  <libadwaita: AdwClampScrollable>
```

It landed 0.1–1.9 px off what the view had written, on **every frame** of the run, and past the
1 px tolerance it read as a foreign scroll: `stop_fling` fired at 97, 122, 174 px and then, two
frames after the release, with `flinging=1`. That call ended the coast at 78 px.

No tolerance fixes this. The size of the child's correction has nothing to do with whether it is a
foreign write — it depends on the row heights and the anchor, and it can be larger than any
distance a fling would survive.

### Why the test suite did not catch it

Every existing test used a `GtkListBox`, which scrolls through its parent's viewport and never
touches the adjustment. The engine coasts 100% of the AOSP distance on a list box, a text view, a
viewport, and even on a bare `GtkListView` driven through the test seam — the seam skips the touch
path, and without a drag the list view's anchor is already where the view wants it. Only a
**touch-driven fling on a `GtkListView`** reproduces it: 217 px where >600 is required.

## The fix

`src/priel-scroll-view.c`: judge the writer, not the distance. The view sets an `allocating` flag
around the one call that allocates its internal window, and `value_changed_cb` ignores anything
that arrives inside it. A scrollable child owns the value during its own layout; everyone else
still wins over a coast, exactly as before. The `written` field and its 1 px tolerance are gone.

No new constant, no value from libspongy, nothing in `behaviour/`. The spec gained one row under
"The gesture" saying what "someone else" is.

Two regression tests:

- `tests/scroll-view-touches.c` `/scroll-view/fling-coasts-on-a-list-view` — the same
  `fling.trace` on the stack an application really has (a `GtkListView` in an
  `AdwClampScrollable`). Fails at 217 px without the fix.
- `tests/scroll-view-motion.c` `/scroll-view-motion/m3-fling-full-distance-{list-view,list-box,clamped,varying}`
  — a fling of 1610 px/s must cover the full `ebb_fling_distance` for its velocity, whatever the
  child is. These compute the expected distance from the curve, so they carry no number of their own.

## What it measures after

**Not yet measured on the device.** The re-run of the matrix was killed when the phone dropped off
the network, and it has not come back since. What is proven is the test: the touch-driven fling on
a `GtkListView` goes from 217 px to past 600, and the seam tests cover the full
`ebb_fling_distance` for every child. The device table above is the before; the after needs one
more `run-each.sh` pass over the same six cells once the phone is up.

## The harness had to be fixed first

`--replay` had been written off as impossible on the phone (`docs/results/2026-11-28-device-notes.md`):
`bench/inject` needs mutter's RemoteDesktop, and `dev/headless-run` could not start a compositor
there. VibeOS keeps GNOME under `/opt/gnome-mobile`, and that `mutter` looks for its plugin under
`/usr/lib/aarch64-linux-gnu/mutter-51/plugins`, where there is none, so it exits at once;
`MUTTER_PLUGIN_DIR` does not move it. `gnome-shell --headless` takes the same four options, owns
the same bus names including RemoteDesktop, and works. `headless-run` now picks whichever
compositor is usable, overridable with `HEADLESS_RUN_COMPOSITOR`.

**One compositor per probe run.** Two runs inside one compositor lose the second injection: the
injector's primed touch slot is still down when the next session starts, its touch-down is
swallowed, and the probe records a run with zero events and zero travel. Taking the median over
repeats hides it — the first matrix looked like "spongy cannot fling" and "priel cannot drag",
which was the loop order, not the engines. Check `events` per CSV, never only the aggregate.
Both facts are in `dev/device.md` § 4a.

## Still open

- Pascal's own preset, scene 0, does not scroll at all under `--replay`: the content stays at
  −12 px for the whole run while the touches arrive. That is a separate defect of the refresh
  view's or the swipe bins' capture-phase claim, not of the engine, and it needs its own phase.
  Every number here is from scene 1.
- The remaining gap to Spongy on the slow-drag trace is not momentum but reach: Spongy and GTK move
  more content for the same finger travel. Worth a look once Pascal has felt the fix.
- The verdict is Pascal's, by finger, on the device. These numbers say the coast is back; they do
  not say it feels right.
