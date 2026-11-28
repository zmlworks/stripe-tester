#!/usr/bin/env python3
"""verify_diag.py SHOT SHOT2 ANGLE WA WB DIR : fixed stripes at ANGLE (0, 45, 90, 135 = the flow direction, counter-clockwise)
with widths WA/WB measured PERPENDICULAR to the stripes.  Fits the phase only (angle fixed) and reports the match,
the perpendicular white and black widths found, and the move between the two shots along the flow (sign must be DIR)."""
import sys
import numpy as np
from PIL import Image

a, b = sys.argv[1], sys.argv[2]
ang, wa, wb, dr = float(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6])
P = wa + wb
t = np.radians(ang)
cx, cy = np.cos(t), -np.sin(t)

def fit(png):
    im = np.asarray(Image.open(png).convert("L"))
    H, W = im.shape
    ys, xs = np.mgrid[0:H, 0:W]
    u0 = cx * (xs + .5) + cy * (ys + .5)
    bs = im > 127
    best = (0, 0)
    for K in np.arange(0, P, 0.05):
        sc = np.mean(((np.mod(u0 - K, P)) < wa) == bs)
        if sc > best[0]:
            best = (sc, K)
    sc, K = best
    d = np.mod(u0 - K, P)
    bad = (d < wa) != bs
    e = np.minimum.reduce([d, np.abs(d - wa), P - d])
    return sc, K, (e[bad].max() if bad.any() else 0), set(np.unique(im).tolist())

s1, k1, f1, l1 = fit(a)
s2, k2, f2, l2 = fit(b)
dk = (k2 - k1 + P / 2) % P - P / 2
print(f"{a}: angle {ang:g}, widths {wa}/{wb} perpendicular, match {100 * s1:.3f} %, farthest mismatch {f1:.3f} px, levels {sorted(l1)}")
print(f"  later shot moved {dk:+.2f} px along the flow (expected sign {'+' if dr > 0 else '-'})")
ok = f1 <= 0.3 and f2 <= 0.3 and dk * dr > 0
sys.exit(0 if ok else 1)
