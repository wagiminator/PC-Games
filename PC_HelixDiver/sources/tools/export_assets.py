#!/usr/bin/env python3
"""Export the original browser game's graphics and sounds for the native version of HELIX DIVER.

Copies the pixel-art bitmaps (assets/spr, assets/bg) and loads the game in headless Chrome to save
  - every sprite that is drawn by code (no bitmap of its own), at texture resolution (2x logical),
  - the smoke puff and the two vignettes,
  - the synthesized sound effects that have no sample (rendered offline with the game's own synth),
and extracts the sampled effects and voices from js/sfx.js. The soundtrack is exported separately as note data
by tools/export_tunes.js (the native game plays it with its own copy of the SID synthesizer).

usage: export_assets.py <path to games/helix-diver> <output data folder>
"""
import base64, os, re, shutil, struct, sys
from playwright.sync_api import sync_playwright

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
for d in ("gen", "sfx", "spr", "bg"):
    os.makedirs(os.path.join(out, d), exist_ok=True)

# 1. bitmaps as they are
for d in ("spr", "bg"):
    for f in os.listdir(os.path.join(src, "assets", d)):
        if f.endswith(".png"):
            shutil.copy(os.path.join(src, "assets", d, f), os.path.join(out, d, f))

# 2. sampled effects and voices: base64 MP3 in js/sfx.js
data = open(os.path.join(src, "js/sfx.js"), encoding="utf-8").read()
n = 0
for key, b64 in re.findall(r'^\s*([A-Za-z0-9_]+):\s*"([A-Za-z0-9+/=]+)"', data, re.M):
    open(os.path.join(out, "sfx", key + ".mp3"), "wb").write(base64.b64decode(b64)); n += 1
print("samples:", n)

# effects that exist only as synthesizer code (the cell "squish" is rendered without and with "big")
SYNTH = ["ping", "dart", "formation", "menuMove", "menuOk", "menuBack", "bounce", "secret", "secretOff",
         "heartvalve", "veinvalve", "squish", "squishBig"]

JS_EXPORT = r"""
() => {
  const Gfx = XA.Gfx, res = { spr: {}, misc: {} };
  const url = (c) => c.toDataURL("image/png");
  for (const k in Gfx.spr) { const c = Gfx.spr[k]; if (!c.pix && k !== "ship") res.spr[k] = { w: c.w, h: c.h, png: url(c) }; }
  res.misc.smoke = { w: 64, h: 64, png: url(Gfx.smoke) };
  res.misc.vignette = { w: 640, h: 360, png: url(Gfx.vignette) };
  res.misc.vignetteRed = { w: 640, h: 360, png: url(Gfx.vignetteRed) };
  return res;
}
"""

JS_SYNTH = r"""
async (name) => {
  // run the game's own synthesizer in an offline context
  const SR = 48000, len = SR * 3;
  const off = new OfflineAudioContext(2, len, SR);
  Object.defineProperty(off, "state", { get: () => "running" });
  const A = XA.Audio;
  const realAC = window.AudioContext;
  window.AudioContext = function () { return off; };
  A.ctx = null; A.muted = false; A.lastSfx = {};
  A.setSfxLvl(8);
  A.init();
  window.AudioContext = realAC;
  // no samples: "pop" and "splat" then play only the squelch that is layered over a bursting cell
  // the effect's own GAP check would block the first call at time 0
  const key = name === "squish" ? "pop" : name === "squishBig" ? "splat" : name;
  A.buf = {}; A.lastSfx = { [key]: -10 };
  A.sfx(key);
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

def save_png(path, durl):
    open(path, "wb").write(base64.b64decode(durl.split(",", 1)[1]))

def wav(path, rate, pcm):
    hdr = b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 2, rate, rate * 4, 4, 16) + b"data" + struct.pack("<I", len(pcm))
    open(path, "wb").write(hdr + pcm)

with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required", "--allow-file-access-from-files"])
    pg = b.new_page()
    pg.route(re.compile(r"https://fonts\..*"), lambda r: r.abort())
    pg.on("pageerror", lambda e: print("page error:", e))
    pg.goto("file://" + os.path.join(src, "index.html"))
    pg.wait_for_function("window.XA && XA.Gfx && XA.Gfx.spr && XA.Gfx.spr.b_pulse && XA.Gfx.bg", timeout=60000)
    res = pg.evaluate(JS_EXPORT)
    with open(os.path.join(out, "gen", "index.txt"), "w") as f:
        for k, v in res["spr"].items():
            save_png(os.path.join(out, "gen", "spr_" + k + ".png"), v["png"]); f.write(f"spr {k} {v['w']} {v['h']}\n")
        for k, v in res["misc"].items():
            save_png(os.path.join(out, "gen", k + ".png"), v["png"]); f.write(f"misc {k} {v['w']} {v['h']}\n")
    print("drawn sprites:", len(res["spr"]))
    for name in SYNTH:
        r = pg.evaluate(JS_SYNTH, name)
        wav(os.path.join(out, "sfx", "synth_" + name + ".wav"), r["rate"], base64.b64decode(r["b64"]))
        print("synth", name, round(r["frames"] / r["rate"], 2), "s")
    b.close()
