# P56 — `PrielPinnedHeader`

Status: done on wip/p56, awaiting review
Executor: `paid-sonnet` · Needs: P50, P55 with a feasible mechanism, P09 · Unblocks: P65

**Goal.** Block G12: the sticky section header that contacts, browser and settings each wrote by
hand, in the shape `docs/design/pinned-header.md` chose.

**Read first:** `docs/design/pinned-header.md` — the type, the API, the state table, the motion
table, the CSS nodes. It is complete by its gate; anything you would have to choose is a gap: stop
and report. `docs/design/touch-arbitration.md` for what a touch on the header does and for the
refresh-gap and overscroll cases.

## Files

`src/priel-pinned-header.{c,h}`, `src/priel-pinned-header-private.h` (the test seam: drive the
scroll position and read back which section is pinned and at which offset), `src/priel.h`,
`src/stylesheet/` as the spec lays out, `tests/pinned-header.c`, `tests/pinned-header-motion.c`,
`tests/a11y-pinned-header.c`, `tests/reftests/pinned-header/<state>.ui`,
`demo/prototypes/pinned-header-demo.c` (MIT, `-Dexamples=true`, not installed, with a
`--self-test`) hosting a 1,000-row `GtkListView` with sections of unequal length.

**Not in this phase:** `demo/` proper and `docs/design/demo.md`. Preset 9 lands in P65, after P64
has specified it.

## Fixed by rule, not by the spec

- Public GTK and libadwaita API only. If the mechanism the spec chose turns out to need a private
  symbol after all, that is a stop-and-report, not a workaround (v0 rule 9).
- The pinned header shows the same widget content the list's own header factory builds. This block
  does not invent a second header look.
- Colours, radii and the `.heading` style come from CSS; no literal reaches C, and nothing is
  drawn in `snapshot` that the stylesheet could draw.
- No `Ebb*` type in public API. This block has no gesture of its own.

## Gate

```bash
./dev/gates.sh core display a11y visual
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-pinned-header-demo --self-test
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-pinned-header-demo \
    --probe=/tmp/ph.csv --replay=bench/traces/flick.trace
python3 -I bench/analyse.py /tmp/ph.csv
! grep -nE '#[0-9a-fA-F]{3,8}\b|rgba?\(|[0-9]+px' src/priel-pinned-header.c
./dev/check-symbols.sh && ./dev/girs-check.sh
```

- **visual:** every state equals its reference in light, dark, high contrast and high-contrast
  dark, and in RTL — including the handover, the first section, the last section, a boxed list and
  `.boxed-list-separate`.
- **motion:** one test per row of the motion table through the seam: at a given adjustment value,
  which section is pinned and where it sits, to the pixel. The handover's start and completion
  pixels are asserted, not approximated.
- **display:** injected traces — a slow scroll through three sections pins each in turn; a fling
  across three sections never pins the wrong one; a scroll back up unpins at the pixel the spec
  names; a list with one section pins nothing after its own top; an empty section model shows no
  header.
- **frame cost:** the flick trace over 1,000 rows stays inside the P03 statistics of the same list
  without the pinned header. A sticky header that costs frames is a defect of this phase: report
  the number, do not accept it.
- **a11y:** the assistive-technology treatment the spec chose, asserted — no doubled announcement,
  no stolen focus, the Tab order over the rows unchanged; large text at 200 %.
- gi-docgen builds the page with its CSS-nodes section.

Append to the report, for werkstatt's upstream log (G12): every public API this widget leans on to
find a position `GtkListView` already knows, and what `gtk_list_view_set_header_factory` would need
for the header to pin itself.
