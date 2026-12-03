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

## Where each event fires

The rule: the same kind of moment always feels the same, everywhere. A tick is for a finger: nothing
fires for a mouse, a touchpad, a key, a button, a menu item or a programmatic change, and nothing
fires for plain scrolling or a fling. The owner of a touch fires, once, when its claim stands
(`docs/design/touch-arbitration.md` § 8). `-` means silent on purpose.

| Moment | Event | Where | State |
|---|---|---|---|
| a long press registers and opens a menu | `long-press` | `PrielContextBin` | fires |
| a long press registers and enters selection mode on a row, or toggles one in the mode | `long-press` | `PrielSelectionGesture`; Photos tile (`demo/apps/demo-photos.c`) | Photos wired in P85 |
| the extending drag reaches a further row (at most one per 100 ms) | `selection` | `PrielSelectionGesture` | fires |
| a swipe row or the pull to refresh passes its arm distance, first time in the touch | `armed` | `PrielSwipeBin`, `PrielRefreshView` | fires |
| a release that commits the action | `commit` | `PrielSwipeBin`, `PrielRefreshView` | fires |
| a release that dismisses the Photos viewer (a drag down past its threshold) | `commit` | Photos viewer | wired in P85 |
| a letter change under the finger on the index strip | `selection` | `demo/demo-index-strip.c` | fires |
| a finger flips a switch row (Clock alarms, Settings, Preferences) | `selection` | `demo_haptics_watch_switch ()` | wired in P85 |
| a page change in `PrielViewPager`, by drag or flick | - | `PrielViewPager` | silent: `view-pager.md` decides "Haptics: none", no armed state to confirm |
| a page change in the Photos viewer, by drag or flick | - | Photos viewer | silent, as the pager: the same kind of moment |
| a tap that opens, toggles in selection mode, or shows chrome | - | Photos, Contacts, Messages, Settings | silent: no threshold crossed (`selection-mode.md`: a tap fires none) |
| a double tap or a pinch to zoom, and the zoom limit | - | Photos viewer | silent; see proposals below |
| scrolling, a fling, the end of a fling, the rubber band | - | `PrielScrollView`, `PrielRefreshView` | silent: `end-of-content.md` "No haptic anywhere else" |
| a tap on the large title header, a button, a row activation, a back swipe | - | demo, `AdwNavigationView` | silent |
| a cancel of any gesture | - | all | silent |
| a mouse, touchpad, key, header-bar button or program | - | all | silent |

How the demo fires: `demo/demo-haptics.{c,h}` holds the one sink for the demo's own gestures, built
the way the widgets build theirs (Adwaita map, app id from the default `GApplication`, counted per
event for the tests). The library's widgets keep their own sinks and counts (`haptic_count`).

Proposals, not done: a `limit` when a pinch reaches the zoom maximum or a swipe in the Photos viewer
pushes past the first or last photo. `touch-arbitration.md` § 8 reserves it for `PrielMediaViewer`
(P57, paused), so the demo's viewer leaves it to that widget.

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
