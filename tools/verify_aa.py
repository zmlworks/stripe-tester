#!/usr/bin/env python3
"""Check anti-alias and edge-fade screenshots without using the C code.

  verify_aa.py aa    NAME ANGLE WA WB EDGE_TENTHS PRIO   (full-screen shot, one pattern)
  verify_aa.py fade  NAME WA WB WIDTH                    (full-screen shot, vertical stripes, edge fade)

aa:   the levels of every pixel equal the box-filtered ramp of the spec for one phase shift; with
      PRIO=1 every pixel of the white band is exactly 255 and every pixel is a grey level.
fade: the area farther than WIDTH from every edge is the plain hard pattern (only 0 and 255),
      the outermost rows are close to the linear-light mix of white and black, and the
      average level moves smoothly from the edge colour toward the stripe average.
"""
import sys
import numpy as np
from PIL import Image


def coverage(w, wa, wb, edge, prio):
    """White coverage at phase w in [0, P); white is [0, wa), black [wa, P)."""
    p = wa + wb
    white = w < wa
    if prio:
        if white:
            return 1.0
        d = min(w - wa, p - w)
        return 0.0 if d >= edge else 1.0 - d / edge
    half = min(0.5 * edge, 0.5 * min(wa, wb))
    d = min(w, wa - w) if white else min(w - wa, p - w)
    if d >= half:
        return 1.0 if white else 0.0
    u = d / half
    return 0.5 * (1 + u) if white else 0.5 * (1 - u)


def lut(wa, wb, edge, prio):
    """Level of a pixel by phase, by numeric integration over the pixel."""
    p = wa + wb
    out = []
    for u in range(p):
        n = 4000
        acc = sum(coverage(u + (i + 0.5) / n, wa, wb, edge, prio) for i in range(n)) / n
        out.append(int(acc * 255 + 0.5))
    return np.array(out)


def phase(ang, h, w):
    y, x = np.mgrid[0:h, 0:w]
    return [x, x - y, y, x + y][ang]


def load(name):
    im = np.asarray(Image.open(f"shots/{name}.png").convert("RGB")).astype(int)
    if not ((im[..., 0] == im[..., 1]) & (im[..., 1] == im[..., 2])).all():
        print("FAIL: not grey")
        sys.exit(1)
    return im[..., 0]


mode = sys.argv[1]
if mode == "aa":
    name, angle, wa, wb, e, prio = sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6]), int(sys.argv[7])
    ang = {0: 0, 45: 1, 90: 2, 135: 3}[angle]
    img = load(name)
    p = wa + wb
    table = lut(wa, wb, e / 10, prio)
    ph = phase(ang, *img.shape)
    found = None
    for s in range(p):
        exp = table[(ph - s) % p]
        if np.abs(exp - img).max() <= 1:          # +-1: rounding of the 8-sample average
            found = s
            break
    print(name, "levels match the spec with phase shift", found, "distinct levels", sorted(set(img.ravel().tolist())))
    ok = found is not None
    if ok and prio:
        white = ((ph - found) % p) < wa
        n = int(white.sum())
        pure = int((img[white] == 255).sum())
        print("white-band pixels: %d, exactly 255: %d" % (n, pure))
        ok = n == pure
    sys.exit(0 if ok else 1)

name, wa, wb, width = sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5])
img = load(name)
h, w = img.shape
p = wa + wb
ph = phase(0, h, w)
inner = img[width:h - width, width:w - width]
ok = True
vals = sorted(set(inner.ravel().tolist()))
print("inner area levels:", vals)
ok &= vals == [0, 255]
inph = ph[width:h - width, width:w - width]
fit = [s for s in range(p) if np.array_equal(((inph - s) % p) < wa, inner == 255)]
print("inner area is the hard pattern, phase shift", fit)
ok &= bool(fit)
lin = wa / p
mix = round((1.055 * lin ** (1 / 2.4) - 0.055) * 255)
top = img[0]
print("row 0 mean %.1f, spec mix %d" % (top.mean(), mix))
ok &= abs(top.mean() - mix) <= 3
rows = [img[r].mean() for r in range(0, width)]
cols = [img[:, c].mean() for c in range(0, width)]
avg = 127.5
print("row means at 0, w/4, w/2, w-1: %.1f %.1f %.1f %.1f" % (rows[0], rows[width // 4], rows[width // 2], rows[-1]))
dev = [abs(r - avg) for r in rows]
ok &= all(dev[i] >= dev[i + 1] - 4 for i in range(len(dev) - 1)) and dev[0] > 40
# the same on all four sides: bottom row and right column look like the top row
print("bottom row mean %.1f, left col mean %.1f, right col mean %.1f" % (img[-1].mean(), img[:, 0].mean(), img[:, -1].mean()))
ok &= abs(img[-1].mean() - mix) <= 3 and abs(img[:, 0].mean() - mix) <= 3 and abs(img[:, -1].mean() - mix) <= 3
sys.exit(0 if ok else 1)
