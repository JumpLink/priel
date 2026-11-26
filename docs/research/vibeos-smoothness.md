# Why VibeOS apps feel smoother than the Priel demo

Question: on the OnePlus 6T, VibeOS's Software app feels like the content sticks under the finger. The
Priel demo list does not. Why, and how does Priel adopt it and stay Adwaita/HIG, stock GNOME/Phosh and
VibeOS compatible?

Sources (all read, none modified): VibeOS `libspongy/` (`spongy.c`, `spongy-gtk.c`), `boost/input-boost.c`,
`patches/mutter/`; GTK 4.24.1 `gtk/gtkscrolledwindow.c` and `gtk/gtkkineticscrolling.c` (gitlab raw, tag
4.24.1) plus `gtk/gtkgestureswipe.c` (local checkout, 4.23.2+); AOSP `OverScroller.java`,
`ViewConfiguration.java`, `RecyclerView.java` (android.googlesource.com, main); Priel `behaviour/`, `src/`,
`demo/`, `bench/`.

## Verdict in five lines

1. The *tracking* code is not where Spongy wins. Both Spongy and GtkScrolledWindow apply the finger
   position per touch event, with no resampling and no prediction. Do not expect a port of the drag
   path to change how it sticks.
2. Spongy differs in how motion *ends*: Android fling spline (long, front-loaded), least-squares
   velocity, a spring stretch at the ends, and content that stays under the finger past the end.
   GTK flings with a plain exponential and, on touch, never moves the content past the end.
3. The GPU clock cannot explain *Software vs Priel*: input-boost is installed but disabled on the 6T,
   so both apps run at the same 257 MHz floor. It can explain "both feel worse than on the S10e".
4. Whether Priel's own widgets cost frames (capture-phase gestures, probe controllers, swipe rows) is
   unmeasured. The measurement plan (section 5) decides it before any port.
5. Ebb already has the pieces for a port: an LSQ estimator, a spring, a rubber band. It lacks a fling
   curve and a scroll view.

## 1. What Spongy does that GtkScrolledWindow does not

| Aspect | GtkScrolledWindow 4.24.1 | SpongyScrollView |
|---|---|---|
| Event application | per event: `drag-update` sets the adjustment (`gtkscrolledwindow.c:978-1013`, `_set_adjustment_value` `:3300-3345`) | per event too: `drag_update` calls `spongy_list_move` then `sync_offset` (`spongy-gtk.c:313-320`), and a tick callback each frame (`:142-157`) |
| Resampling or prediction | none | none. Pointer history folded by GDK is replayed into the velocity tracker (`spongy-gtk.c:298-312`); touches arrive one by one |
| Slop | claims at GTK's drag threshold (`:992`), then the content jumps by the whole offset (`dy = drag_start - offset`, `:1004-1011`) | slop of 8 dp is subtracted, so the content starts at 0 and stays slop behind the finger for the whole drag (`spongy.c:822`, `spongy-gtk.c:110`) |
| Stopping a fling | `drag-begin` cancels the tick (`:948-950`); the finger takes over | a touch during a fling drags at once, without slop (`spongy.c:762-767`, `spongy-gtk.c:275-277`) |
| Velocity | `GtkGestureSwipe`: last event minus first event of a 150 ms backlog (`gtkgestureswipe.c:45`, `:161-192`), i.e. a mean | least-squares quadratic over 100 ms, zero if the last move is older than 40 ms (`spongy.c:404-405`, `:464-488`) |
| Fling curve | exponential, `v(t)=v0*e^(-4t)`, friction 4/s (`:182`; `gtkkineticscrolling.c` `gtk_kinetic_scrolling_new` `:85`, `_tick` `:181`); reaches `v<0.1` px/s before it stops, so the tail is long and thin | Android spline from `OverScroller`: `SCROLL_FRICTION 0.015`, `INFLEXION 0.35`, 100-sample spline (`spongy.c:279-393`); min 50 dp/s, max 8000 dp/s (`spongy-gtk.c:111-112`) |
| Frame clock | `gtk_widget_add_tick_callback`, frame time (`:3350-3395`) | the same, frame time, tick only while something moves (`spongy-gtk.c:142-163`) |
| End of list | touch: `unclamped` value may go 100 px past the end (`:181`, `:3310-3312`), but `gtk_adjustment_set_value` clamps (`gtkadjustment.c:371`), so only the CSS overshoot node is drawn (`:2010-2040`) | pull is damped and the content is re-rendered stretched; release springs back (`spongy.c:36-130`, `spongy-gtk.c:496-690`) |
| Press feedback | `:active` at once | `:active` after 100 ms without scrolling, so a scrolling finger does not flash its row (`spongy-gtk.c:189-228`) |
| Non-scrollable child | n/a | moved by allocation, rounded to device pixels (`spongy-gtk.c:1-10`) |

Only two items are plausibly felt as "sticking": the Android spline (the list keeps moving where the
finger left it, for a predictable time) and the stretch (the finger keeps a grip past the end). The
slop is the opposite: Spongy lags the finger by 8 dp on purpose, GTK jumps.

The mutter patches on the phone (`projects/vibeos/patches/mutter/0001-0005`) deal with blur buffers,
output power, logical size, orientation inhibit and a window-actor sync on size change. None touches
frame timing or input.

### The GPU

`input-boost.c:1-20` raises the GPU floor while a finger is down. On the 6T the service is installed but
disabled, the GPU rests at 257 MHz (steps 257-710 MHz) and the 572 MHz default floor is not a 6T step.
This applies equally to Software and Priel, so it does not separate them. It matters for the comparison
with the S10e and for any heavy frame (blur, large rows).

## 2. Where Ebb is behind

| Piece | Ebb | Spongy / Android |
|---|---|---|
| Velocity | LSQ exists: `ebb-velocity.c` `estimate_least_squares`. The Adwaita preset picks `EBB_VELOCITY_MEAN`, 150 ms (`src/priel-adwaita-preset.c:41-43`) to match `AdwSwipeTracker` | LSQ over 100 ms, 40 ms stopped rule |
| Swipe sampling | `feed_update` adds a sample per `drag-update` (`ebb-swipe-tracker.c:feed_update`), claims at `drag_threshold` 16 px (`priel-adwaita-preset.c:35`) | slop 8 dp, offset starts at 0 |
| Spring | closed form, same maths as `AdwSpringAnimation` (`ebb-spring.h`) | Android spring (damped, closed form) |
| Rubber band | `ebb_rubber_band` (`ebb-rubber-band.c:7-15`), used by `PrielRefreshView` (`priel-refresh-view.c:135-161`) | `spongy_edge_damp` (`spongy.c`, linear 0.016 + exp 0.016) |
| Fling | none: a swipe ends in a spring to a target | spline, plus accumulate, plus absorb into the stretch |
| Scroll view | none: the demo list is a stock `GtkScrolledWindow` (`demo/scenes/priel-demo-scene.c:21,78`) | `SpongyScrollView` |
| Capture-phase touch hooks | refresh view claims in capture phase (`priel-refresh-view.c:875`), the swipe bin's probe adds capture drag and scroll controllers (`src/priel-swipe-bin.c:1043,1048`), and the probe has a capture legacy controller (`demo/priel-probe.c:193`) | none on the path |

Ebb is not behind on the drag path. It is missing the whole kinetic layer, and the demo scrolls through
GTK's, which is the weaker one.

## 3. Licence

| Item | Licence | Evidence |
|---|---|---|
| VibeOS incl. libspongy, input-boost | MIT, Copyright (c) 2026 pulpoff | `projects/vibeos/LICENSE`; `README.md:228-230`. No SPDX headers in `spongy.c`, `spongy-gtk.c`, `input-boost.c` |
| AOSP-derived content | Apache-2.0 | `README.md:230` names icons, images and tables converted from AOSP. `spongy.c` itself ports `OverScroller`, `VelocityTracker` and `EdgeEffect` constants (`spongy.c:36-47`, `:279-393`, `:402-488`) |
| Ebb | MIT | `behaviour/*.c` SPDX header |
| Priel widgets | LGPL-2.1-or-later | `LICENSES/`, `REUSE.toml` |

Verdict:

- **Copy or port from libspongy into Ebb: allowed.** MIT permits it. Keep the copyright line
  ("Copyright (c) 2026 pulpoff") and the MIT text next to the copied code, and add an SPDX
  `SPDX-FileCopyrightText: 2026 pulpoff` line in each file.
- **The physics are Android's.** Apache-2.0 sources sit under the MIT wrapper. The safer route is to
  write the Ebb code from the AOSP source (Apache-2.0: attribution and NOTICE), using Spongy only as a
  reading aid and test oracle. Numbers (friction, inflexion, tension) are facts, not expression.
- **LGPL Priel may include MIT Ebb code.** MIT is compatible with LGPL-2.1+.
- **Do not depend on libspongy at build time** (not packaged outside VibeOS, `0.1.0`, GTK `>= 4.14`).
  A runtime probe (`dlopen`) is legal but see option (b).
- **input-boost** is a system daemon. Priel does not copy or link it; VibeOS ships it.

## 4. Fling accumulation ("anstupsen")

- **GTK 4.24 already accumulates.** `gtk_scrolled_window_accumulate_velocity` (`gtkscrolledwindow.c:3414-3433`):
  if the new flick has the same sign and `|v| >= 0.33 * |last|`, it adds
  `last * min((v - 0.33 last)/(0.67 last), 6)` to the new velocity (constants `:184-186`). A flick equal
  to the running speed doubles it, up to 7x. `last` is read from the running curve at the new frame time,
  so it has decayed. Same-direction condition, no time window other than the decay, cap 6x last.
  It only works if the old curve is still alive when the new deceleration starts: the touch cancels the
  tick (`:948-950`) but keeps `hscrolling`/`vscrolling`, so the next swipe finds it (`:3436-3510`).
- **Spongy does not accumulate.** `spongy_list_down` aborts the fling (`spongy.c:762-767`) and clears the
  tracker (`:757`); the next release gets a fresh LSQ velocity. Adopting Spongy as is would remove a
  behaviour GTK has.
- **Android.** `OverScroller.fling` (`OverScroller.java:424-433`): with flywheel on and a fling running,
  if X and Y signs match the old velocities it adds them (`velocityX += oldVelocityX`). Cap: the caller's
  max fling, 8000 dp/s (`ViewConfiguration.java:245`; `RecyclerView.java:3083-3084`, `:3105`). No time
  window beyond the running curve. `RecyclerView` stops its flinger on touch-down (`RecyclerView.java:3223`
  `stopScroll`, `:4114`), so flywheel mostly serves `ListView` and `ScrollView`.
- **iOS.** Apple documents `decelerationRate` (`normal` 0.998 per ms, `fast` 0.99) but no accumulation.
  Observed behaviour, not documented: a touch stops the deceleration, the next flick is measured fresh.
  Treat "iOS adds velocity" as unverified.
- **Decay compared.** iOS `normal`: `0.998^t(ms)` = friction about 2.0/s, so a fling travels about
  `v/2.0`. GTK: `v/4`. A flick travels about twice as far on iOS as in GTK at equal speed. Android: spline,
  3-4 s for a hard flick.

Recommendation: keep GTK's same-direction accumulation (it is the stock feel, and users of GNOME have it),
and apply it to Ebb's fling. Cap by the max fling velocity.

## 5. End-of-list behaviour: rubber band

- **GTK 4 on touch does not move content past the end.** The unclamped value runs up to 100 px beyond
  (`gtkscrolledwindow.c:181`, `:3310-3312`) and drives the critically damped overshoot spring in
  `gtkkineticscrolling.c` (`k = m²/4`, `OVERSHOOT_FRICTION 20`), but the adjustment clamps, so the only
  visible effect is the CSS `overshoot` gradient (`:2010-2040`).
- **libadwaita** uses `GtkScrolledWindow` for scrolling, so lists look the same. Where libadwaita *does*
  displace content past a limit (`AdwSwipeTracker` in `AdwNavigationView`, `AdwCarousel`, bottom sheets) it
  uses a rubber band and `AdwSpringAnimation`. Priel mirrors this in Ebb.
- **iOS formula (well known):** `f(x) = (1 - 1/((x*c/d) + 1)) * d`, `c = 0.55`, `d` = view dimension.
- **Ebb's `ebb_rubber_band(a, D) = (1 - 1/(1 + a*D))/D`** (`ebb-rubber-band.c:13`) is the same family. The
  travel `arm * ebb(e/arm, m*arm)` simplifies to `(1 - 1/(1 + e*m))/m`, which is iOS's `f` with
  `m = c/d`. To reproduce iOS exactly set `overshoot_multiplier = 0.55 / view_height`. **Reusable as is.**
- **Spongy** stretches (non-uniform scaling of the rendered nodes, `spongy-gtk.c:496-690`), with an Android
  12 spring (`NATURAL_FREQUENCY 24.657`, `DAMPING_RATIO 0.98`, `spongy.c:36-37`).
- **Fit for GNOME HIG/Adwaita:** content displacement with a spring is acceptable and recommended.
  Reasons: (a) libadwaita already displaces content with a rubber band in swipe gestures, so the vocabulary
  exists; (b) GNOME's design language is iOS-inspired, and the HIG does not forbid displacement; (c) the
  stretch distorts content (scale), a Material 3 idiom with no Adwaita equivalent, and has a render cost
  (it re-places every render node each frame, `spongy-gtk.c:496-501`); (d) displacement is a translation
  of one node, free on the GPU. Do not adopt the stretch visual. Draw the overshoot CSS node only when the
  displacement is zero (stock look on non-Priel setups).

## 6. Options, ranked

| # | Option | Effort | Risk | Compatibility |
|---|---|---|---|---|
| a | **`PrielScrollView` on Ebb physics**: a `GtkScrollable`-aware wrapper. Fling = Android spline written from AOSP, LSQ velocity (Ebb has it), GTK-style accumulation, iOS rubber band (Ebb) plus Ebb spring on return. Adwaita look, no stretch. Parity test in `behaviour/tests` against Spongy's fling numbers | M (2-3 weeks: fling curve, scroll view, tests, probe parity) | medium: the scroll path is the most sensitive in GTK (gesture groups, focus scroll, kinetic flag) | stock GNOME/Phosh: pure GTK, no daemon. VibeOS: same. `GtkScrolledWindow` stays default for apps that do not opt in |
| b | **Use libspongy at runtime when present** (`dlopen`, fall back to GTK) | S (3-5 days) | medium-high: two code paths, Material stretch visuals on VibeOS only, behaviour differs between devices, hard to test | works only on VibeOS; no help on stock GNOME. Not recommended as the main route |
| c | **Upstream GTK**: the estimator (LSQ instead of mean) and the fling curve as `GtkKineticScrolling` options | L (months, review) | high: third-party project; rule in AGENTS.md says an agent files no issue or PR at GNOME projects, so Pascal files it by hand | the best long-term fix for every app; not usable now. Open an `Upstream (GTK, file by hand): ...` issue in our repo when (a) has numbers |
| d | **VibeOS: enable input-boost with a 6T floor** (e.g. `INPUT_BOOST_GPU_HZ=<a 6T step>`, `input-boost.c:11-18`) | S (hours) | low | VibeOS only; no change for Priel. Fixes both apps' first-frame cost; can hide an app-level problem, so measure it as a separate factor |

Order of work: **measure first (section 7), then (d) as a free baseline, then (a).** (b) and (c) stay
documented.

### Patterns worth adopting

| Behaviour | iOS | Android | Pick |
|---|---|---|---|
| Deceleration | exponential, 0.998/ms (longer than GTK) | spline, front-loaded | Android spline for a flick (matches Software's feel); expose a `decelerationRate` for tuning |
| End of list | rubber band, content displaced | stretch (Android 12) / glow (older) | iOS rubber band: fits Adwaita, reusable (`ebb_rubber_band`) |
| Fling accumulation | none documented | flywheel (`OverScroller`) | GTK's existing rule (it already ships); keep it |
| Slop | small, content follows at once after | 8 dp, offset starts at 0 (`ViewConfiguration.java:191`) | Android: no jump at claim; but keep the finger offset (do not lag by the slop) unless the measurement shows tracking_error on the claim frame |
| Press feedback while scrolling | immediate highlight is delayed (`delaysContentTouches`, 150 ms) | 100 ms tap timeout | 100 ms delay (Spongy `:189-228`): avoids flashing rows during a scroll |
| Scroll to top | tap on the status bar (documented `scrollsToTop`) | tap on the status bar (system) | optional: a tap on the header bar scrolls to top. Phosh's top panel opens the shade, so offer it only inside the app header |
| Min/max fling | by `decelerationRate` | 50 / 8000 dp/s (`ViewConfiguration.java:240,245`) | Android's, density-scaled (`spongy-gtk.c:97-113`) |

## 7. Measurement plan for the 6T

Question to settle: which factor makes Software feel better than the Priel demo: the physics, the app's
per-frame cost, or the GPU clock?

Tools: `priel-demo --probe <file.csv>` (`demo/main.c:37`), `bench/analyse.py` (metrics: `frame_interval`,
`touch_to_present`, `tracking_error`, `handoff`, `catch_jump`; `--assert METRIC=LO..HI`), `bench/inject`
with traces `vertical-scroll`, `flick`, `slow-drag`, `catch-settle`, `bench/stats` (p50/p95/max,
intervals over 1.5 periods), the results log in `docs/results/`.

1. **A/B in one binary.** Add a demo scene that puts the same rows in (i) a `GtkScrolledWindow` and
   (ii) a `SpongyScrollView` (VibeOS build only, build option off by default). This removes the
   app difference. Record both with `--probe`.
2. **Same input.** Replay the same traces with `bench/inject` (`vertical-scroll.trace`, `flick.trace`,
   `slow-drag.trace`). One run per trace and configuration, five repeats each, 6T, display at its
   native refresh.
3. **Four configurations** (2x2): scroll view (GTK, Spongy) x input-boost (off, on at a 6T step).
   Result rows go to `docs/results/` using `template.md` (configuration **C** for Priel on VibeOS,
   **D** for VibeOS's own widget).
4. **Record per run:** the probe CSV; the GPU frequency (`/sys/class/devfreq/*gpu/cur_freq`, 100 Hz
   sampler) and the CPU frequencies; the number of rows and a note on which widgets are in the row.
5. **Read with `analyse.py`:** `touch_to_present` p50/p95 and `frame_interval` p95/max (stalls over 1.5
   periods) separate *latency and jank* (app cost, GPU clock). `tracking_error` separates the finger
   tracking: it should be equal for GTK and Spongy if section 1 is right. `handoff` and the position at
   a fixed time after release separate the fling curve (physics): run `flick.trace` and compare the
   distance travelled after 500 ms, 1 s, 2 s.
6. **Stock Software vs the demo.** Software has no probe. Take the A/B result as the proxy and confirm
   with one run of Software under `sysprof` frame markers on the same trace.
7. **Subjective column** (not merged into the numbers): Pascal rates each configuration blind, A/B order
   randomised, same trace by hand.
8. **Decision rule.** If `tracking_error` and `touch_to_present` match in the 2x2, the difference is the
   fling and the end behaviour: go with (a). If the GTK scroll view's `frame_interval` p95 is worse with
   input-boost off and equal with it on, the clock is the cause: do (d) first. If the demo's p95 is worse
   than the plain GTK list in the A/B, the cost is in Priel's widgets (capture-phase hooks): fix there.

## 8. References and proposals

Fetched single files into `/tmp` (not kept): `gtkscrolledwindow.c`, `gtkkineticscrolling.c` (4.24.1),
`OverScroller.java`, `ViewConfiguration.java`, `RecyclerView.java` (AOSP main). No submodule added.

Proposal, only if (a) is built: `platform/frameworks/support` is not needed. For the stretch effect's
exact numbers, `platform/frameworks/base` (`EdgeEffect.java`, `~1 MB` as a single file) suffices. No
repo checkout is requested.
