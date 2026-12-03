# One end of content, specified

What a list does when a finger, a fling or a touchpad reaches its end: at the top, at the bottom,
with a `PrielRefreshView` and without one. P69 changes the two widgets from it and chooses nothing.
A gap here means stop and report.

Written 2026-11-28 by `paid-opus` (plan phase P68) from Pascal's device notes of the same day
(`../results/2026-11-28-device-notes.md`, "The two ends of one list differ"): the refresh pull and
the spring at the end behave too differently, and Priel should set one best practice rather than
allow two. Who gets a touch comes from [touch-arbitration.md](touch-arbitration.md) (P50, signed),
which this file cites and does not restate. The band and the springs come from
[scroll-view.md](scroll-view.md) (P32, signed), the pull from
[refresh-view.md](refresh-view.md) (P20, signed). Both are amended by this file, not edited: see
"Amendments". Values marked *computed* are the formulas below evaluated; nothing here was measured
on a device.

## The rule in one paragraph

**Where there is content in that direction, it gives way on one band. Where there is not, nothing
moves.** The top of a list, the bottom of a list, and the gap a refresh view opens above a list are
one curve with one coefficient: the iOS band of `scroll-view.md`, 0.55, against the view's own size.
A refresh arms on a distance of the finger, not on a wall, and the icon and the tick say that it has
armed. A pager at its last page, a row past its last action and a sidebar at its end are discrete
things with nothing beyond them, so they do not stretch at all. One curve, one arm distance, one
spring back, and a bounce for every fling that arrives.

> **Amended by P78 (Pascal, 2026-11-30).** The scroll view's ends no longer use the 0.55 band: they
> use libspongy's soft curve, `D · ebb_edge_damp (x / D)` (`scroll-view.md`, "Geometry"), with the
> spring 0.98 / 608. The refresh view keeps the band below, because the soft curve opens only about
> 12 px at the 144 px arm distance, short of the 48 px holding gap. So "one curve" now reads: one
> curve per widget family, the scroll view's ends and the refresh view's gap. The two ends of one
> list are still the same table. Pager, swipe row and pinned header are unchanged. Where the text
> below says "scroll view" with 0.55, 46 px or the 1 / 1000 spring, the amended values apply.

## One curve at every end

| Decision | Value | Reason |
|---|---|---|
| The curve, at the top of a refresh view | `travel = ebb_rubber_band (0.55 × x, 1 / D)`, which is `0.55·x·D / (D + 0.55·x)`, for `x` px of finger travel past the end | The preset's `rubber_band_c`. Since P78 the scroll view's ends use `D · ebb_edge_damp (x / D)` instead (`scroll-view.md`, "Geometry"), so this band is the refresh view's alone |
| `D` | the view's height for a vertical end, its width for a horizontal one, read each frame | `scroll-view.md`. The band is a share of what is on screen, so a tall list is not stiffer than a short one |
| Where it is computed, at the top of a refresh view | in `priel_refresh_view_travel`, on the gap | The gap is the refresh view's own translation of its child (`refresh-view.md:29`). Putting the band there makes the pull identical over a `PrielScrollView` and over a stock `GtkScrolledWindow`, which cannot displace anything (finding 3) |
| Where it is computed, at every other end | in the scroll view, on the displacement, `D · ebb_edge_damp (x / D)` (`src/priel-scroll-view.c:229`) | P78. The edge curve, not the band; `ebb_edge_damp_slope` and `ebb_edge_damp_inverse` serve the handoff |
| Both at once | unchanged: while `refreshing`, the gap is outside the scroll view and the displacement inside, they add, and each closes on its own spring | `scroll-view.md`, signed. During a *pull* only one of the two has the touch, so they never add then: the refresh view claims before the scroll view (`touch-arbitration.md` § Precedence, places 3 and 4) |
| Rounding, clip, colour | each as its widget already has it: whole logical pixels, the gap clipped to the indicator, no background of either view's own | `refresh-view.md:31`, `:35`; `scroll-view.md`. No new look |
| Direction | physical in both directions of text | `scroll-view.md` |

The band at the top, *computed* (finger travel in px, gap before rounding):

| `D` | 24 | 48 | 72 | 144 | 200 | 400 |
|---|---|---|---|---|---|---|
| 294 (the reference height) | 12.63 | 24.22 | 34.90 | 62.39 | 80.05 | 125.84 |
| 360 | 12.73 | 24.60 | 35.68 | 64.92 | 84.26 | 136.55 |
| 740 (the 6T, full height) | 12.97 | 25.49 | 37.59 | 71.54 | 95.76 | 169.58 |

Since P78 the 200 and 400 columns are no longer the scroll view's own rows: its ends follow the edge
curve, 11.10 px at 400 px of overdrag at `D` 294 (`scroll-view.md:104`). The inverse, `x = d·D / (0.55 (D − d))`, is what a touch that
catches a spring back at gap `d` continues from, so nothing jumps.

A pull that goes back above its start pins at 0 and moves its reference along, as today
(`refresh-view.md:64-66`). The travel up to the claim is still swallowed (`:39-40`).

## Arming

| Decision | Value | Reason |
|---|---|---|
| Arm distance | **144 px of finger travel**, at every window size and every text scale, for a touch and for a pointer that the specs admit | One number on the thing the person moves. 144 is 2 × the preset's `arm_px`, four 36 px steps, and within 16 px of Material's 128 dp of finger (`SwipeRefreshLayout.java:114`, `:440-441`, `:1273`: a 64 dp indicator target at `DRAG_RATE` 0.5) |
| Why not 72 | under the band 72 px of finger uncovers 35 to 38 px of gap, less than the 48 px indicator, so a person would arm before the whole icon had appeared | The table above. 72 px was the row's number because the gap was 1:1 (`refresh-view.md:32`); with a band it no longer is |
| What the gap is at the arm distance | 62 px at `D` 294, 65 px at 360, 72 px at 740, all above the 48 px holding gap | So the icon is whole and the gap only shrinks at the commit, never grows |
| Measured on the finger, not the content | one arm distance everywhere. 72 px of *gap* would be 173, 164 and 145 px of finger at those three heights | A distance for the thumb may not depend on the height of the window |
| What tells the person | the icon at full strength and the `armed` haptic, both of which exist (`refresh-view.md:87-96`, `:262`), and nothing else | There is no wall left to feel, so the cue is the icon's 200 ms step from `--dim-opacity` to 1 and one tick. It is exactly the swipe row's sentence, and the row has no wall either |
| The opacity ramp | `gtk_widget_set_opacity (self->cue, MIN (1, pull / 144))` on the outer widget, the pull fraction as before | `refresh-view.md:87`. The ramp now reaches 1 where the icon arms, which it already did |
| `.armed` | on while a pull is claimed and `pull ≥ 144`, off below it and at the lift | `refresh-view.md:94-95`, with the new distance |
| Decision at release | distance only: `pull ≥ 144` refreshes, 143 does not. No flick rule in either direction | `refresh-view.md:261`, unchanged in substance. A request to a server may not depend on a velocity |
| No haptic anywhere else | no tick at any other end, and none at the band | `refresh-view.md:262` and `touch-arbitration.md` § 8: only the owner ticks, at most once per crossing. No other end has a threshold to cross |
| Without haptics | the icon alone, as on the swipe row | A device without a vibra motor is not a different widget |

## Every end in Priel

| End | Under the finger | At release | A fling that arrives | Haptic |
|---|---|---|---|---|
| Top of a list in an eligible `PrielRefreshView` | the 0.55 band, in the gap, `D` the view's height | armed: the gap to the 48 px holding gap, `refresh-requested`. Not armed: to 0 | the bounce, and it never arms (`scroll-view.md`, signed) | `armed` at 144, `commit` at an armed release |
| Top of a list with no refresh view, or one that is `refreshing` or disabled | the edge curve, in the displacement | the spring to 0 | the bounce | none |
| Bottom of a list, and either end of a sideways scroller | the edge curve, in the displacement, `D` the view's size on that axis | the spring to 0 | the bounce | none |
| `PrielViewPager`, before the first page and past the last | nothing. The offset holds at 0 and the touch goes to whoever is above | nothing to settle | nothing to bounce | none |
| `PrielSwipeBin`, past its last action | nothing. The offset is clamped to the bin's width | the spring to the open side or back | not applicable, a row has no fling | `armed`, `commit`, as the row already has |
| `PrielSidebarGesture`, the sidebar fully open or fully closed | nothing of Priel's. The gesture claims only from the strip and has no range beyond its two ends | stock `AdwOverlaySplitView` | not applicable | none |
| A stock `GtkScrolledWindow` inside any of these | stock: no displacement, GTK's own glow | stock | stock | none |

Why the lower four do not stretch: a page, an action, and a sidebar are discrete states with
nothing behind them, so a band would promise content that does not exist. Decision 16 of
`touch-arbitration.md` says it for the pager, and an overshoot there would also take a drag the back
swipe can act on. A list has more of itself in that direction, even when it has run out, which is
what the band says.

## Motion

The animated values are the gap in pixels at the top of a refresh view and the displacement in
pixels at every other end. Every settle is an `AdwSpringAnimation` with the navigation spring
(damping 1, mass 1, stiffness 1000) for the gap at the top of a refresh view, and since P78 the edge spring (0.98, mass 1, stiffness 608) for the displacement at every other end. "Reduced" is `GtkSettings:gtk-interface-reduced-motion`, "off"
is `gtk-enable-animations` FALSE. These rows replace nothing: they are the rows of
`refresh-view.md` § Motion and `scroll-view.md` § Motion that this file changes, in one table.

| # | Trigger | Changes | From, to | Driver | Reduced | Off |
|---|---|---|---|---|---|---|
| E1 | the finger pulls at the top of an eligible refresh view | gap | the band of the pull | the finger, every event | unchanged | unchanged |
| E2 | the finger drags past any other end | displacement | the edge curve of the overdrag | the finger, every event | unchanged | unchanged |
| E3 | the pull reaches 144 px | `.armed` added, the icon from `--dim-opacity` to 1, the `armed` haptic once | | CSS, 200 ms `$ease-out-quad` | unchanged | jumps |
| E4 | the pull falls below 144 px | `.armed` removed, the icon back | | CSS, 200 ms | unchanged | jumps |
| E5 | release at the top, pull below 144 | gap | current to 0 | spring, clamp TRUE, initial velocity as below | unchanged | jumps |
| E6 | release at the top, pull at least 144 | `refreshing` TRUE, `refresh-requested`, the `commit` haptic, the announcement, the stack to the spinner. Gap | current to 48 | spring, clamp TRUE, initial velocity as below | unchanged | jumps |
| E7 | release or cancel while displaced at any other end | displacement | current to 0 | spring, clamp TRUE, epsilon 0.001, initial velocity as below | unchanged | jumps |
| E8 | a fling reaches any end, including the top of a refreshable list | displacement | 0 out and back to 0 | spring, clamp FALSE, epsilon 0.0001, initial velocity the fling's at that tick | unchanged | not started |

The initial velocity of E5 and E6 is the finger's velocity at the release times the band's slope
there, `0.55·D² / (D + 0.55·x)²`; E7's is the same times `ebb_edge_damp_slope (x / D)`. The rule is `scroll-view.md:253`'s (the curve's speed, not the finger's), applied with each
widget's own curve. *Computed* at `D` 360: the slope is 0.55 at the first pixel, 0.44 at 48 px of
finger and 0.37 at 144 px. The handoff is continuous at every distance, which is why the gap's own
slope rule (`refresh-view.md:275-276`) goes away.

E8's bounce is `scroll-view.md:254`: the same spring (0.98, 1, 608) from 0 to 0, clamp FALSE, so the displacement is `v·t·e^(−31.6t)`.
A bounce at the top of a refreshable list arms nothing, because the refresh view arms from a touch
it owns and a bounce is none. With animations off a fling that reaches an end still stops without a
sign (`scroll-view.md`), and that finding stands at both ends now instead of one.

Every other row of the two specs' motion tables is unchanged, the floating indicator included
(`refresh-view.md` M7 to M20): an app-set refresh never involves a band.

## Pointer, wheel and touchpad

`touch-arbitration.md` § 6 and § "Pointer, wheel and touchpad" decide this, and this file adds one
value and no rule.

| Input | At the top of an eligible refresh view | At every other end |
|---|---|---|
| Two-finger touchpad scroll | arms at 144 px of accumulated overscroll, if the run began at the top (point 6, decision 6). The gap follows the same band | GTK's deceleration and GTK's glow, displacement 0 (`scroll-view.md`) |
| Wheel | the same, a run being the steps between two 150 ms pauses | the same |
| The kinetic tail after the fingers have left | never arms, never pulls | nothing |
| Primary-button drag, `allow-mouse-drag` TRUE | as a touch, with no haptic | as a touch |
| Primary-button drag, FALSE, the default | nothing | nothing |

So the band is a touch's, at both ends, and the gap is a touch's plus the pointers P50 admits. That
is one rule and not two: a pointer gets the band nowhere, because a touchpad's displacement needs
the private scroll path that `scroll-view.md` keeps out of v0. The 144 px is the finger's
number used as the overscroll accumulator's number, which is the unit `ebb_overscroll_feed` already
counts in (`src/priel-refresh-view.c:815-828`).

## What an app may change

| Property | Where | What it does |
|---|---|---|
| none for the coefficient | — | 0.55 stays in the preset, read by both widgets |
| none for the arm distance | — | 144 stays in the preset |
| none for the spring | — | the navigation spring, as everywhere in Priel |
| whether a list refreshes at all | the app's tree | wrapping a list in a `PrielRefreshView`, or not |
| `enabled`, `refreshing` | `PrielRefreshView` | as signed |
| `allow-mouse-drag` | both views and the row | as signed, default FALSE |
| the scrollbar policies, `kinetic-scrolling` | `PrielScrollView`, forwarded | stock |

An app that could set the coefficient or the arm distance would make one list feel unlike the next
in the same window, which is the defect this file exists to remove. The three values are one
decision of Pascal's, not of an app's.

## Amendments to the signed specs

They are signed, so they change when Pascal signs this file, and not before. P69 makes the edits.

1. `refresh-view.md:32`, "Arm distance": 72 px of visible travel becomes 144 px of finger travel.
2. `refresh-view.md:42-56`, § Resistance: the two-part formula becomes the band above. The paragraph
   "Why not a softer band from the first pixel" is replaced by the reason in "Arming": the band's
   answer to "how far is left" is the icon, and the stiffening it removed was never visible at the
   top of a list whose other end was elastic.
3. `refresh-view.md:60-62`, the vectors table: recomputed per `D`, from the table above.
4. `refresh-view.md:87`, `:94`: `MIN (1, pull / 72)` becomes `/ 144`, and `.armed` crosses at 144.
5. `refresh-view.md:261`: `pull ≥ 72` becomes `pull ≥ 144`. The rest of the row stands.
6. `refresh-view.md:274-279`, § Motion: the initial-velocity slope becomes the band's, and the three
   measured durations are taken again from the new gap values.
7. `refresh-view.md:136-139`, § States: the seam inputs stay pulls and the gaps change at `D` 294 —
   `uncovering` 24 → gap 13, `pulling` 48 → 24, and `armed` needs pull 200 → gap 80, because 96 no
   longer arms. No new reference and no new look: the same three pictures at other heights.
8. `scroll-view.md`: the row keeps its answer and gains the note that the band is now the same
   curve on either side of that claim, so the person cannot feel which widget took the touch.
9. `src/priel-adwaita-preset.c`: `rubber_band_c` 0.55 and a new `band_arm_px` 144 must be readable
   by both widgets, so they belong in `EbbPreset`, where `arm_px` is. No literal reaches either
   widget, as today. `arm_px` 72 is untouched and stays the row's and the pager's.

## Findings

1. **One band, two owners.** It is computed in two widgets with two curves since P78: the refresh view for the gap (the 0.55 band) and the
   scroll view for the displacement (the edge curve), each against its own `D`. They cannot add during a
   pull, because only one of them owns the touch. They do add while `refreshing`, which
   `scroll-view.md` signed and this file does not touch.
2. **The overshoot multiplier loses its reader.** 0.1 was read only by `priel_refresh_view_travel`
   (`src/priel-refresh-view.c:154-170`). After this nothing in v0 reads it. It stays in the preset
   as the recorded libadwaita constant, and P69 reports it rather than removing it.
3. **A stock scrolled window now matches at the top.** Because the band moved into the refresh
   view's own travel, a pull feels the same whether the child is a `PrielScrollView` or a stock
   `GtkScrolledWindow`. The *bottom* of a stock list keeps GTK's glow, so one end of one
   configuration still differs, and only that one.
4. **0.55 is unverified against Apple.** `UIRefreshControl` is documented as a control a scroll
   view owns (https://developer.apple.com/documentation/uikit/uirefreshcontrol), and Apple
   publishes no coefficient for the band. 0.55 came from P32's brief (`scroll-view.md`).
   Material's numbers are verified in the source: `DRAG_RATE` 0.5 (`SwipeRefreshLayout.java:99`),
   a 64 dp target (`:114`, `:440-441`), armed above it (`:1208-1209`).
5. **Android stretches both ends with one class.** `EdgeEffect` drives every edge of a view
   (`EdgeEffect.java:92`, `:144` `LINEAR_STRETCH_INTENSITY` 0.016, `:425` `onPullDistance`), and
   `SwipeRefreshLayout` sits above it at the top. So "one curve at both ends, the refresh taking the
   top's place" is what Android does, by construction rather than by a rule. How it feels is
   unverified: no device was touched for this file.
6. **The row's number and the refresh's cannot be one.** The row and the pager arm on 1:1 content;
   the refresh arms through a band. 144 is twice 72 and so stays one family of numbers, but a thumb
   that learned the row still travels further for a refresh. P66's device review is where that is
   judged.

## Decisions for sign-off

1. **One curve at every end.** Recommended: the top of a refresh view uses the scroll view's band,
   0.55 against the view's height, so a person feels no difference between the two ends of a list
   before the refresh arms, and a refresh view over a stock `GtkScrolledWindow` behaves identically
   because the band lives in the refresh view's own gap. The alternative keeps `refresh-view.md:44`
   as signed, 1:1 to 72 px and then a wall, which is the difference Pascal felt on the 6T and would
   also keep two formulas for one gesture.
2. **The arm distance is 144 px of finger.** Recommended: one number on the thing the person moves,
   two `arm_px`, four spacing steps, within 16 px of Material's verified 128 dp, and it uncovers 62
   to 72 px of gap so the whole icon is there before anything arms. The alternative is 72 px of gap,
   which gives one picture at every size but asks for 145 to 173 px of finger depending on the
   window's height, and a distance for the thumb may not depend on that.
3. **Arming is the icon and the tick, and nothing more.** Recommended: the icon's 200 ms step to
   full strength plus one `armed` haptic, both already signed, because that is exactly what the
   swipe row says and the row has never had a wall either. The alternative is a detent, a lower
   coefficient past the arm distance, which is a second curve, a new value and the wall again under
   another name.
4. **Pointers get the gap but never the band.** Recommended: a touchpad or wheel run that began at
   the top arms at 144 px of accumulated overscroll (P50 point 6, decision 6, built in P63) and
   everywhere else keeps GTK's deceleration and glow at displacement 0. The alternative gives the
   touchpad the band at both ends, which needs the private scroll path that `scroll-view.md` kept
   out of v0 and would be the only pointer path with a Priel curve.
5. **No app may set the three values.** Recommended: no public property for the coefficient, the arm
   distance or the spring, ever; an app chooses whether to refresh at all, `enabled`, `refreshing`,
   `allow-mouse-drag` and the stock scroll policies. The alternative is a resistance or arm-distance
   property, which would let two lists in one window feel unlike each other and undo this file.

Signed off: 2026-11-28 (orchestrating session, by delegation per 0008: all five as recommended)
