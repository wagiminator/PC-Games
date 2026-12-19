#!/usr/bin/env python3
"""MOOR MEADOW: the pictures (made with Higgsfield / Nano Banana, see the README) for the game.
prepare_art.py RAW_DIR CRANE_SPR_DIR DATA_DIR
  sprites: cut to their outline, scaled down, anchor = where they stand (bottom middle of the stem or feet)
  tiles:   the four ground textures at 512 x 512 (they tile seamlessly)
  bg:      the paintings at 2560 x 1440"""
import os, sys
from PIL import Image
raw, crane, data = sys.argv[1:4]
for d in ("spr", "tiles", "bg"):
    os.makedirs(f"{data}/{d}", exist_ok=True)
# name: (source, height in pixels, anchor: 'foot' bottom middle of the lowest part, 'centre')
SPR = {"birch": ("p_birch", 256, "foot"), "snag": ("p_snag", 256, "foot"), "willow": ("p_willow", 200, "foot"),
       "sedge": ("p_sedge", 160, "foot"), "cotton": ("p_cotton", 160, "foot"), "reed": ("p_reed", 220, "foot"),
       "heather": ("p_heather", 140, "foot"), "moss": ("p_moss", 120, "foot"), "sundew": ("p_sundew", 96, "foot"),
       "stump": ("p_stump", 96, "foot"), "dam": ("p_dam", 120, "foot"), "sluice": ("p_sluice", 170, "foot"),
       "frog": ("p_frog", 96, "foot"), "curlew": ("p_curlew", 180, "foot"), "dragonfly": ("p_dragonfly", 128, "centre")}
lines = []
for name, (src, h, anchor) in SPR.items():
    im = Image.open(f"{raw}/{src}.png").convert("RGBA")
    a = im.getchannel("A").point(lambda v: 255 if v > 10 else 0)
    im = im.crop(a.getbbox())
    k = h / im.height
    im = im.resize((max(1, round(im.width * k)), h), Image.LANCZOS)
    w = im.width
    if anchor == "centre":
        ax, ay = w / 2, h / 2
    else:
        # the stem or feet: weighted middle of the lowest 8 % of the outline
        al = im.getchannel("A")
        xs = ws = 0
        for y in range(int(h * 0.92), h):
            for x in range(w):
                v = al.getpixel((x, y))
                xs += x * v; ws += v
        ax, ay = (xs / ws if ws else w / 2), h - 2
    if name == "sedge":
        # a warmer green, closer to the moss and the cotton grass
        r, g, b, al = im.split()
        r = r.point(lambda v: min(255, int(v * 1.08))); b = b.point(lambda v: int(v * 0.78))
        im = Image.merge("RGBA", (r, g, b, al))
    im.save(f"{data}/spr/{name}.png")
    lines.append(f"{name} {w} {h} {ax:.1f} {ay:.1f}")
# the cranes of CRANE DANCE (same painted style), smaller
for name, src in (("crane", "idle"), ("crane2", "idle2"), ("cranecall", "call"), ("cranebow", "bowhalf"), ("cranefly1", "fly1"), ("cranefly2", "fly2")):
    im = Image.open(f"{crane}/{src}.png").convert("RGBA")
    idx = {l.split()[0]: l.split()[1:] for l in open(f"{crane}/index.txt")}
    w0, h0, ax0, ay0 = map(float, idx[src])
    k = 0.42
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    im.save(f"{data}/spr/{name}.png")
    lines.append(f"{name} {im.width} {im.height} {ax0 * k:.1f} {ay0 * k:.1f}")
open(f"{data}/spr/index.txt", "w").write("\n".join(lines) + "\n")
for name, src in (("dry", "t_dry"), ("moss", "t_wet"), ("water", "t_water"), ("mud", "t_mud")):
    Image.open(f"{raw}/{src}.png").convert("RGB").resize((512, 512), Image.LANCZOS).save(f"{data}/tiles/{name}.jpg", quality=88)
for name in ("title", "restored", "drained"):
    Image.open(f"{raw}/{name}.png").convert("RGB").resize((2560, 1440), Image.LANCZOS).save(f"{data}/bg/{name}.jpg", quality=86)
print("\n".join(lines))
