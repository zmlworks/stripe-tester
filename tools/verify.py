#!/usr/bin/env python3
"""Check Wine screenshots against the stripe spec without using the C code.

  verify.py NAME ANGLE DIR WA WB [COLORA COLORB]

NAME.png / NAME-later.png are full-screen shots (one pattern, no settings window).
  - every pixel is colour A or B and equals the stripe rule for some phase shift
    (stripe lines: 0 vertical, 45 "\\" , 90 horizontal, 135 "/"), widths WA/WB along x (y for 90)
  - the later shot is the first one shifted along the flow axis in the right direction:
    dir=+1: 0 -> right, 45 -> right (up-right), 90 -> up, 135 -> left (up-left); dir=-1 opposite
Colours are 'R,G,B'.  Exit status 1 on any failure.
"""
import sys
import numpy as np
from PIL import Image

name, angle, d, wa, wb = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
ca = tuple(map(int, sys.argv[6].split(","))) if len(sys.argv) > 6 else (255, 255, 255)
cb = tuple(map(int, sys.argv[7].split(","))) if len(sys.argv) > 7 else (0, 0, 0)
P = wa + wb
ang = {0: 0, 45: 1, 90: 2, 135: 3}[angle]

def load(path):
    im = np.asarray(Image.open(path).convert("RGB")).astype(int)
    isa = (im == ca).all(axis=2)
    isb = (im == cb).all(axis=2)
    return isa, isb

def phase(h, w):
    y, x = np.mgrid[0:h, 0:w]
    return [x, x - y, y, x + y][ang]

def fit(isa):
    ph = phase(*isa.shape)
    for s in range(P):
        if np.array_equal(((ph - s) % P) < wa, isa):
            return s
    return None

ok = True
shifts = []
imgs = []
for path in (f"shots/{name}.png", f"shots/{name}-later.png"):
    isa, isb = load(path)
    if not (isa | isb).all():
        print(path, "FAIL: pixels that are neither colour:", int((~(isa | isb)).sum()))
        ok = False
        continue
    s = fit(isa)
    print(path, "phase shift", s, "(stripes %s widths %d/%d period %d)" % (angle, wa, wb, P))
    if s is None:
        ok = False
    shifts.append(s)
    imgs.append(isa)

if len(imgs) == 2:
    a, b = imgs
    h, w = a.shape
    want_axis = 1 if ang == 2 else 0
    want_sign = {0: 1, 1: 1, 2: -1, 3: -1}[ang] * d
    best = None
    for k in range(-P // 2 - 1, P // 2 + 2):          # shifts along the flow axis, under half a period
        dx, dy = (k, 0) if want_axis == 0 else (0, k)
        ys, xs = slice(max(dy, 0), h + min(dy, 0)), slice(max(dx, 0), w + min(dx, 0))
        yo, xo = slice(max(-dy, 0), h + min(-dy, 0)), slice(max(-dx, 0), w + min(-dx, 0))
        if k != 0 and np.array_equal(b[ys, xs], a[yo, xo]):
            best = k
    print("later shot is the first moved by %s px along %s (want sign %+d)" % (best, "xy"[want_axis], want_sign))
    if best is None or (best > 0) != (want_sign > 0):
        ok = False
sys.exit(0 if ok else 1)
