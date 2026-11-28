# P71 — One real screen: contacts, with every Priel block in it

Status: done
Executor: `paid-sonnet` · Needs: P54, P56, P69, P70 · Unblocks: P66

**Goal.** Pascal, 2026-11-28: the demo is a catalogue, and nothing in it feels like a phone app.
After this phase the demo opens on a contacts screen that a person uses as a whole, the way they
use VibeOS's contacts app (`projects/vibeos/apps/contacts/`), with every built Priel block where
that app would need it. The look stays Adwaita (HIG, stock styles, no Material shapes or colours);
only the behaviour is the phone's.

**Decided by the orchestrating session (0008), no spec phase.** The screen is a composition of
signed blocks; this list is the whole design. Anything it leaves open is a gap: report it.

## The screen

- `AdwToolbarView`, an `AdwHeaderBar` with the title "Contacts" and a search button, an
  `AdwViewSwitcherBar` at the bottom with three pages: **All**, **Favourites**, **Recent**, paged
  by `PrielViewPager` + `PrielViewSwitcherBin`.
- **All:** 300 generated contacts (name, avatar `AdwAvatar` 40 px, phone number as subtitle),
  `GtkListView` with sections by first letter, `PrielPinnedHeader` for the letter, inside the
  engine of P70 (default Priel), inside `PrielRefreshView` (a refresh takes 1.2 s and reshuffles
  nothing).
- Each row: `PrielSwipeBin`, start action "Call" (suggested role), end action "Delete"
  (destructive, dismisses, with an undo toast); `PrielContextBin` with Call, Message, Favourite,
  Delete; `PrielSelectionGesture` on the list — the row menu's "Select" item enters selection (a long press on a `PrielContextBin` row opens its menu, `selection-mode.md` row C16), the header bar shows
  the count and Delete, Escape or the back gesture leaves.
- **Favourites:** the same rows as a grid of avatars is out of scope; a plain list of 12 is enough.
- **Recent:** a list of 40 calls with time, in the same engine.
- Tapping a row opens a detail page (`AdwNavigationView` push) with the avatar, the number and
  three buttons. The back swipe returns.
- The catalogue stays reachable from the preferences ("Show the block catalogue"), so the existing
  presets and self-tests keep working.

## Fixed by rule

- `src/` and `behaviour/` do not change; a defect found in a block is fixed in its own commit with
  a test, and reported.
- Strings in `po/de.po`. Generated names are German and Frisian, as in the pinned-header tests.

## Gate

```bash
./dev/gates.sh
./dev/variants.sh all -- ./dev/gates.sh a11y visual
./dev/headless-run --size 360x740 -- build/demo/priel-demo --self-test
uvx reuse lint
```

Plus a self-test case per block on the contacts screen (injected touch: scroll, fling, pull,
swipe, long press, page swipe, back swipe), and four screenshots where the metainfo expects them for
the metainfo, made under `./dev/headless-run`.
