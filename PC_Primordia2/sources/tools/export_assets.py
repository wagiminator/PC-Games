#!/usr/bin/env python3
"""Export the original browser game's graphics and sounds for the native version.

Loads the game in headless Chrome and saves
  - every sprite that is drawn by code (no bitmap of its own), at texture resolution,
  - the baked parallax layers (desaturated and darkened as in Gfx.init), wall textures, smoke and vignette,
  - the synthesized sound effects that have no sample (rendered offline with the game's own synth),
and extracts the sampled effects and voices from js/sfx.js.

usage: export_assets.py <path to games/primordia-2> <output folder>
"""
import base64, json, os, re, sys
from playwright.sync_api import sync_playwright

src, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
for d in ("gen", "sfx"):
    os.makedirs(os.path.join(out, d), exist_ok=True)

# 1. sampled effects and voices: base64 MP3 in js/sfx.js
data = open(os.path.join(src, "js/sfx.js"), encoding="utf-8").read()
n = 0
for key, b64 in re.findall(r'^\s*([A-Za-z0-9_]+):\s*"([A-Za-z0-9+/=]+)"', data, re.M):
    open(os.path.join(out, "sfx", key + ".mp3"), "wb").write(base64.b64decode(b64)); n += 1
print("samples:", n)

SYNTH = ["menuMove", "menuOk", "menuBack", "ping", "bomb", "secret", "secretOff"]

JS_EXPORT = r"""
() => {
  const Gfx = XA.Gfx, res = { spr: {}, tiles: {}, misc: {} };
  const url = (c) => c.toDataURL("image/png");
  for (const k in Gfx.spr) { const c = Gfx.spr[k]; if (!c.pix) res.spr[k] = { w: c.w, h: c.h, png: url(c) }; }
  for (const k in Gfx.tiles) {
    const T = Gfx.tiles[k], o = { more: [] };
    o.far = { w: T.far.w || T.far.width, h: T.far.h || T.far.height, png: url(T.far) };
    if (T.mid) o.mid = { w: T.mid.w || T.mid.width, h: T.mid.h || T.mid.height, png: url(T.mid) };
    for (const c of T.more) o.more.push({ w: c.width, h: c.height, png: url(c) });
    o.tex = { w: T.tex.width, h: T.tex.height, png: url(T.tex) };
    res.tiles[k] = o;
  }
  res.misc.smoke = { w: 64, h: 64, png: url(Gfx.smoke) };
  res.misc.vignette = { w: 360, h: 360, png: url(Gfx.vignette) };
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
  A.ctx = null; A.muted = false; A.sampled = false; A.lastSfx = { [name]: -10 };
  A.setSfxLvl(8);
  A.init();
  window.AudioContext = realAC;
  A.sfx(name);
  const buf = await off.startRendering();
  // trim the silent tail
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
    import struct
    hdr = b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 2, rate, rate * 4, 4, 16) + b"data" + struct.pack("<I", len(pcm))
    open(path, "wb").write(hdr + pcm)

with sync_playwright() as p:
    b = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required", "--allow-file-access-from-files"])
    pg = b.new_page()
    pg.route(re.compile(r"https://fonts\..*"), lambda r: r.abort())
    pg.on("pageerror", lambda e: print("page error:", e))
    pg.goto("file://" + os.path.join(src, "index.html"))
    pg.wait_for_function("window.XA && XA.Gfx && XA.Gfx.tiles && Object.keys(XA.Gfx.tiles).length >= 8", timeout=60000)
    res = pg.evaluate(JS_EXPORT)
    meta = {"spr": {}, "tiles": {}, "misc": {}}
    for k, v in res["spr"].items():
        save_png(os.path.join(out, "gen", "spr_" + k + ".png"), v["png"]); meta["spr"][k] = [v["w"], v["h"]]
    for k, o in res["tiles"].items():
        m = {}
        for part in ("far", "mid", "tex"):
            if part in o:
                save_png(os.path.join(out, "gen", f"tile_{k}_{part}.png"), o[part]["png"]); m[part] = [o[part]["w"], o[part]["h"]]
        m["more"] = []
        for i, c in enumerate(o["more"]):
            save_png(os.path.join(out, "gen", f"tile_{k}_more{i}.png"), c["png"]); m["more"].append([c["w"], c["h"]])
        meta["tiles"][k] = m
    for k, v in res["misc"].items():
        save_png(os.path.join(out, "gen", k + ".png"), v["png"]); meta["misc"][k] = [v["w"], v["h"]]
    # plain text index for the game: kind name width height (logical size)
    with open(os.path.join(out, "gen", "index.txt"), "w") as f:
        for k, (w, h) in meta["spr"].items(): f.write(f"spr {k} {w} {h}\n")
        for k, m in meta["tiles"].items():
            for part in ("far", "mid", "tex"):
                if part in m: f.write(f"tile_{part} {k} {m[part][0]} {m[part][1]}\n")
            for i, (w, h) in enumerate(m["more"]): f.write(f"tile_more{i} {k} {w} {h}\n")
        for k, (w, h) in meta["misc"].items(): f.write(f"misc {k} {w} {h}\n")
    print("sprites:", len(meta["spr"]), "themes:", len(meta["tiles"]))
    for name in SYNTH:
        r = pg.evaluate(JS_SYNTH, name)
        wav(os.path.join(out, "sfx", "synth_" + name + ".wav"), r["rate"], base64.b64decode(r["b64"]))
        print("synth", name, r["frames"] / r["rate"], "s")
    b.close()
