# Haptics

Five semantic events, no sound. `behaviour/ebb-haptics.{c,h}` sends one `TriggerFeedback` call per
event to feedbackd (`org.sigxcpu.Feedback`) and takes the event names as a parameter. The Adwaita
map lives in `src/priel-adwaita-preset.c`: how strong a tick feels is taste, so it is a preset and
not behaviour.

Without feedbackd on the bus there is no error, no warning, no auto-start (the call carries
`NO_AUTO_START`) and no retry. The client does not rate-limit; *when* a widget fires is in that
widget's spec. `-Dhaptics=disabled` and every non-Linux build link `ebb-haptics-noop.c` instead.

## The Adwaita map

Checked by `behaviour/tests/haptics.c` against this table, row by row.

| Event | feedbackd event | Quiet-profile effect | Use |
|---|---|---|---|
| `selection` | `button-pressed` | VibraPattern 0.2 for 7 ms | a threshold-free tick, a row picked up |
| `armed` | `button-released` | VibraRumble 12 ms | the action is armed: letting go now commits |
| `commit` | `window-close` | VibraRumble 25 ms | the action ran |
| `long-press` | `timeout-completed` | VibraRumble 100 ms | a long press registered |
| `limit` | `bell-terminal` | VibraRumble 100 ms | the end of the range, a refused move |

## Sources

All five names appear in the `quiet` profile of feedbackd's `default.json`:

- upstream `data/default.json` on `main` (agx/feedbackd), read 2026-11-24;
- the copy the OnePlus 6T image ships, `usr/share/feedbackd/themes/default.json` in the fajita
  rootfs (file dated 2025-11-15).

`button-released` is also the click VibeOS's shell already fires (`projects/vibeos/extension/haptics.js`
in werkstatt), so that name is proven on the device.

Unverified:

- The Feedback Theme Specification page was not readable (the host blocks automated clients); the
  names come from the theme files, not from the specification text.
- The five **feels** are a proposal. `commit`, `long-press` and `limit` are borrowed from events
  whose natural meaning is different; their strength ordering is untested on the phone. Pascal
  confirms or changes the map in P08.
- The OnePlus 6T (VibeOS, Debian sid) runs feedbackd 0.8.11-1 with libfeedback 0.8.11-1, and
  `org.sigxcpu.Feedback` is on its session bus (read 2026-11-26).

## Flatpak

A sandboxed app needs the permission to reach feedbackd:

```
--talk-name=org.sigxcpu.Feedback
```

Without it the call fails silently, which is the same as no feedbackd.

## Trying it

```bash
build/behaviour/tests/haptics-fire armed   # selection | armed | commit | long-press | limit
```

Silent, exit 0, when there is no feedbackd.
