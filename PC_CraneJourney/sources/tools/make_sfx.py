#!/usr/bin/env python3
"""CRANE JOURNEY: the small sound effects (synthesized) -> data/sfx/*.ogg.
The wind and nature sounds (amb_*) come from prepare_audio.py, the crane calls from CRANE DANCE."""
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
# flying: a lonely crane joins (a soft rising pair of bells), a bump (a dull thump and fluttering), the leader changes
# (a soft whoosh), rising warm air (an airy rising chime), tiredness (a low soft tone), landing (a long flutter)
def arp(notes, gap, d=1.6, amp=1.0, bright=0.5):
    n = int((gap * len(notes) + d) * SR)
    return sum(at(bell(f, d, amp, bright), i * gap, n) for i, f in enumerate(notes))
save("join", reverb(arp([783.99, 1174.66], 0.08, 1.2, 0.8, 0.5), 0.6, 0.3), 0.4)
def flutter(d, rate=11, amp=1.0):
    x = t(d); n = bp(noise(d), 300, 3000)
    return amp * n * (0.5 + 0.5 * np.sin(2 * np.pi * rate * x)) ** 2 * np.sin(np.pi * np.clip(x / d, 0, 1))
N = int(0.9 * SR)
save("bump", reverb(at(lp(noise(0.25), 220, 3) * np.exp(-t(0.25) * 18) * 2.5, 0, N) + at(flutter(0.6, 14, 0.6), 0.05, N), 0.4, 0.15), 0.6)
save("swap", swoosh(0.6, 300, 1200, 0.6), 0.3)
x = t(1.6)
rise = np.sin(2 * np.pi * np.cumsum(np.geomspace(500, 900, len(x))) / SR) * env(1.6, 0.3, 0.5) * 0.4
save("thermal", reverb(mix(rise, swoosh(1.6, 200, 900, 0.5), at(bell(1318.5, 1.2, 0.5, 0.6), 0.6, len(x))), 0.8, 0.35), 0.35)
save("tired", reverb(mix(np.sin(2 * np.pi * 220 * t(0.7)) * env(0.7, 0.05, 0.3), 0.6 * np.sin(2 * np.pi * 196 * t(0.7)) * env(0.7, 0.2, 0.3)), 0.6, 0.3), 0.3)
save("land", reverb(mix(flutter(1.4, 9, 0.8), at(lp(noise(0.3), 400, 2) * np.exp(-t(0.3) * 10), 1.1, int(1.4 * SR))), 0.5, 0.2), 0.5)
save("flap", flutter(0.35, 6, 0.8), 0.4)
# a soft roll of thunder far away (rain clouds)
x = t(3.5)
save("thunder", reverb(lp(noise(3.5), 180, 4) * (np.minimum(1, x / 0.4) * np.exp(-x / 1.2)) * (1 + 0.6 * np.sin(2 * np.pi * 1.3 * x)), 1.2, 0.3), 0.5)
