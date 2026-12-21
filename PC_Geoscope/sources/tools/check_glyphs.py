#!/usr/bin/env python3
"""GEOSCOPE: list characters of the source texts that no game font can draw. check_glyphs.py"""
import glob, re, sys
from fontTools.ttLib import TTFont
cmaps = {}
for f in glob.glob("data/fonts/*.ttf"):
    cmaps[f.split("/")[-1]] = set(TTFont(f).getBestCmap().keys())
text = "".join(open(f, encoding="utf-8").read() for f in glob.glob("src/*.cpp"))
lits = re.findall(r'"((?:[^"\\]|\\.)*)"', text)
chars = set("".join(lits))
sans = cmaps["Nunito-700.ttf"] | cmaps["DejaVuSans-Bold-symbols.ttf"]
disp = cmaps["CormorantGaramond-700.ttf"] | cmaps["DejaVuSans-Bold-symbols.ttf"]
handled = set("₀₁₂₃₄₅₆₇₈₉āĀēĒīĪōŌūŪʻ")  # drawn by Canvas::textRuns
bad = sorted(c for c in chars if c not in handled and ord(c) > 126 and (ord(c) not in sans or ord(c) not in disp))
for c in bad:
    where = [l for l in lits if c in l][:2]
    print(f"U+{ord(c):04X} {c!r} sans={'ok' if ord(c) in sans else 'MISSING'} display={'ok' if ord(c) in disp else 'MISSING'}  e.g. {where}")
