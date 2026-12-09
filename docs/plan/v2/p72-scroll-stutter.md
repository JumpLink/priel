# P72 — Why Priel's scroll engine had no momentum

Status: done 2026-12-05: P72 and P74 measured on the device, and Pascal confirmed both stutters gone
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
path, and without a drag the list view's anchor is already where the view wants it. On the device,
only a **touch-driven fling on a `GtkListView`** reproduces it: 217 px where >600 is required.

## The fix

`src/priel-scroll-view.c`: judge the writer, not the distance. The `written` field and its 1 px
tolerance are gone; `value_changed_cb` ignores a write that arrives **inside a frame**, which the
view brackets with the frame clock's `before-paint` and `after-paint`. A scrollable child owns the
value during its own layout; everyone else still wins over a coast, exactly as before.

Why that bracket is the rule and not a trick: GDK pauses event delivery for the whole frame and
runs update, layout and paint inside a single main loop callback, so a write that lands in between
can only come from the widgets producing the frame. Keyboard, focus, the scrollbar and an
assistive tool all reach the adjustment from a dispatched event or action, which is never inside a
frame. Measured phase order, with the child's write in the middle:

```
before-paint · update · [the child writes 426.00 over the fling's 427.3] · layout · paint · after-paint
```

Both phases are emitted on every frame without being requested — `flush-events` and
`resume-events`, which would bracket the frame even more tightly, are not, and requesting them
would schedule frames the view does not need.

**The first attempt was narrower and only looked right.** It set the flag around the view's own
`gtk_widget_allocate` of its internal window. That caught the real `GtkListView` — but by luck:
the list view also calls `gtk_adjustment_configure`, which dirties the view's own allocation and so
pulls the next correction inside that call. A child that corrects the value without changing
`upper` or the page size re-allocates alone, through GTK's `ensure_allocate`, and never enters the
view's `size_allocate` at all. The synthetic child below coasts 28 px of 444 (6%) under that
version and 444 px under this one.

No new constant, no value from libspongy, nothing in `behaviour/`. The spec gained one row under
"The gesture" saying what "someone else" is.

Three regression tests:

- `tests/scroll-view-motion.c` `/scroll-view-motion/m3-fling-full-distance-snapping` — a scrollable
  test child that does what a `GtkListView` does: re-derive the value from its anchor row in every
  allocation and write it back, here on a 4 px grid, so the correction is bounded, sub-row, and
  indistinguishable by distance from a scroll made from outside. This is the host-independent one:
  **28 px of 444 (6%) before, 444 px after**, on the workstation. It is also the test that caught
  the narrower first attempt.
- `tests/scroll-view-touches.c` `/scroll-view/fling-coasts-on-a-list-view` — the same
  `fling.trace` twice, once on a child that leaves the adjustment alone and once on the stack an
  application really has (a `GtkListView` in an `AdwClampScrollable`), and the second must come
  within 80% of the first. On the device: **30% without the guard, 104–106% with it**; a real
  `GtkListView` does not misbehave on the workstation, which is why the synthetic child above
  exists.

  It compares the two children instead of naming a distance because the velocity the trace hands
  over depends on how the frames fall across its move events: the same trace, same binary, gives
  the 6T anything from 582 to 622 px where the workstation reaches 656. An absolute bound would
  have to swallow that jitter and would then be loose enough to pass the bug. For the same reason
  the sibling `/scroll-view/fling-coasts-after-the-lift` now asks for >500 px instead of >600: it
  measured 616.7 px on the device, inside its own jitter band of the old bound, and a cut coast is
  ~200 px either way.
- `tests/scroll-view-motion.c` `/scroll-view-motion/m3-fling-full-distance-{list-view,list-box,clamped,varying}`
  — a fling of 1610 px/s must cover the full `ebb_fling_distance` for its velocity, whatever the
  child is. These read the friction and ppi from `priel_adwaita_scroll_preset`, so they carry no
  number of their own.

`/scroll-view-motion/foreign-write-stops-fling` still passes: a write from the test's own main
loop, between frames, stops the fling as the spec asks.

**What the bracket gives up.** One kind of genuinely foreign write does land inside a frame: an
application animating the adjustment from its own tick callback, which GDK runs in the frame's
`update` phase. A fling now outlives that instead of yielding to it, and the two write over each
other until the fling ends. Nothing in Priel or its demos does this, and the alternative — asking
the child to declare its corrections — needs an API a `GtkListView` does not have. If it ever
matters, the discriminator to add is the writer's identity, not another tolerance.

## What it measures after

The same six cells on the phone, same procedure as the before table, scene 1, three repeats,
medians:

| trace | engine | fi p50 | fi p95 | fi max | dropped | travel | coast 500 | coast 2000 |
|---|---|---|---|---|---|---|---|---|
| fling | priel | 16.7 | 16.7 | 300.0 | 5 | **646** | **436** | **467** |
| fling | spongy | 16.7 | 16.7 | 350.0 | 5 | 615 | 424 | 442 |
| fling | gtk | 16.7 | 16.8 | 300.0 | 5 | 574 | 340 | 389 |
| vertical-scroll | priel | 16.7 | 16.8 | 300.0 | 6 | **406** | **120** | **120** |
| vertical-scroll | spongy | 16.7 | 16.7 | 300.0 | 6 | 381 | 104 | 104 |
| vertical-scroll | gtk | 16.7 | 16.7 | 300.0 | 5 | 471 | 155 | 177 |

The coast Pascal was missing: **77 → 467 px** on the flick, **69 → 120 px** on the slow drag, with
the release velocity unchanged (1658 px/s against 1610 before, inside the trace's own jitter). Priel
now carries further than libspongy on both traces — 467 against 442, 120 against 104 — which is what
he said he wanted from it. Frame times did not move, because they never were the problem: 16.7 ms
p50 on every row, before and after, for all three engines.

The same matrix on the workstation under `./dev/headless-run`, scene 1, three repeats, medians,
with the fix reverse-applied for the pre-fix rows:

| trace | engine | fi p50 | fi p95 | drop | handed | travel | coast 2000 |
|---|---|---|---|---|---|---|---|
| fling | priel, pre-fix | 16.7 | 16.7 | 2 | 1682 | 657 | 479 |
| fling | priel | 16.7 | 16.7 | 2 | 1667 | 649 | 471 |
| fling | spongy | 16.7 | 16.7 | 3 | n/a | 633 | 459 |
| fling | gtk | 16.7 | 16.7 | 3 | n/a | 572 | 386 |
| vertical-scroll | priel, pre-fix | 16.7 | 16.7 | 2 | 750 | 403 | 117 |
| vertical-scroll | priel | 16.7 | 16.7 | 3 | 750 | 403 | 117 |
| vertical-scroll | spongy | 16.7 | 16.7 | 2 | n/a | 391 | 105 |
| vertical-scroll | gtk | 16.7 | 16.7 | 3 | n/a | 471 | 177 |

Read it for what it is: **the defect does not reproduce on the workstation**, where pre-fix and
fixed measure the same and a healthy Priel already led libspongy. So these rows say only that the
fix costs nothing, and the host that showed the symptom is the only host that could show it gone.
What makes the fix provable anywhere is the snapping test, 28 px against 444.

## The harness had to be fixed first

`--replay` had been written off as impossible on the phone (`docs/results/2026-11-28-device-notes.md`):
`bench/inject` needs mutter's RemoteDesktop, and `dev/headless-run` could not start a compositor
there. VibeOS keeps GNOME under `/opt/gnome-mobile`, and that `mutter` looks for its plugin under
`/usr/lib/aarch64-linux-gnu/mutter-51/plugins`, where there is none, so it exits at once;
`MUTTER_PLUGIN_DIR` does not move it. `gnome-shell --headless` takes the same four options, owns
the same bus names including RemoteDesktop, and works. `headless-run` now **starts** each candidate
in turn until one opens its Wayland socket, overridable with `HEADLESS_RUN_COMPOSITOR`. Choosing by
`command -v` instead — the first version of that fallback — left the phone exactly where it had
been, because the 6T does have a mutter and it is the one that exits.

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
- GTK still moves more content than either for the same finger travel on the slow-drag trace (471
  against Priel's 406 and Spongy's 381). That is reach, not momentum, and it is the one row where
  Priel is not in front. Worth a look once Pascal has felt the fix.
- Why the device's `GtkListView` drifts 0.1–1.9 px per frame and the workstation's lands on the
  value it was given. The fix does not depend on the answer — it ignores the child's correction
  whether it is zero or two pixels — but the asymmetry is unexplained, and it is why the
  host-independent guard had to be a purpose-built child.
- The verdict is Pascal's, by finger, on the device. These numbers say the coast is back; they do
  not say it feels right.

## P74 — the last pixels before it stops

Pascal's verdict on P72: the momentum is back, he still prefers libspongy, and on both engines —
more on Priel — the list is "hakelig" just before it stops. That is a different quantity from
coast: not how far the content travels, but how its **last** steps get smaller. A deceleration
curve read out on a coarse grid arrives with its steps out of order, and the eye reads that as a
catch.

Two causes, both in how the position reaches the screen.

**The child rounds the value away.** `GtkListView` writes back the exact floor of the value inside
the same frame — workstation `622.531 → 622.000`, device `618.624 → 618.000`. The view asked for a
third of a pixel and the child put the content on a whole one. `PrielScrollView` now remembers the
value it wrote (`Axis.want`), treats the difference to the adjustment as the child's rounding,
bounded by the preset's `child_quantise_px`, and carries it in its own translation; a drag or a
fling starts from that position, not the child's. Frame intervals were never the problem here
either: a clean 16.6–16.7 ms throughout.

**The measurement could not see the grid it was about.** The carry only buys anything where a
logical pixel has parts, and a headless compositor draws at scale 1 — on *both* hosts, which is why
the first device matrix showed the carry doing nothing. `gdk_surface_get_scale` returned 1 on the
phone too, and `GDK_SCALE=3` does not reach it on Wayland. `PRIEL_DEVICE_SCALE` now overrides the
one place the scale is read, as libspongy's `SPONGY_DENSITY` does (`spongy-gtk.c:104`). The before
column of the table below is therefore the P72 CSVs converted ×3, which is what their logical
positions were shown as on the real screen.

The end of the run-out in **device** pixels, both traces, scene 1 on the 6T, three repeats,
medians. `q` is the
smallest step the content ever takes — its visible grid. `up` is how often, over the last 20 moving
frames, a step is *larger* than the one before it; 0 is a monotone run-out. `worst` is the largest
such increase.

| trace | engine | q before | q after | up before | up after | worst before | worst after |
|---|---|---|---|---|---|---|---|
| fling | priel | 3 | **1** | 3 | **0** | 3 | **0** |
| fling | spongy | 3 | 3 | 0 | 0 | 0 | 0 |
| fling | gtk | 3 | 3 | 0 | 0 | 0 | 0 |
| vertical-scroll | priel | 3 | **1** | 2 | **0** | 3 | **0** |
| vertical-scroll | spongy | 3 | 3 | 1 | 2 | 63 | 42 |
| vertical-scroll | gtk | 3 | 3 | 0 | 0 | 0 | 0 |

Priel's tail now runs out on single device pixels where libspongy and GTK still step three at a
time, and the steps no longer go back up: `16 15 14 12 12 11 10 9 8 7 7 6 5 5 4 3 3 2 2 1` against
P72's `15 18 12 15 12 12 12 9 9 6 9 6 6 6 3 3 3 3 3 3`. One of the three fling repeats keeps a
single +1 device-pixel bump, which is a third of what the grid used to be; on the slow drag two
repeats of three are clean and the third has one. Spongy's own monotonicity is not quantisation —
with a scrollable child it returns before its device rounding (`spongy-gtk.c:461`); it comes from
the values it writes, and on the slow drag they are not monotone either: a 42-device-pixel jump
back up where the drag hands over to the fling, in every repeat. That handover is the one thing
libspongy does visibly worse than Priel here, and it is a plausible part of what Pascal feels on
*both* engines.

**The pinned header was right to be suspected, and would have got worse.** The carry translates the
whole pane, and `PrielPinnedHeader`'s copy rides inside it — but the carry belongs to the content,
and the strip holds a place against the *viewport*. Reverse-applied, the new test
`/pinned-header-motion/h13-tail-holds-the-strip` shows the strip stepping a whole logical pixel up
and down on 22 of 50 frames of a tail, i.e. the fix would have created exactly the P56 jitter
Pascal suspected. The strip takes that part of the translation back out when it draws; a band or a
bounce stays in, because there the viewport itself leans (h9 still passes).

Guards: `/scroll-view-motion/m3-fling-tail-finer-than-child` samples the drawn position per frame
from the frame clock's `after-paint` and defines the tail by distance, not frame count, so it does
not depend on the frame rate. With the carry: 7 moving frames, largest step 2 px. Stubbed out: 2
frames, 4 px steps.

### Still open after P74

- The one remaining +1 device-pixel bump in one repeat of three. It is inside the trace's own
  jitter at this size, and finding out would need per-frame velocity from the device, not the
  drawn position.
- `PRIEL_DEVICE_SCALE` is a measurement seam in shipping code. It is read once, in one function,
  and defaults to the surface — but if the harness ever needs a second such override, the pair
  belongs behind one explicit "this process is being measured" switch rather than two env vars.
- Upstream-worthy, not filed: `gdk_surface_get_scale` reporting 1 under a headless compositor
  means no GTK scroll implementation can be measured on its real grid without a real monitor, and
  `GDK_SCALE` does not reach it on Wayland. Worth a GTK issue by hand.

## P75

P75's libspongy port was stopped on 2026-11-30, before a line of it was written, because all three
demos then felt good on the device; no branch holds port work, only the probe fix in the demo.
