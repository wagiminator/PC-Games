// Exports the models, pictures and music of the browser version (games/starhaul) into data/.
// Usage: node tools/export_assets.mjs <path to games/starhaul>
import { execFileSync } from "child_process";
import fs from "node:fs"; import path from "node:path"; import vm from "node:vm"; import { fileURLToPath } from "node:url";
const src = process.argv[2], out = path.join(path.dirname(fileURLToPath(import.meta.url)), "..", "data");
const ctx = { window: {} }; ctx.XA = ctx.window.XA = { WORLD: {}, SKY: [] }; vm.createContext(ctx);
const run = (f) => vm.runInContext(fs.readFileSync(path.join(src, "assets", f + ".js"), "utf8"), ctx);
const webp = (s) => Buffer.from(s.slice(s.indexOf(",") + 1), "base64");
for (const d of ["models", "world", "img", "music"]) fs.mkdirSync(path.join(out, d), { recursive: true });
run("models"); run("fx");
let index = "";
for (const [id, m] of Object.entries(ctx.XA.MODELS)) {
  // <id>.mesh: vertex count, index count, then int16 positions, int8 normals, uint16 uvs, uint16 triangles (little endian)
  const p = webp("," + m.p), n = webp("," + m.n), u = webp("," + m.u), i = webp("," + m.i), head = Buffer.alloc(8);
  head.writeUInt32LE(p.length / 6, 0); head.writeUInt32LE(i.length / 2, 4);
  fs.writeFileSync(path.join(out, "models", id + ".mesh"), Buffer.concat([head, p, n, u, i]));
  fs.writeFileSync(path.join(out, "models", id + ".webp"), webp(m.t));
  // name, scale, mirrored, width, engines (x y z radius)
  index += [id, m.s, m.m, m.w || 0, (m.e || []).length, ...(m.e || []).flat()].join(" ") + "\n";
}
fs.writeFileSync(path.join(out, "models", "index.txt"), index);
fs.writeFileSync(path.join(out, "img", "boom.webp"), webp(ctx.XA.FX.boom));
fs.copyFileSync(path.join(src, "assets", "title.webp"), path.join(out, "img", "title.webp"));
for (let i = 0; i < 4; i++) { run("sky" + i); fs.writeFileSync(path.join(out, "img", `sky${i}.webp`), webp(ctx.XA.SKY[i])); }
for (const f of fs.readdirSync(path.join(src, "assets", "world"))) {
  const n = f.replace(/\.js$/, ""); run("world/" + n);
  if (n === "small") for (const [k, s] of Object.entries(ctx.XA.WORLD.small)) fs.writeFileSync(path.join(out, "world", `small_${k}.webp`), webp(s));
  else fs.writeFileSync(path.join(out, "world", n + ".webp"), webp(ctx.XA.WORLD[n]));
}
// the music: nine of the pieces, as Ogg Vorbis (needs ffmpeg)
for (const n of ["title", "flight-nocturne", "flight-serenade", "flight-stardust", "contact-2", "battle-2", "alien", "waltz-2", "game-over"])
  execFileSync("ffmpeg", ["-v", "error", "-y", "-i", path.join(src, "music", n + ".mp3"), "-c:a", "libvorbis", "-q:a", "2", "-map_metadata", "-1", path.join(out, "music", n + ".ogg")]);
