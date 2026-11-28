#!/usr/bin/env python3
"""Fit a screenshot of the rotating pattern: angle, period and the pixel rule.
   verify_rot.py SHOT.png WA WB [bw|two]
   Stripes are a line pattern u = cos(t)*x - sin(t)*y - K (u mod P < WA is A).  The best fit over the angle t and
   the phase K is searched; every pixel that disagrees must lie within 0.3 px of an edge (the quarter-pixel
   phase gives up to 1/8 px).  Prints the angle, the share of mismatching pixels and the farthest mismatch."""
import sys
import numpy as np
from PIL import Image

png, wa, wb = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
P = wa + wb
im = np.asarray(Image.open(png).convert("L")).astype(float)
H, W = im.shape
b = im > 127
ys, xs = np.mgrid[0:H:2, 0:W:2]
bs = b[0:H:2, 0:W:2]
x = xs + .5
y = ys + .5

# rough angle from the 2-D spectrum
f = np.abs(np.fft.fftshift(np.fft.fft2(im - im.mean())))
f[H // 2 - 2:H // 2 + 3, W // 2 - 2:W // 2 + 3] = 0
iy, ix = np.unravel_index(np.argmax(f), f.shape)
fx, fy = (ix - W // 2) / W, (iy - H // 2) / H
t0 = np.degrees(np.arctan2(-fy, fx))

def score(t, K, inv):
    c, s = np.cos(t), -np.sin(t)
    u = np.mod(c * x + s * y - K, P)
    pred = (u < wa) ^ inv
    return np.mean(pred == bs), u

best = (0, 0, 0, 0)
for t in np.radians(np.arange(t0 - 1.5, t0 + 1.5, 0.1)):
    for K in np.arange(0, P, 0.5):
        for inv in (False, True):
            sc, _ = score(t, K, inv)
            if sc > best[0]:
                best = (sc, t, K, inv)
for step_t, step_k in ((0.02, 0.1), (0.005, 0.03)):
    sc0, t0r, K0, inv = best
    for t in t0r + np.radians(np.arange(-0.15, 0.15, step_t)):
        for K in K0 + np.arange(-0.6, 0.6, step_k):
            sc, _ = score(t, K, inv)
            if sc > best[0]:
                best = (sc, t, K, inv)
sc, t, K, inv = best
_, u = score(t, K, inv)
c, s = np.cos(t), -np.sin(t)
uu = np.mod(c * x + s * y - K, P)
pred = (uu < wa) ^ inv
bad = pred != bs
d = np.minimum.reduce([np.abs(uu - 0), np.abs(uu - wa), np.abs(uu - P)])
far = d[bad].max() if bad.any() else 0.0
print(f"{png}: angle {np.degrees(t) % 360:.2f} deg, match {100 * sc:.3f} %, mismatches {bad.sum()}, "
      f"farthest from an edge {far:.3f} px, polarity {'A=black' if inv else 'A=white'}")
sys.exit(0 if far <= 0.3 else 1)
