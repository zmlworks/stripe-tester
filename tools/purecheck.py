#!/usr/bin/env python3
"""purecheck.py NAME WA WB : exit 0 if shots/NAME.png is nothing but the vertical hard stripe pattern
(only 0 and 255, one phase shift fits every pixel): no settings window, no cursor, nothing on top."""
import sys
import numpy as np
from PIL import Image
name, wa, wb = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
im = np.asarray(Image.open(f"shots/{name}.png").convert("RGB")).astype(int)
h, w, _ = im.shape
x = np.mgrid[0:h, 0:w][1]
white = (im == 255).all(axis=2)
black = (im == 0).all(axis=2)
ok = bool((white | black).all()) and any(np.array_equal(((x - s) % (wa + wb)) < wa, white) for s in range(wa + wb))
print(name, "pure stripes only" if ok else "NOT pure: something else is on screen")
sys.exit(0 if ok else 1)
