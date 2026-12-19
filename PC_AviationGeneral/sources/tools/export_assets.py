#!/usr/bin/env python3
"""Export the original browser game's pictures for the native version of AVIATION GENERAL.

Blend2D does not read WebP, so the pictures are converted: the photo maps and the title picture to JPEG, the unit
sprites and the database pictures (transparent) to PNG. The tutorial's photo map is faded at load time in the browser
(CSS filter brightness(1.12) saturate(0.55) contrast(0.88) and a light veil); here that is done once, in the file,
as the campaign maps already come faded.

usage: export_assets.py <path to games/aviation-general> <output data folder>
"""
import os, sys
import numpy as np
from PIL import Image

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
for d in ("maps", "units", "db"):
    os.makedirs(os.path.join(out, d), exist_ok=True)

def jpg(im, name, q=88):
    im.convert("RGB").save(os.path.join(out, name), quality=q, subsampling=0 if q >= 90 else 2, optimize=True)

def faded(im):
    c = np.asarray(im.convert("RGB")).astype(np.float64) / 255
    c = np.clip(c * 1.12, 0, 1)                                     # brightness(1.12)
    s = 0.55                                                        # saturate(0.55)
    m = np.array([[0.213 + 0.787 * s, 0.715 - 0.715 * s, 0.072 - 0.072 * s],
                  [0.213 - 0.213 * s, 0.715 + 0.285 * s, 0.072 - 0.072 * s],
                  [0.213 - 0.213 * s, 0.715 - 0.715 * s, 0.072 + 0.928 * s]])
    c = np.clip(c @ m.T, 0, 1)
    c = np.clip((c - 0.5) * 0.88 + 0.5, 0, 1)                       # contrast(0.88)
    c = c * (1 - 0.16) + np.array([255, 255, 250]) / 255 * 0.16     # the veil rgba(255,255,250,0.16)
    return Image.fromarray(np.round(c * 255).astype(np.uint8))

total = 0
for f in sorted(os.listdir(os.path.join(src, "assets/maps"))):
    jpg(Image.open(os.path.join(src, "assets/maps", f)), "maps/" + f.replace(".webp", ".jpg"))
jpg(faded(Image.open(os.path.join(src, "assets/map_bridgehead.webp"))), "maps/bridgehead.jpg")
jpg(Image.open(os.path.join(src, "assets/title.webp")), "title.jpg", 90)
for sub in ("units", "db"):
    for f in sorted(os.listdir(os.path.join(src, "assets", sub))):
        Image.open(os.path.join(src, "assets", sub, f)).convert("RGBA").save(os.path.join(out, sub, f.replace(".webp", ".png")), optimize=True)
for root, _, files in os.walk(out):
    total += sum(os.path.getsize(os.path.join(root, f)) for f in files)
print("written to", out, "%.1f MB" % (total / 1e6))
