# `PrielScrollView`, specified

This is the look, the motion and the gesture of the scroll view. P33 builds the widget from it and
chooses nothing: every length, curve, threshold, node and rule is here with its reason. A gap here
means stop and report.

Written 2026-11-27 by `paid-opus` with Fable (plan phase P32). Values come from
[`adwaita-vocabulary.md`](adwaita-vocabulary.md), which gained the section "Scrolling" for this
phase. Mechanisms are cited from GTK 4.24.1 (`gtk/…`), libadwaita `42f647ff` (`src/…`) and AOSP
tag `android-14.0.0_r1` (`OverScroller.java`, `VelocityTracker.cpp`, `ViewConfiguration.java`).
VibeOS libspongy was read as an aid and is the test oracle on the device. No line of it is copied.
Numbers marked *computed* come from the formulas given next to them.

## The widget in one paragraph

A `PrielScrollView` scrolls one child under a finger the way a phone does. It holds a stock
`GtkScrolledWindow` and leaves everything to it that public API reaches: the scrollable child, the
adjustments, the scrollbars, keyboard, wheel, touchpad and focus scrolling. It takes over three
things for touch only. The finger's velocity is measured by least squares over the last 100 ms.
After the release the list coasts on Android's fling curve, and a second flick during the coast
adds to it. Past the end the content follows the finger with growing resistance and springs back,
and a fling that reaches the end runs a short way out and returns. The view draws nothing of its
own.

## Wrap or replace

The view wraps. The internal `GtkScrolledWindow` is created with `kinetic-scrolling` FALSE, which
sets its four touch gestures (drag, swipe, long press, pan) to `GTK_PHASE_NONE`
(`gtkscrolledwindow.c:2664-2686`) and leaves its scroll controllers alone (`:2216`, `:2226`).

| Behaviour | Who does it | Mechanism |
|---|---|---|
| Child handling, viewport for a non-scrollable child | stock | `gtk_scrolled_window_set_child` (`:4360-4367`) |
| Adjustments, scrollbars, policies, natural size | stock | forwarded properties |
| Keyboard (`scroll-child`, `:2933`), focus scrolling | stock | untouched, the key bindings sit on the internal window |
| Mouse wheel, touchpad, touchpad kinetic scrolling and its glow | stock | the internal scroll controllers |
| `edge-reached` | stock | fires on every adjustment change (`:3623-3656`), so also on the view's writes. The view re-emits it |
| Touch drag | **view** | a `GtkGestureDrag` on the view writes `gtk_adjustment_set_value` |
| Velocity at release | **view** | `EbbVelocity`, least squares. GTK's mean over 150 ms sits in `gtkgestureswipe.c:45`, `:192-193` with no setter |
| Kinetic curve | **view** | `behaviour/ebb-fling` driven by `gtk_widget_add_tick_callback`. GTK's curve is `v·e^(−4t)` in private `gtkkineticscrolling.c` (`DECELERATION_FRICTION`, `:182`) with no setter |
| Accumulation | **view** | `ebb_fling_accumulate`. GTK's rule is a static function (`:3414-3433`) |
| Displacement past the end | **view** | the view allocates the internal window with a translation. The stock unclamped value is private (`:3300`) and only feeds the glow |
| Long press steps aside | **view** | a `GtkGestureLongPress` grouped with the drag denies on `pressed`, as stock `:1057` |

**Finding (re-implementation).** The touch drag, the velocity estimate, the kinetic curve and the
accumulation exist in `GtkScrolledWindow` and are written again here, about 350 lines in
`behaviour/` and the gesture half of `src/priel-scroll-view.c`. The reason is the same for all
four: each is a static function or a private struct with no property, signal or vfunc in between.
A `GtkScrolledWindow` cannot be told another curve, another estimator or to move its child past
the end. The wheel and touchpad path is not written again. The cost is a second finding: a
touchpad scroll in the same view keeps GTK's curve and GTK's glow (see "End of the content").

## Geometry

| Decision | Value | Reason |
|---|---|---|
| Size | The view measures and requests exactly as its internal window. Request mode is forwarded | The view adds no chrome, so it must not change any layout it is dropped into |
| Internal window | One child of the view, allocated the view's full size | Same |
| Displacement | One translation of the internal window, `gtk_widget_allocate` with `gsk_transform_translate`, on each scrollable axis | Brief: one translation, no stretch, no scale. A reallocation that changes only the transform does not lay the subtree out again (`gtkwidget.c:4352`) |
| What moves | The whole internal window: content, scrollbar and undershoot shadow | It is the narrowest mechanism: one node, one transform, no second `GtkScrollable`. A private scrollable that moves only the child (as `adw-clamp-scrollable.c:72`, `:441-453`) would keep the scrollbar still, but it is a second widget and a re-implementation of the forwarding. The scrollbar belongs to the pane, so it travels with it |
| Finger coordinates | Taken in the view's coordinates, never the internal window's | The view does not move, so the translation cannot feed back into the gesture |
| Rounding | The displacement is rounded to whole logical pixels before it is applied | `adw-bottom-sheet.c:630`. Text in a list stays sharp while it moves |
| Clip | `gtk_widget_set_overflow (view, GTK_OVERFLOW_HIDDEN)` | The displaced window must not paint over the view's neighbours |
| The gap | The view draws nothing there. What shows is whatever is behind the view | Same rule as the refresh view's gap. No new colour |
| Rubber band | displacement `= ebb_rubber_band (0.55 × x, 1 / D)`, which is `0.55·x·D / (D + 0.55·x)`, for an overdrag of `x` px | Brief. `D` is the view's size on that axis, read each frame. The first pixel moves 0.55 px and the displacement never reaches `D` |
| Sign | The pane moves the way the finger pulled: towards the end when the overdrag is before the start, towards the start when it is past the end | The content gives way, it does not come closer |
| `D` | The view's width for the horizontal axis, its height for the vertical | Brief: the view dimension |
| Direction | Physical. The content moves with the finger in both text directions | Stock drags are physical too (`:978-1017`). Only `edge-reached` and `edge-overshot` name left and right by direction, as stock |

Rubber band, *computed* (overdrag in px, displacement before rounding):

| `D` | 8 | 50 | 100 | 200 | 400 | 740 |
|---|---|---|---|---|---|---|
| 294 (the reference height) | 4.34 | 25.15 | 46.33 | 80.05 | 125.84 | 170.70 |
| 360 | 4.35 | 25.55 | 47.71 | 84.26 | 136.55 | 191.03 |
| 740 (the 6T, full height) | 4.37 | 26.51 | 51.19 | 95.76 | 169.58 | 262.58 |

The inverse is `x = d·D / (0.55 (D − d))`. A touch that catches a spring back at displacement `d`
continues from that overdrag, so nothing jumps.

## States

Every row has a reference built from stock widgets in `tests/reftests/scroll-view/`. P33 renders
the widget into each state through its seam at 360 × 294 and compares, in light, dark, `hc`,
`hc-dark` and RTL. The child is a `.rich-list` `GtkListBox` with eight message rows, taller than
the view. The scrollbar policy is `never` horizontally and `external` vertically, as in the refresh
view's references.

| State | Seam input | Shows |
|---|---|---|
| `rest` | none | The child at its start. Nothing of the view |
| `scrolled` | vertical value 100 | The child 100 px further. Nothing of the view |
| `end` | vertical value at `upper − page-size` | The last rows. Nothing of the view |
| `displaced-top` | value at the start, overdrag −100 px held | The child from its start, 46 px lower. The top 46 px are empty |
| `displaced-bottom` | value at the end, overdrag +100 px held | The last rows, 46 px higher. The bottom 46 px are empty |
| `fits` | a child of two rows | The child alone. The view does not scroll and does not displace |

Notes on the references:

- 46 px is `ebb_rubber_band (0.55 × 100, 1 / 294) = 46.33`, rounded.
- A displaced reference is a stock `GtkScrolledWindow` with `margin-top` or `margin-bottom` 46. It
  is 248 px high and shows the same 248 px of content as the translated, clipped 294 px window.
  This holds because the vertical scrollbar is `external`. With a visible scrollbar the slider
  would have another length, so the travelling scrollbar is asserted by the bounds of the internal
  window in the display test and not by a picture.
- `end` and `displaced-bottom` set the adjustment value far past the end, and the viewport clamps
  it to the end.
- A reference cannot hold motion. The fling, the spring back and the bounce are asserted by value
  in the core and display tests. A bounce at its peak is the `displaced` picture with another
  number.
- Horizontal displacement has no picture. It is the same translation on the other axis, and the
  display test asserts the internal window's bounds for it at `D` = 360: overdrag 100 gives 48 px.
- Press feedback has no row. The view draws nothing for it, the row's own `:active` look is stock,
  and the display test asserts the state flag over time.
- `fits` proves the view adds no node that paints.

## CSS nodes and stylesheet

```
scroll-view
└── scrolledwindow            the internal GtkScrolledWindow, stock nodes below
    ├── <child>
    ├── scrollbar…
    ├── overshoot.top…        touchpad only
    └── undershoot…           as the classes say
```

The view has no style class of its own and its stylesheet file holds no rule:
`src/stylesheet/scroll-view.css` carries the licence header and one comment that says so. P33 adds
the file so the next rule has a home and the resource list stays one line per widget.

libadwaita draws the undershoot shadow from four classes on the scrolled window
(`_scrolling.scss:150-166`: `undershoot-top`, `undershoot-bottom`, `undershoot-start`,
`undershoot-end`). The internal window is private, so the view copies exactly these four classes
from itself to the internal window whenever its own `css-classes` change. Nothing else is copied.

## The gesture

One `GtkGestureDrag` on the view, capture phase, touch only (`gtk_gesture_single_set_touch_only`),
and one `GtkGestureLongPress` in its group. Both are in the capture phase because the stock ones
are (`:2148-2179`) and because a row's click gesture must lose to a scroll.

Velocities below are finger velocities in px/s, positive towards the bottom and the right. The
adjustment moves the other way.

| Decision | Value | Reason |
|---|---|---|
| Which axis may scroll | Its scrollbar policy is not `never` and its adjustment has `upper − page-size > lower` | Public API only. Stock also counts an `external` axis whose content fits (`:917-930`). Here content that fits does not move, so a short list under a `PrielRefreshView` leaves the pull to it |
| Begin, nothing may scroll | Deny at once | Stock `:948-957`. Every later rule is then stock |
| Begin on a scrollbar | Deny when the event's target is one of the internal window's scrollbars (`gtk_scrolled_window_get_hscrollbar`, `_get_vscrollbar`) or a descendant of one | Stock, same lines. The scrollbar's own drag must work |
| Begin while a fling, a bounce or a spring back runs | Stop it where it is, claim at once, no threshold | A touch on a moving list catches it. The claim cancels the row's gestures, so the catch is not a tap. Spongy `spongy.c:763` |
| Threshold | `GtkSettings:gtk-dnd-drag-threshold`, read at begin (8 px by default) | The stock source (`:992-994`). Android's `TOUCH_SLOP` is 8 dp too (`ViewConfiguration.java:181`) |
| Decision moment | The first event where `max (|dx|, |dy|)` reaches the threshold | One rule for one and two axes |
| Who gets it | The dominant axis decides, and a tie goes to vertical. If that axis may scroll, claim. Otherwise deny | A sideways drag on a vertical list belongs to the row swipe and the back swipe. A view that scrolls both ways always claims, as stock |
| Slop | The threshold is swallowed on the dominant axis. The content moves by the travel beyond it | Stock sets the value to `start − offset` at the claim (`:997-1010`), so the content jumps by the threshold. Swallowing it gives no jump and no lag, and the content stays where the finger took hold of it (research note, recommendations). Spongy `spongy.c:822` |
| Second axis of a two-axis view | Follows the full travel from the claim on, no lock | Stock has no axis lock |
| Position | Per axis an unclamped position `u = value at begin − travel`. The adjustment gets `clamp (u)`, the overdrag is `u − clamp (u)` | One number carries the drag across the end and back without a seam |
| Long press | On `pressed` the group is denied | Stock `:1057`. A long press without movement belongs to the child (selection, context menu, drag and drop) |
| Velocity | `EbbVelocity`, `EBB_VELOCITY_LEAST_SQUARES`, window 100 ms, idle gap 40 ms, not from release. Fed with every finger position from touch-down on, per axis | AOSP's default strategy is least squares of degree 2 (`VelocityTracker.cpp:65-66`) over 100 ms (`VelocityTracker.h:208`), and a finger that rests 40 ms has stopped (`VelocityTracker.cpp:79`) |
| Release, displaced | Spring back (M4). No fling | The finger let go of a stretched band |
| Release, not displaced | A fling (M3) per axis when the velocity is at least 50 px/s on it | `ViewConfiguration.java:230` |
| Stopped finger | The estimator returns 0 after the 40 ms gap, so nothing coasts | A list that is put down stays down |
| Someone else writes the adjustment | A fling stops. A drag rebases `u` to the new value | Keyboard, focus scrolling, the scrollbar and an assistive tool win over a coast |
| Any scroll event (wheel, touchpad) | A capture-phase `GtkEventControllerScroll` on the view stops a fling, sets the displacement to 0 without a spring and lets the event through | Then the stock path runs alone, and the stock glow and the displacement are never on screen together |
| Cancel (another gesture claimed) | Drop the drag. A displacement springs back | The refresh view or a parent took the touch |
| `allow-mouse-drag` | FALSE. TRUE lets the primary mouse button drag | Same property as the refresh view and the swipe bin, for the demo and for tests. Stock is touch only |

### Why the estimator changes the feel more than the curve

GTK reports the mean velocity over the last 150 ms. A flick accelerates until the finger leaves the
glass, so the mean reads about half the speed the finger had at the end: for a uniform
acceleration to `V` it reads `V / 2`, and the least-squares slope reads `V`. The same flick
therefore enters the fling up to twice as fast as it enters GTK's. This is the larger part of "too
sluggish", and it costs no constant.

The swipe tracker keeps its Adwaita preset (mean, 150 ms, from release) untouched. The scroll
values live in a second struct, `EbbScrollPreset`, filled by `priel_adwaita_scroll_preset ()` in
`src/priel-adwaita-preset.c`. The two never see the same touch: a sequence is claimed by one
gesture, and each tracker is fed only by its own.

### Press feedback

GTK marks the touched row and all its ancestors `:active` the moment the finger lands
(`gtkmain.c:1404-1407`, `gtkwindow.c:6860-6885`), so every scroll starts with a flash under the
finger. Android waits `TAP_TIMEOUT` = 100 ms before it shows a press inside a scrolling container
(`ViewConfiguration.java:122`). GTK has no setting for this.

| Moment | The view does | Reason |
|---|---|---|
| Touch-down, the view may scroll, nothing is moving | Picks the widget under the finger (`gtk_widget_pick`, `GTK_PICK_DEFAULT`) and removes `GTK_STATE_FLAG_ACTIVE` from it and from each ancestor below the view | The flash is gone before a frame shows it. GTK sets the flags before the event reaches a gesture |
| 100 ms later, finger down, not yet decided | Sets the flag again on the same chain | The finger rests, so this is a press. Brief: 100 ms |
| The view claims | Removes the flag and forgets the widget | A list that scrolls shows no pressed row. Stock keeps it pressed for the whole scroll |
| The view denies | Sets the flag again at once and forgets the widget | The view is out, the rest is stock |
| Another gesture claims | Forgets the widget, flags stay removed | The touch is no longer a tap |
| Release before the 100 ms | Sets the flag, removes it 64 ms later | A quick tap still shows. `PRESSED_STATE_DURATION`, `ViewConfiguration.java:72` |
| Touch-down that catches a moving list | Removes the flag and never sets it | The catch is not a tap |

The flags are changed with the public `gtk_widget_set_state_flags` and
`gtk_widget_unset_state_flags`. GTK's own bookkeeping is a private counter
(`gtkwidget.c:13544-13567`), and its decrement at touch-up clears the flag whatever the view did,
so no flag can stay set after the 64 ms. The view holds the picked widget by a weak pointer and
walks the chain again at each step. The view's own flag and those of its ancestors are left alone.
Reduced motion and animations off change nothing here: it is a delay, not a motion.

**Finding.** GTK has no public delay for `:active` under a touch. The view writes a state flag on
widgets it does not own. The mechanism is public and Spongy runs the same on the device
(`spongy-gtk.c:189-228`, `:273-332`), but it is the one place where the view reaches into its
child. It is decision 5 for sign-off.

## Fling

The curve is AOSP's `SplineOverScroller`, written from `OverScroller.java` into
`behaviour/ebb-fling.{c,h}` under MIT with the AOSP attribution and a NOTICE entry (Apache-2.0),
as the research note's licence rule says.

| Decision | Value | Reason |
|---|---|---|
| Constants | `DECELERATION_RATE = log 0.78 / log 0.9`, `INFLEXION = 0.35`, `START_TENSION = 0.5`, `END_TENSION = 1.0`, `P1 = START_TENSION × INFLEXION`, `P2 = 1 − END_TENSION × (1 − INFLEXION)`, 100 samples | `OverScroller.java:584-591` |
| Table | For `alpha = i / 100`, bisect `x` until `3x(1−x)((1−x)·P1 + x·P2) + x³` is within `1E-5` of `alpha`, carrying the lower bound over from the previous sample. Then `SPLINE_POSITION[i] = 3x(1−x)((1−x)·START_TENSION + x) + x³`, and `SPLINE_POSITION[100] = 1` | `:592`, `:599-629`. Built once, in `double` |
| Physical coefficient | `9.80665 × 39.37 × ppi × 0.84`, `ppi = 160` | `:639`. One logical pixel stands for one dp, so the density is 1. Spongy does the same (`spongy-gtk.c:97-112`) |
| Friction | 0.015 | `ViewConfiguration.java:262`. A parameter of `ebb_fling_init`, set in the preset, not public |
| Deceleration | `l = ln (INFLEXION × |v| / (friction × coefficient))` | `:778-779` |
| Distance | `friction × coefficient × exp (DECELERATION_RATE / (DECELERATION_RATE − 1) × l)` | `:782-785` |
| Duration | `1000 × exp (l / (DECELERATION_RATE − 1))` ms | `:789` |
| Position at `t` | `q = t / duration`, `i = floor (100 q)`. `coef = (S[i+1] − S[i]) × 100`, position `= (S[i] + (q − i / 100) × coef) × distance`, velocity `= coef × distance / duration × 1000` | `:916-931`. At and after `duration` the position is `distance` and the velocity 0 |
| Number type | Distance and duration stay `double` | AOSP truncates both to `int` (`:759-760`) because its scroll offsets are integer pixels. An adjustment is a double |
| Minimum | Below 50 px/s on an axis that axis does not fling | `ViewConfiguration.java:230` |
| Maximum | The velocity is clamped to ±8000 px/s, after accumulation | `ViewConfiguration.java:235` |
| Axes | Each axis has its own fling | `OverScroller` holds one `SplineOverScroller` per axis |
| Time | The tick callback's frame time. Time zero is the first tick, which presents the last finger position | Stock ticks its deceleration from the frame clock as well (`:3435`). The first coasting frame is then exactly one frame after the last dragged one |
| End of the fling | The position reaches `distance`, or the value reaches an end (M5), or one of the stops in "The gesture" | |

### Accumulation

GTK's rule (`:3414-3433`), in `ebb_fling_accumulate (v, last, floor, ceil, max)` with the stock
values 0.33, 1.0 and 6.0 (`:184-186`):

```
if last ≠ 0 and sign (v) = sign (last) and |v| ≥ floor × |last|:
    v += last × min ((v − floor × last) / (ceil × last − floor × last), max)
return v
```

The view clamps the result to ±8000 px/s. The function does not, so its vectors stay GTK's.

`last` is the velocity the interrupted fling would have at the moment of the new release, read
from its curve with `ebb_fling_velocity_at`. The touch that caught the list stopped the movement
but not this clock. Once the old fling's duration has passed, `last` is 0 and nothing is added. A
fling that ended in a bounce or was stopped by a foreign write leaves no `last` either.

What the rule feels like, *computed*: the factor is 1 when the new flick is as fast as the list
still moves, so that flick doubles. It grows up to 6 for a flick much faster than the list, and it
is 0 for a flick at a third of the list's speed. Equal flicks therefore do not add up without end.
A 2000 px/s flick repeated 200 ms after each release leaves at 4359, 3200, 3780, 3478, 3636 px/s
and settles near 3600 px/s, which is 1800 px a flick instead of 647. With 300 ms between releases
it settles near 3770 px/s. A harder second flick is what winds up: 2500 px/s on the same coast
leaves at 5605 px/s (3874 px), 3000 px/s at 6851 px/s (5491 px), and 4000 px/s reaches the cap.

AOSP has its own rule, the flywheel (`OverScroller.java:425`): it adds the old velocity as it is,
so equal flicks climb to the cap (2000, 3272, 4502, 5839, 7224, 8000 px/s at 200 ms). GTK's is
used because the brief names it. It rewards a harder flick and never runs away under a steady
one. It is decision 4 for sign-off, because "winding up" is exactly what it shapes.

## End of the content

| Decision | Value | Reason |
|---|---|---|
| Drag past the end | Rubber band, see Geometry | Brief |
| Release while displaced | M4: `AdwSpringAnimation` (1, 1, 1000), from the displacement to 0, **clamp TRUE**, epsilon 0.001 | Navigation spring. An inward release faster than `31.6 × displacement` px/s would cross 0 and open a gap on the other side of the content, where there is none. The vocabulary clamps wherever an overshoot would show something that is not there |
| Its initial velocity | Finger velocity × the rubber band's slope at the release, `0.55·D² / (D + 0.55·x)²` | The band's speed, not the finger's. The spring continues what the eye saw |
| A fling reaches the end | The value stops at the end. M5: the same spring from 0 to 0, initial velocity the fling's velocity at that tick, **clamp FALSE**, epsilon 0.0001 | The spring is critically damped, so the displacement is `v·t·e^(−31.6t)`: out and back, never across 0. Clamped it would end at once (`adw-spring-animation.c:195-199`), and the bounce is the motion |
| Bounce size, *computed* | Peak `v / 86` px at 31.6 ms: 11.6 px at 1000 px/s, 23.3 at 2000, 46.5 at 4000, 93.1 at 8000. Over after 291 ms | `v / (e × √1000)`. No cap is needed, the maximum fling bounds it. The size tells how hard the list arrived |
| Bounce epsilon | 0.0001, the bottom sheet's (`adw-bottom-sheet.c`, vocabulary) | The value is in pixels. With 0.001 the animation ends after 218 ms with `v × 0.000218` px left, a 1.75 px step at 8000 px/s. With 0.0001 it ends after 291 ms with at most 0.23 px left, which rounds to 0 |
| Stock glow | Drawn only by the internal window, only for touchpad and wheel, and then the displacement is 0 | A touch cannot reach the glow at all: the view writes clamped values. A scroll event zeroes the displacement first |
| `edge-overshot` | Emitted by the view once each time a displacement leaves 0, with the edge | Stock emits it for its own overshoot (`:3346`). Apps that load more at the end keep working |

**Finding (two curves).** A touchpad scroll in a `PrielScrollView` keeps GTK's deceleration and
GTK's glow, because that path is the stock scroll controller. A touch gets the fling and the band.
Unifying them needs the private path and is not part of v0.

**Finding (no cue without motion).** Under reduced motion and with animations off a fling that
reaches the end stops there without a sign. Stock GTK shows its glow in that case. The view cannot
draw the stock glow, and a new cue would be a new look. The band under the finger stays in both
modes, so an end reached by dragging is still felt.

## Motion

The animated values are the adjustment value (M1, M3) and the displacement in pixels (M2, M4, M5),
per axis. "Reduced" is `GtkSettings:gtk-interface-reduced-motion`. "Off" is
`gtk-enable-animations` FALSE, where an `AdwAnimation` jumps to its end (`adw-animation.c:229-230`).

| # | Trigger | Changes | From, to | Driver | Reduced | Off |
|---|---|---|---|---|---|---|
| M1 | Drag inside the range | value | follows `u` | the finger | unchanged | unchanged |
| M2 | Drag past an end | displacement | rubber band of the overdrag | the finger | unchanged | unchanged |
| M3 | Release, not displaced, at least 50 px/s | value | along the fling curve | tick callback, `EbbFling` | unchanged | unchanged |
| M4 | Release or cancel while displaced | displacement | current to 0 | `AdwSpringAnimation` (1, 1, 1000), clamp TRUE, initial velocity as above | unchanged | jumps to 0 |
| M5 | A fling reaches an end | displacement | 0 out and back to 0 | `AdwSpringAnimation` (1, 1, 1000), clamp FALSE, epsilon 0.0001, initial velocity the fling's | not started | not started |

Reasons, by row:

- **M1, M2.** Following the finger is not an animation. libadwaita keeps every finger-driven
  movement in both modes.
- **M3.** Stock GTK keeps its kinetic deceleration with animations off and under reduced motion. It
  gates only its animated scrolling (`:3684`). A coast is the continuation of the user's own
  movement, and without it a long list cannot be crossed.
- **M4.** A settle after a gesture keeps its motion under reduced motion, as every libadwaita
  swipe does. With animations off the `AdwAnimation` skips by itself.
- **M5.** The bounce is the one movement here that the finger did not make. It is decoration with
  a meaning, and reduced motion removes decoration. The view checks both settings before it
  starts the animation, because an animation from 0 to 0 would otherwise still be created.

## Parity vectors

*Computed* with density 1 and friction 0.015. Distances in px, times in ms. GTK is stock
`v·e^(−4t)`, total `v / 4`. The core test `ebb fling` asserts the AOSP columns to 0.1 px and
0.1 ms.

| Release px/s | AOSP total | AOSP duration | at 500 | at 1000 | at 2000 | GTK total | GTK at 500 | at 1000 | at 2000 | AOSP / GTK |
|---|---|---|---|---|---|---|---|---|---|---|
| 50 | 1.1 | 61.2 | 1.1 | 1.1 | 1.1 | 12.5 | 10.8 | 12.3 | 12.5 | 0.09 |
| 500 | 58.3 | 333.3 | 58.3 | 58.3 | 58.3 | 125.0 | 108.1 | 122.7 | 125.0 | 0.47 |
| 1000 | 194.3 | 555.2 | 193.5 | 194.3 | 194.3 | 250.0 | 216.2 | 245.4 | 249.9 | 0.78 |
| 1666.667 | 471.7 | 808.7 | 436.6 | 471.7 | 471.7 | 416.7 | 360.3 | 409.0 | 416.5 | 1.13 |
| 2000 | 647.4 | 924.9 | 572.8 | 647.4 | 647.4 | 500.0 | 432.3 | 490.8 | 499.8 | 1.29 |
| 4000 | 2157.0 | 1540.7 | 1490.1 | 2024.3 | 2157.0 | 1000.0 | 864.7 | 981.7 | 999.7 | 2.16 |
| 8000 | 7186.4 | 2566.6 | 3490.6 | 5496.6 | 7027.5 | 2000.0 | 1729.3 | 1963.4 | 1999.3 | 3.59 |

The spline grows with `v^1.74`, GTK with `v`. They cross at 1408 px/s. Below that the AOSP curve
stops shorter than GTK for the same release velocity, and a slow push settles sooner. Above it the
list keeps going. The estimator moves that point for a real flick. Where the finger still
accelerates at the release, GTK's mean reads up to half of what least squares reads, and for such
a flick the list travels further than stock from about 280 px/s of GTK reading on (*computed*:
`194.3 × (2g / 1000)^1.7364 = g / 4`). For a flick at constant speed, as the traces are, both
estimators read the same and 1408 px/s stands.

Spline samples for the test: `SPLINE_POSITION` at 1, 2, 10, 25, 50, 75, 90, 99 is 0.028561,
0.057052, 0.274002, 0.583811, 0.858411, 0.971068, 0.995811, 0.99996 (to `1E-5`).

Velocity on the curve (px/s) at 0, 100, 200, 300, 500, 1000 ms:

| Release | 0 | 100 | 200 | 300 | 500 | 1000 |
|---|---|---|---|---|---|---|
| 1000 | 998.8 | 699.7 | 386.8 | 207.4 | 28.6 | 0 |
| 2000 | 1997.7 | 1747.6 | 1272.0 | 884.0 | 414.8 | 0 |
| 4000 | 3995.3 | 3785.5 | 3326.9 | 2708.4 | 1768.0 | 567.4 |
| 8000 | 7990.7 | 7869.8 | 7444.0 | 6822.1 | 5416.8 | 2894.8 |

Accumulation, for the core test `ebb fling accumulate` (`v`, `last` → result):

| `v` | `last` | Result | Why |
|---|---|---|---|
| 2000 | 0 | 2000 | nothing running |
| 2000 | 1000 | 4492.5 | factor 2.49 |
| 2000 | 2000 | 4000 | factor 1 |
| 2000 | 200 | 3200 | factor capped at 6 |
| 3000 | 400 | 5400 | factor capped at 6 |
| 660 | 2000 | 660 | exactly at the floor, factor 0 |
| 600 | 2000 | 600 | below the floor |
| 2000 | −1000 | 2000 | other direction |
| −2000 | −1500 | −4246.3 | signs mirror |
| 4000 | 3000 | 8492.5 | factor 1.50. The view clamps it to 8000 |

A wind-up in full, for the display test `scroll view touches`: a 2000 px/s flick, then a second
one released 200 ms later (`last` 1272.0) leaves at 4358.6 px/s and travels 2503.7 px instead of
647.4. A third, 200 ms after that (`last` 3625.1), leaves at 3199.6 px/s and travels 1463.8 px.

### Other friction values

Friction is the one tuning the brief allows, as a preset value. Total px / duration ms:

| Friction | Crosses GTK at | 500 | 1000 | 2000 | 4000 | 8000 |
|---|---|---|---|---|---|---|
| 0.015 (Android) | 1408 px/s | 58.3 / 333 | 194.3 / 555 | 647.4 / 925 | 2157.0 / 1541 | 7186.4 / 2567 |
| 0.012 | 1126 px/s | 68.7 / 393 | 229.0 / 654 | 763.0 / 1090 | 2542.1 / 1816 | 8469.6 / 3025 |
| 0.0107 | 1004 px/s | 74.8 / 427 | 249.2 / 712 | 830.2 / 1186 | 2766.0 / 1976 | 9215.6 / 3291 |
| 0.008 | 751 px/s | 92.6 / 529 | 308.7 / 882 | 1028.4 / 1469 | 3426.4 / 2447 | 11415.9 / 4077 |

The spec sets 0.015. It is the value a billion thumbs know, and rule 11 is written against it. If
the device review still finds the list short at 0.015, 0.0107 is the next step: from 1000 px/s on
it is never shorter than GTK, and it is 28 % further than Android everywhere.

## The device criterion (rule 11)

`bench/traces/flick.trace` is a horizontal flick (200 px in 120 ms, 1666.667 px/s), made for the
row swipe. The demo's list scrolls vertically, so the check runs on a vertical twin:
`bench/traces/fling.trace`, the same 200 px in 120 ms in 8 ms samples, the finger moving up from
`y = 500` to `y = 300` at `x = 180`, `# axis vertical`, `# expect-velocity 1666.667`, added to
`bench/gen-trace.py` next to the flick. The samples are evenly spaced, so the least-squares
estimate is the trace's velocity.

New metrics in `bench/analyse.py`, documented in its header comment with the others:

- `coast_500`, `coast_1000`, `coast_2000`: px. For each row whose `event` is `end`, the absolute
  difference between its `value` and the `value` of the second row whose `frame_time_us` is at
  least 500, 1000 and 2000 ms later. One sample per release. A capture that ends before that row
  gives no sample, and an assert on a metric without samples fails.

Why these rows: the probe writes one row per frame, and the `end` row is the first frame after the
release. The fling's time zero is that same frame (see "Fling", Time), and it still shows the last
finger position, so the `end` row is the baseline whichever tick callback runs first. In a later
frame the probe may read the value before the view's tick has written it. The second row at or
after `T` has therefore coasted at least the curve's distance at `T`, and at most two frames more.

The scene's value is the vertical adjustment's value minus the pane's translation, so a band or a
bounce counts as movement. The view logs the velocity it starts the fling with as the object data
`priel-release-velocity`, as `src/priel-refresh-view.c:458` does, and the demo's release function
reads it for the `handed` column.

The check, under `dev/headless-run` and on the 6T:

```
./dev/headless-run --size 360x740 -- build/demo/priel-demo --scene=1 \
    --probe=/tmp/p.csv --replay=bench/traces/fling.trace
python3 -I bench/analyse.py /tmp/p.csv \
  --assert handoff=0.9..1.1 \
  --assert coast_500=436.5.. \
  --assert coast_1000=471.6.. \
  --assert coast_2000=471.6..
```

The bounds are the AOSP row for 1666.667 px/s, less the table's rounding. Stock GTK on the same
trace reaches at most 360.3, 409.0 and 416.5. `handoff` proves that the release velocity arrives in
the curve. The fling ends after 809 ms, so the last two bounds are exact and only the first has the
two frames of slack (the list moves at 266 px/s there, so at most 9 px at 60 Hz). The list must be
longer than 472 px beyond its position at the release, which the long list preset is. `--scene=1`
must have the scroll view switched on, and `--replay` must not quit before 2 s after the release:
P33 gives the replay that tail if it has none.

## Meeting the others

One rule: **a touch belongs to the first gesture that claims it, ancestors decide before
descendants on the same event, and each gesture decides by direction at its own threshold.**
Nothing here adds a second rule. The table is that rule applied.

| Touch | Result | Why |
|---|---|---|
| Pull down at the top, inside a `PrielRefreshView` that is eligible | The refresh view claims. Its gap opens, the scroll view does not displace | It is the ancestor and decides no later: it measures `hypot (dx, dy)` against the same 8 px, the scroll view the larger axis. Its claim cancels the scroll view's drag (`gtkwidget.c:2360`) |
| Pull down at the top, refresh view `refreshing` or disabled, or none there | The scroll view claims and the band stretches at the top | The refresh view steps out and "every touch scrolls" |
| Both at once | While `refreshing`, the refresh view's gap is outside the scroll view and the displacement inside. They add, and each closes on its own spring | Two nodes, two translations, no shared state |
| Pull up at the end, or any drag along a scrollable axis | The scroll view claims at 8 px | Nobody else wants it |
| Sideways drag on a row of a vertical list | The scroll view denies at 8 px. `PrielSwipeBin` claims at 16 px, or `AdwNavigationView`'s back swipe does | The dominant axis is not scrollable |
| Diagonal, more down than sideways | The scroll view claims at 8 px and the swipe bin's sequence is cancelled | Dominant axis. The swipe bin wants at least as much sideways as vertical |
| A scroll view in a scroll view, other axis | The outer one denies, the inner one claims, on the same event | Each by its own axis |
| A scroll view in a scroll view, same axis | The outer one claims | Ancestor first, as two stock scrolled windows |
| A bounce at the top | Never arms a refresh | The refresh view arms from a touch, and a bounce is none |
| A touch that catches a fling, a bounce or a spring back at the top | The scroll view keeps it. A pull down stretches the band and arms no refresh | The scroll view claimed at touch-down, and a claim takes the sequence from every other gesture in the pick stack, ancestors included (`gtkwidget.c:2405-2432`) |

The refresh view finds the top of the list by walking to a `GtkScrolledWindow` and reading its
adjustment (`src/priel-refresh-view.c:219-233`). The internal window is one, so the walk works
unchanged.

## API

`PrielScrollView` is a final `GtkWidget` with the CSS name `scroll-view`. It is buildable, and its
`<child>` is the `child` property. No version macro is added before decision 0001.

| Member | Type | Default | Meaning |
|---|---|---|---|
| property **child** | `GtkWidget`, nullable | none | the content. A `GtkScrollable` is used as it is, anything else is put into a `GtkViewport` by the internal window. The getter returns the widget that was set, never the viewport |
| property **hadjustment** | `GtkAdjustment`, read-only | the internal window's | for reading and for scrolling by program |
| property **vadjustment** | `GtkAdjustment`, read-only | the internal window's | same |
| property **hscrollbar-policy** | `GtkPolicyType` | `automatic` | forwarded. `never` also means no touch scrolling on that axis |
| property **vscrollbar-policy** | `GtkPolicyType` | `automatic` | forwarded |
| property **propagate-natural-width** | `gboolean` | FALSE | forwarded |
| property **propagate-natural-height** | `gboolean` | FALSE | forwarded |
| property **overlay-scrolling** | `gboolean` | TRUE | forwarded. Overlay scrollbars as stock |
| property **allow-mouse-drag** | `gboolean` | FALSE | the primary mouse button drags like a finger |
| signal **edge-reached** | `(GtkPositionType)` | | re-emitted from the internal window |
| signal **edge-overshot** | `(GtkPositionType)` | | a displacement began at that edge |

Not in v0, each additive later: `min-content-*`, `max-content-*`, `has-frame`,
`window-placement` and a `kinetic-scrolling` switch. No consumer needs them, the view is sized by
its parent, and a frame would have to stay still while its content moves.

```c
#define PRIEL_TYPE_SCROLL_VIEW (priel_scroll_view_get_type ())
PRIEL_API G_DECLARE_FINAL_TYPE (PrielScrollView, priel_scroll_view, PRIEL, SCROLL_VIEW, GtkWidget)

PRIEL_API GtkWidget     *priel_scroll_view_new (void);
PRIEL_API GtkWidget     *priel_scroll_view_get_child (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_child (PrielScrollView *self, GtkWidget *child);
PRIEL_API GtkAdjustment *priel_scroll_view_get_hadjustment (PrielScrollView *self);
PRIEL_API GtkAdjustment *priel_scroll_view_get_vadjustment (PrielScrollView *self);
PRIEL_API GtkPolicyType  priel_scroll_view_get_hscrollbar_policy (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_hscrollbar_policy (PrielScrollView *self, GtkPolicyType policy);
PRIEL_API GtkPolicyType  priel_scroll_view_get_vscrollbar_policy (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_vscrollbar_policy (PrielScrollView *self, GtkPolicyType policy);
PRIEL_API gboolean       priel_scroll_view_get_propagate_natural_width (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_propagate_natural_width (PrielScrollView *self, gboolean propagate);
PRIEL_API gboolean       priel_scroll_view_get_propagate_natural_height (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_propagate_natural_height (PrielScrollView *self, gboolean propagate);
PRIEL_API gboolean       priel_scroll_view_get_overlay_scrolling (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_overlay_scrolling (PrielScrollView *self, gboolean overlay_scrolling);
PRIEL_API gboolean       priel_scroll_view_get_allow_mouse_drag (PrielScrollView *self);
PRIEL_API void           priel_scroll_view_set_allow_mouse_drag (PrielScrollView *self, gboolean allow_mouse_drag);
```

No `Ebb*` type, no velocity, no friction and no distance is public.

What the child keeps doing, since the brief asks:

| Child or input | Behaviour |
|---|---|
| `GtkListView`, `GtkColumnView`, `GtkTextView`, `GtkViewport` | Used directly through their adjustments. A column view's header stays where the column view puts it and travels with a displacement like everything else |
| A widget that is not scrollable | Wrapped in a `GtkViewport` by the internal window (`:4360-4367`) |
| Scrollbar policies | Forwarded. An axis with `never` neither scrolls nor displaces |
| `propagate-natural-*` | Forwarded. The view's own measure passes the internal window's through |
| Focus scrolling | Stock. The write stops a fling |
| Keyboard | Stock bindings on the internal window. The write stops a fling |
| Mouse wheel, touchpad | Stock, including touchpad kinetic scrolling and the glow |
| Dragging a scrollbar | Stock. The view denies touches that begin on one |

### In `behaviour/`

```c
typedef struct _EbbFling EbbFling;   /* plain struct, no allocation: friction, coefficient, velocity, distance, duration */

void   ebb_fling_init        (EbbFling *fling, double friction, double ppi);
void   ebb_fling_start       (EbbFling *fling, double velocity);          /* px/s, signed */
double ebb_fling_distance    (const EbbFling *fling);                     /* px, signed */
double ebb_fling_duration    (const EbbFling *fling);                     /* ms */
double ebb_fling_value_at    (const EbbFling *fling, double time_ms);     /* px from the start, signed */
double ebb_fling_velocity_at (const EbbFling *fling, double time_ms);     /* px/s, signed, 0 from the duration on */
double ebb_fling_accumulate  (double velocity, double last, double floor, double ceil, double max);

typedef struct {
  double               rubber_band_c;         /* 0.55 */
  double               fling_friction;        /* 0.015 */
  double               fling_ppi;             /* 160 */
  double               fling_min_velocity;    /* 50 px/s */
  double               fling_max_velocity;    /* 8000 px/s */
  double               accumulate_floor;      /* 0.33 */
  double               accumulate_ceil;       /* 1.0 */
  double               accumulate_max;        /* 6.0 */
  EbbVelocityEstimator velocity_estimator;    /* EBB_VELOCITY_LEAST_SQUARES */
  double               velocity_window_ms;    /* 100 */
  double               velocity_idle_gap_ms;  /* 40 */
  bool                 velocity_from_release; /* false */
  double               press_delay_ms;        /* 100 */
  double               press_flash_ms;        /* 64 */
} EbbScrollPreset;
```

`EbbScrollPreset` sits in `behaviour/ebb-preset.h` next to `EbbPreset`, and the comments are the
values `priel_adwaita_scroll_preset (EbbScrollPreset *preset)` writes. `ebb_fling_accumulate` does
not clamp, the caller clamps to `fling_max_velocity`. The drag threshold is not in the struct
because it is read from `GtkSettings`. The springs are `AdwSpringAnimation`s in `src/` with the
vocabulary's parameters.

The seam (`src/priel-scroll-view-private.h`) can hold an overdrag on an axis without a touch
(negative before the start, positive past the end, 0 lets go without a spring), start a fling with
a given finger velocity, and report per axis the displacement, the running motion (none, drag,
fling, spring back, bounce) and the fling's velocity. How a test file reaches it is P33's code, as
in P14.

## Documentation paragraph

> A scroll view scrolls its [property@Priel.ScrollView:child] the way a phone does. Under a finger
> the content keeps moving after the release, a second flick adds to the first, and past the end
> the content gives way and springs back. Keyboard, mouse wheel, touchpad and scrollbars behave
> exactly as in a [class@Gtk.ScrolledWindow], which the view uses inside.
>
> Use it in place of a `GtkScrolledWindow` around a list on a touch screen. Read and set the
> position through [property@Priel.ScrollView:vadjustment]. To load more at the end, connect to
> [signal@Priel.ScrollView::edge-reached]. A [class@Priel.RefreshView] goes around the scroll
> view, not inside it.
>
> The view draws no background. Past the end the content moves away and what is behind the view
> shows, so give the view's parent the background the list should have.

## Accessibility

| Decision | Value | Reason |
|---|---|---|
| Role | `GTK_ACCESSIBLE_ROLE_GENERIC` | The stock scrolled window has the same (`:913`). The view is a container without meaning of its own |
| Scroll actions | The internal window's scrollbars: role `scrollbar` (`gtkscrollbar.c:259`), a `GtkAccessibleRange` whose `set_current_value` writes the adjustment (`:114-143`), and the `controls` relation to the child (`gtkscrolledwindow.c:4383-4387`) | This is GTK's accessible scroll path and it is untouched. GTK answers AT-SPI `ScrollTo` with "not supported" for every widget (`gtkatspicomponent.c:214`, `:218`), so there is nothing else to forward |
| A write from an assistive tool | Stops a fling, like any foreign write | The tool's position wins |
| Keyboard and wheel | Unchanged, see API | Brief |
| Reduced motion | The bounce is not started. Fling, band and spring back stay | Motion table |
| Strings | None. The view has no label, no tooltip and no announcement | It says nothing a scrollbar does not say |
| Focus | The view is not focusable and adds no focus stop | The child takes focus as in a scrolled window |

The a11y test asserts: the view's role, a scrollbar accessible below it whose value follows the
adjustment, a value written the way `set_current_value` writes it stops a running fling and leaves
the displacement at 0, Page Down moves the value by the stock amount, and with reduced motion a
fling to the end leaves the displacement at 0 on every frame.

## Follow-ups for other phases

These are outside this file and are in the P32 report.

1. **Refresh view text.** `refresh-view.md` calls its child "usually a `GtkScrolledWindow`". With
   P33 that line names the scroll view as well. The refresh view's code does not change: its walk
   finds the internal window, and the scroll view's early claim needs no help from it.
2. **`EbbScrollPreset`** and `priel_adwaita_scroll_preset ()`, with P33. `EbbPreset` and the swipe
   tracker's values do not change.
3. **`bench/traces/fling.trace`**, its generator entry and the three `coast_*` metrics in
   `bench/analyse.py`, with P33.
4. **The demo.** `demo.md` gets the scroll view's switch and its row in the nesting table (the
   refresh view around the scroll view, the scroll view around the list). `demo/demo-mouse-scroll.c`
   goes when the demo's list sits in a `PrielScrollView` with `allow-mouse-drag`.
5. **Vocabulary.** The section "Scrolling" in `adwaita-vocabulary.md` holds the values this spec
   took from outside Adwaita, each with its source line. It is written with this spec.
6. **Curlew** is the first consumer. Its message list sits in a `GtkScrolledWindow` inside a
   `PrielRefreshView` today. The swap is one widget and belongs to Curlew's own plan.

## Findings

1. Four parts of `GtkScrolledWindow` are written again because none has a public hook ("Wrap or
   replace").
2. Touch and touchpad have different curves and different end cues in one widget ("End of the
   content").
3. Without motion a fling that reaches the end gives no cue ("End of the content").
4. GTK has no press delay under a touch, and the view writes `:active` on its child's widgets
   ("Press feedback").
5. The values of the fling, the estimator, the band's 0.55 and the two press times are not in
   Adwaita. They are Android's and iOS's, named in the brief, and recorded in the vocabulary as
   borrowed, not as Adwaita. No radius, opacity, colour or easing is new.
6. Rule 11 names `flick.trace`, which is horizontal. The check uses a vertical twin with the same
   numbers ("The device criterion").

## Decisions for sign-off

1. **Wrap, with four parts written again.** The internal `GtkScrolledWindow` keeps the child, the
   scrollbars, keyboard, wheel and touchpad. Drag, velocity, curve and accumulation are the view's.
2. **The whole pane moves** past the end, scrollbar included, by one translation.
3. **Friction 0.015**, Android's. Below 1408 px/s a fling stops shorter than GTK's for the same
   release velocity, above it much further, and the least-squares estimate raises the release
   velocity of a real flick. 0.0107 is the prepared alternative.
4. **Accumulation by GTK's rule**, as the brief says. Equal flicks settle near 1.8 times the
   finger's speed (about 2.8 times one flick's distance), and a harder flick multiplies. Android's
   flywheel, which climbs to the cap under equal flicks, is the alternative.
5. **Press feedback by state flags** on the child's widgets: 100 ms delay, 64 ms flash for a quick
   tap.
6. **The bounce**: a fling that reaches the end runs out `v / 86` px and returns in 291 ms. It is
   removed under reduced motion and with animations off, and then the end has no cue.
7. **Spring back clamped**, bounce not clamped, both on the navigation spring.
8. **Content that fits does not move.** No band on a list shorter than the view.
9. **Rule 11 on a vertical twin** of `flick.trace`, with the bounds 436.5, 471.6 and 471.6 px.
10. **API subset**: no `min-content-*`, `max-content-*`, `has-frame`, `window-placement` in v0.

The device review of P33 decides 3, 4 and 6 by feel on the 6T. A change of friction is one number
in the preset and one regenerated vector table. A change of the accumulation rule is one function
in `behaviour/` and its vector table.

Signed off:
