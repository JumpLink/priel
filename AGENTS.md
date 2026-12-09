# AGENTS.md — priel

Operating guide for AI agents in **priel**: Adwaita widgets that libadwaita does not ship, in C on
GTK 4, shaped so each one could move upstream by swapping its prefix. Follows the
[agents.md](https://agents.md/) convention; when this repo is a submodule of **werkstatt**, that
repo's AGENTS.md carries the workspace rules. The executable plan is
[docs/plan/README.md](docs/plan/README.md), which orders every open phase across `v0`–`v3` — read
it, [v0's README](docs/plan/v0/README.md) for the shared rules, and **your phase file**, nothing else.
The concept lives in werkstatt (`docs/projects/adwaita-extension-concept.md`) and is the
authority for scope; [docs/design/adwaita-vocabulary.md](docs/design/adwaita-vocabulary.md) is
the authority for every value a widget may use.

## Layout

- `src/` — `libpriel-0`, the public widget library. **LGPL-2.1-or-later.** Public API uses GTK and
  libadwaita types only. Ships GIR (`Priel-0`), typelib, pkg-config and gi-docgen docs.
- `behaviour/` — internal static library, prefix `ebb_` / `Ebb*`, **MIT**. Gesture trackers,
  velocity, springs, rubber band, commit decisions. Not installed, not in the GIR, symbols hidden.
  Written to move into libspongy (or its successor) later: keep it free of anything Priel-specific.
- `demo/` — `eu.jumplink.PrielDemo`, the product face and the home of the measurement probe. MIT.
- `bench/` — trace corpus, replay runner, result log tooling. The probe ships in the demo, never in
  a library.
- `tests/` — widget tests and `reftests/`; `docs/design/` — one spec per widget, `docs/decisions/`
  — numbered verdicts, `docs/results/` — the run log and the experiment log.
- `po/` — gettext domain `priel`; English msgids, `de.po` complete in the same commit.

## Gates (must pass)

```bash
./dev/gates.sh            # everything below, in order; CI runs the same script
meson setup build -Dintrospection=enabled -Ddocumentation=true -Dtests=true -Dexamples=true
meson compile -C build
meson test -C build --suite core --print-errorlogs
./dev/headless-run -- meson test -C build --suite display --suite a11y --suite visual --print-errorlogs
uvx reuse lint
clang-format --dry-run --Werror $(git ls-files '*.c' '*.h')
msgfmt --check --statistics po/de.po -o /dev/null
```

A GUI or a long-running process goes through `./dev/headless-run` — never onto the real desktop.
Benchmarks (`meson test -C build --suite bench`) do not gate a commit. A skipped test is a failure.

## Hard rules

| Rule | Why |
|---|---|
| **Priel is Adwaita, without compromise** | No design decision may be bent towards Material or any other language. The only review questions are "what does the HIG say" and "what would libadwaita's maintainers do". A question starting with "would this still work when restyled" is out of order |
| **Adwaita's vocabulary first, every addition named and logged** | Use libadwaita's springs (navigation: damping 1, mass 1, stiffness 1000), the stylesheet's variables (`--dim-opacity`, `--destructive-bg-color`, …) and its radii. Where a phone needs motion or feedback Adwaita lacks, a new value is allowed in exactly two places: a look value (radius, opacity, colour, duration of a CSS transition) as a `--priel-*` variable in `src/stylesheet/tokens.css`, a motion value as a field of the Adwaita preset (`src/priel-adwaita-preset.c`). Each carries one sentence why, a row in the "Additions" section of `docs/design/adwaita-vocabulary.md` and a V row in werkstatt's upstream-candidates log. Never a palette colour, never a new font, never a new radius family: the look stays Adwaita's, the additions are motion and feedback. Values reach C through CSS variables, classes and preset fields, never as literals |
| **Code never decides look or motion** | Geometry, transitions, strings and accessible names come from `docs/design/<widget>.md`, whose states are reftests (`tests/reftests/`) and whose motion table is tested row by row. A gap in a spec means stop and report, not pick a value |
| **`behaviour/` contains no visuals** | No CSS, no `snapshot`, no colour, no icon, no string, no CSS name. It turns input into numbers and decisions. Every threshold is a parameter; the Adwaita preset lives in `src/`, never in `behaviour/`. A piece of it that needs a string is in the wrong layer |
| **No `Ebb*` type in public API** | `behaviour/` is internal in v0 and its name is unsettled (`libebb` is taken). A widget that needs a behaviour parameter exposes it as Priel API |
| **Prefer GTK's and libadwaita's machinery** | `AdwSpringAnimation` for settles, `AdwSpinner` for progress, `AdwToast` for undo, `GtkPopoverBin` for context menus. Wrap, never re-implement, where a public, sufficient API exists |
| **Licence per directory, REUSE-clean** | `src/` LGPL-2.1-or-later, `behaviour/` + `demo/` MIT, data CC0-1.0. Every file carries SPDX headers; `reuse lint` is a gate. A file in the wrong directory for its licence is a licensing bug |
| **No patched GTK, ever** | Only public GTK and libadwaita API. Platform improvements are detected at runtime, never by a build option, so one binary is correct on stock GNOME and faster on VibeOS. A platform problem is logged as an upstream candidate, never papered over inside a widget |
| **Accessibility before a widget counts as done** | Role and name, a keyboard and pointer path to every action a gesture triggers, an announcement for state that is otherwise only visible, reduced motion honoured, high contrast, RTL mirrored, large text at 200 %. Asserted with `gtk_test_accessible_assert_*` in the `a11y` suite. `--dark` is not high contrast and there is no `GTK_TEXT_DIR` variable: the variants are in the vocabulary file |
| **API version 0 is not frozen before the phone prototype** | The back-swipe-versus-row-swipe conflict decides `PrielSwipeBin`'s API. Do not add `PRIEL_AVAILABLE_IN_*` promises before `docs/decisions/0001-back-swipe-vs-row-swipe.md` is decided (plan P08) |
| **Agents never file anything upstream** | No issue, comment or merge request at GNOME, GTK or any third-party project — they reject AI-written contributions. Candidates go into werkstatt's upstream-candidates log; Pascal raises them by hand |
| **Decisions are tested, not asserted** | The commit decision is a pure function with the vectors Reminder already has (72 px commits at width 100, 71 does not; 140 at width 400, 139 does not). Conformance against `AdwSwipeTracker` and `adw_spring_animation_calculate_value` is a test, not a claim |

## Commits

Conventional, imperative, subject ≤ 50 chars, atomic, each leaves the tree building. Scopes:
`src`, `behaviour`, `demo`, `bench`, `build`, `po`, `docs`, `ci`.

Author and committer are both `Pascal Garber <pascal@jumplink.eu>`. An environment that sets
`GIT_COMMITTER_NAME` or `GIT_COMMITTER_EMAIL` overrides the repository config, so commit with
`GIT_COMMITTER_NAME='Pascal Garber' GIT_COMMITTER_EMAIL=pascal@jumplink.eu git -c
user.email=pascal@jumplink.eu commit`.
