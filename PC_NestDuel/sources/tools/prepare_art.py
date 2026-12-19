#!/usr/bin/env python3
"""NEST DUEL: prepare the pictures made with Higgsfield (see the README) for the game.
prepare_art.py RAW_DIR DATA_DIR
- storks (stork_a.png = idle, s_<pose>.png), chimney.png, nest_half.png, nest_full.png: 2048x2048 with transparent
  background -> data/spr/<name>.png at 30 %, data/spr/index.txt "name width height anchorX anchorY"
  (anchor: storks between the feet, nests and chimney in the middle of the bottom edge)
- t_<material>.png (1024x1024) -> data/tiles/<material>.png, 128x128 (wool a little bluer, to tell it from the feathers; mud a cool, wet grey)
- bg_morning, bg_afternoon, bg_evening, title (5440x3060) -> data/bg/<name>.jpg, 2560x1440"""
import sys
import numpy as np
from PIL import Image
raw, data = sys.argv[1], sys.argv[2]
S = 0.3
SPR = [("idle", "stork_a"), ("clatter", "s_clatter"), ("wings", "s_wings"), ("wet", "s_wet"), ("tuck", "s_tuck"), ("rest", "s_rest"),
       ("chimney", "chimney"), ("nest_half", "nest_half"), ("nest_full", "nest_full")]
with open(f"{data}/spr/index.txt", "w") as out:
    for n, f in SPR:
        im = np.array(Image.open(f"{raw}/{f}.png").convert("RGBA")).astype(np.uint8)
        a = im[:, :, 3]; a[a < 14] = 0; im[:, :, 3] = a
        m = a > 40; ys, xs = np.nonzero(m)
        y0, y1, x0, x1 = ys.min(), ys.max(), xs.min(), xs.max()
        if n in ("chimney", "nest_half", "nest_full"):
            ax, ay = (x0 + x1) / 2, y1
        else:
            lo = m[y1 - int((y1 - y0) * 0.04):y1 + 1]; fy, fx = np.nonzero(lo); ax, ay = fx.mean(), y1
        pad = 10
        X0, Y0 = max(0, x0 - pad), max(0, y0 - pad); X1, Y1 = min(im.shape[1], x1 + pad), min(im.shape[0], y1 + pad)
        crop = Image.fromarray(im[Y0:Y1, X0:X1])
        w, h = round(crop.width * S), round(crop.height * S)
        crop.resize((w, h), Image.LANCZOS).save(f"{data}/spr/{n}.png")
        out.write(f"{n} {w} {h} {(ax - X0) * S:.1f} {(ay - Y0) * S:.1f}\n")
for m in ["reed", "moss", "straw", "twig", "bark", "feather", "wool", "mud"]:
    im = Image.open(f"{raw}/t_{m}.png").convert("RGB")
    w, h = im.size
    im = im.crop((int(w * 0.01), int(h * 0.01), int(w * 0.99), int(h * 0.99))).resize((128, 128), Image.LANCZOS)
    tint = {"wool": [0.80, 0.90, 1.06], "mud": [0.78, 0.86, 1.08]}.get(m)
    if tint:
        a = np.array(im).astype(float); a *= np.array(tint); im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    im.save(f"{data}/tiles/{m}.png")
for n in ["bg_morning", "bg_afternoon", "bg_evening", "title"]:
    Image.open(f"{raw}/{n}.png").convert("RGB").resize((2560, 1440), Image.LANCZOS).save(f"{data}/bg/{n.replace('bg_', '')}.jpg", quality=88, optimize=True)
