# P67 — Every list that is tried by touch scrolls in `PrielScrollView`

Status: done 2026-11-28
Executor: `paid-sonnet` · Needs: P33, P52, P61, P63 · Unblocks: P66

**Goal.** Pascal tries the prototypes on the 6T with a finger, and four of them scroll with stock
`GtkScrolledWindow`, which keeps the touched row lit for the whole scroll and coasts with GTK's
friction (`docs/results/2026-11-28-device-notes.md`). The demo's rule is that every sensible
feature is on by default, and the scroll view is one. After this phase, every list a person can
scroll by touch in `demo/` is in `PrielScrollView`.

**No spec phase.** Nothing new is drawn and no value is chosen: the scroll view is signed
(`docs/design/scroll-view.md`), and so is how it meets each widget here
(`docs/design/touch-arbitration.md`). A conflict between two of them is a finding to report, not a
thing to design here.

## Files

- `demo/prototypes/view-pager-demo.c`: each page's list.
- `demo/prototypes/overscroll-demo.c`: the list under the refresh view. The pointer path of P63
  must keep working through a scroll view, which is what P50 point 6 already rules.
- `demo/prototypes/long-press-demo.c`: the `AdwPreferencesPage` becomes an `AdwToolbarView` with
  a `PrielScrollView`, an `AdwClamp` and the same `AdwPreferencesGroup`s, so that it looks the
  same in every variant. **Finding of the build:** the page is a plain `GtkBox` and nothing in
  it scrolls, so the file stayed unchanged; the brief misread it.
- `demo/priel-demo-window.c`: the message page (`:599`).
- Out of scope, and said so in the report: `demo/prototypes/arbitration.c` and
  `demo/prototypes/refresh-spike.c` (measurement tools of P50 and P13), and the preferences
  dialog (an `AdwPreferencesDialog` owns its scrolled window).

## Fixed by rule

- `src/` and `behaviour/` do not change. The library gains no symbol.
- Each prototype's `--self-test` keeps its cases and passes. A case that changes its result
  because the scroll view now owns the touch is reported with the P50 row that decides it.
- Every reference render that shows one of these pages is unchanged in all four variants.

## Gate

```bash
./dev/gates.sh
./dev/variants.sh all -- ./dev/gates.sh a11y visual
for p in view-pager-demo long-press-demo overscroll-demo text-guard-demo; do
  ./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-$p --self-test || exit 1; done
! grep -nE 'gtk_scrolled_window_new|adw_preferences_page_new' \
    demo/prototypes/view-pager-demo.c demo/prototypes/long-press-demo.c demo/prototypes/overscroll-demo.c
uvx reuse lint
```

Plus an `nm -D --defined-only` diff of `libpriel-0.so` against main that is empty.
