#!/usr/bin/env python3
"""PAPER CRANES: the sound effects (synthesized) -> data/sfx/*.ogg. make_sfx.py [OUT_DIR]
Paper: noise with fine crackle, shaped and filtered. Chimes and koto-like plucks on a pentatonic scale."""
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
    w = f"/tmp/pc_{name}.wav"; sf.write(w, y.astype(np.float32), SR)
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", w, "-ac", "1", "-c:a", "libvorbis", "-q:a", "4", f"{OUT}/{name}.ogg"], check=True)
os.makedirs(OUT, exist_ok=True)
PENTA = [293.66, 329.63, 392.0, 440.0, 523.25, 587.33, 659.25, 783.99, 880.0, 1046.5]  # D major pentatonic
def arp(notes, gap, d=1.6, amp=1.0, f=koto):
    n = int((gap * len(notes) + d) * SR)
    return sum(at(f(fr, d, amp), i * gap, n) for i, fr in enumerate(notes))
# menus
save("move", pluck(880, 0.18), 0.32)
save("ok", reverb(np.concatenate([koto(587.33, 0.12)[:int(0.09 * SR)], koto(880, 0.9)]), 0.5, 0.3), 0.5)
save("back", reverb(np.concatenate([koto(880, 0.1)[:int(0.08 * SR)], koto(587.33, 0.7)]), 0.5, 0.25), 0.45)
save("tick", pluck(1318.5, 0.12), 0.28)
save("bump", lp(noise(0.12), 300) * np.exp(-t(0.12) * 35), 0.35)
# paper
save("rustle", paper(0.5, 700, 8000, True, 420), 0.5)
save("grab", paper(0.18, 1200, 9000, False, 300), 0.35)
save("fold", mix(paper(0.42, 600, 7000, True, 300), at(lp(noise(0.05), 2500) * np.exp(-t(0.05) * 70), 0.36, int(0.5 * SR))), 0.55)
save("unfold", paper(0.38, 800, 8000, True, 240)[::-1].copy(), 0.45)
x = t(0.32)
save("crease", bp(noise(0.32), 2500, 9000) * np.sin(np.pi * x / 0.32) ** 2 * (0.6 + 0.4 * np.sin(x * 90)), 0.35)
save("slip", paper(0.3, 400, 3000, True, 120), 0.4)
# chimes
save("chime", reverb(koto(1046.5, 1.0, 0.8), 0.6, 0.3), 0.4)
save("star", reverb(bell(1318.5, 1.2, 1, 0.4), 0.6, 0.35), 0.4)
save("solved", reverb(arp([587.33, 659.25, 783.99, 880.0, 1174.66], 0.09, 1.6), 0.8, 0.35), 0.6)
save("crane", reverb(arp([440.0, 587.33, 783.99, 1174.66, 1567.98], 0.11, 2.0, 1.0, bell), 0.9, 0.4), 0.55)
save("step", reverb(arp([783.99, 1174.66], 0.07, 1.0), 0.5, 0.3), 0.35)
# wind
save("home", reverb(mix(*[at(bell(PENTA[i], 1.6, 0.7, 0.6), 0.05 * k, int(2.0 * SR)) for k, i in enumerate([6, 8, 9])]), 0.9, 0.45), 0.42)
save("splash", mix(lp(noise(0.5), 1400) * np.exp(-t(0.5) * 9), at(np.sin(2 * np.pi * 520 * t(0.2) * (1 + t(0.2) * 3)) * np.exp(-t(0.2) * 22) * 0.4, 0.01, int(0.5 * SR))), 0.45)
save("land", paper(0.14, 700, 6000, False, 200), 0.3)
save("snag", mix(paper(0.35, 300, 4000, False, 500), bp(noise(0.35), 150, 600) * np.exp(-t(0.35) * 9)), 0.4)
x = t(1.2); y = bp(noise(1.2), 200, 1400) * np.sin(np.pi * x / 1.2) ** 1.5
save("gust", y, 0.5)
save("lost", reverb(np.concatenate([koto(523.25, 0.12)[:int(0.1 * SR)], koto(392.0, 0.8, 0.8)]), 0.5, 0.25), 0.3)
save("launch", paper(0.3, 1500, 9000, True, 180), 0.3)
save("whistle", reverb(np.concatenate([np.zeros(10)] + [bell(f, 0.4, 0.6, 0.3)[:int(0.12 * SR)] for f in [783.99, 1046.5, 1318.5]]), 0.5, 0.3), 0.4)
# loops: blowing, the river, gentle wind
def loop(y, fade=0.3):
    n = int(fade * SR); a = y[:n] * np.linspace(0, 1, n); y = y[n:].copy(); y[-n:] = y[-n:] * np.linspace(1, 0, n) + a
    return y
save("amb_blow", loop(bp(noise(3.3), 250, 2600) * (0.8 + 0.2 * np.sin(t(3.3) * 9))), 0.5)
br = np.cumsum(rng.standard_normal(len(t(8.3)))); br = hp(br - np.mean(br), 60); br = br / np.abs(br).max()
save("amb_river", loop(mix(lp(br, 900) * 0.7, bp(noise(8.3), 1500, 6000) * 0.12 * (0.6 + 0.4 * np.sin(t(8.3) * 3.1)))), 0.5)
print("ok")
