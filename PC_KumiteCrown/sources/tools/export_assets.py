#!/usr/bin/env python3
"""Export the original browser game's graphics and sounds for the native version of KUMITE CROWN.

Copies the pixel-art bitmaps (img) and all music, effects and voices (snd, MP3) and converts the sprite data of
js/data.js (frames with anchors, hit points and boxes, stage sizes, effect frames, portraits) into a plain text file
data/gen/data.txt that the native program reads.

usage: export_assets.py <path to games/kumite-crown> <output data folder>
"""
import json, os, shutil, sys

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
for d in ("gen", "img", "snd"):
    os.makedirs(os.path.join(out, d), exist_ok=True)
for d in ("img", "snd"):
    for f in sorted(os.listdir(os.path.join(src, d))):
        if f.endswith(".png") or f.endswith(".mp3"):
            shutil.copy(os.path.join(src, d, f), os.path.join(out, d, f))

js = open(os.path.join(src, "js", "data.js"), encoding="utf-8").read()
data = json.loads(js[js.index("KC.DATA = ") + 10:].strip().rstrip(";"))
lines = []
for fid, frames in data["frames"].items():
    for name, f in frames.items():
        lines.append("frame %s %s %d %d %d %d %d %d %d %d %d %d %d %d" % (fid, name, f["x"], f["y"], f["w"], f["h"], f["ax"], f["ay"],
                     f["front"][0], f["front"][1], *f["box"]))
for n, s in data["stages"].items():
    lines.append("stage %s %d %d %d %d %d" % (n, s["farW"], s["midW"], s["midH"], s["floorW"], s["floorH"]))
for kind, frames in data["fx"].items():
    for f in frames:
        lines.append("fx %s %d %d %d %d" % (kind, f["x"], f["y"], f["w"], f["h"]))
for pid, kinds in data["portraits"].items():
    for kind, p in kinds.items():
        lines.append("portrait %s %s %d %d %d %d" % (pid, kind, p["x"], p["y"], p["w"], p["h"]))
open(os.path.join(out, "gen", "data.txt"), "w").write("\n".join(lines) + "\n")
print("frames, stages, effects, portraits:", len(lines), "lines")
