#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Pascal Garber
# SPDX-License-Identifier: MIT
#
# analyse.py CSV [--assert METRIC=LO..HI]...
#
# Reads the per-frame CSV of `priel-demo --probe` and prints each metric with p50, p95 and max
# (concept section 3.4). A metric with no samples in the run prints "n/a". --assert exits 1 when the
# metric's p50 lies outside LO..HI; either bound may be empty (`frames=1..`). `frames` and `events`
# are counts, the rest are statistics of their samples; the asserted figure is the p50 for those.
#
# Metrics:
#   frames            rows in the CSV
#   frame_interval    ms between consecutive frames
#   touch_to_present  ms from a GDK event to the presentation time of the frame that showed it
#   tracking_error    px, |content movement - finger movement| per frame while a finger is down
#   handoff           content velocity at release / finger velocity at release. Where the scene
#                     logs the velocity it handed to its spring (the `handed` column, in the frame of
#                     the release), that is the content velocity; a critically damped settle changes
#                     velocity within one frame, so a frame difference cannot measure it. Without it
#                     (a coasting swipe) the content velocity is the first frame after the release.
#   coast_500, coast_1000, coast_2000
#                     px the content travelled between a release (the `end` row) and the second
#                     row at least 500, 1000 and 2000 ms later: |value there - value at the end row|.
#                     One sample per release; a capture that ends sooner gives none.
#   catch_jump        px, the discontinuity at the handover: |the position the tracker adopts at claim
#                     - the position last rendered by the spring|, from the `claim` column. The spring
#                     moving between touch-down and claim is intended (M10) and is not measured. Rows
#                     without a claim that caught a settle give n/a.
import argparse
import csv
import math
import sys


def pct(values, q):
    s = sorted(values)
    return s[min(len(s) - 1, int(len(s) * q))]


def load(path):
    rows = []
    with open(path, encoding='utf-8', newline='') as f:
        for r in csv.DictReader(f):
            rows.append({
                'frame': int(r['frame']),
                't': int(r['frame_time_us']) / 1000.0,
                'present': int(r['presentation_us']) / 1000.0 or None,
                'event_ms': float(r['event_time_ms']) if r['event_time_ms'] else None,
                'event': r['event'],
                'x': float(r['x']) if r['x'] else None,
                'y': float(r['y']) if r['y'] else None,
                'value': float(r['value']) if r['value'] else None,
                'handed': float(r['handed']) if r.get('handed') else None,
                'claim': float(r['claim']) if r.get('claim') else None,
            })
    return rows


def event_slope(samples, window_ms):
    """px/s, least squares over the (event ms, position) pairs within window_ms of the last one."""
    if len(samples) < 3:
        return None
    last = samples[-1][0]
    pts = [q for q in samples if last - q[0] <= window_ms]
    if len(pts) < 3:
        return None
    mt = sum(t for t, _ in pts) / len(pts)
    mp = sum(p for _, p in pts) / len(pts)
    sxx = sum((t - mt) ** 2 for t, _ in pts)
    if sxx <= 0:
        return None
    return sum((t - mt) * (p - mp) for t, p in pts) / sxx * 1000.0


def metrics(rows):
    m = {'frames': [float(len(rows))]}
    # A touch moves on one axis: the one it travelled further on. The scroll scenes move on y, a
    # swipe on x; the widget's value moves against the finger in both.
    start = None
    for i, r in enumerate(rows):
        if r['event'] == 'begin':
            start = i
        if start is not None and r['event'] in ('end', 'cancel'):
            seg = [q for q in rows[start:i + 1] if q['x'] is not None and q['y'] is not None]
            dx = abs(seg[-1]['x'] - seg[0]['x']) if seg else 0
            dy = abs(seg[-1]['y'] - seg[0]['y']) if seg else 0
            for q in rows[start:i + 1]:
                q['p'] = q['x'] if dx > dy else q['y']
            start = None
    for r in rows:
        r.setdefault('p', r['y'])
    m['frame_interval'] = [b['t'] - a['t'] for a, b in zip(rows, rows[1:])]
    m['touch_to_present'] = [r['present'] - r['event_ms'] for r in rows
                             if r['present'] and r['event_ms'] is not None]
    track, handoff, jump = [], [], []
    down, prev, last_move, touch, samples = False, None, None, [], []
    for i, r in enumerate(rows):
        if r['claim'] is not None:
            jump.append(r['claim'])
        if r['event'] == 'begin':
            down, prev, touch = True, r, [r]
            samples = []
            if r['event_ms'] is not None and r['p'] is not None:
                samples.append((r['event_ms'], r['p']))
            continue
        if r['event'] == 'end' and down:
            down = False
            if last_move and r['handed'] is not None:
                # The finger's speed is the least-squares slope of position over the GDK event
                # timestamps of the last 100 ms of the touch, the pairs the widget's own estimator
                # fits. The frame time is not the time of the position a frame shows: a frame shows
                # the latest event, which arrived 0 to 8 ms before it, and the replay's events
                # arrive in bursts, so a slope over frame times read 1328 to 1599 px/s for a
                # 1666.7 px/s trace, the same widget and the same frames' worth of motion. The
                # release event itself is no sample: it repeats the last position, later.
                fv = event_slope(samples, 100)
                if fv is None:
                    # Fewer than three events in the window: the first frame 100 ms before the end.
                    end = last_move[1]
                    start = next((x for x in reversed(touch) if end['t'] - x['t'] >= 100), touch[0])
                    fdt = end['t'] - start['t']
                    fv = (end['p'] - start['p']) / fdt * 1000.0 if fdt > 0 else 0
                if abs(fv) > 1e-6:
                    handoff.append(abs(r['handed'] / fv))
            elif last_move and i + 1 < len(rows):
                a, b = rows[i + 1], r
                dt = a['t'] - b['t']
                fdt = last_move[1]['t'] - last_move[0]['t']
                if dt > 0 and fdt > 0 and a['value'] is not None and b['value'] is not None:
                    fv = (last_move[1]['p'] - last_move[0]['p']) / fdt
                    cv = (a['value'] - b['value']) / dt
                    if abs(fv) > 1e-6:
                        handoff.append(abs(cv / fv))
            last_move = None
            continue
        if down and r['event'] == 'update' and r['event_ms'] is not None and r['p'] is not None:
            samples.append((r['event_ms'], r['p']))
        if down and r['p'] is not None and prev and prev['p'] is not None \
                and r['value'] is not None and prev['value'] is not None:
            track.append(abs((r['value'] - prev['value']) + (r['p'] - prev['p'])))
            last_move = (prev, r)
            touch.append(r)
        if down:
            prev = r
    for ms in (500, 1000, 2000):
        coast = []
        for i, r in enumerate(rows):
            if r['event'] != 'end' or r['value'] is None:
                continue
            later = [q for q in rows[i + 1:] if q['t'] - r['t'] >= ms and q['value'] is not None]
            if len(later) >= 2:
                coast.append(abs(later[1]['value'] - r['value']))
        m[f'coast_{ms}'] = coast
    m['tracking_error'] = track
    m['handoff'] = handoff
    m['catch_jump'] = jump
    return m


def fmt(v):
    return 'n/a' if v is None or (isinstance(v, float) and math.isnan(v)) else f'{v:.3f}'


def main():
    ap = argparse.ArgumentParser(description='Metrics of a priel-demo --probe CSV')
    ap.add_argument('csv')
    ap.add_argument('--assert', dest='asserts', action='append', default=[], metavar='METRIC=LO..HI')
    args = ap.parse_args()
    m = metrics(load(args.csv))

    print(f'{"metric":<18}{"n":>6}{"p50":>12}{"p95":>12}{"max":>12}')
    for name, v in m.items():
        if v:
            print(f'{name:<18}{len(v):>6}{fmt(pct(v, .5)):>12}{fmt(pct(v, .95)):>12}{fmt(max(v)):>12}')
        else:
            print(f'{name:<18}{0:>6}{"n/a":>12}{"n/a":>12}{"n/a":>12}')

    rc = 0
    for a in args.asserts:
        try:
            name, rng = a.split('=', 1)
            lo, hi = rng.split('..', 1)
            lo = float(lo) if lo else -math.inf
            hi = float(hi) if hi else math.inf
        except ValueError:
            sys.exit(f'analyse: bad --assert {a!r}, want METRIC=LO..HI')
        if name not in m:
            sys.exit(f'analyse: unknown metric {name!r}')
        v = m[name]
        got = pct(v, .5) if v else None
        if got is None or not lo <= got <= hi:
            print(f'analyse: FAIL {name} = {fmt(got)}, wanted {a.split("=", 1)[1]}', file=sys.stderr)
            rc = 1
        else:
            print(f'analyse: ok {name} = {fmt(got)} within {a.split("=", 1)[1]}')
    return rc


sys.exit(main())
