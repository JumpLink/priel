# P51 — `PrielViewPager`: look and motion, specified

Status: written 2026-11-28, waiting for sign-off (`docs/design/view-pager.md`)
Executor: `paid-opus` + Fable · Needs: P50 signed off · Unblocks: P52

**Goal.** `docs/design/view-pager.md`, complete enough that P52 chooses nothing — a sideways drag
that turns the pages of an `AdwViewStack` while the view switcher's indicator follows the finger,
and a widget that reads as if libadwaita had shipped it. Five VibeOS apps wrote this by hand; the
dialer flings its tabs at 400 px/s (`dialer/src/call-history.c:21`).

**Read first:** `docs/design/adwaita-vocabulary.md`; `docs/design/touch-arbitration.md` (P50 — the
axis lock and the pager's rank against a swipe row are decided there, not here); concept §8.2 row
1 and the A8 row of werkstatt's upstream-candidates log; `docs/design/swipe-bin.md` (the two must
speak one language for a horizontal drag). Measure `AdwCarousel`, `AdwViewStack`,
`AdwViewSwitcher` and `AdwViewSwitcherBar` in the installed 1.10 before writing: the concept's
"holds no stack and drives no switcher" is the gap this fills, and the exact public surface of
each decides whether the pager wraps or composes.

## Deliverables

`docs/design/view-pager.md` with a **state table**, a **motion table**, the CSS nodes, the API, the
accessibility section and a **Retirement** section; `tests/reftests/view-pager/<state>.ref.ui`
(+ `.css`) for every row of the state table, built from stock widgets only and rendered with
`build/tests/render`. State names are the first column, in backticks; no other table row in the
file starts that way.

## Must decide

1. **Wrap, compose or carry.** `AdwCarousel` has the gesture and no stack; `AdwViewStack` has the
   pages and no gesture. Decide whether the pager holds an `AdwViewStack` and drives the
   transition itself, or hosts an `AdwCarousel` and keeps the stack's page objects beside it.
   Name every behaviour the rejected option cannot reach. A re-implementation of a stock
   transition is a finding with a reason, not a default.
2. **What the pages are.** `AdwViewStackPage` carries title, icon, badge and `visible`. Say what
   a hidden page does to the drag (skipped, or a dead end), what a page added or removed mid-drag
   does, and whether the pager ever instantiates more than the two pages a drag can show.
3. **The switcher's indicator follows the drag.** This is the point of the block and the hardest
   part: `AdwViewSwitcher` draws its own selection and has no public per-fraction API (measure
   it). Decide the mechanism — the pager sets the stack's visible child only at the end and the
   switcher is told a fraction through a Priel API, or Priel ships its own switcher. Whichever,
   **the switcher's buttons stay the pointer and keyboard path**, which is exactly what the
   upstream candidate promises.
4. **Motion table.** Follow 1:1. Content follows the finger 1:1 inside the page width. Released:
   navigation spring with the release velocity, to the neighbour or back. A flick shorter than
   the commit distance that carries enough velocity still commits (the dialer's 400 px/s is
   evidence of the need, not a value to copy — give the value from the vocabulary and the
   tracker's preset). At the first and last page: no overshoot (P50 decision 16, which
   overrides the `ebb_rubber_band` this brief first asked for). A second touch on a running settle. The switcher's indicator in each row.
5. **The commit distance.** Say whether it is the swipe row's max(72 px, 35 %) or the stack's
   own, and why one horizontal gesture in Priel may or may not differ from the other.
6. **No new value.** Page spacing, the gap between pages while dragging, any dimming of the
   outgoing page: from the vocabulary or not at all. If pages touch edge to edge, say so; a
   stock carousel's spacing is a measured number to cite, not to invent.
7. **Reduced motion and animations off**, per motion row. The finger still moves content, as
   `AdwNavigationView` does.
8. **Pointer, touchpad and keyboard.** Two-finger horizontal scrolling drives the same tracker;
   `allow-mouse-drag` as the v0 widgets have it. The keyboard path is the switcher's buttons plus
   whatever `AdwViewStack` already answers; name it, add nothing that duplicates it.
9. **Where it may appear.** Top-level views only, the HIG's view-switcher pattern. Not for a
   navigation stack, not for a carousel of content. The API cannot enforce it, so the
   documentation paragraph says it.
10. **Accessibility, with the strings.** Role and name, the announcement when the page changes
    without a visible switcher (English msgid, priority), and the guarantee that every page is
    reachable by key and pointer with no gesture at all.
11. **Variants.** RTL mirrors the direction of travel and the switcher; large text at 200 %;
    high contrast — say what carries "this page is current" when the indicator's colour is not
    enough.
12. **Where it meets the others.** Cite `docs/design/touch-arbitration.md` for the row-versus-page
    case and the diagonal drag; do not restate the rule. Say which rows of P50's vector table are
    this widget's to test.
13. **API**, final: the properties, the signals and the page accessor. Name the type that an app
    passes a stack through, and whether `GtkBuildable` builds pages inline as `AdwViewStack` does.
14. **Retirement.** A8 is a libadwaita candidate. If libadwaita ships a paging `AdwViewStack`:
    what Priel deletes, what an app changes, and whether a type alias or a deprecation cycle
    carries it across. Design the API so that the answer is "change the type name", not "rewrite
    the page handling".

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/view-pager.md
for s in $(grep -oP '^\| `\K[a-z0-9-]+(?=` \|)' docs/design/view-pager.md); do
  ./dev/headless-run -- build/tests/render tests/reftests/view-pager/$s.ref.ui /tmp/$s.png || exit 1; done
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/view-pager/dragging.ref.ui /tmp/pager-%s.png
grep -qE '^## Retirement' docs/design/view-pager.md
grep -c '^Signed off: ' docs/design/view-pager.md     # 1, written by Pascal
```

All fourteen points are answered with a value and a reason, and no value is missing from the
vocabulary file. A measured claim about `AdwViewSwitcher`'s public surface carries the header and
line it came from. If the widget cannot be drawn from the vocabulary, say so and stop.
