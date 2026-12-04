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
   plus a `Signed off: <date>` line, written by the orchestrating session by
   delegation ([0008](../../decisions/0008-delegated-spec-sign-off.md)); Pascal signs the reviews.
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
| [24](p24-reference-android.md) | ~~Reference Android app~~ dropped | — | — | R is measured on existing apps |
| [25](p25-baselines.md) | Runs R and A, tolerances frozen | P | 12 | the baseline |
| [31](p31-scroll-measurement.md) | Scroll feel: Software against the demo, on the 6T | P, S | 22 | decision 0007: go or no-go |
| [32](p32-scroll-view-spec.md) | `PrielScrollView` spec | F | 0007 (go) | spec, references, parity vectors |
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
measurement   12 → 25 (Pascal)                24 dropped
scroll        22 → 31 (Pascal) → 32 → 33        go only; 31 decides, 23 does not wait
consumer      16 + 23 + 31 (+ 33 on go) → 26 → 27 → 28 → 29 → 30
```

**Can run in parallel:** 00 and 10 now. After 00: 01, 03, 06, 09 and 11 together; 17 and 24 as
soon as 03 is done. After 04: 05, 07 and 19 together — the phone prototype and the riskiest
block start as early as they can. Only the swipe track waits for Pascal's thumb.

## Where v0 stands (2026-11-27)

| | Phases |
|---|---|
| **Done** | 00–07, 09–15, 17–22. P08 is folded into P16: decision 0001 holds provisionally |
| **Done, device check open** | 33 on 2026-11-27: `PrielScrollView`, Android fling and flywheel, rubber band; headless coast 445/477/477 px against AOSP's 436.5/471.6/471.6 (stock 340/379/386). The 6T run is in `dev/device.md` ([scroll-view.md](../../design/scroll-view.md); decision [0007](../../decisions/0007-scroll-view-go-no-go.md) went go from Pascal's device feedback) |
| **Waits for Pascal and the 6T** | 16 (with 08's arbitration, the haptics retest, Shift+F10 in the demo left open by 15), 23, 25, 31 (now the stutter half only) |
| **Then** | 33 after 32's sign-off; 26 (both decisions taken in 0004) → 27 → 28 → 29 |
| **After v0, running alongside** | the P1 catalogue as [v2](../v2/README.md), P50–P66; P50 running since 2026-11-27 |
| **Dropped** | 24 |
| **Outside v0** | 30, a proposal for the VibeOS developer |

Work outside the phases, done on the way:

- **Mouse drag-scroll in the demo** (was `demo/demo-mouse-scroll.c`, now `PrielScrollView:allow-mouse-drag` since P33; spec in
  [demo.md](../../design/demo.md)). With *Drag with Mouse* on, a vertical press-drag scrolls the
  list instead of opening a row. Stock `GtkListView` opens the row; that is an upstream candidate.
- **Going public**, decision [0004](../../decisions/0004-curlew-distribution.md): the name check,
  the README and the history sweep are done. Open: the history
  rewrite to the public commit email, and Pascal's go for the flip.

**Alongside and after v0:** carrying all of `@gjsify/adwaita-extended` into Priel is
[decision 0009](../../decisions/0009-all-widgets-in-c.md) (2026-12-04, replacing 0006's C/TypeScript
rule) and the phases of the [v1 plan](../v1/README.md). The composer, chip and pane specs and the
Windows/macOS build start now; what changes an app waits for 26. P27's step 5 is bounded by that decision —
the TypeScript `SwipeRow` is deleted in p40, not at 27.

**The wider aim** (Pascal, 2026-11-26): Priel is the "future Adwaita" that gives every VibeOS app
the Adwaita look back, modernised for touch and desktop alike, not a scrolling project. Which
widget blocks follow v0 and v1 is decided in the concept (werkstatt,
`docs/projects/adwaita-extension-concept.md`, §8.2 and §8.3) before any phase is written. Approved 2026-11-27; the phases are [v2](../v2/README.md).

## What needs Pascal

| Phase | What | Blocks |
|---|---|---|
| 16 | the swipe review on the 6T, including 08's arbitration rule and the haptics retest | 26 |
| 23, 28 | sign-off on a review, with the device in hand | 26, 29 |
| 31 | `sudo` for input-boost, the phone, the blind rating | nothing: 0007 is go |
| 25, 29 | baselines, frozen tolerances, the verdict | everything after v0 |
| before going public | the moment of the flip ([0004](../../decisions/0004-curlew-distribution.md)) | 26 |
| any time | the libspongy conversation; filing anything upstream | nothing in v0 |

Answered: the spec sign-offs 10, 13, 17, 20 (17 chose outcome B); 19 went go; the reference app
(dropped); public and Linux-only (0004).

## Left open on purpose

Settled since: block 5 wraps `GtkPopoverBin` (P17, outcome B), pull to refresh ships (P19 go),
and `EbbSwipeTracker` survived P05.

- **Scrolling may stay GTK's.** Settled 2026-11-27 for the fling and the end of the content: 0007 went go. P31 still decides the stutter.
- **The behaviour layer's name and home.** `behaviour/` stays internal, MIT, `ebb_`-prefixed.
  `libebb` already owns that prefix, so Ebb is renamed before it is ever published on its own
  (decision 0004).
