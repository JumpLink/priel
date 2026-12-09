# P57 — `PrielMediaViewer`: look and motion, specified

Status: resumed 2026-12-09 by [the remaining-work plan](../README.md): specified from the Photos app's viewer (P73, P82), an O draft revised by Fable
Executor: `paid-opus` + Fable · Needs: P50 signed off · Unblocks: P58

**Goal.** `docs/design/media-viewer.md`, complete enough that P58 chooses nothing — a full-screen
picture that follows the finger, pages sideways to its neighbours, dismisses on a drag down, and
zooms by pinch and double tap with a rubber band at the limits. No blur, no lift: the backdrop
fades with the drag distance and the navigation spring settles everything. VibeOS Software wrote
the whole thing (`software/src/sw-viewer.h`: paging, drag-away, pinch to 4×, one-finger pan);
camera (`camera/src/cam-viewfinder.h`) and video (`video/main.c`, double tap skips 10 s) each wrote
part of it, and Curlew has `media-viewer.ts`.

**Read first:** `docs/design/adwaita-vocabulary.md` (`.osd`, the backdrop and dimming variables,
the pill radius, `GtkVideo`'s overlay precedent); `docs/design/touch-arbitration.md` (P50 — the
axis lock between the drag-down dismiss and the sideways paging is decided there, and point 1 says
whether a claim can be revised when the finger turns); concept §8.2 row 3; `docs/design/demo.md`
for how a full-screen surface sits over the shell. Measure `AdwCarousel`, `GtkPicture`,
`GtkGraphicsOffload`, `AdwDialog` presented fullscreen and `GtkGestureZoom` in the installed
GTK 4.24.1 and libadwaita 1.10 before writing.

## Deliverables

`docs/design/media-viewer.md` with a **state table**, a **motion table**, the CSS nodes, the API
and the accessibility section; `tests/reftests/media-viewer/<state>.ref.ui` (+ `.css`) for every
row of the state table, built from stock widgets only and rendered with `build/tests/render`.
State names are the first column, in backticks; no other table row in the file starts that way.

This block has **no Retirement section**: unlike A7, A8, A9 and G12 it is not an upstream
candidate. Say in one line why — the viewer composes stock pieces an app could also compose, and
what libadwaita is missing is the gesture arbitration, which Priel owns.

## Must decide

1. **What the viewer is.** A widget an app puts in a window, a presentation of its own, or an
   `AdwDialog` shown fullscreen. The decision carries the Escape key, the back gesture, the
   window title and whether the app's header bar is still there. Pick one with the HIG's reason;
   name what the rejected options cannot reach.
2. **Paging.** `AdwCarousel` holds the neighbours and already swipes (concept: "Priel on
   `AdwCarousel`"). Decide whether the viewer hosts one or whether `PrielViewPager` (P51) is the
   right host instead — and if the two blocks share a mechanism, say which one owns it, so the
   same drag is not written twice. A zoomed picture pans instead of paging: give the exact rule
   for when panning hands back to paging at the picture's edge.
3. **The drag-down dismiss.** The picture follows the finger 1:1 downwards; the backdrop fades
   with the distance; past a commit distance the release dismisses. Give the distance from the
   vocabulary (the swipe row's max(72 px, 35 %) is the nearest precedent — take it or justify
   another), what the backdrop fades between (two existing variables, never a literal), and
   whether the picture also shrinks as it travels. A shrink is a scale, which is motion Adwaita's
   dialogs already do: cite the precedent or drop it.
4. **Zoom.** Pinch to a maximum (the survey measured 4× in Software — a value to cite, not
   automatically to copy) and a minimum of fit. Double tap toggles between fit and a fixed step,
   centred on the tap point. At the limits `ebb_rubber_band` resists and the navigation spring
   returns. Say what happens to the zoom when the picture is paged away and back.
5. **The chrome.** Any close button, counter or caption is `.osd` as the vocabulary's OSD rules
   describe, and it hides while the finger is down. Give what shows, where, and when it comes
   back. If it auto-hides on a timer, the duration comes from the vocabulary or there is no timer.
6. **Motion table.** Follow 1:1. Opening, the drag down, the release that dismisses, the release
   that returns, paging, the pinch, the rubber band at each limit, the double tap, the chrome
   appearing and hiding. Trigger, property, from, to, driver, clamp, reduced motion, animations
   off. A second touch during each transition — a pinch that starts while a dismiss settles is
   the realistic case.
7. **Haptics.** Which of the five events fire and where, consistent with
   `docs/design/touch-arbitration.md` point 8. `limit` at a zoom limit is the obvious candidate;
   decide whether it repeats while the finger holds past the limit (it must not buzz).
8. **Reduced motion and animations off**, per motion row. A fade is not a substitute for a
   dismiss the finger drove: say what reduced motion actually changes.
9. **Variants.** RTL mirrors the paging direction and the chrome; large text at 200 % for the
   counter and caption; high contrast for the OSD surface (the vocabulary names the only
   treatment it has, a 1 px `currentColor` ring).
10. **What it shows.** A `GtkPicture` is the first case; a `GtkVideo` and a live camera
    viewfinder are named consumers. Say whether the viewer takes any widget, any `GdkPaintable`,
    or a model of them, and what `GtkGraphicsOffload` means for a video that must not be
    transformed. Video's double-tap-to-skip is the app's action, not this widget's: say how an
    app gets the tap.
11. **Accessibility, with the strings.** Role and name, the announcement when the picture changes
    (English msgid, priority), Escape and the keyboard path to every gesture: next, previous,
    zoom in, zoom out, reset, close. A gesture with no key is a defect.
12. **Where it may appear.** Content worth filling the screen with. Never as a navigation
    mechanism between pages of an app. The documentation says it.
13. **API**, final: the properties, the signals, and the model or child the app supplies.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/media-viewer.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/media-viewer.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/media-viewer/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/media-viewer/dragging-away.ref.ui /tmp/mv-%s.png
grep -c '^Signed off: ' docs/design/media-viewer.md     # 1, by delegation (0008)
```

All thirteen points are answered with a value and a reason, and no value is missing from the
vocabulary file. A measured claim about `AdwCarousel` or `GtkGraphicsOffload` carries the header
and line it came from. If the viewer cannot be drawn from the vocabulary, say so and stop.
