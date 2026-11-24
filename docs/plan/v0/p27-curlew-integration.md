# P27 — Curlew uses the three widgets

Status: open
Executor: `paid-sonnet` · Needs: P26 · Unblocks: P28

**Goal.** Curlew's conversation list and conversation view use Priel, and their hand-wired
equivalents are deleted. The code lands in `projects/curlew` under its own `AGENTS.md` and
gates. A swipe that archives or deletes is a **write**: it goes through the paths Curlew already
has for the person's own frontends, never around a grant.

**Read first:** Curlew's `AGENTS.md`; Priel's `docs/design/swipe-bin.md` (host pattern, roles),
`docs/design/context-bin.md`, `docs/design/refresh-view.md`; `docs/decisions/0001-…`.

## Steps

1. **Swipe actions** in `conversation-list.ts`: a `PrielSwipeBin` per row, hosted exactly as the
   spec's host pattern says. Which action sits on which side and which role it carries follows
   the spec and decision 0001 — archive is not destructive. The destructive one dismisses and
   shows an `AdwToast` with Undo; both actions are also in the row's menu with mnemonics.
2. **Pull to refresh** around the list, bound to the action Curlew's refresh already uses, so
   the gesture is a shortcut. Skipped after a no-go in P19.
3. **Context menu** on a conversation row and in `conversation-view.ts`: the outcome of P17
   replaces the three hand-wired paths. `bubble-menu.ts` keeps the menu *model*; only the
   plumbing goes.
4. Curlew's rows use `.dim-label`; where a row is touched anyway, move it to `.dimmed`.
5. `@gjsify/adwaita-extended`'s TypeScript `SwipeRow`: its pure `swipe-rules` helpers stay as
   the readable specification, pointed at the vectors P02 implements; the widget is deleted.
6. `bubble-select.ts`'s touch-selection workaround is not Priel's job in v0 (GTK candidate G5):
   leave it, with a note.

## Gate

```bash
# in projects/curlew, per its AGENTS.md:
gjsify workspace curlew-cli build && gjsify workspace curlew-cli test
! grep -rn 'GestureLongPress' app/src/window/conversation-list.ts app/src/window/conversation-view.ts
../../scripts/headless-run --size 360x740 -- <curlew's screenshot command> /tmp/curlew-priel/
```

The hand-wired paths are gone, not left beside the new widgets. Screenshots of the conversation
list at rest, mid-swipe, armed, with the menu open and while refreshing exist for P28.
