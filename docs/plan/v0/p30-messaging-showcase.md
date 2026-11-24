# P30 — Showcase: an Adwaita variant of VibeOS Messaging

Status: open — a proposal until its developer agrees
Executor: **Pascal** first, then `paid-opus` + Fable and `paid-sonnet` · Needs: P29 · Outside v0

**Goal.** Make the concept's proposal to VibeOS — *"Adwaita, made consistently touch-capable"*
(§4.3) — something a person can hold. VibeOS's Messaging (`projects/vibeos/apps/messaging`) has
the most swipe, refresh, long-press and list code of its apps, so it is the fairest subject: an
Adwaita variant of the conversation list and the thread view beside the Material one, both on
the same behaviour layer.

**VibeOS is not our repository.** Nothing is written there before step 1 has an answer. Once it
does, cut steps 2 to 4 into phases of one run each, in this directory.

## Sequence

1. **Pascal:** propose it to the VibeOS developer — the shared behaviour layer, a second visual
   variant, who reviews what. This is also where the libspongy question is settled. Record the
   outcome in `docs/decisions/0005-vibeos-messaging-showcase.md` (agreed, declined or deferred,
   and the conditions). *Declined* ends the phase; configuration D still only needs the stock
   Material build.
2. **F:** `docs/design/messaging-adwaita.md` — how the two screens read in Adwaita. The hard
   cases are Material structures Adwaita answers differently (concept §8.4): the FAB becomes a
   header-bar or pill button, the collapsing app bar a plain `AdwHeaderBar`, the ripple a 200 ms
   background change, the elevation tint named surfaces and one border opacity. Same rules as
   every spec: the vocabulary file, a state table, a motion table, no new constant.
3. **S:** build it in Pascal's fork as a **second variant chosen at runtime**; the Material
   widgets stay. One pull request per self-contained piece, each with its test. VibeOS invites
   AI contributions (the carve-out is in werkstatt's `AGENTS.md`), but only to our fork's
   branches until its developer says otherwise.
4. **Pascal:** the same app, device and traces with two widget sets — configurations **C** and
   **D** of concept §3.2, the only way to tell "our widgets are the problem" from "the platform
   is not there yet".

## Gate

```bash
grep -cE '^Status: (agreed|declined|deferred)$' docs/decisions/0005-vibeos-messaging-showcase.md   # 1
```

If agreed: the variant runs on the 6T, the switch flips both ways in one session,
`docs/results/` has a row each for C and D, and the side-by-side is screenshotted under
`dev/headless-run --size 360x740` where that suffices and from the device where it does not.

**Rule.** Priel learns nothing about Material, `libtonal` or Material roles from this
(concept §4.2). If the showcase needs a hook in a Priel widget, that is a finding to write down,
not a hook to add.
