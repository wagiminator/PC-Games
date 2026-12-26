#!/usr/bin/env python3
"""Tudo bem?: is there a recording (normal and slow) for everything that can be said, and a meaning for every spoken word?"""
import os, re
from content import *
D = HERE + '/../data/'
rec = {}
for l in open(D + 'voice/index.txt', encoding='utf-8'):
    who, text, *at = l.rstrip('\n').split('|'); rec[(who, text)] = at
need = voices() + [('wort_lucia', w) for p in pairs() for w in (p[1], p[3])] + [('vok', w[1]) for w in words()] + [('vok', w) for w in loose()]
bad = [n for n in need if n not in rec] + [w for w in {k[0] for k in rec} if not os.path.exists(D + f'voice/{w}.ogg')]
extra = [k for k in rec if k not in need and not k[0].startswith('wort')]
print(len(need), 'lines needed,', len(rec), 'recorded, missing:', bad or 'none', ' not used:', extra or 'none')
gl = {cells(l)[0].lower() for n, l in lines('glossar.txt')}
said = {t.lower() for who, s in voices() for t in tiles(s) if t}
print('words without a meaning:', sorted(w for w in said if w not in gl) or 'none')
