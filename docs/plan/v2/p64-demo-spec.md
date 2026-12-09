# P64 — The demo's eight new presets, specified

Status: superseded 2026-12-09 by P73 ([the remaining-work plan](../README.md)): the demo is an app suite, presets 7 to 14 are not built
Executor: `paid-opus` + Fable · Needs: P51, P53, P55, P57, P59 · Unblocks: P65

**Goal.** `docs/design/demo.md` revised so that P65 chooses nothing: eight new presets, one per P1
block, each a scene a person can try in under a minute, with its strings, its sizes, its states
and its screenshot. The demo is how Pascal tests on the 6T and how a VibeOS developer sees what
Priel does, so a preset that needs explaining is a preset that failed.

**Read first:** `docs/design/demo.md` in full — the structure, the Things to Try list, the
preferences, the preset table, the state table, the screenshot list and the captions. Presets 0 to
6 keep every meaning they have and no existing `--scene` or `--state` invocation may change. Then
the five specs this phase waits for (`view-pager.md`, `selection-mode.md`, `pinned-header.md`,
`media-viewer.md`, `sidebar-gesture.md`) and `docs/design/touch-arbitration.md`. The three Ebb
helpers have no spec: read P61, P62 and P63 for what they do.

## Deliverables

A revision of `docs/design/demo.md` that adds, for each of presets **7** to **14**:

- the scene (what is on the screen, built from which widgets, with which content),
- its Things to Try lines (English msgid, the German catalogue is P65's),
- its states for `--state`, named as the existing table names them,
- its screenshot and its caption for the metainfo,
- any preference switch it needs, and where that switch sits in the existing dialog.

Plus one addition that is not per preset: the **arbitration scene**. P50's vector table is the
thing a device review has to exercise, and it does not belong to any single block. Decide whether
it is a preset of its own, a mode of each block's preset, or a `--state` applied across them, and
specify it: a person with the phone must be able to reach every contested touch without reading
the table.

## Must decide

1. **The preset numbers are fixed** by [the v2 README](README.md): 7 paging, 8 selection mode, 9
   pinned headers, 10 media viewer, 11 sidebar, 12 long press, 13 text guard, 14 pointer
   overscroll. This phase does not renumber them; it fills them.
2. **One minute each.** Say what the person does first, what they see, and what tells them it
   worked. A preset that requires a sequence of three gestures before anything happens is one to
   restructure, not to document.
3. **The three Ebb helpers have no widget to show.** Long press, the text guard and the pointer
   overscroll are behaviour: decide what each preset actually puts on screen so the behaviour is
   visible — a calculator keypad whose buttons have second actions, a thread of selectable
   bubbles, a list with the refresh view and a visible mouse-wheel instruction. The text guard's
   preset in particular shows a *bug not happening*, which is the hardest thing to demonstrate:
   decide how (a switch that turns the guard off, side by side, or a counter).
4. **The preference switches.** The demo already has a preferences dialog. Eight blocks could add
   eight switches and ruin it. Decide which blocks need a switch at all, which share one, and
   whether the dialog grows a group or a page. A switch exists to let Pascal compare with and
   without on the device: a block where that comparison proves nothing gets none.
5. **Does the existing list grow?** Preset 0's message list carries all three v0 widgets on every
   row. Decide whether any P1 block joins it (pinned headers and the text guard are the plausible
   two) or whether every block stays in its own preset. The answer changes what Pascal is actually
   testing when he opens the demo, so give the reason.
6. **Strings.** Every new string as an English msgid with its context, in the table the file
   already uses. No string that an existing one covers.
7. **The screenshots.** `dev/screenshot.sh` takes them by name. Give the name, the size, the
   preset and the state for each, in the file's existing list, and the metainfo caption. Decide
   which of the eight go into the metainfo at all — Flathub shows a handful well and a dozen
   badly.
8. **Sizes.** The demo is checked at 360×740 and at the sizes the file already names. Say what
   each new preset does at the widest of them: a media viewer and a sidebar both change shape, and
   a preset that only works at phone width is a preset that hides a breakpoint bug.
9. **Nothing removed.** Every preset, state, string, screenshot and caption that exists keeps
   working. A thing this revision deletes is named in a list, with the reason, as the file's
   earlier revision did.

## Gate

```bash
! grep -inE 'tbd|todo|open question' docs/design/demo.md
grep -oP '^\| `?\K[0-9]+' docs/design/demo.md | sort -n | uniq -d   # no preset number twice
for n in 7 8 9 10 11 12 13 14; do grep -q "^| $n " docs/design/demo.md || exit 1; done
grep -c '^Signed off: ' docs/design/demo.md     # 1, by delegation (0008)
```

All nine points are answered. Every new preset names its widget, its states, its strings and its
screenshot. The arbitration scene is specified and reachable. Presets 0 to 6 are unchanged, or
each change is in the deletions list with its reason.
