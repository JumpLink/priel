# P53 — Selection mode: look and motion, specified

Status: written 2026-11-28, waiting for sign-off (`docs/design/selection-mode.md`)
Executor: `paid-opus` + Fable · Needs: P50 signed off · Unblocks: P54

**Goal.** `docs/design/selection-mode.md`, complete enough that P54 chooses nothing — a long press
on a row enters selection mode, a drag extends the selection, the header bar swaps, and no new
colour or radius appears anywhere. Four VibeOS apps repeat this by hand; contacts does it at
`contacts/src/ct-list.c:178,882`.

**Read first:** `docs/design/adwaita-vocabulary.md` (`.selection-mode`, the check button, the
header bar's styles); `docs/design/touch-arbitration.md` (P50 — the long press is ranked there
against `PrielContextBin` and `EbbLongPress`, and the extending drag against scrolling, so neither
is this file's to settle); concept §8.2 row 2 and the A9 row of werkstatt's upstream-candidates
log; `docs/design/context-bin.md` (the long press's timing, what cancels it, the `.has-open-popup`
convention); `docs/design/swipe-bin.md` (a row that both swipes and selects). Measure
`GtkSelectionModel`, `GtkMultiSelection`, `GtkListView`'s selection handling and libadwaita's
`.selection-mode` in the installed 1.10 before writing: the concept says the state exists and the
gestures do not, and the exact public surface decides what this widget adds.

## Deliverables

`docs/design/selection-mode.md` with a **state table**, a **motion table**, the CSS nodes, the API,
the accessibility section and a **Retirement** section;
`tests/reftests/selection-mode/<state>.ref.ui` (+ `.css`) for every row of the state table, built
from stock widgets only and rendered with `build/tests/render`. State names are the first column,
in backticks; no other table row in the file starts that way.

## Must decide

1. **What the block actually is.** The HIG's selection mode is a *pattern*: a model, a style class,
   a header bar. The gap is the two gestures. Decide whether Priel ships a gesture object that an
   app attaches to its list (and the app keeps its own header bar), a controller that also drives
   the model, or a list wrapper. The smallest thing that closes the gap wins; name what each
   rejected option could not reach. A wrapper that owns the app's header bar is almost certainly
   too much — say so with a reason, or justify it.
2. **Entering.** A long press on a row enters the mode and selects that row. Give the delay
   (`gtk-long-press-time`, unscaled, as the context bin has it — or a reason to differ), what
   movement cancels, and whether the pressed row keeps its `:active` look until the mode opens.
   Name the second path for a pointer and a keyboard: a menu item, Ctrl+click, a button. Entering
   with no row selected at all: allowed or not.
3. **The row grows a check button.** This is the one visual change and it has to come from stock:
   `GtkCheckButton` in an `AdwActionRow` prefix, or the list's own selection drawing. Decide which,
   where it sits, what it displaces, and whether the row's other prefix moves or the row widens.
   References for a boxed list, a plain list, a `.rich-list` and a `GtkListView` item.
4. **The transition into the mode.** The check buttons appear, the header bar swaps. The nearest
   stock precedent is `GtkRevealer` (250 ms, eased out cubic, measured in the vocabulary file) and
   `AdwHeaderBar`'s own swap. Pick one per element with the reason; no new duration.
5. **The extending drag.** After the mode is open, a drag over rows extends the selection. This is
   vertical movement, which is scrolling — P50 ranks them, and this file says what the *user sees*:
   which rows are picked (every row the finger passes, or the range from the anchor), what happens
   when the finger reaches the top or bottom edge (auto-scroll, or stop), and whether a drag can
   deselect. On a `PrielSwipeBin` row the same drag may drift sideways: cite P50, do not re-rule.
6. **Motion table.** Follow 1:1. Entering, leaving, a row selected by tap, a row selected by drag,
   the header bar swap, the check button's own check mark (stock). The edge auto-scroll if there is
   one: driver and clamp, from the vocabulary. A second touch during each transition.
7. **Leaving.** Escape, the header bar's Cancel, deselecting the last row — decide which of these
   leave the mode and which do not, and whether the list scrolls back anywhere. Nothing is
   animated that stock does not already animate.
8. **Haptics.** Recommended: `long-press` once when the mode opens, `selection` once per row the
   drag adds. Decide whether a fast drag over twenty rows fires twenty times (it must not buzz) and
   give the rule, consistent with P50's point 8.
9. **Reduced motion and animations off**, per motion row.
10. **Variants.** RTL mirrors the check button's side; large text at 200 % — the check button stays
    its stock size and the row grows; high contrast — the selected row's cue must not rely on the
    accent alone.
11. **Accessibility, with the strings.** The selected state on each row, the announcement when the
    mode opens and when the count changes (English msgid, priority, and whether every row change is
    announced or only the mode), and the full keyboard path: enter, extend with Shift, select all,
    leave. A gesture with no key is a defect.
12. **Where it may appear.** Lists whose items have actions worth doing in bulk. The API cannot
    enforce it, so the documentation says it.
13. **API**, final: the type, its properties, its signals, and how it meets `GtkSelectionModel`
    rather than replacing it. No `Ebb*` type in public API.
14. **Retirement.** A9 is a libadwaita candidate. If libadwaita ships selection mode: what Priel
    deletes, what an app changes, and whether a type alias or a deprecation cycle carries it across.
    Shape the API so an app's migration is a type rename, not a rewrite of its model handling.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/selection-mode.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/selection-mode.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/selection-mode/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/selection-mode/selected.ref.ui /tmp/sel-%s.png
grep -qE '^## Retirement' docs/design/selection-mode.md
grep -c '^Signed off: ' docs/design/selection-mode.md     # 1, written by Pascal
```

All fourteen points are answered with a value and a reason, and no value is missing from the
vocabulary file. A measured claim about `GtkSelectionModel` or `.selection-mode` carries the header
or stylesheet line it came from. If the pattern cannot be drawn from the vocabulary, say so and
stop.
