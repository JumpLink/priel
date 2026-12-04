# P41 — `PrielMessageEntry` and `PrielComposerBar`: look and motion, specified

Status: open — may start now (decision 0009, point 2). Windows and macOS gate the consumer, P43, not the spec
Executor: `paid-opus` + Fable (`anthropic/claude-fable-5-2`; check `kontingent`, line `7d-fable`)
Needs: nothing · Unblocks: P42

**Goal.** `docs/design/composer.md`: one spec covering a growing multi-line message field and the
rounded bar around it, with a state table and a motion table per v0's shared rule 2.

Two independent hand-written versions already exist and **both are inputs, not references to
copy**: `@gjsify/adwaita-extended`'s `ChatEntry` / `ComposerBar` / `ChatActionButton`, and
lotsman's `packages/widget/src/composer.ts`. Where they agree, the agreement is evidence. Where
they differ, the spec decides and says why.

**Read first:** `docs/design/adwaita-vocabulary.md` (the authority for every value);
[decision 0006](../../decisions/0006-adwaita-extended-migration.md); the two implementations named
above, including lotsman's own file comment, which records the measurements that forced its shape.

## What the spec must settle

1. **The growing field.** Visible lines before it scrolls, the floor it never shrinks under, and
   where those numbers come from. `chat-entry-rules.ts` is the existing answer in pure form
   (`LINE_HEIGHT` 22, `ENTRY_PADDING` 12, 1…5 lines) — a line height in px is a font assumption,
   so the spec says whether it stays one or becomes a Pango measurement.
2. **Why the hint is drawn and not a property.** `Gtk.TextView` has no `placeholder-text`;
   lotsman proved it with `GObject.Object.find_property`. The spec records that and the
   `canTarget: false` label in a `Gtk.Overlay` as the pattern, with its dim class from the
   vocabulary.
3. **The surface.** The rounded bar is Adwaita's `card` plus the widget's own class. Radius,
   margins and the status line's typography come from the vocabulary table — no new radius.
4. **The action button.** One widget whose content is swapped, never two shown and hidden. Icon,
   tooltip and accessible name move together; the suggested and destructive roles come from the
   colour roles, never a palette colour.
5. **Keys.** Enter submits, Shift+Enter and Ctrl+Enter break the line, Alt and Super pass to the
   window and the input method. This is `entryKeyAction`'s table; the spec's motion and state
   tables must agree with it row for row, because P42 is held to both.
6. **Slots.** What a host may put before the entry and between the entry and the button, and that
   they sit on the bottom line so they stay put while the entry grows upwards.
7. **Scrolling policy.** `EXTERNAL`, not `AUTOMATIC`: the automatic bar forces a ~58 px minimum on
   an empty field (the TS widget's recorded measurement). Verify it on the current GTK and record
   the result either way.
8. **Accessibility,** to v0's standard: role and name, the field's name when there is no
   placeholder, large text at 200 % against a line-count cap, RTL, reduced motion.

No API promise: the entry and the bar are two types or one with a child, and the spec says which,
but no `PRIEL_AVAILABLE_IN_*` before v1 has its own API gate.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/composer.md
grep -c '^Signed off: ' docs/design/composer.md        # 1, the orchestrating session's (decision 0008)
ls tests/reftests/composer/*.ref.ui                    # one per static state
```

A value that cannot be drawn from `docs/design/adwaita-vocabulary.md` is a finding to write down,
not an addition to make.
