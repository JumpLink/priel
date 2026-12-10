# P58 — `PrielMediaViewer`

Status: resumed 2026-12-09 by [the remaining-work plan](../README.md): the Photos app's viewer moves into `src/`, and Photos uses it; built on `phase/p58`, done 2026-12-10. The flick handoff gate had failed (viewer 4 of 10, pager 7 of 10 at load 3-4.7) on the estimator, not on the widget: `bench/analyse.py` paired the latest event's position with the frame time, and bursty replay events made the 100 ms window span 87-104 ms of motion, so `fv` read 1328-1599 px/s for a 1666.7 px/s trace (`handed` was 1.00 throughout). The estimator now fits a least-squares slope over the event timestamps (`2bf3125`, same for every scene, band unchanged); re-measured at load 5.6-8.4, viewer 10 of 10, pager 10 of 10. The viewer's drag frames cost 13-15 us at p50 and 2 ms at worst of CPU, the pager's the same, so the 50 ms frames were scheduling stalls under load, not a viewer defect
Executor: `paid-sonnet` · Needs: P50, P57, P06, P09, P12 · Unblocks: P65

**Goal.** The viewer VibeOS Software wrote by hand (`software/src/sw-viewer.h`), in the shape
`docs/design/media-viewer.md` chose, with camera and video as the second and third consumers.

**Read first:** `docs/design/media-viewer.md` — the API, the state table, the motion table, the
CSS nodes. It is complete by its gate; anything you would have to choose is a gap: stop and
report. `docs/design/touch-arbitration.md` for the axis lock and the rows this widget owns.

## Files

`src/priel-media-viewer.{c,h}`, `src/priel-media-viewer-private.h` (the test seam: set the zoom,
the pan offset, the dismiss offset and the page fraction, and read each back), `src/priel.h`,
`src/stylesheet/` as the spec lays out, `tests/media-viewer.c`, `tests/media-viewer-motion.c`,
`tests/a11y-media-viewer.c`, `tests/reftests/media-viewer/<state>.ui`,
`demo/prototypes/media-viewer-demo.c` (MIT, `-Dexamples=true`, not installed, with a
`--self-test`), `po/` if the spec names strings.

If the spec decided the viewer pages through `PrielViewPager`, this phase uses it and adds no
second pager. If it decided the opposite, the paging lives here and P52's widget is untouched.
Either way, one mechanism exists in the tree, not two.

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 10 lands in P65, after P64
has specified it.

## Fixed by rule, not by the spec

- Settles are `AdwSpringAnimation`s started with the finger's release velocity. The rubber band at
  a zoom or pan limit is `ebb_rubber_band`, the existing one, with no new multiplier.
- The tracker is `EbbSwipeTracker` with the Adwaita preset. The pinch is `GtkGestureZoom`; Priel
  wraps GTK's machinery and never re-implements a gesture that exists.
- Colours, opacities and radii come from CSS variables; no literal reaches C. `.osd` chrome is
  styled, never drawn.
- Haptics through P06 at the moments the spec names, at most one per threshold crossing per touch.
- No `Ebb*` type in public API.
- A video child is offloaded as the spec says; a transform that breaks offloading is a finding to
  report, not a thing to leave in.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-media-viewer-demo --self-test
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-media-viewer-demo \
    --probe=/tmp/mv.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/mv.csv --assert handoff=0.9..1.1
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|0\.55|[0-9]+px' src/priel-media-viewer.c
! grep -rn 'Ebb' src/priel-media-viewer.h
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **visual:** every state equals its reference in light, dark, high contrast and high-contrast
  dark, and in RTL — at rest, dragging away at two distances, zoomed, at a zoom limit, paging,
  with the chrome hidden.
- **motion:** one test per row of the motion table through the seam, including the second touch
  during each transition and the reduced-motion and animations-off columns.
- **display:** injected traces — a drag down past the commit distance dismisses, one pixel short
  returns; a horizontal drag pages; a diagonal drag resolves to exactly one of them per the axis
  lock, and the claim is revised or not as `docs/design/touch-arbitration.md` point 1 rules; a
  pinch past the maximum rubber-bands and returns; a double tap toggles the zoom at the tap point;
  a zoomed picture pans to its edge and only then pages.
- **arbitration:** the rows of P50's vector table that name this widget, as display tests.
- **a11y:** role and name, the picture-change announcement through `priel_announce ()`, Escape,
  and every gesture reachable by key with no touchscreen at all; large text at 200 %.
- gi-docgen builds the page with its CSS-nodes section.

Append to the report, for werkstatt's upstream log: what `AdwCarousel` would need to hold this
viewer's zoomed state, and whether `GtkGraphicsOffload` survived the transforms this widget
applies.
