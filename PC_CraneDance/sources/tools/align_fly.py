#!/usr/bin/env python3
"""CRANE DANCE: put the two flying poses on top of each other, so that head, body and legs stay in place and only the
wings beat; at the end both are turned 9 degrees towards the level. align_fly.py RAW_DIR DATA_DIR – rewrites data/spr/fly1.png, fly2.png and their lines in index.txt.
The second pose is turned, scaled and moved onto the first (similarity transform) so that the bird without its wings
covers the same pixels: the masks are compared only in a band along the line from the red crown to the toes, which
holds head, neck, body and legs but hardly any wing. Both get their anchor at the crown of the first pose."""
import sys
import numpy as np
from PIL import Image
raw, data = sys.argv[1], sys.argv[2]
S, Q = 0.4, 4       # sprite scale, working downscale for the search

def load(n):
    im = Image.open(f"{raw}/pose_{n}.png").convert("RGBA")
    a = np.array(im); a[:, :, 3][a[:, :, 3] < 14] = 0
    return Image.fromarray(a)
def landmarks(im):
    a = np.array(im).astype(int)
    r, g, b, al = a[:, :, 0], a[:, :, 1], a[:, :, 2], a[:, :, 3]
    ys, xs = np.nonzero((r > 170) & (g < 90) & (b < 90) & (al > 200))
    crown = np.array([xs.mean(), ys.mean()])
    my, mx = np.nonzero(al > 40)
    toe = np.array([mx.min(), my[mx == mx.min()].mean()])
    return crown, toe
def band(im, crown, toe, width):
    al = np.array(im)[:, :, 3] > 40
    H, W = al.shape
    yy, xx = np.mgrid[0:H, 0:W]
    d = toe - crown; L = np.hypot(*d); u = d / L
    px, py = xx - crown[0], yy - crown[1]
    along = px * u[0] + py * u[1]; across = np.abs(-px * u[1] + py * u[0])
    keep = (along > -320) & (along < L + 40) & (across < width)
    return al & keep
def similar(im, center, ang, sc, size=3000):
    # rotate (degrees, counter-clockwise) and scale about center, result centered at (size/2, size/2)
    w, h = im.size
    big = im.resize((round(w * sc), round(h * sc)), Image.BICUBIC)
    c = np.array(center) * sc
    can = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    can.paste(big, (int(round(size / 2 - c[0])), int(round(size / 2 - c[1]))), big)
    return can.rotate(ang, resample=Image.BICUBIC, center=(size / 2, size / 2))

f1, f2 = load("fly1"), load("fly2")
c1, t1 = landmarks(f1); c2, t2 = landmarks(f2)
a1 = np.degrees(np.arctan2(t1[1] - c1[1], c1[0] - t1[0])); a2 = np.degrees(np.arctan2(t2[1] - c2[1], c2[0] - t2[0]))
ref = similar(f1, c1, 0, 1)
m1 = band(ref, np.array([1500, 1500]), np.array([1500 - np.hypot(*(t1 - c1)) * np.cos(np.radians(a1)), 1500 + np.hypot(*(t1 - c1)) * np.sin(np.radians(a1))]), 150)
m1s = np.array(Image.fromarray(m1.astype(np.uint8) * 255).resize((3000 // Q, 3000 // Q), Image.BILINEAR)) / 255.0
F1 = np.fft.rfft2(m1s)
def search(angles, scales):
    best = None
    for ang in angles:
        for sc in scales:
            mov = similar(f2, c2, ang, sc)
            L2 = np.hypot(*(t2 - c2)) * sc; aa = a2 + ang   # turning counter-clockwise lowers the toes on the left
            m2 = band(mov, np.array([1500, 1500]), np.array([1500 - L2 * np.cos(np.radians(aa)), 1500 + L2 * np.sin(np.radians(aa))]), 150)
            m2s = np.array(Image.fromarray(m2.astype(np.uint8) * 255).resize((3000 // Q, 3000 // Q), Image.BILINEAR)) / 255.0
            cc = np.fft.irfft2(F1 * np.conj(np.fft.rfft2(m2s)), s=m1s.shape)
            k = np.unravel_index(np.argmax(cc), cc.shape)
            score = cc[k] / np.sqrt((m1s ** 2).sum() * (m2s ** 2).sum())
            dy, dx = [v if v < n // 2 else v - n for v, n in zip(k, cc.shape)]
            if best is None or score > best[0]: best = (score, ang, sc, dx * Q, dy * Q)
    return best
# coarse, then fine around the best
best = search(np.arange(a1 - a2 - 8, a1 - a2 + 8.01, 1.0), np.arange(0.92, 1.121, 0.02))
best = search(np.arange(best[1] - 1, best[1] + 1.01, 0.25), np.arange(best[2] - 0.02, best[2] + 0.021, 0.01))
score, ang, sc, dx, dy = best
print(f"fly2 onto fly1: turn {ang:.1f} deg, scale {sc:.2f}, shift {dx},{dy} px, overlap {score:.3f}")
mov = similar(f2, c2, ang, sc)
mov = mov.transform(mov.size, Image.AFFINE, (1, 0, -dx, 0, 1, -dy), resample=Image.BICUBIC)
# finally both a little more level (the poses were drawn with the tail low), turned about the shared anchor
LEVEL = -9
ref = ref.rotate(LEVEL, resample=Image.BICUBIC, center=(1500, 1500))
mov = mov.rotate(LEVEL, resample=Image.BICUBIC, center=(1500, 1500))
lines = [l for l in open(f"{data}/spr/index.txt") if not l.startswith("fly")]
out = []
for n, im in (("fly1", ref), ("fly2", mov)):
    al = np.array(im)[:, :, 3] > 40; ys, xs = np.nonzero(al)
    pad = 12; X0, Y0, X1, Y1 = xs.min() - pad, ys.min() - pad, xs.max() + pad, ys.max() + pad
    crop = im.crop((X0, Y0, X1, Y1)); w, h = round(crop.width * S), round(crop.height * S)
    crop.resize((w, h), Image.LANCZOS).save(f"{data}/spr/{n}.png")
    out.append(f"{n} {w} {h} {(1500 - X0) * S:.1f} {(1500 - Y0) * S:.1f}\n")
open(f"{data}/spr/index.txt", "w").write("".join(lines + out))
print("".join(out), end="")
