#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# gen-trace.py -- parametric finger traces to the exact pixel.
#
#   bench/gen-trace.py DIR      write the whole corpus into DIR (bench/traces)
#
# Every trace is `t_ms x y [touch_id]` at 8 ms steps (a moving finger on a 120 Hz panel) with a
# comment header: `surface`, `intent`, an optional `axis vertical` (default: horizontal), and for the boundary traces `expect-displacement` (px, along
# the drag axis) and `expect-velocity` (px/s at release, over the last 40 ms). The last sample of a
# segment is placed exactly, so 71 px is 71 px and not 70.998.
import os
import sys

STEP = 8  # ms


def fmt(v):
    return f'{v:.3f}'.rstrip('0').rstrip('.') if '.' in f'{v:.3f}' else f'{v:.3f}'


def line(t, x, y, tid=None):
    s = f'{t} {fmt(x)} {fmt(y)}'
    return s + (f' {tid}' if tid is not None else '')


def segment(t0, p0, p1, duration, tid=None, skip_first=False):
    """Linear move p0 -> p1 over `duration` ms; the final sample is exactly p1."""
    n = max(1, round(duration / STEP))
    out = []
    for i in range(0 if not skip_first else 1, n + 1):
        f = i / n
        out.append(line(t0 + i * STEP, p0[0] + (p1[0] - p0[0]) * f, p0[1] + (p1[1] - p0[1]) * f, tid))
    return out, t0 + n * STEP


def write(dirname, name, surface, intent, body, axis=None, **expect):
    head = [f'# surface {surface}', f'# intent {intent}']
    if axis:
        head.append(f'# axis {axis}')
    head += [f'# expect-{k.replace("_", "-")} {fmt(v)}' for k, v in expect.items()]
    head.append('# format t_ms x y [touch_id]')
    with open(os.path.join(dirname, name + '.trace'), 'w', encoding='utf-8') as f:
        f.write('\n'.join(head + body) + '\n')


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    d = sys.argv[1]
    os.makedirs(d, exist_ok=True)
    S = '360x740'

    # Slow drag: 240 px right in 600 ms (400 px/s), ends nearly at rest.
    body, _ = segment(0, (60, 400), (300, 400), 600)
    write(d, 'slow-drag', S, 'slow horizontal drag, 240 px in 600 ms', body, displacement=240)

    # Flick: 200 px in 120 ms (about 1667 px/s) at release.
    body, _ = segment(0, (80, 400), (280, 400), 120)
    write(d, 'flick', S, 'fast horizontal flick, 200 px in 120 ms', body, displacement=200, velocity=200 / 0.12)

    # Fling: the vertical twin of the flick (docs/design/scroll-view.md, "The device criterion"), the
    # finger moving up from y = 500 to y = 300 at x = 180, 200 px in 120 ms. The tracker's offset
    # and velocity follow the finger, so both expectations are negative.
    body, _ = segment(0, (180, 500), (180, 300), 120)
    write(d, 'fling', S, 'fast vertical flick, 200 px in 120 ms', body, axis='vertical', displacement=-200,
          velocity=-200 / 0.12)

    # Wind-up: two vertical flicks, the second finger landing 80 ms after the first lifts, while the
    # list still coasts (docs/design/scroll-view.md, "Accumulation").
    a, t = segment(0, (180, 500), (180, 300), 120, tid=0)
    b, _ = segment(t + 80, (180, 500), (180, 300), 120, tid=1)
    write(d, 'fling-wind-up', S, 'two vertical flicks, the second catches the coast of the first', a + b,
          axis='vertical', displacement=-200)

    # Hesitation: drag, stop for 300 ms, drag on.
    a, t = segment(0, (60, 400), (140, 400), 240)
    b, t = segment(t, (140, 400), (140, 400), 304, skip_first=True)
    c, t = segment(t, (140, 400), (260, 400), 320, skip_first=True)
    write(d, 'hesitation', S, 'drag, rest for 300 ms, drag on', a + b + c, displacement=200)

    # Diagonal: 160 px right and 120 px down, so 200 px along the path.
    body, _ = segment(0, (100, 300), (260, 420), 400)
    write(d, 'diagonal', S, 'diagonal drag, 160 right and 120 down', body, displacement=160)

    # Reversal mid-drag: right 150 px, back left 100 px.
    a, t = segment(0, (80, 400), (230, 400), 360)
    b, t = segment(t, (230, 400), (130, 400), 240, skip_first=True)
    write(d, 'reversal', S, 'right 150 px, then back 100 px without lifting', a + b, displacement=50)

    # Vertical scroll: 300 px up in 400 ms.
    body, _ = segment(0, (180, 600), (180, 300), 400)
    write(d, 'vertical-scroll', S, 'vertical scroll, 300 px up in 400 ms', body, displacement=0)

    # Second touch during a settle: finger 0 flicks and lifts; finger 1 lands 80 ms later and drags.
    a, t = segment(0, (80, 400), (240, 400), 120, tid=0)
    b, _ = segment(t + 80, (200, 400), (120, 400), 240, tid=1)
    write(d, 'second-touch', S, 'flick, release, a second finger lands during the settle', a + b, displacement=160)

    # Catch during a cancel: finger 0 drags 60 px slowly and lifts below the arm distance, so the row
    # springs back (M4); finger 1 lands 60 ms later while it is still moving and drags (M10).
    a, t = segment(0, (80, 400), (140, 400), 400, tid=0)
    b, _ = segment(t + 60, (140, 400), (220, 400), 240, tid=1)
    write(d, 'catch-settle', S, 'slow short drag, release, a second finger catches the springing row', a + b, displacement=60)

    # PrielMediaViewer (docs/design/touch-arbitration.md V50 to V55, docs/design/media-viewer.md):
    # the vectors that have no trace yet, and the three display tests the viewer adds.
    # Their own directory: the tracker corpus plays every trace of the top one as a single horizontal
    # touch, which an exact tie and a two-finger pinch are not.
    v = os.path.join(d, 'media-viewer')
    os.makedirs(v, exist_ok=True)
    body, _ = segment(0, (300, 400), (60, 400), 600)
    write(v, 'slow-drag-left', S, 'slow horizontal drag towards the start, 240 px in 600 ms', body, displacement=-240)

    body, _ = segment(0, (180, 300), (180, 540), 400)
    write(v, 'slow-drag-down', S, 'vertical drag down, 240 px in 400 ms', body, axis='vertical', displacement=240)

    body, _ = segment(0, (100, 300), (260, 460), 400)
    write(v, 'diagonal-tie', S, 'diagonal drag, 160 right and 160 down: an exact tie', body, displacement=160)

    body, _ = segment(0, (60, 400), (260, 400), 500)
    write(v, 'slow-drag-200', S, 'slow horizontal drag, 200 px in 500 ms', body, displacement=200)

    # Two fingers apart: from (140, 400) and (220, 400) to (80, 400) and (280, 400) in 300 ms.
    a, _ = segment(0, (140, 400), (80, 400), 300, tid=0)
    b, _ = segment(0, (220, 400), (280, 400), 300, tid=1)
    merged = sorted(a + b, key=lambda l: int(l.split()[0]))
    write(v, 'pinch-apart', S, 'two fingers apart, 60 px each, in 300 ms', merged, displacement=-60)

    # A dismiss released at 100 px, slow enough for no flick, and two fingers landing 50 ms later,
    # while the viewer springs back: the pinch claims and the settle is dropped.
    a, t = segment(0, (180, 300), (180, 400), 400, tid=0)
    b, _ = segment(t + 50, (140, 500), (80, 500), 300, tid=1)
    c, _ = segment(t + 50, (220, 500), (280, 500), 300, tid=2)
    merged = sorted(a + b + c, key=lambda l: int(l.split()[0]))
    write(v, 'dismiss-then-pinch', S, 'dismiss released at 100 px, two fingers land 50 ms later', merged,
          axis='vertical', displacement=100)

    # Boundary pairs of the commit decision (see AGENTS.md): px at width 100 and 400, px/s at release.
    for width, px in ((100, 71), (100, 72), (400, 139), (400, 140)):
        body, _ = segment(0, (10, 300), (10 + px, 300), 400)
        write(d, f'boundary-w{width}-{px}px', f'{width}x740',
              f'distance boundary at width {width}: {px} px', body, displacement=px)
    for v in (299, 300):
        px = v * 0.12
        body, _ = segment(0, (10, 300), (10 + px, 300), 120)
        write(d, f'boundary-{v}-pxs', '400x740',
              f'velocity boundary: {v} px/s at release', body, displacement=px, velocity=v)

    # Pull to refresh (P21): one pixel per 8 ms sample, so the 16 px claim lands on a sample and the
    # finger travels 16 px more than the pull. Releases one pixel short of and at the arm distance (144 px of finger, docs/design/end-of-content.md).
    for px in (143, 144):
        body, _ = segment(0, (180, 200), (180, 200 + 16 + px), (16 + px) * 8)
        # The lift carries no position (GTK takes the last motion), so the finger rests one sample
        # at the end and the lift follows it.
        body = body + [line((16 + px) * 8 + STEP, 180, 200 + 16 + px)]
        write(d, f'pull-{px}px', S, f'pull down, released {px} px after the claim', body, axis='vertical', displacement=16 + px)

    # Released early: still moving, below the arm distance, so the handoff has a velocity to carry.
    body, _ = segment(0, (180, 200), (180, 266), 200)
    write(d, 'pull-release-early', S, 'pull down 50 px after the claim, lifted while moving', body,
          axis='vertical', displacement=66, velocity=66 / 0.2)


main()
