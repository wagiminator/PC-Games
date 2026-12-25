#!/usr/bin/env python3
"""NEST DUEL: all sound effects (synthesized) -> data/sfx/*.ogg.
The stork clatter, the rain and the chimes are made here too."""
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
# the pieces: a soft wooden tick to move, a little twig crack to turn, a rustle to hold, a thud on straw to land
save("shift", mix(bp(rng.standard_normal(len(t(0.04))), 1800, 5000) * np.exp(-t(0.04) * 120), 0.6 * np.sin(2 * np.pi * 1200 * t(0.04)) * np.exp(-t(0.04) * 90)), 0.22)
crack = bp(rng.standard_normal(len(t(0.07))), 2500, 9000) * np.exp(-t(0.07) * 70)
tail = 0.7 * bp(rng.standard_normal(int(0.058 * SR)), 1500, 6000) * np.exp(-t(0.058) * 90)
crack[int(0.012 * SR):int(0.012 * SR) + len(tail)] += tail[:len(crack) - int(0.012 * SR)]
save("turn", crack, 0.3)
save("hold", bp(rng.standard_normal(len(t(0.25))), 1200, 6500) * env(0.25, 0.03, 0.07), 0.35)
thud = mix(np.sin(2 * np.pi * 95 * t(0.22)) * np.exp(-t(0.22) * 22), 0.5 * bp(rng.standard_normal(len(t(0.22))), 300, 2500) * np.exp(-t(0.22) * 35))
save("land", thud, 0.5)
save("drop", mix(1.3 * thud, 0.5 * bp(rng.standard_normal(len(t(0.12))), 2000, 7000) * np.exp(-t(0.12) * 40)), 0.62)
# woven rows: a soft swoosh and chimes, more for more rows
PENTA = [587.33, 659.25, 739.99, 880.0, 987.77, 1174.66, 1318.5, 1479.98]
for n in range(1, 5):
    y = 0.5 * swoosh(0.35, 500, 3000)
    for i in range(n + 1):
        s = bell(PENTA[i * 2 % 8] * (1 if i < 4 else 2), 1.0, 0.9 - i * 0.08, 0.6); o = int(i * 0.07 * SR)
        z = np.zeros(o + len(s)); z[o:] = s; y = mix(y, z)
    save(f"weave{n}", reverb(y, 0.6, 0.3), 0.5 + n * 0.06)
spot = np.zeros(int(2.2 * SR))
for i, fr in enumerate([587.33, 739.99, 880.0, 1174.66, 1479.98, 1760.0, 2349.3]):
    s = bell(fr, 1.4, 1 - i * 0.07, 0.6); o = int(i * 0.08 * SR); spot[o:o + len(s)] += s[:len(spot) - o]
save("spotless", reverb(spot, 0.8, 0.35), 0.6)
save("level", reverb(mix(bell(880, 1.2, 1, 0.5), bell(1318.5, 1.2, 0.6, 0.4)), 0.6, 0.3), 0.5)
# rain: sent away (a gust), falling (patter on leaves), arriving (a muddy splash); a storm for four rows
save("gust", lp(swoosh(0.9, 200, 1400), 3000), 0.5)
d = 2.0; x = t(d); patter = np.zeros_like(x)
for i in range(420):
    p0 = int(rng.uniform(0, d - 0.02) * SR); L = int(0.012 * SR)
    patter[p0:p0 + L] += rng.uniform(0.3, 1) * bp(rng.standard_normal(L), 2500, 9000) * np.exp(-np.arange(L) / SR * 400)
hiss = bp(rng.standard_normal(len(x)), 1500, 8000) * 0.25
r = (patter + hiss) * np.minimum(1, x / 0.3) * np.minimum(1, (d - x) / 0.6)
save("rain", r, 0.5)
splash = mix(lp(rng.standard_normal(len(t(0.35))), 1800) * env(0.35, 0.01, 0.08), 0.6 * np.sin(2 * np.pi * 70 * t(0.35)) * np.exp(-t(0.35) * 14))
save("splash", splash, 0.55)
thunder = lp(rng.standard_normal(len(t(2.4))), 180, 4) * np.minimum(1, t(2.4) / 0.05) * (np.exp(-t(2.4) * 1.6) + 0.4 * np.exp(-((t(2.4) - 0.5) ** 2) * 20))
save("thunder", thunder, 0.7)
# the stork clatters its bill: quick wooden knocks with a hollow ring, faster in the middle of the bout
def clatter(d, rate0=9, rate1=17):
    x = t(d); y = np.zeros(len(x)); tt = 0.0
    while tt < d - 0.02:
        k = tt / d; rate = rate0 + (rate1 - rate0) * np.sin(np.pi * k)
        L = int(0.018 * SR); o = int(tt * SR)
        knock = bp(rng.standard_normal(L), 900, 4200) * np.exp(-np.arange(L) / SR * 260)
        knock += 0.8 * np.sin(2 * np.pi * rng.uniform(1300, 1600) * np.arange(L) / SR) * np.exp(-np.arange(L) / SR * 200)
        y[o:o + L] += knock[:len(y) - o] * (0.6 + 0.4 * np.sin(np.pi * k)) * rng.uniform(0.8, 1.1)
        tt += 1 / rate * rng.uniform(0.85, 1.15)
    return reverb(y, 0.35, 0.18)
save("clatter", clatter(1.4), 0.6)
save("clatter2", clatter(2.4, 8, 19), 0.6)
# end of a round: a little fanfare for the winner, a soft fall for the end of a solo nest
win = np.zeros(int(2.0 * SR))
for i, (fr, at) in enumerate([(587.33, 0), (739.99, 0.14), (880, 0.28), (1174.66, 0.46)]):
    s = mix(pluck(fr, 1.2), 0.5 * bell(fr * 2, 1.2, 0.8, 0.4)); o = int(at * SR); win[o:o + len(s)] += s[:len(win) - o]
save("win", reverb(win, 0.7, 0.3), 0.6)
lose = np.zeros(int(1.8 * SR))
for i, (fr, at) in enumerate([(659.25, 0), (587.33, 0.2), (493.88, 0.4), (440, 0.65)]):
    s = pluck(fr, 1.0); o = int(at * SR); lose[o:o + len(s)] += s[:len(lose) - o]
save("over", reverb(lose, 0.6, 0.3), 0.5)
print("ok")
