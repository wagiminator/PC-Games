#!/usr/bin/env python3
"""GEOSCOPE: the sound effects (synthesized) -> data/sfx/*.ogg. make_sfx.py [OUT_DIR]
Menus: soft marimba-like plucks. Lab: scratches, clinks, fizz. Volcano: rumbles, hiss, booms. Sea: sonar pings, winch, splash."""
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
    w = f"/tmp/geo_{name}.wav"; sf.write(w, y.astype(np.float32), SR)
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
save("star", reverb(bell(1318.5, 1.2, 1, 0.4), 0.6, 0.35), 0.4)
save("done", reverb(arp([523.25, 659.25, 783.99, 1046.5, 1318.5, 1567.98], 0.1, 2.0, 1.0, marimba), 0.9, 0.4), 0.6)
# lab
x = t(0.45)
save("scratch", bp(noise(0.45), 2200, 7000) * np.sin(np.pi * x / 0.45) ** 1.5 * (0.55 + 0.45 * np.abs(np.sin(x * 140))), 0.4)
save("slide", bp(noise(0.35), 500, 2500) * np.sin(np.pi * t(0.35) / 0.35), 0.3)
save("clink", reverb(bell(2637, 0.35, 1, 0.8), 0.3, 0.2), 0.35)
save("fizz", mix(*[at(bp(noise(0.03), 3000, 10000) * np.exp(-t(0.03) * 120), float(s), int(1.4 * SR)) for s in np.sort(rng.uniform(0, 1.3, 90))]) * np.exp(-t(1.4)[:int(1.4 * SR)] * 1.2), 0.4)
save("magnet", mix(lp(noise(0.05), 3000) * np.exp(-t(0.05) * 90), bell(1800, 0.15, 0.3, 0.5)), 0.4)
save("uv", (np.sin(2 * np.pi * 120 * t(0.6)) * 0.3 + bp(noise(0.6), 4000, 9000) * 0.2) * np.minimum(1, t(0.6) / 0.05) * np.minimum(1, (0.6 - t(0.6)) / 0.1), 0.25)
save("drop", mix(lp(noise(0.08), 1200) * np.exp(-t(0.08) * 50), at(bell(1400, 0.2, 0.3, 0.3), 0.005, int(0.25 * SR))), 0.4)
save("pick", bp(noise(0.08), 800, 4000) * np.exp(-t(0.08) * 40), 0.3)
save("page", paper(0.35, 900, 8000, True, 200), 0.35)
save("focus", (np.sin(2 * np.pi * (300 + 200 * t(0.25)) * t(0.25)) * 0.2 + bp(noise(0.25), 1500, 4000) * 0.15) * np.sin(np.pi * t(0.25) / 0.25), 0.2)
# volcano
save("quake", rumble(1.6, 20, 90, 1, lambda x: np.exp(-x * 2.2) * np.minimum(1, x / 0.03)), 0.7)
save("tremor", rumble(1.2, 30, 140), 0.35)
save("boom", reverb(mix(lp(noise(1.8), 160) * np.exp(-t(1.8) * 2.5) * np.minimum(1, t(1.8) / 0.01), lp(noise(0.4), 900) * np.exp(-t(0.4) * 9) * 0.6), 0.9, 0.35), 0.8)
save("hiss", bp(noise(0.9), 1500, 9000) * np.exp(-t(0.9) * 3) * np.minimum(1, t(0.9) / 0.02), 0.4)
save("dig", mix(lp(noise(0.25), 700) * np.exp(-t(0.25) * 14), crackle(0.25, 400, 0.6)), 0.4)
save("burn", mix(crackle(1.0, 900, 1.0), lp(noise(1.0), 400) * 0.5) * np.sin(np.pi * t(1.0) / 1.0), 0.45)
save("pump", (np.sign(np.sin(2 * np.pi * 9 * t(0.7))) * 0.4 + 1) * lp(noise(0.7), 600) * np.sin(np.pi * t(0.7) / 0.7), 0.35)
y = np.concatenate([np.sin(2 * np.pi * f * t(0.32)) * np.minimum(1, t(0.32) / 0.01) * np.minimum(1, (0.32 - t(0.32)) / 0.02) for f in [880, 660, 880, 660]])
save("alarm", y * 0.4 + 0.12 * np.sign(y), 0.4)
save("beep", np.sin(2 * np.pi * 1500 * t(0.09)) * np.minimum(1, (0.09 - t(0.09)) / 0.02), 0.25)
# sea
save("ping", reverb(np.sin(2 * np.pi * 1760 * t(0.9)) * np.exp(-t(0.9) * 5) * np.minimum(1, t(0.9) / 0.004), 0.9, 0.45), 0.35)
save("winch", (bp(noise(1.2), 300, 1200) * 0.5 + np.sin(2 * np.pi * (140 + 20 * np.sin(t(1.2) * 6)) * t(1.2)) * 0.4) * np.sin(np.pi * t(1.2) / 1.2) ** 0.5, 0.35)
save("splash", mix(lp(noise(0.5), 1400) * np.exp(-t(0.5) * 9), at(np.sin(2 * np.pi * 520 * t(0.2) * (1 + t(0.2) * 3)) * np.exp(-t(0.2) * 22) * 0.4, 0.01, int(0.5 * SR))), 0.45)
save("horn", reverb(mix(*[np.sin(2 * np.pi * f * t(1.4)) * np.minimum(1, t(1.4) / 0.08) * np.minimum(1, (1.4 - t(1.4)) / 0.2) for f in [146.83, 220.0, 293.66]]), 1.0, 0.3), 0.4)
