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

## Contributing

Contributions and constructive criticism are explicitly welcome. That includes code, but just
as much design feedback: does a widget feel like Adwaita, does a gesture feel right under your
thumb, is a measurement fair? An experiment gets better through disagreement, so please open an
issue or a discussion and tell us where we are wrong.

## Status

Early development. The v0 plan lives in [docs/plan/v0/](docs/plan/v0/README.md). The API is not
stable yet. Research notes with evidence live in [docs/research/](docs/research/README.md).
