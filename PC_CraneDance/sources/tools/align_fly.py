#!/usr/bin/env python3
"""CRANE DANCE: the flying cranes over the title meadow use the five flying pictures of CRANE JOURNEY (wings up, level,
a little down, half down, down; RAW_DIR holds its crane_up/glide/halfdown/lowdown/down.png). They are put on top of
each other so that the head stays in place and only the wings beat. align_fly.py RAW_DIR DATA_DIR – writes
data/spr/fly1.png ... fly5.png (up ... down) and their lines in index.txt (run after prepare_art.py).
Landmarks: the red crown and the tip of the beak. Each pose is turned, scaled and moved so that its crown and beak
lie on those of the gliding pose (a flying crane holds its head steady while the wings beat). All get their anchor
at the crown."""
import sys
import numpy as np
from PIL import Image
raw, data = sys.argv[1], sys.argv[2]
S = 0.40   # about as long as the standing crane is high, like the other poses
def load(n):
    im = Image.open(f"{raw}/crane_{n}.png").convert("RGBA")
    a = np.array(im); a[:, :, 3][a[:, :, 3] < 14] = 0
    return Image.fromarray(a)
def landmarks(im):
    a = np.array(im).astype(int)
    r, g, b, al = a[:, :, 0], a[:, :, 1], a[:, :, 2], a[:, :, 3]
    ys, xs = np.nonzero((r > 170) & (g < 90) & (b < 90) & (al > 200))
    crown = np.array([xs.mean(), ys.mean()])
    # the beak: the opaque pixel furthest to the right near the head
    H, Wd = al.shape
    y0, y1 = int(max(0, crown[1] - 150)), int(min(H, crown[1] + 250))
    sub = al[y0:y1, int(crown[0]):] > 60
    yy, xx = np.nonzero(sub)
    k = np.argmax(xx)
    beak = np.array([xx[k] + int(crown[0]), yy[k] + y0])
    return crown, beak
ref = load("glide")
c0, b0 = landmarks(ref)
v0 = b0 - c0
C = 1500
def place(im, c, b):
    v = b - c
    sc = np.hypot(*v0) / np.hypot(*v)
    ang = np.degrees(np.arctan2(v[1], v[0]) - np.arctan2(v0[1], v0[0]))   # PIL rotates counter-clockwise
    w, h = im.size
    big = im.resize((round(w * sc), round(h * sc)), Image.BICUBIC)
    can = Image.new("RGBA", (2 * C, 2 * C), (0, 0, 0, 0))
    can.paste(big, (int(round(C - c[0] * sc)), int(round(C - c[1] * sc))), big)
    print(f"  turn {ang:.1f} deg, scale {sc:.3f}")
    return can.rotate(ang, resample=Image.BICUBIC, center=(C, C))
frames = []
for name in ("glide", "up", "halfdown", "lowdown", "down"):
    im = load(name)
    c, b = landmarks(im)
    print(name, "crown", c.round(1), "beak", b)
    frames.append(({"up": "fly1", "glide": "fly2", "halfdown": "fly3", "lowdown": "fly4", "down": "fly5"}[name], place(im, c, b)))
lines = [l for l in open(f"{data}/spr/index.txt") if not l.split()[0] in ("fly1", "fly2", "fly3", "fly4", "fly5")]
out = []
for n, im in frames:
    al = np.array(im)[:, :, 3] > 40; ys, xs = np.nonzero(al)
    pad = 12; X0, Y0, X1, Y1 = xs.min() - pad, ys.min() - pad, xs.max() + pad, ys.max() + pad
    crop = im.crop((X0, Y0, X1, Y1)); w, h = round(crop.width * S), round(crop.height * S)
    crop.resize((w, h), Image.LANCZOS).save(f"{data}/spr/{n}.png")
    out.append(f"{n} {w} {h} {(C - X0) * S:.1f} {(C - Y0) * S:.1f}\n")
open(f"{data}/spr/index.txt", "w").write("".join(lines + out))
print("".join(out), end="")
