# AGENTS.md — priel

Operating guide for AI agents in **priel**: Adwaita widgets that libadwaita does not ship, in C on
GTK 4, shaped so each one could move upstream by swapping its prefix. Follows the
[agents.md](https://agents.md/) convention; when this repo is a submodule of **werkstatt**, that
repo's AGENTS.md carries the workspace rules. The executable plan is
[docs/plan/v0.md](docs/plan/v0.md); the concept lives in werkstatt
(`docs/projects/adwaita-extension-concept.md`) and is the authority for scope.

## Layout

- `src/` — `libpriel-0`, the public widget library. **LGPL-2.1-or-later.** Public API uses GTK and
  libadwaita types only. Ships GIR (`Priel-0`), typelib, pkg-config and gi-docgen docs.
- `behaviour/` — internal static library, prefix `ebb_` / `Ebb*`, **MIT**. Gesture trackers,
  velocity, springs, rubber band, commit decisions. Not installed, not in the GIR, symbols hidden.
  Written to move into libspongy (or its successor) later: keep it free of anything Priel-specific.
- `demo/` — `eu.jumplink.PrielDemo`, the product face and the home of the measurement probe. MIT.
- `bench/` — trace corpus, replay runner, result log tooling. The probe ships in the demo, never in
  a library.
- `po/` — gettext domain `priel`; English msgids, `de.po` complete in the same commit.

## Gates (must pass)

```bash
meson setup build -Dintrospection=enabled -Ddocumentation=true -Dtests=true -Dexamples=true
meson compile -C build
meson test -C build --suite core --print-errorlogs
./dev/headless-run -- meson test -C build --suite display --print-errorlogs
uvx reuse lint
clang-format --dry-run --Werror $(git ls-files '*.c' '*.h')
msgfmt --check --statistics po/de.po -o /dev/null
```

A GUI or a long-running process goes through `./dev/headless-run` — never onto the real desktop.
Benchmarks (`meson test -C build --suite bench`) do not gate a commit.

## Hard rules

| Rule | Why |
|---|---|
| **Priel is Adwaita, without compromise** | No design decision may be bent towards Material or any other language. The only review questions are "what does the HIG say" and "what would libadwaita's maintainers do". A question starting with "would this still work when restyled" is out of order |
| **No new motion constant, radius, opacity or colour in v0** | Use libadwaita's springs (navigation: damping 1, mass 1, stiffness 1000), the stylesheet's variables (`--dim-opacity`, `--destructive-bg-color`, …) and its radii. A widget that cannot be drawn from that vocabulary means the design is wrong, not that the vocabulary needs an addition |
| **`behaviour/` contains no visuals** | No CSS, no `snapshot`, no colour, no icon, no string, no CSS name. It turns input into numbers and decisions. Every threshold is a parameter; the Adwaita preset lives in `src/`, never in `behaviour/`. A piece of it that needs a string is in the wrong layer |
| **No `Ebb*` type in public API** | `behaviour/` is internal in v0 and its name is unsettled (`libebb` is taken). A widget that needs a behaviour parameter exposes it as Priel API |
| **Prefer libadwaita's machinery** | `AdwSpringAnimation` for settles, `AdwSpinner` for progress, `AdwToast` for undo. Never a parallel implementation where a public, sufficient API exists |
| **Licence per directory, REUSE-clean** | `src/` LGPL-2.1-or-later, `behaviour/` + `demo/` MIT, data CC0-1.0. Every file carries SPDX headers; `reuse lint` is a gate. A file in the wrong directory for its licence is a licensing bug |
| **No patched GTK, ever** | Only public GTK and libadwaita API. Platform improvements are detected at runtime, never by a build option, so one binary is correct on stock GNOME and faster on VibeOS. A platform problem is logged as an upstream candidate, never papered over inside a widget |
| **Accessibility before a widget counts as done** | Role and name, a keyboard and pointer path to every action a gesture triggers, an announcement for state that is otherwise only visible, reduced motion honoured, high contrast, RTL mirrored, large text at 200 %. Asserted with `gtk_test_accessible_assert_*` in the `display` suite |
| **API version 0 is not frozen before the phone prototype** | The back-swipe-versus-row-swipe conflict decides `PrielSwipeBin`'s API. Do not add `PRIEL_AVAILABLE_IN_*` promises before plan phase 10 has a verdict |
| **Agents never file anything upstream** | No issue, comment or merge request at GNOME, GTK or any third-party project — they reject AI-written contributions. Candidates go into werkstatt's upstream-candidates log; Pascal raises them by hand |
| **Decisions are tested, not asserted** | The commit decision is a pure function with the vectors Reminder already has (72 px commits at width 100, 71 does not; 140 at width 400, 139 does not). Conformance against `AdwSwipeTracker` and `adw_spring_animation_calculate_value` is a test, not a claim |

## Commits

Conventional, imperative, subject ≤ 50 chars, atomic, each leaves the tree building. Scopes:
`src`, `behaviour`, `demo`, `bench`, `build`, `po`, `docs`, `ci`.
