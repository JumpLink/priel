# Priel v0 — plan

The executable plan for the five v0 blocks of the Adwaita extension concept (werkstatt,
`docs/projects/adwaita-extension-concept.md`). The concept decides *what* and *why*; this
directory decides *in which order* and *when a phase is done*.

| | |
|---|---|
| Written | 2026-11-24 (Opus); revised the same day (Fable): one file per phase, executable gates, measured Adwaita inputs |
| Target | GNOME runtime 51 — `gtk4 >= 4.24`, `libadwaita-1 >= 1.10` |
| First consumer | Curlew. Showcase: VibeOS Messaging, after v0 and after the developer conversation |
| First device | OnePlus 6T, VibeOS 0.1.3 / LineageOS |

## How to execute a phase

Read **this file and your phase file**, then what the phase lists under "Read first". Not the
other phases, and the concept only where a section is cited. A phase is done when its gate passes
on a clean checkout; the last commit of the phase sets `Status: done <date>` in its file
(`grep -H '^Status:' docs/plan/v0/p*.md` is the board).

| Executor | For |
|---|---|
| **S** `paid-sonnet` | code: C, meson, GIR, tests, CI, catalogues |
| **F** `paid-opus` with Fable (`anthropic/claude-fable-5-2`; check `kontingent`, line `7d-fable`) | look and motion: specs and visual reviews |
| **P** Pascal | the phone, a camera, a human conversation, a sign-off |

No `GO` agent: that tier is exhausted. S escalates to `paid-opus` only after failing its gate,
with the failing output quoted.

## Shared rules

1. **An S phase makes no visual decision.** Look, motion, strings and accessible names come from
   `docs/design/<widget>.md`. A gap in the spec means stop and report; the spec phase is re-run.
   Guessing a margin is a gate failure even when the tests pass.
2. **Specs are checkable.** A widget spec carries a *state table* (one row per static state,
   each with a reference built from stock widgets in `tests/reftests/<widget>/*.ref.ui`, GTK's
   reftest convention) and a *motion table* (one row per transition: trigger, property, from, to,
   driver, clamp, reduced motion, animations off). The implementation passes when it renders
   like the reference and a test asserts every motion row. A mismatch is fixed in the code or by
   re-running the spec, never by loosening the comparison.
3. **The vocabulary is `docs/design/adwaita-vocabulary.md`.** F phases read it first. No new
   motion constant, radius, opacity or colour in v0; a widget that cannot be drawn from it is a
   finding to write down.
4. **Gates are commands.** `./dev/gates.sh` runs every commit gate; `./dev/gates.sh <suite>…`
   runs the named suites, with `display`, `a11y` and `visual` under `./dev/headless-run`. Suites:
   `core` (no display), `display` (injected input), `a11y`, `visual` (reftests),
   `introspection`, `bench` (never gates a commit). **A skipped test is a failure** unless the
   phase names the skip. A doc phase passes on `! grep -inE 'tbd|todo|open question' <file>`
   plus Pascal's `Signed off: <date>` line.
5. **Variants** come from the vocabulary file's last table. `--dark` is not high contrast and
   `GTK_TEXT_DIR` does not exist.
6. **Nothing reaches the real desktop:** every GUI, test and screenshot runs under
   `./dev/headless-run`.
7. **Parallel phases** work in their own worktree on `phase/pNN`, touch only their own files, and
   rebase onto `main` before pushing.
8. **The experiment log.** Every phase appends a row to `docs/results/ai-log.md`: phase, who
   wrote it, review rounds, defects a person found that the gates missed.
9. **Stop conditions are outcomes.** Where a phase says "stop and report", stopping passes it.
   Widening a tolerance or working around the platform does not.
10. Agents never file anything upstream and never edit werkstatt from here; follow-ups for
    werkstatt go into the phase's report.

## Phases

| P | Phase | By | Needs | Delivers |
|---|---|---|---|---|
| [00](p00-scaffold.md) | Scaffold, CI, harness | S | — | a tree where every gate runs |
| [01](p01-behaviour-maths.md) | Spring, velocity, rubber band | S | 00 | `behaviour/` maths |
| [02](p02-decision.md) | Commit decision, preset struct | S | 01 | the pure decision |
| [03](p03-traces-injection.md) | Trace corpus, touch injection | S | 00 | proof that injected touch arrives |
| [04](p04-swipe-tracker.md) | `EbbSwipeTracker`, Adwaita preset | S | 02, 03 | the tracker |
| [05](p05-conformance.md) | Conformance with `AdwSwipeTracker` | S | 04 | keep or drop the tracker |
| [06](p06-haptics.md) | Haptics client | S | 00 | five events, no-op without feedbackd |
| [07](p07-arbitration-prototype.md) | Back swipe vs row swipe, build | S | 04, 06 | prototype on the 6T |
| [08](p08-arbitration-verdict.md) | Back swipe vs row swipe, verdict | P | 07 | decision 0001 — **the API gate** |
| [09](p09-introspection.md) | GIR, typelib, docs, GJS smoke | S | 00 | `gi://Priel?version=0` |
| [10](p10-demo-spec.md) | Demo: shell, content, screenshots | F | — | `docs/design/demo.md` |
| [11](p11-demo-skeleton.md) | Demo skeleton, gettext, metainfo | S | 00, 10 | the product face |
| [12](p12-probe.md) | Measurement probe | S | 03, 11 | per-frame CSV |
| [13](p13-swipe-bin-spec.md) | `PrielSwipeBin` spec | F | 05, 08 | spec, references, motion table |
| [14](p14-swipe-bin.md) | `PrielSwipeBin` | S | 06, 09, 12, 13 | block 3 |
| [15](p15-swipe-bin-a11y.md) | `PrielSwipeBin` accessibility | S | 14 | the a11y suite |
| [16](p16-swipe-bin-review.md) | `PrielSwipeBin` review | F, P | 15 | accepted or defects |
| [17](p17-context-spec.md) | Context menu: `GtkPopoverBin` audit, spec | F | 03 | outcome A or B |
| [18](p18-context-bin.md) | Context menu, built | S | 06, 09, 11, 17 | block 5 |
| [19](p19-refresh-spike.md) | Pull to refresh: feasibility | S | 04 | decision 0002, go or no-go |
| [20](p20-refresh-view-spec.md) | `PrielRefreshView` spec | F | 19 (go) | spec, references, motion table |
| [21](p21-refresh-view.md) | `PrielRefreshView` | S | 06, 09, 12, 20 | block 4 |
| [22](p22-gallery.md) | The list, its presets, screenshots | S | 14, 18, 21 | the gallery |
| [23](p23-gallery-review.md) | Gallery and widget review | F, P | 22 | accepted or defects |
| [24](p24-reference-android.md) | Reference Android app | S | 03 | configuration R's subject |
| [25](p25-baselines.md) | Runs R and A, tolerances frozen | P | 12, 24 | the baseline |
| [31](p31-scroll-measurement.md) | Scroll feel: Software against the demo, on the 6T | P, S | 22 | decision 0007: go or no-go |
| [32](p32-scroll-view-spec.md) | `PrielScrollView` spec | F | 31 (go) | spec, references, parity vectors |
| [33](p33-scroll-view.md) | `PrielScrollView` | S | 09, 12, 32 | the scroll view, Ebb physics |
| [26](p26-curlew-packaging.md) | Priel inside Curlew's builds | S | 16, 23, 31 (33 on go) | module, `@girs/priel-0` |
| [27](p27-curlew-integration.md) | Curlew uses the three widgets | S | 26 | hand-written paths deleted |
| [28](p28-curlew-review.md) | Curlew review, device check | F, P | 27 | accepted or defects |
| [29](p29-verdict.md) | Run B, first verdict | P | 25, 28 | **v0 done** |
| [30](p30-messaging-showcase.md) | VibeOS Messaging showcase | P, F, S | 29 | runs C and D; outside v0 |

The "Needs" column is authoritative. The tracks:

```
foundation    00 → 01 → 02 → 04 → 05        03 and 06 beside 01 and 02
arbitration   04 + 06 → 07 → 08 (Pascal)
swipe         05 + 08 → 13 → 14 → 15 → 16
context       03 → 17 → 18
refresh       04 → 19 → 20 → 21
product       10 → 11 → 12                  09 beside
gallery       14 + 18 + 21 → 22 → 23
measurement   03 → 24 → 25 (Pascal)
scroll        22 → 31 (Pascal) → 32 → 33        go only; 31 decides, 23 does not wait
consumer      16 + 23 + 31 (+ 33 on go) → 26 → 27 → 28 → 29 → 30
```

**Can run in parallel:** 00 and 10 now. After 00: 01, 03, 06, 09 and 11 together; 17 and 24 as
soon as 03 is done. After 04: 05, 07 and 19 together — the phone prototype and the riskiest
block start as early as they can. Only the swipe track waits for Pascal's thumb.

**After v0:** carrying `@gjsify/adwaita-extended` into Priel is
[decision 0006](../../decisions/0006-adwaita-extended-migration.md) and the four phases of the
[v1 stub](../v1/README.md); none may start before 29. P27's step 5 is bounded by that decision —
the TypeScript `SwipeRow` is deleted in p40, not at 27.

## What needs Pascal

| Phase | What | Blocks |
|---|---|---|
| 08 | the arbitration rule on the 6T, and the five haptic events in the same session | `PrielSwipeBin`'s API: 13 to 16 |
| 10, 13, 17, 20 | sign-off on a spec; 17 also picks outcome A or B | the build phase after each |
| 31 | `sudo` for input-boost, the phone, the blind rating, acknowledge a no-go | 32, 33 |
| 32 | sign-off on the scroll spec | 33 |
| 16, 23, 28 | sign-off on a review, with the device in hand | 26, 29 |
| 19 | acknowledge a no-go, if it is one | 20, 21 |
| 25, 29 | baselines, frozen tolerances, the verdict | everything after v0 |
| before 24, 26 | three decisions listed in those files: a purpose-built reference app, when Priel goes public, Windows and macOS | 25, 27 |
| any time | the libspongy conversation; filing anything upstream | nothing in v0 |

## Left open on purpose

- **Block 5 may be GTK's.** `GtkPopoverBin` (GTK 4.22) does most of what `PrielContextBin` was
  meant to. P17 measures the gap; Priel wraps it or ships nothing, and never re-implements it.
- **Pull to refresh may not ship.** P19 can end in a no-go, as the concept says in advance.
- **`EbbSwipeTracker` may not survive P05.** The Adwaita rule outranks sharing.
- **The behaviour layer's name and home.** `behaviour/` stays internal, MIT, `ebb_`-prefixed.
