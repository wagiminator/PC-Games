#!/usr/bin/env python3
"""Export the original browser game's pictures for the native version of BEDSIDE MANOR.

Converts the painted sprite atlases, the floor textures and the title picture from WebP (which Blend2D does not
read) to PNG and writes the tables of js/sprites.js to data/gen/frames.txt:
  frame <name> <atlas> <sx> <sy> <sw> <sh> <dx> <dy> <dw> <dh>   (destination in game pixels around the ground point)
  hips <name> <x> <y>                                             (where a sitting figure's seat is)
  nose <name> <x> <y>                                             (where a patient's nose is)
  fix <sprite> <scale> <dx> <dy>                                  (seat points measured before the drawings were fitted)

usage: export_assets.py <path to games/bedside-manor> <output data folder>
"""
import json, os, re, sys
from PIL import Image

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(os.path.join(out, "img"), exist_ok=True)
os.makedirs(os.path.join(out, "gen"), exist_ok=True)

def png(webp, name):
    im = Image.open(os.path.join(src, webp))
    im.save(os.path.join(out, "img", name), optimize=False)
    print(name, im.size, im.mode)

text = open(os.path.join(src, "js/sprites.js"), encoding="utf-8").read()
obj = re.search(r"XA\.SPRITES\s*=\s*(\{.*\});?\s*$", text, re.S).group(1)
spr = json.loads(re.sub(r"([{,]\s*)([A-Za-z_]\w*)\s*:", r'\1"\2":', obj))  # JS object -> JSON
for i, a in enumerate(spr["atlases"]):
    png(a, "atlas%d.png" % i)
png(spr["floors"], "floors.png")
png(spr["title"], "title.png")
lines = ["frame %s %s" % (k, " ".join("%g" % x for x in v)) for k, v in spr["frames"].items()]
lines += ["hips %s %g %g" % (k, v[0], v[1]) for k, v in spr.get("hips", {}).items()]
lines += ["nose %s %g %g" % (k, v[0], v[1]) for k, v in spr.get("nose", {}).items()]
lines += ["fix %s %g %g %g" % (k, v[0], v[1], v[2]) for k, v in spr.get("objfix", {}).items()]
open(os.path.join(out, "gen", "frames.txt"), "w").write("\n".join(lines) + "\n")
print(len(spr["frames"]), "frames")
