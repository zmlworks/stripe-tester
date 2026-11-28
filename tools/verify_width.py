#!/usr/bin/env python3
"""verify_width.py SHOT... : vertical stripes; prints the white and black run lengths of the middle row of each shot
(widths that follow the random change differ from shot to shot, but a shot is always whole bands)."""
import sys
import numpy as np
from PIL import Image
for f in sys.argv[1:]:
    row = np.asarray(Image.open(f).convert("L"))[360] > 127
    edges = np.flatnonzero(np.diff(row.astype(int))) + 1
    runs = np.diff(edges)[1:-1]
    white = runs[::2] if row[edges[0]] else runs[1::2]
    black = runs[1::2] if row[edges[0]] else runs[::2]
    print(f"{f}: white widths {sorted(set(white.tolist()))}, black widths {sorted(set(black.tolist()))}")
