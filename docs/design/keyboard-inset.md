# `PrielKeyboardInset`, specified

A per-window helper that moves the bottom bar (a composer) with the on-screen keyboard where the
shell says how the keys move, and does nothing anywhere else. Issue atoll-os/priel#2; the shell
side is VibeOS's `vibeos.Shell` (pulpoff/vibeos#58, werkstatt
`docs/projects/vibeos-fork.md`, "The on-screen keyboard makes room").

**Kind:** platform helper, not a widget. It draws nothing and chooses no motion value: the
curve, the start and the length are the shell's, so it adds nothing to
[adwaita-vocabulary.md](adwaita-vocabulary.md). The upstream path is a Wayland protocol for
keyboard insets; the D-Bus interface below is shaped so one could replace it.

## The interface it reads

Session bus, name, path and interface `vibeos.Shell` (`/vibeos/Shell`). The shell sends both only
for apps whose desktop file says `X-Vibeos-Keyboard=overlay`; any other app keeps the shell's own
slide, and the helper sees overlap 0 and no motion.

| Member | Type | Meaning |
|---|---|---|
| `KeyboardOverlap` | property `u` | the logical px the keys cover of the window in front, 0 when they are down |
| `KeyboardMotion` | signal `(i from, i to, x start, u duration, s curve)` | the keys' top edge above the window's bottom at the slide's start and end (negative: below it); `start` in µs of CLOCK_MONOTONIC, the frame clock's time; `duration` in ms, 0 is a jump; `curve` an `AdwEasing` nick (`ease-out-cubic` 200 ms in, `ease-in-quad` 190 ms out, `ease-out-expo`/`ease-out-back` after a swipe down) |

At time *t* the keys cover `max (0, from + (to − from) · curve ((t − start) / duration))`. An
unknown curve name is linear.

## What it does

| Shell | Behaviour |
|---|---|
| no `vibeos.Shell` on the bus (GNOME, Phosh, KDE, a desktop, no session bus) | nothing: `inset` 0, `available` FALSE, the bottom widget's margin and transform untouched |
| `KeyboardOverlap` only (VibeOS before #58) | each change is a jump: margin and `inset` at once, no transform |
| with `KeyboardMotion` | the slide is followed, below |

**A slide.** At the motion's arrival the layout inset becomes `min (inset, covered (from),
covered (to))`: a slide out gives the space back at its start, under the keys; a slide in keeps
it until its end. On each frame of the window's frame clock the bottom widget is translated by
`inset − covered (frame time)` (negative is up). At the end the inset is `covered (to)` and the
translation 0, in the same frame. So the layout changes at most once per slide, never per frame.

**A takeover.** A motion that arrives while one runs replaces it; the shell's `from` is where the
keys are. A slide re-announced with new keys' height keeps its start.

**The overlap with a motion-capable shell.** The shell sends the overlap at the slide's start and
the motion at its first frame. An overlap change therefore waits
`PRIEL_KEYBOARD_INSET_OVERLAP_GRACE_MS` (100 ms, protocol timing, not a motion value) for a
motion; if none comes (a turn of the screen, another window size) it is a jump. During a slide
the overlap is only recorded, and settled after the slide if it differs.

**Motion support** is read once per shell owner by introspecting `/vibeos/Shell` for the signal,
so the first slide after start is already followed. A received `KeyboardMotion` also counts.

**Reduced motion** is the shell's decision: with animations off it sends 0 ms motions, which the
helper applies as jumps.

**The window in front.** The shell measures against the focused window. A motion or overlap is
applied only while the helper's window is active; when it stops being active the inset jumps to
0, when it comes back the last overlap applies as a jump.

## How it touches the widgets

- **Translation:** the bottom widget's CSS `transform: translateY()` through a provider of its
  own (`gtk_style_context_add_provider`, deprecated but the only per-widget provider GTK has; a
  display-wide one would restyle the whole window per frame). GTK re-allocates only that widget
  with the new transform.
- **Inset:** the bottom widget's `margin-bottom` = the margin it had when set + `inset`. Unset,
  it gets its margin back and loses the provider.
- **Scroller:** before each inset change its distance from the end of its content is recorded and
  restored on the adjustment's `changed` until its page size has changed, for at most three
  frames. A transcript at its newest message stays there; one scrolled up keeps its distance.
  The scroller is any widget with a readable `vadjustment` property of type `GtkAdjustment`:
  `GtkScrolledWindow`, `PrielScrollView` and every `GtkScrollable` (`GtkViewport`,
  `GtkListView`, …). GTK has no interface the first two share (`GtkScrolledWindow` is not a
  `GtkScrollable`), so that property is the contract. A replaced adjustment
  (`notify::vadjustment`) is followed; a widget without one is a programmer error
  (`g_return_if_fail`).
- **No bottom widget:** the app reads `inset` and its `notify` and lays out the space itself.

## API

`PrielKeyboardInset` (GObject, final): `priel_keyboard_inset_new (window)`; properties `window`
(construct-only, not referenced), `bottom-widget`, `scroller` (`GtkWidget` with a `vadjustment`, above; was `GtkScrolledWindow` before priel#9), `inset`
(read-only int, changes once per slide) and `available` (read-only). The app keeps a reference
for the window's life. Binding is asynchronous; every failure leaves the helper inert, logged
with `g_debug` only.

## Tests

| Test | Suite | What |
|---|---|---|
| `tests/keyboard-inset.c` | core | the curves against `adw_easing_ease`, the edge vectors, show and hide at sampled frame times, a takeover, an overshoot, the overlap grace |
| `tests/keyboard-inset-bus.c` | core (Linux) | a private bus (`GTestDBus`): no shell is a no-op, an overlap-only shell jumps, a motion shell is followed and a malformed signal ignored |
| `tests/keyboard-inset-display.c` | display | real widgets on the frame clock: no shell touches nothing; each frame the widget sits at layout + translation, the scroller keeps its height during the slide, one relayout per direction, the scroller stays at its end, unset restores the margin; the same slide with a `PrielScrollView`; which widgets the `scroller` accepts, and a replaced adjustment |
