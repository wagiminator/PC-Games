#!/usr/bin/env python3
"""MOOR MEADOW: the small sound effects (synthesized) -> data/sfx/*.ogg.
The nature sounds (amb_*) come from prepare_audio.py, the crane calls from CRANE DANCE."""
import numpy as np, scipy.signal as sg, soundfile as sf, subprocess, os, sys
SR = 44100
OUT = sys.argv[1] if len(sys.argv) > 1 else "data/sfx"
rng = np.random.default_rng(7)
def t(d): return np.arange(int(d * SR)) / SR
def env(d, a=0.005, r=None):
    x = t(d); e = np.minimum(1, x / a)
    return e * np.exp(-x / (r or d / 4))
def bp(y, lo, hi, o=2): return sg.sosfilt(sg.butter(o, [lo / (SR / 2), hi / (SR / 2)], 'band', output='sos'), y)
def lp(y, f, o=2): return sg.sosfilt(sg.butter(o, f / (SR / 2), 'low', output='sos'), y)
def bell(f, d, amp=1.0, bright=1.0):
    x = t(d); y = np.zeros_like(x)
    for k, (m, g, dec) in enumerate([(1, 1, 1), (2.76, 0.45 * bright, 0.55), (5.40, 0.22 * bright, 0.35), (8.93, 0.1 * bright, 0.2)]):
        y += g * np.sin(2 * np.pi * f * m * x) * np.exp(-x / (d * 0.35 * dec))
    return amp * y * np.minimum(1, x / 0.002)
def pluck(f, d, amp=1.0):
    x = t(d); y = np.zeros_like(x)
    for h in range(1, 7): y += (0.6 ** (h - 1)) * np.sin(2 * np.pi * f * h * x) * np.exp(-x * (3 + h * 2.5))
    return amp * y * np.minimum(1, x / 0.003)
def reverb(y, size=0.6, mix=0.25):
    n = int(SR * size * 2.2); ir = rng.standard_normal(n) * np.exp(-np.arange(n) / (SR * size * 0.45))
    ir = lp(ir, 5000); w = sg.fftconvolve(y, ir)[:len(y) + n]; w /= np.abs(w).max() + 1e-9
    d = np.zeros(len(w)); d[:len(y)] = y
    return d * (1 - mix) + w * mix * np.abs(y).max()
def swoosh(d, f0, f1, amp=1.0):
    # a wing beat: noise through a band that sweeps, with a soft swell
    x = t(d); n = rng.standard_normal(len(x))
    out = np.zeros_like(x); seg = 256
    fc = np.geomspace(f0, f1, len(x) // seg + 1)
    for i in range(0, len(x), seg):
        c = fc[i // seg]; out[i:i + seg] = bp(n[max(0, i - 2048):i + seg], c * 0.6, min(c * 1.7, 18000))[-len(n[i:i + seg]):]
    e = np.sin(np.pi * np.clip(x / d, 0, 1)) ** 1.5
    return amp * out * e
def mix(*ys):
    n = max(len(y) for y in ys); o = np.zeros(n)
    for y in ys: o[:len(y)] += y
    return o
def save(name, y, gain=0.85):
    y = np.asarray(y, dtype=np.float64); y = y / (np.abs(y).max() + 1e-9) * gain
    w = f"/tmp/{name}.wav"; sf.write(w, y.astype(np.float32), SR)
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", w, "-ac", "1", "-c:a", "libvorbis", "-q:a", "4", f"{OUT}/{name}.ogg"], check=True)
os.makedirs(OUT, exist_ok=True)
# menus (as in CRANE DANCE)
save("move", pluck(880, 0.18), 0.35)
save("ok", reverb(np.concatenate([bell(659.25, 0.12, 1, 0.5)[:int(0.09 * SR)], bell(987.77, 0.9, 1, 0.5)]), 0.5, 0.3), 0.5)
save("back", reverb(np.concatenate([bell(880, 0.1, 1, 0.4)[:int(0.08 * SR)], bell(587.33, 0.7, 1, 0.4)]), 0.5, 0.25), 0.45)
save("tick", pluck(1318.5, 0.12), 0.3)
save("go", reverb(mix(bell(783.99, 1.0, 1, 0.5), bell(1174.66, 1.0, 0.7, 0.4)), 0.6, 0.3), 0.55)
def noise(d): return rng.standard_normal(len(t(d)))
def at(y, sec, n):
    o = np.zeros(n); i = int(sec * SR); o[i:i + len(y)] += y[:max(0, n - i)]; return o
# tools
def knock(f, d=0.16, amp=1.0):
    # a wooden board: a short resonant body plus a click
    x = t(d)
    body = sum(g * np.sin(2 * np.pi * f * m * x) * np.exp(-x * k) for m, g, k in ((1, 1, 30), (2.3, 0.5, 45), (3.9, 0.3, 70)))
    return amp * (body + 0.6 * bp(noise(d), 1500, 6000) * np.exp(-x * 160))
def slosh(d, amp=1.0):
    x = t(d); n = noise(d)
    y = bp(n, 300, 1800) * (np.sin(np.pi * np.clip(x / d, 0, 1)) ** 2) * (0.6 + 0.4 * np.sin(2 * np.pi * 7 * x))
    return amp * y
N = int(0.9 * SR)
save("dam", reverb(at(knock(180), 0, N) + at(knock(150), 0.17, N) + at(knock(205, 0.2), 0.34, N) + at(slosh(0.5, 0.5), 0.3, N), 0.4, 0.2), 0.7)
def chop(f=320):
    d = 0.18; x = t(d)
    return mix(np.sin(2 * np.pi * f * x) * np.exp(-x * 40) * 0.8, bp(noise(d), 900, 5000) * np.exp(-x * 55))
def rustle(d, amp=1.0):
    x = t(d); n = bp(noise(d), 2000, 9000)
    gr = (rng.random(len(x)) < 0.004).astype(float); gr = np.convolve(gr, np.exp(-np.arange(400) / 60), 'same')
    return amp * n * (0.3 + gr) * np.sin(np.pi * np.clip(x / d, 0, 1))
N = int(1.1 * SR)
save("chop", reverb(at(chop(), 0, N) + at(chop(300), 0.24, N) + at(rustle(0.6, 0.6), 0.42, N), 0.5, 0.18), 0.7)
def squelch(d=0.35, f0=500, f1=180):
    x = t(d); f = np.geomspace(f0, f1, len(x)); ph = 2 * np.pi * np.cumsum(f) / SR
    tone = np.sin(ph) * (0.5 + 0.5 * np.sin(2 * np.pi * 23 * x)) * np.exp(-x * 9)
    wet = bp(noise(d), 600, 3500) * np.exp(-x * 14) * (rng.random(len(x)) < 0.3)
    return mix(0.6 * tone, 0.5 * wet) * np.minimum(1, x / 0.01)
save("gather", mix(squelch(), at(squelch(0.25, 700, 260), 0.16, int(0.45 * SR)) * 0.7), 0.55)
save("plant", mix(squelch(0.25, 320, 150) * 0.8, 0.6 * lp(noise(0.2), 900) * np.exp(-t(0.2) * 20)), 0.5)
save("deny", mix(np.sin(2 * np.pi * 180 * t(0.22)) * env(0.22, 0.01, 0.06), 0.5 * np.sin(2 * np.pi * 150 * t(0.22)) * env(0.22, 0.01, 0.08)), 0.3)
save("tool", pluck(660, 0.14), 0.3)
# the rangers' wood arrives in spring: a few knocks of boards being stacked
N = int(1.3 * SR)
save("wood", reverb(sum(at(knock(f, 0.15, 0.8), s, N) for f, s in ((210, 0), (190, 0.22), (230, 0.41), (200, 0.6), (220, 0.78))), 0.5, 0.2), 0.6)
# news: a new animal (a soft rising arpeggio), a goal (bells), the new season (wind chimes), the end (bells and harp)
def arp(notes, gap, d=1.6, amp=1.0, bright=0.5):
    n = int((gap * len(notes) + d) * SR)
    return sum(at(bell(f, d, amp, bright), i * gap, n) for i, f in enumerate(notes))
save("species", reverb(arp([523.25, 659.25, 783.99, 1046.5], 0.11), 0.8, 0.35), 0.55)
save("goal", reverb(mix(arp([392, 493.88, 587.33, 783.99], 0.09, 2.2, 1, 0.6), arp([783.99, 987.77], 0.45, 2.0, 0.6, 0.4)), 0.9, 0.35), 0.6)
save("season", reverb(sum(at(bell(f, 2.4, 0.6, 0.9), s, int(3.6 * SR)) for f, s in ((1567.98, 0), (2093, 0.23), (1760, 0.5), (2349.3, 0.74), (1975.5, 1.05))), 1.0, 0.4), 0.4)
save("finish", reverb(arp([392, 493.88, 587.33, 739.99, 783.99, 987.77, 1174.66], 0.13, 2.6, 1, 0.5), 1.1, 0.4), 0.6)
# animals: a moor frog's soft "wog wog" (in nature it sounds like a bottle under water), a splash
def wog(d=0.13, f=520):
    x = t(d)
    return np.sin(2 * np.pi * f * x + 2.5 * np.sin(2 * np.pi * 37 * x)) * np.sin(np.pi * x / d) ** 2 * (0.6 + 0.4 * np.sin(2 * np.pi * 70 * x))
N = int(0.75 * SR)
save("frog", reverb(at(wog(), 0, N) + at(wog(0.12, 540), 0.17, N) + at(wog(0.12, 510), 0.33, N) + at(wog(0.14, 530), 0.5, N), 0.4, 0.2), 0.4)
save("splash", mix(bp(noise(0.35), 600, 5000) * env(0.35, 0.004, 0.07), 0.4 * np.sin(2 * np.pi * np.geomspace(900, 300, len(t(0.12))).cumsum() / SR) * np.exp(-t(0.12) * 30)), 0.4)
# the rain on the hood: a soft roll of thunder far away (heavy rain)
x = t(3.5)
save("thunder", reverb(lp(noise(3.5), 180, 4) * (np.minimum(1, x / 0.4) * np.exp(-x / 1.2)) * (1 + 0.6 * np.sin(2 * np.pi * 1.3 * x)), 1.2, 0.3), 0.5)
