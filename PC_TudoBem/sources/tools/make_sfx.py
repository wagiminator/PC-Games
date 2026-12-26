#!/usr/bin/env python3
"""TUDO BEM?: the sound effects (synthesized) -> data/sfx/*.ogg. make_sfx.py [OUT_DIR]
Soft marimba and bell notes, paper, wood and cups."""
import numpy as np, scipy.signal as sg, soundfile as sf, subprocess, os, sys
SR = 44100
OUT = sys.argv[1] if len(sys.argv) > 1 else "data/sfx"
rng = np.random.default_rng(11)
def t(d): return np.arange(int(d * SR)) / SR
def bp(y, lo, hi, o=2): return sg.sosfilt(sg.butter(o, [lo / (SR / 2), hi / (SR / 2)], 'band', output='sos'), y)
def lp(y, f, o=2): return sg.sosfilt(sg.butter(o, f / (SR / 2), 'low', output='sos'), y)
def hp(y, f, o=2): return sg.sosfilt(sg.butter(o, f / (SR / 2), 'high', output='sos'), y)
def bell(f, d, amp=1.0, bright=1.0):
    x = t(d); y = np.zeros_like(x)
    for m, g, dec in [(1, 1, 1), (2.76, 0.45 * bright, 0.55), (5.40, 0.22 * bright, 0.35), (8.93, 0.1 * bright, 0.2)]:
        y += g * np.sin(2 * np.pi * f * m * x) * np.exp(-x / (d * 0.35 * dec))
    return amp * y * np.minimum(1, x / 0.002)
def koto(f, d, amp=1.0):
    # a plucked string with a slightly bent attack
    x = t(d); y = np.zeros_like(x)
    bend = 1 + 0.012 * np.exp(-x * 30)
    for h in range(1, 8): y += (0.55 ** (h - 1)) * np.sin(2 * np.pi * f * h * x * bend) * np.exp(-x * (2.2 + h * 1.8))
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
def noise(d): return rng.standard_normal(len(t(d)))
def at(y, sec, n):
    o = np.zeros(n); i = int(sec * SR); o[i:i + len(y)] += y[:max(0, n - i)]; return o
def mix(*ys):
    n = max(len(y) for y in ys); o = np.zeros(n)
    for y in ys: o[:len(y)] += y
    return o
def crackle(d, rate, amp=1.0):
    # tiny clicks of paper fibres
    n = len(t(d)); o = np.zeros(n)
    k = int(rate * d)
    for i in rng.integers(0, n - 200, k):
        L = int(rng.integers(20, 160)); o[i:i + L] += rng.standard_normal(L) * np.exp(-np.arange(L) / (L / 4)) * rng.uniform(0.3, 1)
    return amp * hp(o, 1800)
def paper(d, lo=900, hi=9000, swell=True, rate=260, amp=1.0):
    x = t(d)
    e = np.sin(np.pi * np.clip(x / d, 0, 1)) ** 0.8 if swell else np.exp(-x / (d / 3))
    y = bp(noise(d), lo, hi) * 0.6 + crackle(d, rate)
    return amp * y * e
def save(name, y, gain=0.85):
    y = np.asarray(y, dtype=np.float64); y = y / (np.abs(y).max() + 1e-9) * gain
    w = f"/tmp/tb_{name}.wav"; sf.write(w, y.astype(np.float32), SR)
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", w, "-ac", "1", "-c:a", "libvorbis", "-q:a", "4", f"{OUT}/{name}.ogg"], check=True)
os.makedirs(OUT, exist_ok=True)
PENTA = [293.66, 329.63, 392.0, 440.0, 523.25, 587.33, 659.25, 783.99, 880.0, 1046.5]  # D major pentatonic
def arp(notes, gap, d=1.6, amp=1.0, f=koto):
    n = int((gap * len(notes) + d) * SR)
    return sum(at(f(fr, d, amp), i * gap, n) for i, fr in enumerate(notes))
def marimba(f, d, amp=1.0):
    x = t(d); y = np.sin(2 * np.pi * f * x) * np.exp(-x * 9) + 0.35 * np.sin(2 * np.pi * f * 3.93 * x) * np.exp(-x * 30)
    return amp * y * np.minimum(1, x / 0.002)
def rumble(d, lo=25, hi=110, amp=1.0, shape=None):
    x = t(d); e = shape(x) if shape else np.sin(np.pi * np.clip(x / d, 0, 1)) ** 0.7
    return amp * lp(bp(noise(d), lo, hi, 2), hi * 1.5) * e
# menus
save("move", marimba(880, 0.2), 0.3)
save("ok", reverb(np.concatenate([marimba(587.33, 0.1)[:int(0.08 * SR)], marimba(880, 0.7)]), 0.4, 0.25), 0.5)
save("back", reverb(np.concatenate([marimba(880, 0.1)[:int(0.08 * SR)], marimba(587.33, 0.6)]), 0.4, 0.2), 0.45)
save("tap", marimba(1174.66, 0.15), 0.28)
save("bump", lp(noise(0.12), 300) * np.exp(-t(0.12) * 35), 0.35)
# results
save("right", reverb(arp([659.25, 880.0, 1318.5], 0.07, 1.0, 1.0, marimba), 0.6, 0.3), 0.5)
save("wrong", reverb(mix(marimba(311.13, 0.5), at(marimba(293.66, 0.6), 0.12, int(0.75 * SR))), 0.4, 0.2), 0.45)
save("found", reverb(arp([587.33, 739.99, 880.0, 1174.66, 1479.98], 0.08, 1.8, 1.0, bell), 0.9, 0.4), 0.55)
# things
save("slide", bp(noise(0.35), 500, 2500) * np.sin(np.pi * t(0.35) / 0.35), 0.3)
save("drop", mix(lp(noise(0.08), 1200) * np.exp(-t(0.08) * 50), at(bell(1400, 0.2, 0.3, 0.3), 0.005, int(0.25 * SR))), 0.4)
save("page", paper(0.35, 900, 8000, True, 200), 0.35)
# the four drums of the verb game, low to high
def drum(f, d, bend=0.5, skin=0.25, amp=1.0):
    x = t(d); fr = f * (1 + bend * np.exp(-x * 26)); y = np.sin(2 * np.pi * np.cumsum(fr) / SR) * np.exp(-x * (3.2 / d))
    y += 0.4 * np.sin(2 * np.pi * np.cumsum(fr * 1.59) / SR) * np.exp(-x * (7 / d))
    return amp * mix(y, skin * bp(noise(0.05), 300, 5000) * np.exp(-t(0.05) * 90))
for i, (f, d, b) in enumerate([(62, 0.75, 0.6), (98, 0.5, 0.5), (165, 0.32, 0.4), (330, 0.16, 0.25)]):
    save(f"drum{i}", reverb(drum(f, d, b, 0.25 + i * 0.12), 0.35, 0.15), 0.8)
