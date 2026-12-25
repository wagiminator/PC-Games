#!/usr/bin/env python3
"""CRANE DANCE: the small synthesized effects (wing flaps, chimes, menu sounds) -> data/sfx/*.ogg.
The crane calls themselves are recordings generated with ElevenLabs Music (see README)."""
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
# wing flaps: two strokes (leap, wings)
f = np.zeros(int(0.55 * SR)); a = swoosh(0.22, 300, 1400); f[:len(a)] += a; b = swoosh(0.24, 260, 1200, 0.8); f[int(0.24 * SR):int(0.24 * SR) + len(b)] += b
save("flap", lp(f, 6000), 0.7)
g = swoosh(0.32, 250, 900); save("flap1", lp(g, 5000), 0.6)
# bow: soft feather rustle
r = bp(rng.standard_normal(int(0.35 * SR)), 1500, 7000) * env(0.35, 0.04, 0.09) * (1 + 0.5 * np.sin(2 * np.pi * 23 * t(0.35)))
save("rustle", r, 0.45)
# hit chimes on a pentatonic scale (D major pentatonic), soft
PENTA = [587.33, 659.25, 739.99, 880.0, 987.77, 1174.66]
for i, fr in enumerate(PENTA):
    save(f"perfect{i}", reverb(mix(bell(fr, 1.2, 1, 0.7), 0.35 * bell(fr * 2, 0.6, 1, 0.3)), 0.5, 0.3), 0.55)
save("good", reverb(pluck(440, 0.6), 0.4, 0.2), 0.45)
# miss: a soft muted wooden knock
m = np.sin(2 * np.pi * 160 * t(0.18)) * np.exp(-t(0.18) * 30) + 0.4 * bp(rng.standard_normal(int(0.18 * SR)), 400, 1500) * np.exp(-t(0.18) * 60)
save("miss", m, 0.35)
# menu
save("move", pluck(880, 0.18), 0.35)
save("ok", reverb(np.concatenate([bell(659.25, 0.12, 1, 0.5)[:int(0.09 * SR)], bell(987.77, 0.9, 1, 0.5)]), 0.5, 0.3), 0.5)
save("back", reverb(np.concatenate([bell(880, 0.1, 1, 0.4)[:int(0.08 * SR)], bell(587.33, 0.7, 1, 0.4)]), 0.5, 0.25), 0.45)
save("tick", pluck(1318.5, 0.12), 0.3)
save("tock", pluck(659.25, 0.2), 0.4)
# harmony: a gentle rising arpeggio with shimmer
arp = np.zeros(int(2.4 * SR))
for i, fr in enumerate([587.33, 739.99, 880.0, 1174.66, 1479.98]):
    s = bell(fr, 1.6, 1 - i * 0.08, 0.6); o = int(i * 0.11 * SR); arp[o:o + len(s)] += s[:len(arp) - o]
save("harmony", reverb(arp, 0.8, 0.35), 0.6)
# star / feather awarded
st = np.zeros(int(1.6 * SR))
for i, fr in enumerate([1174.66, 1479.98, 1760.0]):
    s = bell(fr, 1.0, 0.9, 0.5); o = int(i * 0.07 * SR); st[o:o + len(s)] += s[:len(st) - o]
save("star", reverb(st, 0.6, 0.3), 0.5)
# echo turn change / fail
save("turn", reverb(mix(bell(739.99, 1.0, 1, 0.4), bell(1108.73, 1.0, 0.6, 0.3)), 0.6, 0.3), 0.45)
save("oops", reverb(np.concatenate([pluck(392, 0.16)[:int(0.14 * SR)], pluck(330, 0.4)]), 0.4, 0.2), 0.45)
print("ok")
