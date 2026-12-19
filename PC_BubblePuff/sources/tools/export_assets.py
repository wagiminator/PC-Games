#!/usr/bin/env python3
"""Export the original browser game's data for the native version of BUBBLE PUFF.

Converts the painted sprite atlas from WebP (which Blend2D does not read) to PNG and writes
  data/gen/frames.txt  the frame table of js/sprites.js: frame <name> <atlas> <sx> <sy> <sw> <sh> <dx> <dy> <dw> <dh>
  data/gen/maps.txt    the 16 rounds of js/levels.js, every map as its left half (21 rows of 16 columns), one block per map
The start screen (assets/bg/start.webp) is left out: the native version starts in the main menu.

usage: export_assets.py <path to games/bubble-puff> <output data folder>
"""
import json, os, re, sys
from PIL import Image

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(os.path.join(out, "img"), exist_ok=True)
os.makedirs(os.path.join(out, "gen"), exist_ok=True)

text = open(os.path.join(src, "js/sprites.js"), encoding="utf-8").read()
obj = re.search(r"XA\.SPRITES\s*=\s*(\{.*\});?\s*$", text, re.S).group(1)
spr = json.loads(re.sub(r"([{,]\s*)([A-Za-z_]\w*)\s*:", r'\1"\2":', obj))  # JS object -> JSON
for i, a in enumerate(spr["atlases"]):
    im = Image.open(os.path.join(src, a))
    im.save(os.path.join(out, "img", "atlas%d.png" % i), optimize=False)
    print("atlas%d.png" % i, im.size)
open(os.path.join(out, "gen", "frames.txt"), "w").write("".join("frame %s %s\n" % (k, " ".join("%g" % x for x in v)) for k, v in spr["frames"].items()))
print(len(spr["frames"]), "frames")

levels = open(os.path.join(src, "js/levels.js"), encoding="utf-8").read()
maps = re.findall(r"\[\s*((?:\"[#.ef]{16}\",?\s*)+)\]", levels)
blocks = ["\n".join(re.findall(r"\"([#.ef]{16})\"", m)) for m in maps]
assert all(len(b.split("\n")) == 21 for b in blocks), [len(b.split("\n")) for b in blocks]
open(os.path.join(out, "gen", "maps.txt"), "w").write("\n\n".join(blocks) + "\n")
print(len(blocks), "maps")
