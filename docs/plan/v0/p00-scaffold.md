# P00 — Scaffold, licences, CI, harness

Status: done 2026-11-24
Executor: `paid-sonnet` · Needs: — · Unblocks: everything

**Goal.** A repository that builds almost nothing and passes every gate, so each later phase
inherits a working harness — including the two tools the specs depend on: the reftest runner and
the variant wrapper.

## Files

- `meson.build`, `meson_options.txt` — options `introspection`, `vapi`, `documentation`, `tests`,
  `examples`, `haptics`. Version `0.0.1`, API version `0`, library `libpriel-0.so.0`.
  `gtk4 >= 4.24`, `libadwaita-1 >= 1.10`.
- `src/` — `priel.h`, `priel-version.h.in`, `priel-macros.h` (hidden visibility plus an export
  macro in libadwaita's shape), one trivial symbol. Build **two** targets as libadwaita does: the
  shared library and a static `libpriel_internal` that tests link, so tests reach `*-private.h`.
- `behaviour/meson.build`, `behaviour/ebb.h` — a `static_library`, not installed, not in the GIR.
- `demo/`, `bench/`, `po/`, `docs/` placeholders behind their options.
- `LICENSES/`, `REUSE.toml` — `src/` LGPL-2.1-or-later; `behaviour/`, `demo/`, `bench/`, `dev/`,
  `tests/` MIT; data and docs CC0-1.0. SPDX headers on every file.
- `.editorconfig` — copy libadwaita's. `.clang-format` — libadwaita ships none, so start from
  GTK's and adjust until it fits libadwaita's style. **Measure it:** run the candidate over
  libadwaita's `adw-bin.c` and `adw-spinner.c`; if it rewrites more than 5 % of their lines, drop
  the clang-format gate, keep `.editorconfig` plus `git diff --check`, and correct `AGENTS.md`.
  The style authority is libadwaita's source, not a formatter.
- `dev/headless-run` — copy werkstatt's `scripts/headless-run` with its comment block and the
  three files it needs from `scripts/lib/` (`window-shot.js`, `window-matte.py`,
  `headless-input.js`).
- `dev/variants.sh` — `dev/variants.sh <light|dark|hc|hc-dark|all> -- <cmd>` runs the command
  once per variant with `PRIEL_VARIANT` exported and `%s` in its arguments replaced by the
  variant's name. It starts no compositor itself: `dev/headless-run` reads `PRIEL_VARIANT` and
  sets the colour scheme and `ADW_DEBUG_HIGH_CONTRAST`. The in-process variants (RTL, large text,
  reduced motion, animations off) are set by the tests themselves.
- `tests/render.c` — loads a `.ui` (and a `.css` beside it, if any), renders it offscreen at a
  given size to a PNG. `tests/reftest.c` — renders `X.ui` and `X.ref.ui` and fails when they
  differ, writing `X.diff.png`. Include one passing pair and one pair that must fail
  (`should_fail`), so the runner itself is tested.
- `dev/gates.sh` — as described in the README, rule 4, with `--builddir <dir>` (default `build`).
- `docs/results/ai-log.md` — the experiment log with its header row and this phase's row.
- `.github/workflows/ci.yml` — a `fedora:45` container; `dnf install` the build dependencies plus
  `mutter`; run `dev/gates.sh`. The `visual` suite **must run** in CI.
- gi-docgen comes through a meson wrap (`subprojects/gi-docgen.wrap`), as libadwaita does; REUSE
  through `uvx reuse lint`. One way each.

## Gate

```bash
meson setup build -Dintrospection=enabled -Ddocumentation=true -Dtests=true -Dexamples=true
./dev/gates.sh                       # exit 0
./dev/gates.sh visual                # 2 tests: the pair passes, the should_fail pair is detected
./dev/variants.sh all -- ./dev/headless-run -- build/tests/render tests/reftests/selftest/row.ui /tmp/v-%s.png
magick compare -metric AE /tmp/v-light.png /tmp/v-hc.png null:   # non-zero: high contrast took effect
uvx reuse lint                       # "Congratulations! Your project is compliant"
gh run watch --exit-status           # once, after the push; never poll
```

The CI log must show the `visual` suite with two tests and zero skips. If `mutter --headless`
cannot start in the container, stop and report — a CI without a display tests none of the widgets.
