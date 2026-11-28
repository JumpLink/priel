# P55 — `PrielPinnedHeader`: look and motion, specified

Status: written 2026-11-28, waiting for sign-off (`docs/design/pinned-header.md`)
Executor: `paid-opus` + Fable · Needs: P50 signed off · Unblocks: P56

**Goal.** `docs/design/pinned-header.md`, complete enough that P56 chooses nothing — a boxed-list
section header in `.heading` that stays at the top of the view while the rows of its section pass
under it. Nothing new is drawn: this block is pure position. VibeOS Contacts wrote a recycling
list of its own for it (`contacts/src/ct-list.c:229`, "the pinned one: it covers the rows passing
under it"); browser and settings each wrote the same sticky header again.

**Read first:** `docs/design/adwaita-vocabulary.md` (`.heading`, the boxed list's shape and radii,
the separator, `can-target`); `docs/design/touch-arbitration.md` (P50 — whether a pinned header can
be touched at all, and what it does while the refresh gap opens, is decided there); concept §8.2
row 6 and the G12 row of werkstatt's upstream-candidates log;
`docs/design/refresh-view.md` (the gap opens above the content, which is exactly where a pinned
header sits); `docs/plan/v0/p32-scroll-view-spec.md` decision 6 (the scroll view displaces content
past the end). Measure `gtk_list_view_set_header_factory`, `GtkListHeader` and `GtkSectionModel` in
the installed GTK 4.24.1 before writing: the candidate says the header is placed and scrolls away,
and the exact public surface decides whether this wraps the list view or overlays it.

## Deliverables

`docs/design/pinned-header.md` with a **state table**, a **motion table**, the CSS nodes, the API,
the accessibility section and a **Retirement** section;
`tests/reftests/pinned-header/<state>.ref.ui` (+ `.css`) for every row of the state table, built
from stock widgets only and rendered with `build/tests/render`. State names are the first column,
in backticks; no other table row in the file starts that way.

## Must decide

1. **Where the position comes from.** The candidate's own words: "the position is known inside the
   list view and nowhere else." Decide the mechanism from public API — an overlay above the scrolled
   window that reads the adjustment and the section boundaries from the model, a second header
   widget outside the list, or a wrapper. Name what each rejected option cannot reach, and name
   every public symbol the chosen one leans on. A private symbol or a timing hack is a no-go, as
   P19's rule had it: say so and stop.
2. **Which header is shown.** With sections of unequal length and a fast fling, the pinned header
   must be the section whose rows are under it, not one frame late. Say how the boundary is found
   (the model's section, a hit test on the list's children) and what happens for a `GtkListView`
   that recycles its rows out from under the query.
3. **The handover between two sections.** The classic behaviour: the incoming header pushes the
   outgoing one up and takes its place. Decide whether Priel does that or crossfades or simply
   swaps, with a reason from the HIG, and get the geometry exactly: the pixel at which the push
   starts, the pixel at which the swap completes. This is the one place the block has a look.
4. **It is not a new surface.** The pinned header is the list's own header, held in place. Decide
   what sits behind it so the rows passing under do not show through — the window background, the
   boxed list's own background, or a dedicated node — and prove it with references on a view, a
   boxed-list page and a sidebar. No new colour, no shadow, no elevation: if the header needs a
   separation cue when content is under it, it is the stylesheet's existing one, cited.
5. **The boxed list's corners.** A section inside `.boxed-list` rounds its first and last row. A
   header pinned over the first row of the next section must not break that shape, and the one
   pinned over a list's own top edge must not round the wrong corners. References for first,
   middle and last section, and for `.boxed-list-separate`.
6. **Motion table.** Follow 1:1. Scrolling down into a section, scrolling up out of it, the
   handover, a fling that crosses three sections, the list at rest. For each: trigger, property,
   from, to, driver, clamp, reduced motion, animations off. A pinned header tracks the finger, so
   most rows have no animation at all — say that explicitly rather than leaving it blank.
7. **The top of the list is crowded.** `PrielRefreshView`'s gap opens above the content and
   `PrielScrollView` displaces it past the end. Cite `docs/design/touch-arbitration.md` point 4 for
   what the header does in each case; do not re-rule it here. Say which states of the state table
   show those cases and build their references.
8. **Reduced motion and animations off**, per motion row.
9. **Variants.** RTL; large text at 200 % — the header grows with the text and the rows below it
   are not covered further than the spec allows; high contrast.
10. **Accessibility, with the strings.** The pinned header must not be announced twice when it is
    both in the list and pinned, and it must not steal focus or the Tab order from the rows. Say
    whether the pinned copy is hidden from assistive technology entirely (and the list's own header
    carries the semantics), the role and name if it is not, and what a screen reader hears when the
    section changes.
11. **Where it may appear.** Long grouped lists whose group matters while reading. Not for a list
    of three sections of two rows. The API cannot enforce it, so the documentation says it.
12. **API**, final: the type, the properties, and how an app says what a section is — whether this
    block requires a `GtkSectionModel` or takes a factory of its own.
13. **Retirement.** G12 is a GTK candidate. If `GtkListView` ever pins its own header: what Priel
    deletes, what an app changes, and whether the app's section model and factory survive untouched.
    Shape the API so the migration is "drop the wrapper", not "rewrite the model".

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/pinned-header.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/pinned-header.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/pinned-header/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/pinned-header/handover.ref.ui /tmp/ph-%s.png
grep -qE '^## Retirement' docs/design/pinned-header.md
grep -c '^Signed off: ' docs/design/pinned-header.md     # 1, written by Pascal
```

All thirteen points are answered with a value and a reason, and no value is missing from the
vocabulary file. Every claim about `GtkListView`'s header factory carries the header and line it
came from. If the position cannot be had from public API, that is a no-go: write it down with the
evidence, say so and stop — the finding goes to werkstatt's G12 row and P56 is skipped.
