<img src="demo/icons/hicolor/scalable/apps/eu.jumplink.PrielDemo.svg" width="128" height="128" alt="">

# Priel

Touch-first widgets that carry Adwaita's ideas further, on GTK 4 and libadwaita.

## An AI experiment

Priel is an **AI experiment**. It asks whether AI can build apps that are as comfortable on a
phone as on Android and iOS, while staying true to the
[GNOME HIG](https://developer.gnome.org/hig/) and Adwaita's own style. We measure the answer
rather than claim it, and "no" counts as a result.

Priel tries out concepts in the form they might one day take in libadwaita or GTK: swipe
actions on rows, pull to refresh, gestures that hand the finger's velocity to a spring,
long-press context menus, haptic feedback. Ideas that prove themselves are collected as
candidates for upstream and brought to the GNOME community for discussion. Priel does not try
to replace libadwaita, and it is not a GNOME project.

## A toolkit you can use today

Priel is also a real toolkit, maintained on its own so apps can use it in production now
rather than waiting for upstream. It is fully optional: it builds on libadwaita and adds to it,
and an app that uses Priel still looks and behaves like an Adwaita app.

Priel has two parts:

- **a behaviour layer** with no visuals: gesture tracking, spring physics, haptics (MIT)
- **Adwaita widgets** on top of it (LGPL-2.1-or-later)

Priel ships GObject Introspection data, so it works from C, GJS, Python, Rust and Vala.

## Try the demo

The demo is a small suite of phone apps on one home page, and it turns every feature on:
Contacts, Clock, Settings, Messages and Photos. They show swipe actions on rows, pull to
refresh, long-press menus and selection, tabs you swipe between, a photo viewer that grows out
of its thumbnail and that you swipe, zoom and drag away, and a scroll feel tuned for a finger.
The back swipe returns from an app to the home page. It needs GTK 4.24, libadwaita 1.10 and
Meson 1.0 or later.

```bash
meson setup build -Dexamples=true
meson compile -C build
./build/demo/priel-demo
```

Or as a Flatpak, on the GNOME 51 runtime:

```bash
flatpak-builder --user --install --force-clean build-flatpak demo/eu.jumplink.PrielDemo.json
flatpak run eu.jumplink.PrielDemo
```

Priel is made for touch, so a touchscreen shows it best. On a desktop, open Preferences and
turn on *Drag with Mouse*: the mouse then swipes rows, pulls to refresh and drags the list. The
coasting after a mouse drag is a simplified stand-in; the real scroll feel needs a finger.
*Things to Try* (<kbd>F1</kbd>) lists what to look for, and
[docs/design/demo.md](docs/design/demo.md) describes every part.

Haptic feedback goes through [feedbackd](https://gitlab.freedesktop.org/agx/feedbackd) when it
runs, as on Phosh. Without it Priel stays silent and logs nothing.

## The name

A *Priel* is a tidal channel in the Wadden Sea, the path the water takes when the tide goes out.
The behaviour layer inside it is called *Ebb*. The logo is the demo's app icon: a piece of
mudflat with one Priel winding through it, drawn to the GNOME app icon guidelines in the GNOME
palette.

## Contributing

Contributions and constructive criticism are explicitly welcome. That includes code, but just
as much design feedback: does a widget feel like Adwaita, does a gesture feel right under your
thumb, is a measurement fair? An experiment gets better through disagreement, so please open an
issue or a discussion and tell us where we are wrong.

## Status

Early development, tested day to day on a OnePlus 6T running
[VibeOS](https://github.com/pulpoff/vibeos) on a mainline kernel. The API is not stable yet.
The plans live in [docs/plan/](docs/plan/): [v0](docs/plan/v0/README.md) built the core
widgets, [v2](docs/plan/v2/README.md) what phone apps need next, shown in the demo. The
experiment log, [docs/results/ai-log.md](docs/results/ai-log.md), has one row per phase with the
defects a person found that the gates missed. Research notes
with evidence live in [docs/research/](docs/research/README.md), and the decisions behind the
design in [docs/decisions/](docs/decisions/). Priel targets Linux for now; Windows and macOS
follow only if the experiment's verdict is positive.

## Licences

The widgets (`src/`) are LGPL-2.1-or-later. The behaviour layer (`behaviour/`), the demo code,
the tests and the developer scripts are MIT. Documentation, translations, recorded traces and
data files are CC0-1.0. Every file carries its SPDX header;
`reuse lint` checks them. The licence texts are in [LICENSES/](LICENSES/).
