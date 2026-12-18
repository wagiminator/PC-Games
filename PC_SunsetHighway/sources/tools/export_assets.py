#!/usr/bin/env python3
"""Export the original browser game's graphics and sounds for the native version of SUNSET HIGHWAY.

Copies the pixel-art bitmaps (assets/spr, assets/bg) and the sampled radio stations (assets/music),
extracts the sampled engine, effects and voices from js/sfx.js and loads the game in headless Chrome to
  - render the effects that exist only as synthesizer code (offline, with the game's own synth),
  - measure the static curve of the game's compressor (threshold -12 dB, ratio 4, default knee),
    which the native mixer reproduces.

usage: export_assets.py <path to games/sunset-highway> <output data folder>
"""
import base64, os, re, shutil, struct, sys
from playwright.sync_api import sync_playwright

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
for d in ("gen", "sfx", "spr", "bg", "music"):
    os.makedirs(os.path.join(out, d), exist_ok=True)

# 1. bitmaps and music as they are
for d in ("spr", "bg", "music"):
    for f in os.listdir(os.path.join(src, "assets", d)):
        if f.endswith(".png") or f.endswith(".mp3"):
            shutil.copy(os.path.join(src, "assets", d, f), os.path.join(out, d, f))

# 2. sampled engine, effects and voices: base64 MP3 in js/sfx.js
data = open(os.path.join(src, "js/sfx.js"), encoding="utf-8").read()
n = 0
for key, b64 in re.findall(r'^\s*([A-Za-z0-9_]+):\s*"([A-Za-z0-9+/=]+)"', data, re.M):
    open(os.path.join(out, "sfx", key + ".mp3"), "wb").write(base64.b64decode(b64)); n += 1
print("samples:", n)

# effects that exist only as synthesizer code (no entry in the sample map of js/audio.js)
SYNTH = ["beep", "beepHi", "tick", "whee", "menuMove", "menuOk", "menuBack", "secret", "secretOff"]

JS_SYNTH = r"""
async (name) => {
  const SR = 48000, len = SR * 3;
  const off = new OfflineAudioContext(2, len, SR);
  Object.defineProperty(off, "state", { get: () => "running" });
  const A = XA.Audio;
  const realAC = window.AudioContext;
  window.AudioContext = function () { return off; };
  A.ctx = null; A.muted = false; A.lastSfx = {}; A.sfxVol = 1;
  A.init();
  window.AudioContext = realAC;
  A.buf = {}; A.lastSfx = { [name]: -10 };
  A.sfx(name);
  const buf = await off.startRendering();
  const L = buf.getChannelData(0), R = buf.getChannelData(1);
  let end = len - 1; while (end > 0 && Math.abs(L[end]) < 1e-4 && Math.abs(R[end]) < 1e-4) end--;
  end = Math.min(len, end + Math.floor(SR * 0.02));
  const pcm = new Int16Array(end * 2);
  for (let i = 0; i < end; i++) { pcm[i * 2] = Math.max(-1, Math.min(1, L[i])) * 32767; pcm[i * 2 + 1] = Math.max(-1, Math.min(1, R[i])) * 32767; }
  let s = ""; const u = new Uint8Array(pcm.buffer); for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000));
  return { rate: SR, frames: end, b64: btoa(s) };
}
"""

# steady output level of the game's compressor for a constant input level (dB in -> gain in dB)
JS_CURVE = r"""
async () => {
  const out = [];
  for (let db = -60; db <= 24; db += 3) {
    const SR = 48000, off = new OfflineAudioContext(1, SR * 2, SR);
    const c = off.createDynamicsCompressor();
    c.threshold.value = -12; c.ratio.value = 4; c.attack.value = 0.004; c.release.value = 0.2;
    const s = off.createConstantSource(); s.offset.value = Math.pow(10, db / 20);
    s.connect(c); c.connect(off.destination); s.start();
    const b = await off.startRendering(), d = b.getChannelData(0);
    out.push([db, 20 * Math.log10(Math.abs(d[d.length - 10]) / Math.pow(10, db / 20))]);
  }
  return out;
}
"""

def wav(path, rate, pcm):
    hdr = b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 2, rate, rate * 4, 4, 16) + b"data" + struct.pack("<I", len(pcm))
    open(path, "wb").write(hdr + pcm)

with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required", "--allow-file-access-from-files"])
    pg = b.new_page()
    pg.route(re.compile(r"https://fonts\..*"), lambda r: r.abort())
    pg.on("pageerror", lambda e: print("page error:", e))
    pg.goto("file://" + os.path.join(src, "index.html"))
    pg.wait_for_function("window.XA && XA.Gfx && XA.Gfx.bg", timeout=60000)
    for name in SYNTH:
        r = pg.evaluate(JS_SYNTH, name)
        wav(os.path.join(out, "sfx", "synth_" + name + ".wav"), r["rate"], base64.b64decode(r["b64"]))
        print("synth", name, round(r["frames"] / r["rate"], 2), "s")
    curve = pg.evaluate(JS_CURVE)
    print("compressor:", ", ".join("{%d, %.2ff}" % (a, g) for a, g in curve))
    with open(os.path.join(out, "gen", "index.txt"), "w") as f:
        f.write("sunset highway data\n")
    b.close()
