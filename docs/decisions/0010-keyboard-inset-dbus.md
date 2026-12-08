Status: decided 2026-12-07 — written with issue #2; the shell side is JumpLink/atoll#1

# 0010 — The keyboard inset is a small session D-Bus interface, and a client without it does nothing

Date: 2026-12-07 · Written by an implementing session · Affects `PrielKeyboardInset`,
`PrielKeyboardInsetBin` and Atoll

## Question

GTK and libadwaita have no API for the on-screen keyboard's area, and Wayland has no adopted
protocol for it. Atoll (the GNOME Shell Mobile fork) knows the keyboard's height and its
animation. An app that animates its own bottom bar needs both, and the shell must leave such a
window alone. Which contract carries that, and how does a window say "I handle it"?

## Decision

1. **One interface on the session bus.** Bus name `eu.jumplink.Atoll`, object path
   `/eu/jumplink/Atoll/KeyboardInset`, interface `eu.jumplink.Atoll.KeyboardInset1`. The
   introspection XML is
   [data/eu.jumplink.Atoll.KeyboardInset1.xml](../../data/eu.jumplink.Atoll.KeyboardInset1.xml)
   and is installed to `share/dbus-1/interfaces`. The domain is the one the project already
   uses (`eu.jumplink.PrielDemo`).
2. **Content.** Property `Height` (u, logical px, 0 when hidden). Signal
   `Animation(u from, u to, x start_time, u duration, (dddd) curve)`: `start_time` is
   `CLOCK_MONOTONIC` in µs, so it compares with `gdk_frame_clock_get_frame_time ()` without
   conversion; `duration` is ms; `curve` is a CSS cubic-bezier. Direction is `to > from`.
   Methods `Register(s app_id)` and `Unregister(s app_id)`.
3. **Why a bezier and no name.** A named easing needs a table both sides agree on and grows a
   version question; four numbers are the table. Atoll's own curve is whatever it sends.
4. **How a window is identified: by app id.** The Wayland `app_id` (for a `GApplication`, its
   application id) is the one thing both sides already see without a new protocol. Alternatives
   weighed:
   - *xdg-foreign handle or xdg-activation token*: identifies one toplevel exactly, but GTK
     exposes it only through `GdkWayland`, which does not exist on X11, macOS or Windows, and a
     token is single-use. Rejected for v1.
   - *app id plus window title as a tag*: titles change and collide. Rejected.
   - *app id, per bus connection (chosen)*: coarser, since every window of the app is opted out
     together. That fits the helper's intent, because an app that animates its keyboard
     handling animates it in all its windows. The shell drops a registration when the caller's
     bus name vanishes, so a crash cannot leave a window unmanaged forever. Registrations count,
     so two windows of one app are two `Register` calls and two `Unregister` calls.
   If a per-toplevel handle is needed later, it is a new method (`RegisterToplevel`) and not a
   change to these.
5. **The fallback is a no-op.** The helper watches the bus name. Without the name, without a
   session bus, on Windows and macOS: no call, no log line, no state change. The window gets
   whatever its shell does. No app may depend on Atoll.
6. **How a client animates without relayout per frame.** `PrielKeyboardInsetBin` allocates its
   one child with a translation; changing the translation reallocates the bin and nothing above
   it. `PrielKeyboardInset` runs the animation on the window's frame clock:
   - the visual inset `I(t)` is `from + (to − from) · bezier(t)`;
   - the bin's translation is `I(t) − L`, with `L = min(from, to)` the bottom margin the
     content has meanwhile;
   - one relayout at the start gives `content` the margin `L` and the scroller's child a spacer
     of `|to − from|`, which adds no visible change, since `L` only moves the translation's
     origin and the spacer extends the scroll range;
   - if the scroller was at its end it is kept there: its value follows `I(t)`;
   - at the end `content` takes the margin `to`, the spacer goes, the translation drops to 0,
     in one frame. The bottom edge of the bar does not move.
   A scroller that was not at its end (someone reading history) is left alone.

## Consequences

- Atoll implements the interface and exempts a registered `app_id` from its translation and
  resize. It sends `Animation` first, then updates `Height`.
- A client that comes up while the keyboard is open reads `Height` and settles without an
  animation.
- The helper adds no `PRIEL_AVAILABLE_IN_*` promise, as for every v0 API.
