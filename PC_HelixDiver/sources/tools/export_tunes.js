#!/usr/bin/env node
/* Export the soundtrack of HELIX DIVER (js/tunes.js) as plain note data for the native game, which plays it
   with its own copy of the SID synthesizer (src/sid.cpp). The patterns are expanded here with the original parser,
   so the native side only has to read a flat list of events per voice.

   usage: export_tunes.js <path to games/helix-diver> <output file> [--ref <folder>]
   --ref also renders every tune with the original synthesizer into raw 32-bit float files for comparison. */
"use strict";
const fs = require("fs"), path = require("path");
const [, , game, outFile, refFlag, refDir] = process.argv;
const SID = require(path.resolve(game, "js/sid.js"));
const TUNES = require(path.resolve(game, "js/tunes.js"));

const num = (v) => (v == null ? "_" : String(v));
function insLine(name, I) {
  const kv = [];
  for (const k of ["wave", "a", "d", "s", "r", "pw", "pws", "pwMin", "pwMax", "vib", "vibSpeed", "vibDelay", "vol", "glide", "arpSpeed"]) if (I[k] != null) kv.push(`${k}=${I[k]}`);
  if (I.flt) kv.push("flt=1");
  if (I.hr === false) kv.push("hr=0");
  if (I.reset) kv.push("reset=1");
  if (I.arp) kv.push("arp=" + I.arp.join(","));
  if (I.wt) kv.push("wt=" + I.wt.map((s) => [s[0], num(s[1]), num(s[2]), s[3] ? 1 : 0].join(",")).join(";"));
  return `ins ${name} ${kv.join(" ")}`;
}
// the same as sid.js's expand(): an order list of patterns (with transpose and repeat) -> events
function expand(song, list) {
  const out = [];
  for (const item of list.trim().split(/\s+/)) {
    const m = /^([A-Za-z0-9_]+)([+-]\d+)?(?:\*(\d+))?$/.exec(item);
    if (!m) throw new Error("bad order " + item);
    const rep = m[3] ? +m[3] : 1;
    for (let k = 0; k < rep; k++) out.push(...SID.parse(song.pat[m[1]], m[2] ? +m[2] : 0));
  }
  return out;
}
function evTok(e) {
  if (e.ins) return "I:" + e.ins;
  if (e.fx) return `F:${e.fx}:${e.v}`;
  if (e.rest) return "R:" + e.len;
  if (e.hold) return "H:" + e.len;
  if (e.drum) return `D:${e.drum}:${e.len}`;
  if (e.arp) return `A:${e.note}:${e.arp.join(",")}:${e.len}`;
  return `${e.slide ? "S" : "N"}:${e.note}:${e.len}`;
}

const lines = ["# HELIX DIVER soundtrack for the SID synthesizer, exported from js/tunes.js by tools/export_tunes.js"];
const insDone = new Set();
for (const [name, song] of Object.entries(TUNES)) {
  for (const [k, I] of Object.entries(song.ins)) if (!insDone.has(k)) { insDone.add(k); lines.push(insLine(k, I)); }
  const f = Object.assign({ cut: 0.5, res: 0.3, mode: "lp", sweep: 0 }, song.filter || {});
  const drums = Object.entries(song.drums || {}).map(([k, v]) => `${k}:${v}`).join(",");
  lines.push(`tune ${name} speed=${song.speed || 6} vol=${song.vol == null ? 0.3 : song.vol} once=${song.once ? 1 : 0} cut=${f.cut} res=${f.res} mode=${f.mode} sweep=${f.sweep} start=${(song.start || ["_", "_", "_"]).join(",")} drums=${drums}`);
  for (let c = 0; c < 3; c++) {
    const intro = song.intro ? expand(song, song.intro[c]) : [];
    lines.push(`intro ${c} ${intro.map(evTok).join(" ")}`);
    lines.push(`body ${c} ${expand(song, song.ch[c]).map(evTok).join(" ")}`);
  }
}
fs.writeFileSync(outFile, lines.join("\n") + "\n");
console.log("tunes:", Object.keys(TUNES).length, "instruments:", insDone.size, "bytes:", fs.statSync(outFile).size);

if (refFlag === "--ref") {
  fs.mkdirSync(refDir, { recursive: true });
  for (const [name, song] of Object.entries(TUNES)) {
    const r = SID.render(song, 32000);
    fs.writeFileSync(path.join(refDir, name + ".f32"), Buffer.from(r.data.buffer));
    console.log("ref", name, (r.data.length / 32000).toFixed(1) + " s", "loop", (r.loopStart / 32000).toFixed(2), (r.loopEnd / 32000).toFixed(2));
  }
}
