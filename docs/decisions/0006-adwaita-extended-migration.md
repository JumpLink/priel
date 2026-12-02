# 0006 — `@gjsify/adwaita-extended` moves into Priel, widget by widget

Status: decided 2026-11-25 — Pascal accepted all five points as proposed; amended 2026-12-02
(points 3 to 5, for the composer only: [amendment](#amendment-2026-12-02-the-composer-goes-first))
Date: 2026-11-24 · Written by `paid-opus` · Affects P26, P27, P29 and the v1 plan

**Number.** Pascal asked for 0005; `docs/plan/v0/p30-messaging-showcase.md` already reserves
`0005-vibeos-messaging-showcase.md` by name and greps for it in its gate, so this is 0006.

## The question

`@gjsify/adwaita-extended` (public gjsify monorepo, `packages/framework/adwaita-extended`, MIT,
0.64.x, own gettext domain `gjsify-adwaita-extended`, 18 widgets, 12 Node-testable helper
entry points, a story per widget) is the home of the hand-written widgets Priel was conceived to
replace. Pascal's direction: adwaita-extended is carried over into Priel, one home for these
widgets. The concept says the opposite for most of them (§2 non-goals, §5: "Calendar, kanban, task
and chat widgets — `@gjsify/adwaita-extended`"), so the two have to be reconciled widget by widget
rather than by moving a package.

The reconciling rule is the concept's own (§11, *GIR and GJS*): **C when it runs per frame or per
event, or when it is general enough to be an upstream candidate; TypeScript when it is
app-domain.** Under that rule "one home for these widgets" is true of the *touch* widgets and
false of the calendar, board and task widgets — those have no gesture, no per-frame work and no
plausible path into libadwaita, and a C month grid would be a second implementation of
`@gjsify/calendar-layout` with no consumer asking for it.

## Classification

| Widget | Class | Where it ends up |
|---|---|---|
| `SwipeRow` | general touch pattern | **C now** — v0 block 3, `PrielSwipeBin`, P13–P16. No new phase |
| `ChatEntry` | general touch pattern | **C in v1** — `PrielMessageEntry`, [p41](../plan/v1/p41-composer-spec.md)/[p42](../plan/v1/p42-composer.md) |
| `ComposerBar` | general | **C in v1** — `PrielComposerBar`, same spec and build phase |
| `ChatActionButton` | general, thin | **C in v1**, folded into the composer spec; 43 lines over `GtkButton` do not earn a type of their own |
| `FilterChip` | general, undecided | stays TS until the upstream question is asked: libadwaita ships no chip, and a pill with a remove button is a HIG gap, not an app widget. Candidate, not a plan item |
| `AdaptivePane` | general, undecided | stays TS. It is composition over `AdwBottomSheet`, `AdwDialog` and a size class — no gesture, no per-frame code. Its value is an upstream candidate (`AdwMultiLayoutView`'s neighbour) and the GTK measurement in its comment, not a C port |
| `TaskRow` | tasks | TS, rebased from `SwipeRow` onto `Priel.SwipeBin` ([p40](../plan/v1/p40-task-row.md)) |
| `DueChip`, `ColorCheck`, `SourceDot`, `SourceBadge`, `SourceList` | tasks, sources | TS. Domain vocabulary — a "source" is Reminder's and Curlew's word, not Adwaita's |
| `BoardCard`, `BoardColumn`, `KanbanBoard` | boards | TS. A kanban board is not an Adwaita pattern and has no upstream path |
| `MonthGrid`, `TimeGrid`, `AgendaList` | calendar | TS, on `@gjsify/calendar-layout`. Their geometry is already one tested place |

18 widgets: 1 to C in v0 (in flight), 3 to C in v1, 2 general but undecided, 12 stay TypeScript.

**Pure logic.** All 12 helper modules stay in the TS package; none moves.

- `swipe-rules` is *reproduced*, not moved: its vectors are P02's C test vectors (72 commits at
  width 100, 71 does not; 140 at width 400, 139 does not — the numbers Reminder's
  `app/tests/unit/widgets/swipe-rules.test.ts` already asserts). The TS file stays as the readable
  specification, which is what P27 step 5 already says.
- `chat-entry-rules` (and its `.spec.ts`) is the **source material for p41's spec**: `entryKeyAction`,
  `submittableText` and `entryHeightRange` are the composer's behaviour, already written down and
  already tested on Node. The C widget must agree with them row for row; the TS file stays.
- `due-state`, `size-class`, `source-names`, `priority-marks`, `adaptive-container`,
  `board-rules`, `calendar-format`, `month-rules`, `time-grid-rules`, `agenda-rules`: domain or
  formatting, Node-testable, no C counterpart.

## Fate of the TS package

**It stays, and becomes a Priel consumer.** Not a thin wrapper over `gi://Priel`, not deprecated.

1. For a ported widget the package exports a **thin TS subclass of the C type** under the same
   name, so a consumer's import does not change: `SwipeRow extends Priel.SwipeBin` keeps
   `TaskRow extends SwipeRow` working, and the subclass carries only what the app layer owns
   (the two action labels, `setSizeClass`, the TS signal names).
2. `@girs/priel-0` becomes a **peer** dependency, as the package already treats `@girs/*`
   (P26 step 2 generates it). The package keeps its MIT licence, its own gettext domain, its
   stories and its 12 helper entry points.
3. What is deleted is the *hand-written gesture code*, not the package: `swipe-row.ts`'s
   `GestureDrag`, the 180 ms `Adw.TimedAnimation` that throws the release velocity away (the
   defect P14 names), the hand-rolled popover and the three menu paths.
4. Nothing is deprecated. A package whose domain widgets have no C counterpart and never will is
   not on a deprecation path; the README gains a line saying which widgets are Priel's now.

**Licence.** No relicensing anywhere, in either direction.

- The TS package may depend on and load an LGPL-2.1-or-later library and stay MIT. LGPL's
  reciprocity binds the library's own source, not a separate work that links it, and MIT is in
  any case compatible in that direction.
- Code *translated* from the MIT TS widget into Priel's `src/` becomes LGPL-2.1-or-later. That is
  allowed twice over: MIT permits relicensing under stricter terms, and Pascal holds the
  copyright on every commit in that directory (`git log --format=%an origin/main --
  packages/framework/adwaita-extended`: Pascal Garber and his own `gjsify-bot`, nobody else).
  Priel's REUSE headers name him, which stays correct.
- **No string moves.** Priel takes action titles from the app, by API (concept §11, *i18n*).
  "Complete" and "Postpone" are Reminder's words and stay in the TS catalogue; Priel's `priel`
  domain holds only what Priel itself says.

**Flathub and Linux-only.** Decision 0004 point 2 (Pascal, 2026-11-24) makes v0 Linux only, so
the TS package must keep working **without** Priel on Windows and macOS, where Curlew also
ships. That bites the composer, not the swipe row:

- `SwipeRow`'s only consumer is Reminder, which ships as a Linux Flatpak (`eu.jumplink.Reminder.json`)
  and nothing else. A Linux-only C subclass is safe there.
- `ChatEntry` and `ComposerBar` are Curlew's, and Curlew ships for Windows and macOS. Either the
  composer port waits until Priel builds on those two through gjsify's Meson machinery, or the
  package carries two implementations behind one export. **Pascal decides** (question 3 below).

## How Reminder and Curlew migrate without breaking

Nothing is big-bang, and the order is forced by the plan, not chosen here.

1. **Curlew first, unchanged.** P26 and P27 stand as written. Curlew does not use `SwipeRow`, so
   P27 touches none of this except its step 5.
2. **A contradiction in P27 step 5, found while writing this.** It says the TypeScript `SwipeRow`
   "is deleted" at P27. It cannot be: Reminder's `TaskRow` extends it, and P29 puts Reminder's
   migration *after* the verdict. Deleting it at P27 breaks Reminder's task list. Read step 5 as
   bounded by this decision: at P27 only the `swipe-rules` sentence applies, and the widget goes
   in [p40](../plan/v1/p40-task-row.md), after the verdict, in the same commit that rebases
   `TaskRow`. P27's own gate does not test for the deletion, so no gate changes.
3. **Reminder after the verdict** (p40), which is also P29's own wording and the better test: the
   API meets an app it was not shaped around.
4. **The composer in v1** (p41, p42, p43), with Lotsman as the consumer that proves it (below).
5. Every step is one version bump of the TS package with the import names unchanged, so a
   consumer that does not want the new widget yet simply does not bump.

## Lotsman or Curlew as the v0 consumer

**Curlew. Measured, not preferred.** The three v0 blocks are swipe actions on rows, pull to
refresh and a long-press context menu; the consumer's job is to *delete hand-written code*, which
is what makes v0 done (concept §9).

| Block | Curlew today | Lotsman today |
|---|---|---|
| Swipe actions on rows | conversation rows with archive and delete, both real writes | nothing. The session list has no per-row action at all — no delete, no rename, no archive (`app/src/frontends/gui/session-list.ts`, 301 lines, `onOpen` is its whole interface) |
| Long-press context menu | three hand-wired paths in two files: `conversation-list.ts:591–600`, `conversation-view.ts:1098–1109`. The concept's whole context-menu rationale is Curlew's | none. No `GestureLongPress`, no `GestureDrag`, no `GestureClick` for a secondary button anywhere in `packages/` or `app/` |
| Pull to refresh | IMAP, a remote source where "check now" means something | nothing to refresh: the agent streams, and the session list reads a local file |

Lotsman exercises **zero of the three blocks**, and using it would mean inventing new app
behaviour — "swipe a session away" — as a side effect of testing a library. That is the wrong
order: Priel replaces code an app already wrote by hand.

**Lotsman is the right second consumer, for the composer, not for v0.** Its `composer.ts` (613
lines) and adwaita-extended's `ChatEntry` + `ComposerBar` are a measured duplicate pair: both are
a `Gtk.TextView` in a `Gtk.ScrolledWindow` capped by min/max content height, both draw the
placeholder as a `canTarget: false` label in a `Gtk.Overlay` because `Gtk.TextView` has no
`placeholder-text` (lotsman's file records the probe that proved it), both use one icon-only
circular button whose icon, tooltip and accessible name move together, both put Enter-sends and
Shift/Ctrl+Enter-breaks in a pure function. They are not quite duplicates — lotsman's bar also
hosts the model, effort and mode row and a status line, and it is `LGPL-3.0-or-later` in its own
repo — but the overlap is the part a C widget would own. That makes Lotsman the consumer that
proves the composer port against a second, independent hand-written version (p43), which is a
stronger test than Curlew alone.

## What Pascal must decide

1. **The rule above** — C for touch and upstream candidates, TypeScript for app domain — rather
   than moving the package. Accepting it means the concept's §2 and §5 keep their wording and
   only the chat widgets move out of them.
2. **`FilterChip` and `AdaptivePane`:** leave both in TypeScript and raise them as upstream
   questions, or put one in v1. My reading: leave both, raise the chip.
3. **The composer and Windows/macOS.** Wait for Priel on those platforms (gjsify's Meson
   machinery, haptics as the no-op) before the composer port, or let the TS package carry two
   implementations behind one export. My reading: wait — decision 0004 already made v0 Linux
   only, and a second implementation of a widget is what this whole decision removes.
4. **Lotsman as the second consumer** for the composer in v1, and Reminder as the first for the
   swipe row after the verdict.
5. **The v1 phases exist but do not start before P29.** The concept's rule, unchanged.

## Consequences if accepted

- `docs/plan/v1/` holds four phases (p40–p43); none may start before P29 is done.
- P26 and P27 are unchanged except P27 step 5's reading, recorded above.
- One entry for werkstatt's upstream candidates log: a chip widget (`FilterChip`) and an adaptive
  one-content-three-containers pane (`AdaptivePane`). Agents file nothing; Pascal raises them.
- The TS package's README gains a line per ported widget. That edit happens in the gjsify repo,
  in the phase that ports the widget, never from here.

## Amendment 2026-12-02: the composer goes first

Pascal asked for Lotsman as Priel's *first* consumer. v0 stays Curlew's for the reason measured
above: Lotsman has none of the three v0 blocks. Lotsman comes first for the **composer** instead,
and the composer phases (p41–p43) are pulled ahead of v0's verdict. Pascal chose this on
2026-12-02 over moving v0 to Lotsman. It changes three points, for p41–p43 only:

- **Point 5 (no v1 before P29) no longer holds for p41–p43.** P41 is a spec and needs nothing
  from P29. P42 builds on what v0 already delivered (P09 introspection, P12 probe, P22 gallery).
  P40 (Reminder's swipe row) still waits for P29.
- **Point 3 (wait for Windows and macOS) no longer holds for p41–p43.** Lotsman uses the Priel
  composer where Priel builds, which is Linux today. Where it does not, Lotsman keeps
  `@gjsify/adwaita-extended`'s `ComposerBar`, which it already uses. That is a fallback inside
  Lotsman, behind its own seam, and not a second implementation inside the TS package: the TS
  package's composer stays exactly as it is until Priel builds on Windows and macOS, and only
  then is it ported for Curlew, as point 3 decided.
- **Point 4: Lotsman is the first consumer of the composer**, not the second. Curlew follows once
  the TS package is ported.

