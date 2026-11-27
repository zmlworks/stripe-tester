#!/usr/bin/env python3
"""Draw the diagonal-stripe icon and write src/app.ico (16, 24, 32, 48, 64, 256 px)."""
from pathlib import Path
from PIL import Image

def icon(n):
    im = Image.new("RGB", (n, n))
    px = im.load()
    p = max(n * 5 // 16, 2)           # stripe period along x
    for y in range(n):
        for x in range(n):
            px[x, y] = (255, 255, 255) if (x - y) % p < p // 2 else (16, 16, 16)
    return im

big = icon(256)
big.save(Path(__file__).resolve().parent.parent / "src" / "app.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 256)],
         append_images=[icon(s) for s in (16, 24, 32, 48, 64)])
