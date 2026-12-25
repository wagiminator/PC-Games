#!/usr/bin/env python3
"""Export the original browser game's pictures for the native version of DINO HAVEN.

Converts the painted sprite atlas, the four ground textures and the painted start picture from WebP (which Blend2D
does not read) to PNG and writes the frame table of js/sprites.js as data/gen/frames.txt:
  frame <name> <atlas> <sx> <sy> <sw> <sh> <dx> <dy> <dw> <dh>   (destination in game pixels around the ground point)
The texts of js/almanac.js become data/gen/almanac.txt, its paintings data/img/almanac/*.jpg.
The start picture is only drawn behind the campaign and sandbox menus, over the 1280x720 screen with a slow zoom of at
most 6 %, so it is stored at 1600x900 (enough for the zoom at the native resolution, a third of the original pixels).

usage: export_assets.py <path to games/dino-haven> <output data folder>
"""
import json, os, re, sys
from PIL import Image

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
os.makedirs(os.path.join(out, "img"), exist_ok=True)
os.makedirs(os.path.join(out, "gen"), exist_ok=True)

def png(webp, name, size=None):
    im = Image.open(os.path.join(src, webp))
    if size and im.size != size:
        im = im.convert("RGB").resize(size, Image.LANCZOS)
    im.save(os.path.join(out, "img", name), optimize=False)
    print(name, im.size, im.mode)

text = open(os.path.join(src, "js/sprites.js"), encoding="utf-8").read()
obj = re.search(r"XA\.SPRITES\s*=\s*(\{.*\});?\s*$", text, re.S).group(1)
spr = json.loads(re.sub(r"([{,]\s*)([A-Za-z_]\w*)\s*:", r'\1"\2":', obj))  # JS object -> JSON
for i, a in enumerate(spr["atlases"]):
    png(a, "atlas%d.png" % i)
png(spr["ground"], "ground.png")
png("assets/bg/start.webp", "start.png", (1600, 900))
# the almanac: paintings as JPEG, texts as one line per species with tabs between the fields
os.makedirs(os.path.join(out, "img", "almanac"), exist_ok=True)
rows = re.findall(r"^    (\w+): (\{ latin: .*\}),?$", open(os.path.join(src, "js/almanac.js"), encoding="utf-8").read(), re.M)
FIELDS = "latin meaning period age length weight food found named metres text fact".split()
with open(os.path.join(out, "gen", "almanac.txt"), "w", encoding="utf-8") as f:
    for key, o in rows:
        d = json.loads(re.sub(r"([{,] )(%s): " % "|".join(FIELDS), r'\1"\2": ', o))
        f.write("\t".join([key] + [str(d[k]) for k in FIELDS]) + "\n")
        Image.open(os.path.join(src, "assets/almanac", key + ".webp")).convert("RGB").save(os.path.join(out, "img/almanac", key + ".jpg"), quality=82, optimize=True)
print(len(rows), "pages of the almanac")
lines = ["frame %s %s" % (k, " ".join("%g" % x for x in v)) for k, v in spr["frames"].items()]
open(os.path.join(out, "gen", "frames.txt"), "w").write("\n".join(lines) + "\n")
print(len(spr["frames"]), "frames")
