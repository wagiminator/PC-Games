#!/usr/bin/env python3
"""CRANE DANCE: prepare the painted pictures (made with Higgsfield, see the README) for the game.
prepare_art.py RAW_DIR DATA_DIR
RAW_DIR holds the generated 2048x2048 crane poses with transparent background (crane_ref_a.png = idle, pose_<name>.png)
and the 5440x3060 paintings (bg1..bg5.png, title.png). Writes data/spr/<pose>.png (cropped, 40 %), data/spr/index.txt
("name width height anchorX anchorY"; the anchor lies between the feet, for the flying poses in the middle) and
data/bg/<name>.jpg (2560x1440)."""
import sys
import numpy as np
from PIL import Image
raw, data = sys.argv[1], sys.argv[2]
S = 0.4
POSES = [("idle", "crane_ref_a.png"), ("idle2", "pose_idle2.png"), ("bowhalf", "pose_bowhalf.png"), ("bow", "pose_bow.png"),
         ("crouch", "pose_crouch.png"), ("leap", "pose_leap.png"), ("wingshalf", "pose_wingshalf.png"), ("wings", "pose_wings.png"),
         ("call", "pose_call.png"), ("startled", "pose_startled.png"), ("fly1", "pose_fly1.png"), ("fly2", "pose_fly2.png")]
with open(f"{data}/spr/index.txt", "w") as out:
    for n, f in POSES:
        im = np.array(Image.open(f"{raw}/{f}").convert("RGBA")).astype(np.uint8)
        a = im[:, :, 3]; a[a < 14] = 0; im[:, :, 3] = a      # drop the faint haze around the bird
        m = a > 40; ys, xs = np.nonzero(m)
        y0, y1, x0, x1 = ys.min(), ys.max(), xs.min(), xs.max()
        if n.startswith("fly"):
            ax, ay = (x0 + x1) / 2, (y0 + y1) / 2
        else:
            lo = m[y1 - int((y1 - y0) * 0.04):y1 + 1]; fy, fx = np.nonzero(lo); ax, ay = fx.mean(), y1
        pad = 12
        X0, Y0 = max(0, x0 - pad), max(0, y0 - pad); X1, Y1 = min(im.shape[1], x1 + pad), min(im.shape[0], y1 + pad)
        crop = Image.fromarray(im[Y0:Y1, X0:X1])
        w, h = round(crop.width * S), round(crop.height * S)
        crop.resize((w, h), Image.LANCZOS).save(f"{data}/spr/{n}.png")
        out.write(f"{n} {w} {h} {(ax - X0) * S:.1f} {(ay - Y0) * S:.1f}\n")
for n in ["bg1", "bg2", "bg3", "bg4", "bg5", "title"]:
    Image.open(f"{raw}/{n}.png").convert("RGB").resize((2560, 1440), Image.LANCZOS).save(f"{data}/bg/{n}.jpg", quality=88, optimize=True)
