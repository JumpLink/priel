<!--
SPDX-FileCopyrightText: 2026 Pascal Garber
SPDX-License-Identifier: CC0-1.0
-->

# libspongy, vendored for the demo's comparison (P70)

`spongy.c`, `spongy.h`, `spongy-gtk.c` and `spongy-gtk.h` are copied **unchanged** from
`libspongy/` in VibeOS (`projects/vibeos` of the werkstatt workspace), commit
`44c7a22f2abc0f2ec2263c19342c4714f4efdf86`. MIT, Copyright (c) 2026 pulpoff; the notice is in
`REUSE.toml` at the root. Nothing is prefixed or patched.

**Why.** The demo's message list can run on `PrielScrollView`, on libspongy's `SpongyScrollView`
or on a stock `GtkScrolledWindow` (`--engine=priel|spongy|gtk`, or Preferences), so the same rows
under the same finger can be felt and measured on each.

**Never shipped in the library.** It is compiled into `priel-demo` and nothing else: `src/` and
`behaviour/` do not include it, `libpriel-0.so` exports no symbol of it, and the demo does not link
the installed `libspongy-gtk-1.so`.

**Temporary.** This copy is a yardstick, not a dependency. Priel may copy code from libspongy
(MIT; keep pulpoff's copyright line, and Android's Apache-2.0 line for what comes from AOSP) or
build an idea its own way, whichever is faster to a good result (Pascal, 2026-11-28). It never
links libspongy: Priel runs on stock GNOME too. Once Pascal's comparison on the 6T is done and what it found
is in `PrielScrollView`, this directory and the `spongy` engine are removed.

**Updating.** Copy the four files again from a newer VibeOS checkout and change the commit above.
`.clang-format` here switches formatting off, so the format gate skips these files.

## What does not work on Spongy

The refresh view, the swipe rows and the context menus stay as they are around the list, and the
rows are the same. What `SpongyScrollView` does not offer, and the demo does not work around:

- **Pull to refresh.** `PrielRefreshView` takes its pull from `PrielScrollView`'s overscroll
  seam. Spongy has no such seam, so the refresh view falls back to its own touch gesture: the pull
  and Spongy's stretch at the top are two motions, not the one band of
  `docs/design/end-of-content.md`. Until `fix(src): find the top through any GtkScrollable`, that
  gesture took every downward drag on Spongy for a pull, wherever the list stood (Pascal, 6T,
  2026-11-28).
- **Release velocity in the probe.** Spongy hands no fling velocity out, so the `handed` column
  stays empty and the stretch is not part of `value`.
- **Scroll bars and mouse drag.** There are none; `Drag with Mouse` does not apply to the list's
  scrolling (the wheel and touch do).
