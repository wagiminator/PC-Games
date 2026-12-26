#!/usr/bin/env python3
"""Tudo bem?: list characters of the texts and of the source that a game font cannot draw. Run from the sources folder."""
import glob, re
from fontTools.ttLib import TTFont
cm = {f.split("/")[-1]: set(TTFont(f).getBestCmap()) for f in glob.glob("data/fonts/*.ttf")}
text = "".join("".join(re.findall(r'"((?:[^"\\]|\\.)*)"', open(f, encoding="utf-8").read())) for f in glob.glob("src/*.cpp"))
text += "".join(open(f, encoding="utf-8").read() for f in glob.glob("data/text/**/*.txt", recursive=True))
sym = set().union(*(v for k, v in cm.items() if "symbols" in k))
for name, c in sorted(cm.items()):
    if "symbols" not in name: print(name, "missing:", " ".join(sorted(x for x in set(text) if ord(x) > 126 and ord(x) not in c | sym)) or "nothing")
