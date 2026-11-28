# P69 — One end of content, built

Status: open
Executor: `paid-sonnet` · Needs: P68 signed, P67 · Unblocks: P66

**Goal.** `PrielRefreshView` and `PrielScrollView` behave at their ends exactly as the signed
`docs/design/end-of-content.md` says, and the amendments it lists are made in `refresh-view.md`
and `scroll-view.md` in the same branch.

**Read first:** `docs/design/end-of-content.md` (the whole file), then the sections of
`refresh-view.md` and `scroll-view.md` it amends. A gap in the spec means stop and report.

## Files

The spec names them. Expected: `src/priel-refresh-view.c`, `src/priel-scroll-view.c`,
`src/priel-adwaita-preset.c`, their tests, and `bench/traces/` for any new distance.

## Fixed by rule

- Every settle is an `AdwSpringAnimation` started with the release velocity.
- No new public property for a curve, a distance or a spring.
- The existing refresh and scroll-view tests keep their cases. A case whose expected value the spec
  changes is changed in the commit that changes the behaviour, with the spec's line cited.

## Gate

```bash
./dev/gates.sh
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/prototypes/priel-overscroll-demo --self-test
./dev/check-symbols.sh && ./dev/girs-check.sh
uvx reuse lint
```

Plus the spec's own motion rows, each asserted by value in a core or display test, and an
`nm -D --defined-only` diff against main that lists only what the spec's API section names.
