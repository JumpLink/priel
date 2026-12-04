# P89 — Priel on Windows and macOS

Status: done 2026-12-04 — CI builds and tests on Linux, Windows x64 (MSYS2 UCRT64), macOS arm64 and x64; floor GTK 4.22 / libadwaita 1.9
Executor: `paid-sonnet` · Needs: nothing · Unblocks: P43, P94, P97

**Goal.** Priel builds on Windows (x64) and macOS (arm64 and x64) against the same GTK and
libadwaita that Curlew and Lotsman ship there, and passes its `core` suite in CI on both. Curlew
and Lotsman can then load `libpriel-0` and `Priel-0.typelib` from their bundles.

Why: Curlew and Lotsman ship on Windows and macOS. Decision 0009 lets neither drop a TypeScript
widget for a Priel one until Priel works there.

## Steps

1. **Find out first, change nothing.** How do Curlew's release builds get GTK, libadwaita and
   their typelibs for `darwin` and `windows` (`projects/curlew/.github/workflows/release.yml`,
   `gjsify ship`, the gjsify hub's runtime packaging)? Where would a C library built with Meson
   join that bundle? Report in at most 15 lines with a proposal, then stop until the orchestrating
   session answers.
2. Add a `windows` and a `macos` job to `.github/workflows/ci.yml` that build Priel with
   `-Dintrospection=enabled -Dtests=true -Dexamples=false` and run the `core` suite.
3. Fix what breaks inside Priel, portably: no POSIX-only calls in `src/` or `behaviour/`. Haptics
   are a no-op off Linux, detected at runtime as the concept requires, never by a build option
   that changes behaviour on Linux.
4. A bug in gjsify's machinery is fixed there, at the core, with a test (werkstatt's
   "fix at the core" rule), never worked around in Priel.
5. One row in `docs/results/ai-log.md`.

## Gate

```bash
./dev/gates.sh            # Linux unchanged
gh run list -R JumpLink/priel --workflow ci.yml -L 1 --json conclusion --jq '.[0].conclusion'   # success, all jobs
```

The `display`, `a11y` and `visual` suites stay Linux-only; say so in the job, do not skip them
silently. A skipped `core` test is a failure.
