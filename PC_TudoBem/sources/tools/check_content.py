#!/usr/bin/env python3
"""Tudo bem?: is there a recording (normal and slow) for everything that can be said, and a meaning for every spoken word?
Do the English files agree with the German ones in everything that is Portuguese or a number?"""
import os, re
from content import *
D = HERE + '/../data/'
rec = {}
for l in open(D + 'voice/index.txt', encoding='utf-8'):
    who, text, *at = l.rstrip('\n').split('|'); rec[(who, text)] = at
need = voices() + [('wort_lucia', w) for p in pairs() for w in (p[1], p[3])] + [('vok', w[1]) for w in words()] + [('vok', w) for w in loose()]
bad = [n for n in need if n not in rec and not (n[0] == 'vok' and ('verb', n[1]) in rec)] + [w for w in {k[0] for k in rec} if not os.path.exists(D + f'voice/{w}.ogg')]
extra = [k for k in rec if k not in need and not k[0].startswith('wort') and k[0] != 'verb']
print(len(need), 'lines needed,', len(rec), 'recorded, missing:', bad or 'none', ' not used:', extra or 'none')
word = lambda w: ('vok', w) in rec or ('verb', w) in rec
forms = [(c[1], p, f) for c in table('verben.txt', 'verb') for t in c[3:6] for p, f in enumerate(t.split()) if c[0] != '2' or p == 1] + [(c[1], 9, f) for c in table('verben.txt', 'verb') for f in (c[1], c[6])]
gaps = table('verben.txt', 'gap')
print(len(forms), 'verb forms, without a recording:', [f for i, p, f in forms if not word(f) and not word('eu ' + f)] or 'none', ' sentences with a gap:', len(gaps), 'recorded:', sum((c[3], re.sub(r'[\[\]]', '', c[4])) in rec or ('verb', re.sub(r'[\[\]]', '', c[4])) in rec for c in gaps))
gl = {cells(l)[0].lower() for n, l in lines('glossar.txt')}
said = {t.lower() for who, s in voices() + [('', re.sub(r'[\[\]]', '', c[4])) for c in gaps] for t in tiles(s) if t} - {f for i, p, f in forms}
print('words without a meaning:', sorted(w for w in said if w not in gl) or 'none')

# which cells of a line are explanations; everything else has to be the same in data/text and data/text/en
WHOLE = 'call intro build choose ask yes no schritt hilde'.split()
CELLS = dict(station=[1, 4, 6], scene=[1, 4], say=[2], hear=[2], mumble=[2], wrong=[1], ware=[5], order=[4], danke=[2], falsch=[2], level=[0, 1], pair=[2, 4, 5], sticker=[1, 2],
             recipe=[2], zutat=[1], thing=[2], task=[2], animal=[2], clue=[3], verb=[2], gap=[5], verse=[4], plan=[2, 5])
def fixed(f, l):
    if f == 'glossar.txt': c = cells(l); return c[:1] + c[2:]
    if f == 'woerter.txt': return cells(l)[:2]
    k, _, r = l.partition(' ')
    if k in WHOLE: return [k]
    if k == 'tip': return [k, len(cells(r))]
    if k in ('ok', 'opt'): a, q, b = r.partition('||'); a = cells(a); return [k, a[0], a[1], a[3], a[4:] == ['='], cells(b)[0] if q else None]
    return [k] + [c for i, c in enumerate(cells(r)) if i not in CELLS.get(k, [])]
other = []
for f in sorted(os.listdir(DIR)):
    if not f.endswith('.txt'): continue
    a = list(lines(f)); b = list(lines('en/' + f))
    if len(a) != len(b): other.append((f, len(a), len(b)))
    other += [(f, n) for (n, x), (m, y) in zip(a, b) if fixed(f, x) != fixed(f, y)]
print('English files that differ:', other or 'none')
