#!/usr/bin/env python3
"""Difference matting for `headless-run --window-shot`.

  window-matte.py <on-black.png> <on-white.png> <out.png> <scale>
  window-matte.py --probe <frame.png>        exit 0 when a window is on the monitor

The same frame was captured over a black and over a white backdrop. For a pixel of colour C and
opacity a: black = C*a, white = C*a + (1-a)*255, so a = 1 - (white-black)/255 and C = black/a.
Opaque window pixels are identical in both; the shadow differs a little, the transparent corners
and everything outside the shadow differ by the full 255. The bounding box of a > 0 is the window
with its shadow. Exit 1 when no window shows up or it fills the whole monitor (a maximised or
fullscreen window has neither shadow nor rounded corners). A window larger than Flathub's
1000x700 logical px (measured on the opaque window, shadow excluded) only warns.
"""
import sys

import numpy as np
from PIL import Image

# Presence probe: is anything but the black backdrop on the monitor? Used to WAIT for the window
# instead of trusting a fixed delay. A window is light and its shadow is not pure black either, so
# any non-trivial pixel is one.
if sys.argv[1] == "--probe":
    frame = np.asarray(Image.open(sys.argv[2]).convert("L"), dtype=np.int16)
    sys.exit(0 if frame.max() > 8 else 1)

black_path, white_path, out_path, scale = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4])
black = np.asarray(Image.open(black_path).convert("RGB"), dtype=np.float64)
white = np.asarray(Image.open(white_path).convert("RGB"), dtype=np.float64)
if black.shape != white.shape:
    sys.exit("window-matte: the two captures differ in size")

alpha = np.clip(1.0 - (white - black).mean(axis=2) / 255.0, 0.0, 1.0)
# Under 2/255 is capture noise (the backdrop itself), not window.
alpha[alpha < 2 / 255] = 0.0
ys, xs = np.nonzero(alpha)
if len(ys) == 0:
    sys.exit("window-matte: no window on the monitor (did the command open one before --shot-delay?)")
y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
h, w = alpha.shape
if (x1 - x0, y1 - y0) == (w, h):
    sys.exit("window-matte: the window fills the whole monitor -- no shadow to keep; use a larger --size")

a = alpha[y0:y1, x0:x1]
rgb = np.where(a[..., None] > 0, black[y0:y1, x0:x1] / np.maximum(a[..., None], 1e-6), 0.0)
rgba = np.dstack([np.clip(rgb, 0, 255), a * 255.0]).round().astype(np.uint8)
Image.fromarray(rgba, "RGBA").save(out_path)

pw, ph = x1 - x0, y1 - y0
# Flathub's limit is the WINDOW, not the window plus its shadow: measure the opaque part.
oy, ox = np.nonzero(a >= 0.98)
lw, lh = round((ox.max() + 1 - ox.min()) / scale), round((oy.max() + 1 - oy.min()) / scale)
print(f"wrote {out_path} ({pw}x{ph} px with shadow, window {lw}x{lh} logical at scale {scale:g})")
if lw > 1000 or lh > 700:
    print(f"warning: {lw}x{lh} logical exceeds Flathub's 1000x700 -- resize the window or "
          "use a smaller default size", file=sys.stderr)
