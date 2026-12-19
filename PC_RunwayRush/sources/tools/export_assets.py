#!/usr/bin/env python3
"""Export the original browser game's pictures for the native version of RUNWAY RUSH.

Converts the painted sprite atlas and the three airport backgrounds from WebP (which Blend2D does not read) to PNG
and writes the frame table of js/sprites.js as data/gen/frames.txt:
  frame <name> <atlas> <sx> <sy> <sw> <sh> <dx> <dy> <dw> <dh>   (destination in game pixels around the anchor)
The backgrounds are always drawn over the whole 1280x720 screen, so they are scaled to that size once here.
The start screen (assets/bg/start.webp) is left out: the native version starts in the main menu.

usage: export_assets.py <path to games/runway-rush> <output data folder>
"""
import json, os, re, sys
from PIL import Image

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(os.path.join(out, "img"), exist_ok=True)
os.makedirs(os.path.join(out, "gen"), exist_ok=True)

def png(webp, name, size=None):
    im = Image.open(os.path.join(src, webp))
    if size and im.size != size:
        im = im.convert("RGB").resize(size, Image.BILINEAR, reducing_gap=None)
    im.save(os.path.join(out, "img", name), optimize=False)
    print(name, im.size, im.mode)

text = open(os.path.join(src, "js/sprites.js"), encoding="utf-8").read()
obj = re.search(r"XA\.SPRITES\s*=\s*(\{.*\});?\s*$", text, re.S).group(1)
spr = json.loads(re.sub(r"([{,]\s*)([A-Za-z_]\w*)\s*:", r'\1"\2":', obj))  # JS object -> JSON
lines = []
for i, a in enumerate(spr["atlases"]):
    png(a, "atlas%d.png" % i)
for i in range(3):
    png("assets/bg/bg%d.webp" % i, "bg%d.png" % i, (1280, 720))
for k, v in spr["frames"].items():
    lines.append("frame %s %s" % (k, " ".join("%g" % x for x in v)))
open(os.path.join(out, "gen", "frames.txt"), "w").write("\n".join(lines) + "\n")
print(len(spr["frames"]), "frames")
