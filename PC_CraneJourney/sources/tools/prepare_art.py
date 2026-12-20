#!/usr/bin/env python3
"""CRANE JOURNEY: the pictures (made with Higgsfield / Nano Banana, see the README) for the game.
prepare_art.py RAW_DIR DATA_DIR  (then align_fly.py for the three flying cranes)
  sprites: cut to their outline and scaled down; anchor = where they stand (bottom middle) or the middle
  bg:      title and arrival at 2560 x 1440, the six panoramas at 5760 x 1440 (4:1), the ground texture at 512 x 512"""
import os, sys
from PIL import Image
raw, data = sys.argv[1:3]
for d in ("spr", "bg"):
    os.makedirs(f"{data}/{d}", exist_ok=True)
# name: (source, height in pixels, anchor)
SPR = {"pine": ("pine", 360, "foot"), "oak": ("oak", 300, "foot"), "poplar": ("poplar", 400, "foot"), "holmoak": ("holmoak", 260, "foot"),
       "reeds": ("reeds", 180, "foot"), "farm": ("farm", 240, "foot"), "church": ("church", 380, "foot"), "village": ("village", 260, "foot"),
       "cland": ("crane_land", 340, "crown"), "cstand": ("crane_stand", 360, "foot"),
       "cloud": ("cloud1", 420, "centre"), "storm": ("storm", 520, "centre")}
def crown(im):
    import numpy as np
    a = np.array(im).astype(int)
    ys, xs = np.nonzero((a[:, :, 0] > 170) & (a[:, :, 1] < 90) & (a[:, :, 2] < 90) & (a[:, :, 3] > 200))
    return xs.mean(), ys.mean()
lines = []
for name, (src, h, anchor) in SPR.items():
    im = Image.open(f"{raw}/{src}.png").convert("RGBA")
    a = im.getchannel("A").point(lambda v: 255 if v > 10 else 0)
    im = im.crop(a.getbbox())
    k = h / im.height
    im = im.resize((max(1, round(im.width * k)), h), Image.LANCZOS)
    w = im.width
    if anchor == "centre": ax, ay = w / 2, h / 2
    elif anchor == "crown": ax, ay = crown(im)
    else:
        al = im.getchannel("A"); xs = ws = 0
        for y in range(int(h * 0.94), h):
            for x in range(w):
                v = al.getpixel((x, y)); xs += x * v; ws += v
        ax, ay = (xs / ws if ws else w / 2), h - 3
    im.save(f"{data}/spr/{name}.png")
    lines.append(f"{name} {w} {h} {ax:.1f} {ay:.1f}")
open(f"{data}/spr/index.txt", "w").write("\n".join(lines) + "\n")
for name in ("title", "arrival"):
    Image.open(f"{raw}/{name}.png").convert("RGB").resize((2560, 1440), Image.LANCZOS).save(f"{data}/bg/{name}.jpg", quality=86)
for i in range(1, 7):
    Image.open(f"{raw}/leg{i}.png").convert("RGB").resize((5760, 1440), Image.LANCZOS).save(f"{data}/bg/leg{i}.jpg", quality=84)
Image.open(f"{raw}/ground.png").convert("RGB").resize((512, 512), Image.LANCZOS).save(f"{data}/bg/ground.jpg", quality=88)
print("\n".join(lines))
