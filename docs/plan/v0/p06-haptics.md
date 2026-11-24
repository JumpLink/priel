# P06 — Haptics client

Status: done 2026-11-24
Executor: `paid-sonnet` · Needs: P00 · Unblocks: P07, P14, P18, P21

**Goal.** v0 block 2: five semantic events, no sound, and silence when there is no feedbackd.
Built before the widgets so they call it from their first commit, and before the phone session
so Pascal checks it in the same sitting.

**Read first:** `projects/vibeos/extension/haptics.js` (werkstatt): feedbackd over D-Bus without
auto-start, `TriggerFeedback` on `org.sigxcpu.Feedback`.

## Files

`behaviour/ebb-haptics.{c,h}`, `behaviour/ebb-haptics-noop.c`, `behaviour/tests/haptics.c`,
`behaviour/tests/haptics-fire.c` (a tiny CLI: `haptics-fire <event>`),
`src/priel-adwaita-preset.c` (the event map), `docs/haptics.md`.

## Content

- Events `selection`, `armed`, `commit`, `long-press`, `limit`.
- The **map from a semantic event to a feedbackd event name is a preset**, not behaviour: it
  decides how strong a tick feels, which is taste. `behaviour/` takes the map as a parameter; the
  Adwaita map lives in `src/`.
- The names are **unverified**. Read them from feedbackd's Feedback Theme Specification at the
  version the device runs, or from the theme files on the device; `docs/haptics.md` records each
  name with its source and marks what is still unverified. This phase proposes the Adwaita map;
  Pascal confirms it by feel in P08.
- No feedbackd on the bus: no error, no warning, no auto-start, no retry storm.
- The client does not rate-limit by itself; *when* a widget fires is in that widget's spec.
- `-Dhaptics=disabled` and every non-Linux build get the no-op.
- The Flatpak permission `--talk-name=org.sigxcpu.Feedback` is documented in `docs/haptics.md`.

## Gate

```bash
./dev/gates.sh core          # a fake bus (GTestDBus): five events, one call each
meson setup build-nohaptics -Dhaptics=disabled -Dtests=true && meson compile -C build-nohaptics
./dev/headless-run -- build/behaviour/tests/haptics-fire armed 2>&1 | wc -c    # 0: silent without feedbackd
```

The unit test passes a map of made-up names (`x-armed`, …) and sees exactly those on the fake
bus: proof that no event name is baked into `behaviour/`. A second test loads the Adwaita map
and checks it against the table in `docs/haptics.md`.
