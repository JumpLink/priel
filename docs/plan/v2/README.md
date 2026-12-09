# Priel v2 — plan

The executable plan for the **eight P1 blocks** of the Adwaita extension concept (werkstatt,
`docs/projects/adwaita-extension-concept.md`, §8.2). The concept decides *what* and *why*; this
directory decides *in which order* and *when a phase is done*.

| | |
|---|---|
| Written | 2026-11-27 (Opus), from the catalogue Pascal approved the same day |
| Authority | concept §8.2, the catalogue approved 2026-11-27 ("as proposed"), and §14's lift of "no P1 work before the first verdict" |
| Target | GNOME runtime 51; floor `gtk4 >= 4.22`, `libadwaita-1 >= 1.9` since P89 |
| Consumers | the VibeOS apps, one named per block below. Curlew stays v0's and v1's business |
| First device | OnePlus 6T, VibeOS 0.1.3 / LineageOS |

[v0's README](../v0/README.md) owns the shared rules, the executor legend (**S** `paid-sonnet`,
**F** `paid-opus` with Fable, **P** Pascal; v2 adds **O**, `paid-opus` without Fable, for a short
draft that Fable then revises) and the gate conventions. They apply here unchanged,
including rule 1 (an S phase makes no visual decision), rule 2 (specs carry a state table and a
motion table), rule 3 (the vocabulary file is the authority for every value), rule 7 (a parallel
phase works in its own worktree on `phase/pNN` and touches only its own files) and rule 8 (every
phase appends a row to `docs/results/ai-log.md`).

## Why P1 runs now

Pascal decided on 2026-11-27 that the catalogue is approved and P1 is built next, which lifts the
concept's rule that no P1 work starts before the first verdict. He tests on the device at the end.
So:

- **No phase here may depend on [P16](../v0/p16-swipe-bin-review.md),
  [P23](../v0/p23-gallery-review.md), [P25](../v0/p25-baselines.md),
  [P29](../v0/p29-verdict.md) or [P31](../v0/p31-scroll-measurement.md).** Those are the phases
  that wait for a thumb on the 6T, and v2 would otherwise inherit that wait. The "Needs" columns
  below contain none of them.
- The two couplings that exist anyway are written down, not wished away. **P16 may change
  decision [0001](../../decisions/0001-back-swipe-vs-row-swipe.md)**, whose arbitration rule
  P50 cites: P50 therefore writes every rule so that it holds under all four of 0001's rules, and
  says per row which of them it would have to be re-read under. **P23 may file defects against
  `PrielRefreshView`**, which P63 extends: P63 touches the pointer path only and leaves the
  touch path as P21 built it, so a P23 defect lands in P21's files, not in P63's.
- v1 is decision 0009's: every adwaita-extended widget in C. Its widget-only phases start now,
  its app phases wait for P26. v1 phases and v2 phases share the three-agent limit.

## The eight blocks, their consumer and their phases

Every block names the VibeOS app that needs it, with the evidence path from concept §8.2 (paths
relative to `projects/vibeos/apps/` in werkstatt). The demo gains one preset per block.

| Block | Working type | Named consumer, evidence | Preset | Spec | Build |
|---|---|---|---|---|---|
| View-stack paging (**A8**) | `PrielViewPager` | dialer `dialer/src/call-history.c:21` (fling at 400 px/s); also software, contacts, clock, camera | 7 | [51](p51-view-pager-spec.md) | [52](p52-view-pager.md) |
| Selection mode (**A9**) | `PrielSelectionGesture` | contacts `contacts/src/ct-list.c:178,882`; also files, settings, dictate | 8 | [53](p53-selection-mode-spec.md) | [54](p54-selection-mode.md) |
| Pinned section headers (**G12**) | `PrielPinnedHeader` | contacts `contacts/src/ct-list.c:229` ("it covers the rows passing under it"); also browser, settings | 9 | [55](p55-pinned-header-spec.md) | [56](p56-pinned-header.md) |
| Media viewer | `PrielMediaViewer` | software `software/src/sw-viewer.h` (paging, drag-away, pinch to 4×, pan); also camera, video | 10 | [57](p57-media-viewer-spec.md) | [58](p58-media-viewer.md) |
| Sidebar swipe (**A7**) | `PrielSidebarGesture` | files `files/src/fm-drawer.c:244` `fm_drawer_attach_edge` | 11 | [59](p59-sidebar-gesture-spec.md) | [60](p60-sidebar-gesture.md) |
| Long press as a second action | `EbbLongPress` | calculator `calculator/src/calc-button.h`; clock `clock/src/timer-setup.h` (⌫ held clears), dialer, files | 12 | — | [61](p61-long-press.md) |
| Touch selection guard | `EbbTextGuard` | messaging `messaging/src/msg-bubble.h` (selectable bubble text in a scrolling thread); also browser, Curlew | 13 | — | [62](p62-text-guard.md) |
| Pointer overscroll for refresh | `EbbOverscroll` | browser `browser/src/nb-refresh.c` is touch-only, so a docked phone has no refresh gesture | 14 | — | [63](p63-pointer-overscroll.md) |

The last three are **Ebb-only helpers that make no visual decision**, so each is a single S phase
under v0 rule 1. The five widgets each get a spec phase (F) and a build phase (S).

## Phases

| P | Phase | By | Needs | Delivers |
|---|---|---|---|---|
| [50](p50-touch-arbitration.md) | The touch arbitration map | F | — | `docs/design/touch-arbitration.md` — **the gate on everything** |
| [51](p51-view-pager-spec.md) | `PrielViewPager` spec | F | 50 | spec, references, motion table, retirement |
| [52](p52-view-pager.md) | `PrielViewPager` | S | 50, 51, P06, P09, P12 | block A8 |
| [53](p53-selection-mode-spec.md) | Selection mode spec | F | 50 | spec, references, motion table, retirement |
| [54](p54-selection-mode.md) | Selection mode, built | S | 50, 53, P06, P09 | block A9 |
| [55](p55-pinned-header-spec.md) | `PrielPinnedHeader` spec | F | 50 | spec, references, motion table, retirement |
| [56](p56-pinned-header.md) | `PrielPinnedHeader` | S | 50, 55, P09 | block G12 |
| [57](p57-media-viewer-spec.md) | `PrielMediaViewer` spec | F | 50 | spec, references, motion table |
| [58](p58-media-viewer.md) | `PrielMediaViewer` | S | 50, 57, P06, P09, P12 | the viewer |
| [59](p59-sidebar-gesture-spec.md) | `PrielSidebarGesture` spec | F | 50 | spec, references, motion table, retirement |
| [60](p60-sidebar-gesture.md) | `PrielSidebarGesture` | S | 50, 59, P06, P09 | block A7 |
| [61](p61-long-press.md) | `EbbLongPress`, the second action | S | 50, P06 | an Ebb helper, no widget |
| [62](p62-text-guard.md) | `EbbTextGuard`, the selection guard | S | 50 | an Ebb helper, no widget |
| [63](p63-pointer-overscroll.md) | `EbbOverscroll` + the refresh view's pointer path | S | 50, P21 | pointer and wheel refresh |
| [64](p64-demo-spec.md) | The demo's eight new presets, specified | F | 51, 53, 55, 57, 59 | `docs/design/demo.md` revised |
| [65](p65-demo.md) | The demo built, screenshots, metainfo | S | 52, 54, 56, 58, 60, 61, 62, 63, 64 | presets 7 to 14 |
| [66](p66-device-review.md) | The P1 review, with the device in hand | F, P | 65 | accepted or defects |
| [67](p67-prototype-scroll-views.md) | Every touch-scrolled demo list in `PrielScrollView` | S | P33, 52, 61, 63 | no stock scrolling left in the prototypes |
| [68](p68-end-of-content-spec.md) | One end of content, specified | O, F | P32, 50 | `docs/design/end-of-content.md` |
| [69](p69-end-of-content.md) | One end of content, built | S | 67, 68 | refresh pull and band as one |
| [70](p70-spongy-comparison.md) | The demo's list on Priel, libspongy or stock, switchable | S | 67 | a felt and measured comparison |
| [71](p71-contacts-screen.md) | One real screen: contacts, every block in it | S | 54, 56, 69, 70 | the demo opens on an app, not a catalogue |
| [72](p72-scroll-stutter.md) | Why the engine had no momentum, measured on the 6T | O | 70 | the coast survives a scrollable child |
| 82 | Photos opens from its tile; tiles and cards take a press | S | 71, P79 | the viewer grows from the tile and shrinks back, `.priel-tile` press feedback, tests |
| 83 | Large title, tap on the header, index strip | S | 73, 82 | Contacts: the title shrinks into the header bar with the scroll, a tap on the bar scrolls to the top, an A–Z strip with a haptic tick, tests |
| 84 | Large title on the other apps | S | 83 | Messages, Settings and Photos get the large title and the header tap; Clock only the tap (its title is the switcher's); the strip stays Contacts-only; the self-test flake hunt |
| 85 | Uniform haptics | S | 84 | An audit of every touch moment in `docs/haptics.md` ("Where each event fires"); the Photos tile long press, the viewer dismiss and a finger on a switch row tick; tests that a pointer, a key and a program do not |
| 86 | Cleanup | S | 85 | The demo self-test's 11 CRITICALs fixed in `PrielSwipeBin`; rule 2 in the design docs; the ai-log filled to P85; `po/priel.pot` regenerated; rule 2 tests for RTL and a root page; `PRIEL_DEVICE_SCALE` not read by release builds |

P86 note, open: one `--self-test` run in 14 segfaulted after "photos tap" (0 in 13 before the P86 fix, 10/10 clean either side on a re-run): `GtkScrolledWindow` measures a freed child under `AdwViewStack`, in `gtk_widget_get_request_mode`. Treated as a rare flake that predates the fix; not chased in P86.

The "Needs" column is authoritative. The tracks:

```
arbitration   50                                  one document, and nothing starts before it
ebb           50 → 61                             the three helpers are independent of each other
              50 → 62
              50 → 63
paging        50 → 51 → 52
selection     50 → 53 → 54
headers       50 → 55 → 56
viewer        50 → 57 → 58
sidebar       50 → 59 → 60
demo          51 + 53 + 55 + 57 + 59 → 64 → 65    65 also needs every build phase
device notes  67, 68 → 69 → 66                     from Pascal's 6T notes of 2026-11-28
feel first    67 → 70 → 71 → 6T, then 57, 59, 64 resume or change
review        65 → 66 (Pascal, batched)
```

**Can run in parallel.** Nothing beside 50. After 50: 61, 62, 63 and the whole F chain at once —
three S worktrees plus one F. After a spec is signed off, its build phase joins them, so 52, 54,
56, 58 and 60 run beside each other and beside the remaining specs. 65 is the first phase that
needs everything, and 66 is one sitting.

**At most one F phase at a time**, because only one Fable agent runs at once. The order is
**50 → 51 → 53 → 55 → 57 → 59 → 64**, by value to the VibeOS apps: paging is written by hand in
five apps, selection mode in four, pinned headers in three, the viewer in three, the sidebar in
one. Check `kontingent`, line `7d-fable`, before each dispatch.

## Preset numbers are assigned here

Each build phase proves itself through its own standalone prototype under `demo/prototypes/`
(MIT, `-Dexamples=true`, not installed — the pattern of
[P19](../v0/p19-refresh-spike.md)) and **touches neither `demo/` proper nor
`docs/design/demo.md`**. The presets land in one commit in P65, after P64 has specified them.
That is what keeps five parallel S phases out of one preset table.

The numbers are fixed here so no two phases reach for the same one: **7** paging, **8** selection
mode, **9** pinned headers, **10** media viewer, **11** sidebar, **12** long press, **13** text
guard, **14** pointer overscroll. Presets 0 to 6 keep every meaning
[demo.md](../../design/demo.md) gives them, and every existing call of `--scene` and `--state`
keeps working.

## Where the blocks meet v0's widgets

Six of the eight blocks want a touch that a v0 widget may also want. That is why P50 is first and
why no spec may settle its own case. One rule, written once, in
`docs/design/touch-arbitration.md`; every build phase tests its own rows of it.

| Block | Meets | The fight |
|---|---|---|
| Paging (A8) | `PrielSwipeBin`, `AdwNavigationView` | a horizontal drag on a row inside a paged view: three claimants for one direction. Decision 0001's rules rank navigation against the row; the pager is a fourth |
| Paging (A8) | `PrielScrollView` (P33) | a diagonal drag in a list inside a page: the axis lock decides, and it must decide once for both |
| Selection mode (A9) | `PrielContextBin` | both enter on a long press on the same row. One of them may have it, and the loser needs another path |
| Selection mode (A9) | `PrielScrollView` (P33), `PrielSwipeBin` | the drag that extends a selection is vertical, which is scrolling; on a swipe row it is also the row's gesture if it drifts sideways |
| Pinned headers (G12) | `PrielRefreshView`, `PrielScrollView` (P33) | the refresh gap opens above the content and the scroll view displaces it past the end: does the pinned header travel with either? |
| Media viewer | `PrielSwipeBin` | none in one window, but the viewer's own drag-down dismiss and its horizontal paging fight each other, which is the same axis-lock rule |
| Sidebar (A7) | `AdwNavigationView`, `PrielSwipeBin`, the VibeOS compositor | an edge swipe is decision 0001's rule 2 strip, and on VibeOS the compositor takes a 30 px edge strip before the app sees it (0001, "The system back gesture") |
| Text guard | `PrielScrollView` (P33), `PrielSwipeBin` | a touch on selectable text inside a scrolling thread, on a row that swipes |
| Pointer overscroll | `PrielRefreshView`, `PrielScrollView` (P33) | a wheel or two-finger scroll at the top of a list: scroll, or arm the refresh |

**`PrielScrollView` is not a dependency.** P32 is running and P33 is open, so every rule above is
written to hold **today against stock `GtkScrolledWindow`** and to stay true when P33 lands;
P32's decision 8 already owns the scroll view's side of it and P50 may not contradict it. A rule
that can only be stated once P33 exists is a finding to write down, not a phase that waits.

## Upstream, and how Priel retires a block

A7, A8, A9 and G12 are filed in werkstatt's
`docs/projects/adwaita-extension-upstream-candidates.md` — libadwaita's or GTK's job, not Priel's,
if either ever takes it. Agents never file anything upstream; Pascal raises them by hand.

So the four specs each carry a **Retirement** section: what Priel deletes, what an app has to
change, and whether a deprecation cycle or a type alias carries the app across. A block that
cannot describe its own retirement is a block whose API is shaped wrong, and that is the point of
asking before the code exists.

## Feel first (2026-11-28)

Pascal on the 6T: the demo is a catalogue and feels nowhere near the VibeOS apps, which scroll with
libspongy. So P57, P58, P59, P60, P64 and P65 are paused. P70 puts libspongy beside Priel in the
same list, P71 builds one real screen from every block, and both go to the device after each
step. What Pascal feels there decides whether the paused phases resume as written.

P72 found the "hakt": a `GtkListView` child's own layout write cut every fling after 78 px. Since
then the rule is **every package ends on the 6T with something Pascal can feel or see**, no spec
or design doc for feel work, one gate run before the merge. P73 turns the demo into a suite of
phone apps ([p73-app-suite.md](p73-app-suite.md)); the paused media viewer lives on in its Photos
app, built in the demo first.

On 2026-12-09 [the remaining-work plan](../README.md) found the condition met and resumed P57–P60
(the viewer specified from Photos'), superseded P64 and P65 by P73, and closed P72.

## What needs Pascal

| Phase | What | Blocks |
|---|---|---|
| specs | nothing since 2026-11-28: the orchestrating session signs by delegation ([0008](../../decisions/0008-delegated-spec-sign-off.md)) | — |
| 66 | the eight blocks on the 6T in one sitting, and the sign-off | v2 done |
| any time | filing A7, A8, A9, G12 or the viewer upstream | nothing here |

## Not in v2

P2 (concept §8.3) — the date and time pickers (A10, a libadwaita candidate first), sheet detents
(A6, an upstream discussion first), false-touch rejection for a full-screen directional swipe, the
back-gesture protocol with VibeOS, and the four items Reminder and Curlew asked for alone. The
widgets concept §5 keeps on the app side stay there: the calendar, board, task and source widgets,
`libspongy`'s scroll view and `libtonal`'s roles.

P78: libspongy behaviour adopted, comparison engines removed (Pascal, 2026-11-30)
