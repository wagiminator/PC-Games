// DEEP DINER (native): eat smaller fish, avoid bigger ones, grow and survive five underwater worlds
// (counterpart of js/game.js; only the painted look of the browser version, not its vector fallback)
#include <algorithm>
#include <cmath>
#include <SDL3/SDL.h>
#include <cstdio>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "prof.h"
#include "states.h"

namespace I = Input;

namespace DD {
const char* OUT = "#1a1030";
using U::TAU;

/* ---------- worlds and levels ---------- */
const World WORLDS[5] = {
  {"Coral Reef", "Sunny shallows full of snacks", "#3fd0ff", "#1590d8", "#0b4f9a", "#f2d38a", "#d0a860", "rgba(255,255,220,0.13)", "rgba(120,230,255,0.10)", "reef"},
  {"Kelp Forest", "Tall swaying jungles of green", "#4ad8b0", "#14806a", "#0a3f3a", "#c8b880", "#9a8a58", "rgba(230,255,200,0.11)", "rgba(120,255,200,0.08)", "kelp"},
  {"Sunken Ship", "Pirate wrecks, mines and treasure", "#3a8ab0", "#1a4a70", "#0a1a34", "#a89870", "#7a6a48", "rgba(220,240,255,0.08)", "rgba(80,150,200,0.10)", "wreck"},
  {"Frozen Sea", "Icebergs, orcas and chilly bites", "#b8f0ff", "#4ab0e0", "#1a4a8a", "#e8f4ff", "#b0c8e0", "rgba(255,255,255,0.14)", "rgba(220,250,255,0.10)", "arctic"},
  {"The Abyss", "Dark, deep and full of teeth", "#1a2a6a", "#0a0c30", "#020210", "#2a2440", "#1a1430", "rgba(150,120,255,0.04)", "rgba(80,60,200,0.06)", "abyss"},
};
// species: c = size class (1..5), r = radius, sp = speed
static Species sp(const char* key, int c, float r, float speed, int pts, float grow) { Species s; s.key = key; s.c = c; s.r = r; s.sp = speed; s.pts = pts; s.grow = grow; return s; }
std::map<std::string, Species> SPECIES;
Species PLAYER_SP, FROG_SP;
static void initSpecies() {
  SPECIES["guppy"] = sp("guppy", 1, 13, 110, 10, 2);
  SPECIES["tetra"] = sp("tetra", 1, 12, 140, 10, 2);
  SPECIES["shrimp"] = sp("shrimp", 1, 11, 90, 15, 2);
  SPECIES["clown"] = sp("clown", 2, 21, 115, 25, 5);
  SPECIES["angel"] = sp("angel", 2, 22, 100, 25, 5); SPECIES["angel"].tall = 1.5f;
  SPECIES["puffer"] = sp("puffer", 2, 20, 70, 40, 6); SPECIES["puffer"].puffer = true;
  SPECIES["grouper"] = sp("grouper", 3, 34, 95, 50, 9);
  SPECIES["tuna"] = sp("tuna", 3, 33, 160, 50, 9); SPECIES["tuna"].lng = 1.3f;
  SPECIES["barracuda"] = sp("barracuda", 4, 42, 170, 100, 14); SPECIES["barracuda"].lng = 2; SPECIES["barracuda"].teeth = true;
  SPECIES["lion"] = sp("lion", 4, 40, 90, 100, 14); SPECIES["lion"].spiky = true;
  SPECIES["angler"] = sp("angler", 4, 40, 80, 120, 14); SPECIES["angler"].teeth = true; SPECIES["angler"].lure = true;
  SPECIES["shark"] = sp("shark", 5, 72, 150, 0, 0); SPECIES["shark"].lng = 2.2f; SPECIES["shark"].teeth = true;
  SPECIES["orca"] = sp("orca", 5, 74, 140, 0, 0); SPECIES["orca"].lng = 2; SPECIES["orca"].teeth = true;
  SPECIES["seahorse"] = sp("seahorse", 1, 14, 50, 300, 3); SPECIES["seahorse"].bonus = true;
  PLAYER_SP = sp("player", 0, 22, 0, 0, 0);
  FROG_SP = sp("frog", 3, 24, 0, 2000, 8); FROG_SP.frog = true;
}
// per world: which species appear by class, and the hazards
struct Pool { std::vector<std::string> cls[6]; int jelly, mine, ice; };
static const Pool POOL[5] = {
  {{{}, {"guppy", "tetra"}, {"clown", "angel"}, {"grouper"}, {"barracuda"}, {"shark"}}, 1, 0, 0},
  {{{}, {"guppy", "shrimp"}, {"angel", "puffer"}, {"grouper", "tuna"}, {"lion"}, {"shark"}}, 2, 0, 0},
  {{{}, {"tetra", "shrimp"}, {"puffer", "clown"}, {"tuna", "grouper"}, {"barracuda", "lion"}, {"shark"}}, 1, 3, 0},
  {{{}, {"shrimp", "guppy"}, {"angel", "puffer"}, {"tuna"}, {"barracuda"}, {"orca"}}, 2, 0, 2},
  {{{}, {"tetra", "shrimp"}, {"puffer", "clown"}, {"grouper", "tuna"}, {"angler", "lion"}, {"shark"}}, 3, 0, 0},
};
struct Level { int world, num; float goal[3]; float spawn; int maxFish; float shark; };
static std::vector<Level> LEVELS;
static const float STAGE_R[4] = {0, 22, 33, 47};
static void initLevels() {
  for (int w = 0; w < 5; w++)
    for (int l = 0; l < 2; l++) {
      int n = w * 2 + l;
      Level L{w, n + 1, {}, 0.8f - n * 0.03f, 11 + n / 2, n >= 1 ? 0.2f + n * 0.05f : 0};
      const float g[3] = {22, 54, 96};
      for (int k = 0; k < 3; k++) L.goal[k] = std::round(g[k] * (1 + n * 0.06f));
      LEVELS.push_back(L);
    }
}

bool cheat = false;
std::unique_ptr<Run> run;

/* ---------- scenery: static layers rendered once per world, animated details every frame ---------- */
// one picture per world at the resolution of the screen (sceneK: pixels per logical pixel); only the two used last are kept
static Img scenes[5];
static double sceneK[5];
static int sceneUse[5], sceneClock = 0;
static std::string shade(const char* hex, float k, float mixDark) {
  unsigned n = (unsigned)std::strtoul(hex + 1, nullptr, 16);
  auto f = [&](unsigned v) { return (int)std::lround(v * k * (1 - mixDark * 0.3f)); };
  char b[40]; std::snprintf(b, sizeof b, "rgb(%d,%d,%d)", f((n >> 16) & 255), f((n >> 8) & 255), f(n & 255));
  return b;
}
static void starfish(Canvas& g, float x, float y, float r, const char* col, float rot) {
  g.save(); g.translate(x, y); g.rotate(rot); g.beginPath();
  for (int i = 0; i < 10; i++) { float a = (i / 10.f) * TAU - U::PI / 2, rr = i % 2 ? r * 0.45f : r; g.lineTo(std::cos(a) * rr, std::sin(a) * rr); }
  g.closePath(); g.fillStyle(col); g.fill(); g.strokeStyle(OUT); g.lineWidth(2.5); g.stroke();
  g.fillStyle("rgba(255,255,255,0.6)");
  for (int i = 0; i < 5; i++) { float a = (i / 5.f) * TAU - U::PI / 2; g.beginPath(); g.arc(std::cos(a) * r * 0.5f, std::sin(a) * r * 0.5f, 1.5, 0, TAU); g.fill(); }
  g.restore();
}
static void coral(Canvas& g, float x, float y, float h, const char* col, U::Rng& r) {
  g.strokeStyle(OUT); g.lineWidth(3); g.fillStyle(col);
  std::function<void(float, float, float, float, int)> branch = [&](float bx, float by, float len, float ang, int depth) {
    float ex = bx + std::cos(ang) * len, ey = by + std::sin(ang) * len;
    g.lineWidth(3 + depth * 3); g.strokeStyle(OUT); g.beginPath(); g.moveTo(bx, by); g.lineTo(ex, ey); g.stroke();
    g.lineWidth(depth * 3 + 0.5); g.strokeStyle(col); g.beginPath(); g.moveTo(bx, by); g.lineTo(ex, ey); g.stroke();
    if (depth > 0) {
      float a1 = ang - 0.5f - r() * 0.3f;
      branch(ex, ey, len * 0.7f, a1, depth - 1);
      float a2 = ang + 0.5f + r() * 0.3f;
      branch(ex, ey, len * 0.7f, a2, depth - 1);
    } else { g.fillStyle(col); g.beginPath(); g.arc(ex, ey, 4, 0, TAU); g.fill(); g.strokeStyle(OUT); g.lineWidth(2); g.stroke(); }
  };
  branch(x, y, h * 0.4f, -U::PI / 2, 3);
}
static void buildScene(int wi, double k) {
  Img& im = scenes[wi];
  im.img.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
  im.w = W; im.h = H; im.dropScaled();
  sceneK[wi] = k;
  Canvas g;
  g.begin(im.img, k);
  g.smoothing(true);
  const World& Wd = WORLDS[wi];
  U::Rng r((uint32_t)(wi * 977 + 5));
  g.fillStyle(linear(0, 0, 0, H).stop(0, Wd.top).stop(0.45, Wd.mid).stop(1, Wd.bot)); g.fillRect(0, 0, W, H);
  // far silhouettes
  auto far = [&](float y0, float amp, const std::string& col, int seed) {
    U::Rng n((uint32_t)seed);
    g.fillStyle(col); g.beginPath(); g.moveTo(0, H);
    for (int x = 0; x <= (int)W; x += 20) g.lineTo(x, y0 - (std::sin(x * 0.006f + seed) * 0.5f + 0.5f) * amp - n() * amp * 0.25f);
    g.lineTo(W, H); g.fill();
  };
  far(560, 120, shade(Wd.bot, 0.85f, 0.5f), wi * 3 + 1);
  far(600, 80, shade(Wd.bot, 0.7f, 0.75f), wi * 3 + 2);
  Gfx::backdrop(g, wi);  // the painted wreck and icebergs
  if (wi == 4) {  // glowing vents and a few distant lights
    for (int i = 0; i < 40; i++) {
      float cr = 100 + r() * 155, cg = 150 + r() * 100, a = 0.2f + r() * 0.4f;
      g.fillStyle(rgba((int)cr, (int)cg, 255, a));
      float x = r() * W, y = 150 + r() * 400, rr = 1 + r() * 2;
      g.beginPath(); g.arc(x, y, rr, 0, TAU); g.fill();
    }
  }
  // sand floor
  auto sandY = [&](int x) { return FLOOR + std::sin(x * 0.012f + wi) * 10 + std::sin(x * 0.041f) * 4; };
  g.fillStyle(Wd.sand); g.beginPath(); g.moveTo(0, H);
  for (int x = 0; x <= (int)W; x += 16) g.lineTo(x, sandY(x));
  g.lineTo(W, H); g.closePath(); g.fill();
  g.strokeStyle(OUT); g.lineWidth(4); g.beginPath();
  for (int x = 0; x <= (int)W; x += 16) { if (x) g.lineTo(x, sandY(x)); else g.moveTo(x, sandY(x)); }
  g.stroke();
  g.fillStyle(Wd.sandS);
  for (int i = 0; i < 160; i++) { float x = r() * W, y = FLOOR + 20 + r() * 50, rx = 2 + r() * 4, ry = 1 + r() * 2; g.beginPath(); g.ellipse(x, y, rx, ry, 0, 0, TAU); g.fill(); }
  // rocks and shells
  for (int i = 0; i < 10; i++) {
    float x = r() * W, s = 18 + r() * 40, y = FLOOR + 14;
    g.fillStyle(wi == 3 ? "#c8dcf0" : wi == 4 ? "#3a2a50" : "#8a8a9a"); g.strokeStyle(OUT); g.lineWidth(3);
    g.beginPath(); g.ellipse(x, y, s, s * 0.6f, 0, U::PI, 0); g.closePath(); g.fill(); g.stroke();
    g.fillStyle("rgba(255,255,255,0.25)"); g.beginPath(); g.ellipse(x - s * 0.3f, y - s * 0.35f, s * 0.3f, s * 0.12f, -0.3f, 0, TAU); g.fill();
  }
  static const char* STAR[3] = {"#ff7a5a", "#ffb03a", "#ff5aa0"};
  if (wi == 0 || wi == 1)
    for (int i = 0; i < 6; i++) { float x = r(); float y = r(), rr = r(), rot = r(); starfish(g, x * W, FLOOR + 30 + y * 20, 10 + rr * 6, STAR[i % 3], rot * 6); }
  static const char* CORAL[4] = {"#ff6a9a", "#ffa040", "#c060ff", "#ff5050"};
  if (wi == 0)
    for (int i = 0; i < 7; i++) { float x = 60 + i * 190 + r() * 60, h = 50 + r() * 50; coral(g, x, FLOOR + 6, h, CORAL[i % 4], r); }
  g.end();
}
// animated parts: light rays, kelp, bubbles, plankton, background schools
struct BgFish { float x, y, s, sp, d, ph; };
struct AmbBubble { float x, y, r, sp, ph; };
static std::vector<BgFish> bgFish;
static std::vector<AmbBubble> ambBubbles;

void drawScene(Canvas& ctx, int wi, float t, bool menu) {
  (void)menu;
  Prof::Scope ps("scene");
  const World& Wd = WORLDS[wi];
  if (!scenes[wi].ok() || sceneK[wi] != ctx.scale()) {
    buildScene(wi, ctx.scale());
    // keep this one and the one used last before it
    int other = -1;
    for (int i = 0; i < 5; i++) if (i != wi && scenes[i].ok() && (other < 0 || sceneUse[i] > sceneUse[other])) other = i;
    for (int i = 0; i < 5; i++) if (i != wi && i != other) scenes[i] = Img();
  }
  sceneUse[wi] = ++sceneClock;
  ctx.drawImage(scenes[wi], 0, 0, W, H);
  // background schools of tiny fish
  ctx.save(); ctx.globalAlpha(wi == 4 ? 0.25 : 0.35);
  ctx.fillStyle(wi == 4 ? "#80a0ff" : "#0a3060");
  for (auto& f : bgFish) {
    float x = std::fmod(std::fmod(f.x + t * f.sp * f.d, W + 100) + W + 100, W + 100) - 50, y = f.y + std::sin(t + f.ph) * 10;
    ctx.beginPath(); ctx.ellipse(x, y, 10 * f.s, 4 * f.s, 0, 0, TAU); ctx.fill();
    ctx.beginPath(); ctx.moveTo(x - f.d * 9 * f.s, y); ctx.lineTo(x - f.d * 16 * f.s, y - 5 * f.s); ctx.lineTo(x - f.d * 16 * f.s, y + 5 * f.s); ctx.fill();
  }
  ctx.restore();
  // kelp (kelp forest and wreck) or sea grass
  int kelpN = wi == 1 ? 16 : wi == 2 ? 6 : wi == 3 ? 0 : 9;
  std::vector<int> order;
  for (int i = 1; i < kelpN; i += 2) order.push_back(i);
  for (int i = 0; i < kelpN; i += 2) order.push_back(i);
  for (int i : order) {
    float x = (i + 0.5f) * (W / kelpN) + std::sin(i * 7.3f) * 30, h = wi == 1 ? 380 + (i % 4) * 70 : 90 + (i % 3) * 40;
    Gfx::kelp(ctx, x, FLOOR + 10, h, t, i, wi);
  }
  Gfx::floor(ctx, wi);
  // light rays from the surface
  ctx.save(); ctx.comp(Comp::Lighter);
  for (int i = 0; i < 7; i++) {
    float x = std::fmod(i * 230 + t * 12, W + 400) - 200, w = 50 + (i % 3) * 30, a = 0.5f + 0.5f * std::sin(t * 0.7f + i);
    ctx.globalAlpha(a); ctx.fillStyle(linear(0, 0, 0, H * 0.9f).stop(0, Wd.ray).stop(1, "rgba(255,255,255,0)"));
    ctx.beginPath(); ctx.moveTo(x, 0); ctx.lineTo(x + w, 0); ctx.lineTo(x + w * 2.6f + 120, H * 0.9f); ctx.lineTo(x + 120, H * 0.9f); ctx.fill();
  }
  ctx.restore();
  // caustics on the sand
  ctx.save(); ctx.globalAlpha(wi == 4 ? 0.05 : 0.18); ctx.strokeStyle("#ffffff"); ctx.lineWidth(2);
  for (int k = 0; k < 14; k++) {
    ctx.beginPath();
    for (int x = 0; x <= (int)W; x += 24) {
      float y = FLOOR + 18 + k * 4 + std::sin(x * 0.05f + t * 1.6f + k * 2) * 4 + std::sin(x * 0.013f - t + k) * 3;
      if (x) ctx.lineTo(x, y); else ctx.moveTo(x, y);
    }
    ctx.stroke();
  }
  ctx.restore();
  // surface waves
  ctx.fillStyle("rgba(255,255,255,0.22)"); ctx.beginPath(); ctx.moveTo(0, 0);
  for (int x = 0; x <= (int)W; x += 16) ctx.lineTo(x, 30 + std::sin(x * 0.02f + t * 2) * 6 + std::sin(x * 0.05f - t * 3) * 3);
  ctx.lineTo(W, 0); ctx.fill();
  // ambient bubbles and plankton
  ctx.strokeStyle("rgba(255,255,255,0.55)"); ctx.lineWidth(1.5);
  for (auto& b : ambBubbles) {
    float y = std::fmod(std::fmod(b.y - t * b.sp, H) + H, H), x = b.x + std::sin(t * 2 + b.ph) * 6;
    ctx.beginPath(); ctx.arc(x, y, b.r, 0, TAU); ctx.stroke();
    ctx.fillStyle("rgba(255,255,255,0.5)"); ctx.beginPath(); ctx.arc(x - b.r * 0.35f, y - b.r * 0.35f, b.r * 0.3f, 0, TAU); ctx.fill();
  }
  ctx.fillStyle(wi == 4 ? "rgba(140,200,255,0.6)" : "rgba(255,255,255,0.35)");
  for (int i = 0; i < 70; i++) {
    float x = std::fmod(U::hash(i, 3) * W + std::sin(t * 0.3f + i) * 20 + t * 4, W), y = std::fmod(U::hash(i, 9) * H + std::cos(t * 0.4f + i) * 15, H);
    ctx.fillRect(x, y, 2, 2);
  }
}

void drawFish(Canvas& ctx, const Fish& f, float t, const char* glow) { Gfx::fish(ctx, f, t, glow); }

/* ---------- logo and attract fish ---------- */
static Fish mkFish(const std::string& kind, float x, float y, float face) {
  const Species& s = SPECIES.at(kind);
  Fish f;
  f.kind = kind; f.sp = &s; f.x = x; f.y = y; f.r = s.r; f.face = face; f.speed = s.sp * U::rand(0.8f, 1.2f);
  f.ph = U::random() * 10; f.blinkT = U::rand(1, 4); f.wagSpeed = 7 + U::random() * 3;
  return f;
}
static std::vector<Fish> titleFish;
static float attractT = -1;
static void attract(Canvas& ctx, float t) {
  if (titleFish.empty()) {
    static const std::vector<std::string> K = {"guppy", "clown", "angel", "tetra", "grouper", "tuna", "puffer"};
    for (int i = 0; i < 7; i++) {
      std::string k = U::pick(K);
      float x = U::random() * W, y = 380 + U::random() * 240, face = U::random() < 0.5f ? 1.f : -1.f;
      titleFish.push_back(mkFish(k, x, y, face));
    }
  }
  // the browser moves them by 1/60 s per drawn frame; here by the time that passed
  float dt = t - attractT;
  if (attractT < 0 || dt <= 0 || dt > 0.25f) dt = 1 / 60.f;
  attractT = t;
  for (auto& f : titleFish) {
    f.x += f.face * f.speed * dt; f.y += std::sin(t + f.ph) * 0.3f * dt * 60;
    if (f.x < -100) f.x = W + 90;
    if (f.x > W + 100) f.x = -90;
    f.mouth = std::max(0.f, std::sin(t * 2 + f.ph)) * 0.3f;
    drawFish(ctx, f, t);
  }
}
void logo(Canvas& ctx, float t, float y) {
  ctx.save();
  const std::string s = "DEEP DINER";
  ctx.font(400, 110, Family::Comic); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  float x = W / 2 - ctx.measureText(s) / 2;
  for (size_t i = 0; i < s.size(); i++) {
    std::string ch(1, s[i]);
    float w = ctx.measureText(ch), yy = y + std::sin(t * 2.5f + i * 0.5f) * 8, rot = std::sin(t * 2 + i) * 0.05f;
    ctx.save(); ctx.translate(x + w / 2, yy); ctx.rotate(rot);
    ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(16); ctx.strokeStyle(OUT); ctx.strokeText(ch, 0, 0);
    Grad gr = linear(0, -50, 0, 50).stop(0, "#fff36a").stop(0.5, "#ffb020").stop(1, "#ff5a20");
    ctx.fillStyle(gr); ctx.fillText(ch, 0, 0);
    ctx.fillStyle("rgba(255,255,255,0.5)"); ctx.fillText(ch, -2, -3); ctx.fillStyle(gr); ctx.fillText(ch, 0, 0);
    ctx.restore();
    x += w;
  }
  ctx.restore();
  UI::txt(ctx, "EAT  ·  GROW  ·  DON'T GET EATEN!", W / 2, y + 86, 30, "#ffffff");
}
void back(Canvas& ctx, float t, const std::string& kind) {
  drawScene(ctx, kind == "title" || kind == "boot" ? 0 : 1, t, true);
  ctx.fillStyle(kind == "menu" ? "rgba(5,20,50,0.45)" : "rgba(5,20,50,0.15)"); ctx.fillRect(0, 0, W, H);
  if (kind != "menu") attract(ctx, t);
}

/* ---------- game state ---------- */
struct Player : Fish {
  int stage = 1; float growth = 0, inv = 2.5f, dash = 0, dashCool = 0, stun = 0, deadT = 0; int chain = 0; float chainT = 0;
};
struct Hazard { std::string kind; float x, y, r, ph, vy = 0, dir = 1; bool boom = false; float respawn = 0; };
struct Oyster { float x, y, open = 0, t; bool pearl = true; };
struct Part { int k; float x, y, vx = 0, vy = 0, r = 0, t = 0, life = 1, rot = 0, vr = 0, face = 1; };
enum { BUB, BONES, FIRE, STAR };
struct Pop { float x, y; std::string text; std::string col; float t = 0, size = 22; bool big = false; float rot = 0; };
struct Frog {
  float x, y, r = 24, face, vx = 0, vy = 0, rot = 0; std::string state = "sit"; float t = 0, sitT, breathT, kick = 0, snap = 0;
  std::string mode; float tx = 0, ty = 0; FishP target; bool dead = false;
};
static Player P;
static const Level* L = nullptr;
static std::vector<FishP> fish;
static std::vector<Hazard> hazards;
static std::vector<Part> parts;
static std::vector<Pop> pops;
static std::vector<Oyster> oysters;
static std::vector<Frog> frogs;
static float frogT = 0;

struct PlayState;
static PlayState* play = nullptr;
static void startLevel(int n);
static Frog mkFrog(float x, bool walkIn);

void newGame() {
  run = std::make_unique<Run>();
  run->cheated = cheat;
  startLevel(0);
}
static void spawnFish(bool initial);
static void startLevel(int n) {
  run->level = n; L = &LEVELS[n];
  fish.clear(); hazards.clear(); parts.clear(); pops.clear(); oysters.clear(); frogs.clear();
  frogs.push_back(mkFrog(U::rand(200, W - 200), false));
  frogT = 0;
  P = Player();
  P.x = W / 2; P.y = 200; P.face = 1; P.r = STAGE_R[1]; P.sp = &PLAYER_SP; P.player = true; P.ph = 0; P.blinkT = 3; P.smile = true; P.wagSpeed = 9;
  run->levelEaten = 0; run->levelFrenzy = 0; run->levelPearls = 0; run->time = 0;
  for (int i = 0; i < 5; i++) spawnFish(true);
  const Pool& hz = POOL[L->world];
  for (int i = 0; i < hz.jelly; i++) { float x = U::rand(150, W - 150), y = U::rand(200, 560), ph = U::random() * 6; hazards.push_back({"jelly", x, y, 26, ph}); }
  for (int i = 0; i < hz.mine; i++) { float x = 200 + i * 380 + U::rand(-60, 60), y = U::rand(300, 520), ph = U::random() * 6; hazards.push_back({"mine", x, y, 22, ph}); }
  for (int i = 0; i < 2; i++) { float x = 300 + i * 680 + U::rand(-80, 80), t = U::random() * 5; oysters.push_back({x, FLOOR + 22, 0, t, true}); }
  Main::setState("intro");
}

static void spawnFish(bool initial) {
  if ((int)fish.size() >= L->maxFish + 4) return;
  const Pool& pool = POOL[L->world];
  int st = P.stage, cls;
  // mostly edible fish, sometimes bigger ones
  float r = U::random();
  if (r < 0.65f) cls = U::randi(1, st);
  else if (r < 0.88f) cls = std::min(4, st + 1);
  else cls = std::min(4, st + U::randi(1, 2));
  if (!initial && U::random() < L->shark * 0.15f && !std::any_of(fish.begin(), fish.end(), [](const FishP& f) { return f->sp->c == 5; })) {
    cls = 5; A::sfx("warn");
    A::say(U::pick(std::vector<std::string>{"Shark! Swim for your life!", "Uh oh. Big teeth incoming!", "Something big is coming!"}), {0.8f});
    pops.push_back({W / 2, 140, "WATCH OUT!", "#ff4040", 0, 54});
  }
  std::string kind = U::pick(pool.cls[cls]);
  if (cls == 1 && U::random() < 0.06f) kind = "seahorse";
  float face = U::random() < 0.5f ? 1.f : -1.f;
  float x = initial ? U::rand(100, W - 100) : face > 0 ? -90.f : W + 90;
  auto f = std::make_shared<Fish>(mkFish(kind, x, U::rand(SURFACE + 60, FLOOR - 50), face));
  if (initial && f->sp->c > 1 && std::fabs(f->x - P.x) < 300) f->x = P.x > W / 2 ? 150 : W - 150;
  fish.push_back(f);
  // small fish often come in schools – perfect for a frenzy
  if (cls == 1 && kind != "seahorse" && !initial && U::random() < 0.45f) {
    int n = U::randi(3, 5);
    for (int i = 0; i < n; i++) {
      float ox = f->x - face * (30 + i * 28), oy = f->y + U::rand(-40, 40);
      auto o = std::make_shared<Fish>(mkFish(kind, ox, oy, face));
      o->speed = f->speed;
      fish.push_back(o);
    }
  }
}
static long long addScore(long long n) {
  if (cheat) { run->cheated = true; return 0; }
  run->score += n;
  if (run->score >= run->nextLife) {
    run->nextLife += 40000; run->lives++; A::sfx("extra"); A::say("Extra life!", {1, 1, true});
    pops.push_back({P.x, P.y - 60, "1UP!", "#60ff90", 0, 44});
  }
  return n;
}
static void bubbles(float x, float y, int n, float spread = 20) {
  for (int i = 0; i < n; i++) {
    Part p; p.k = BUB; p.x = x + U::rand(-spread, spread); p.y = y + U::rand(-spread, spread); p.vx = U::rand(-30, 30); p.vy = U::rand(-140, -40); p.r = U::rand(2, 7); p.life = U::rand(0.8f, 1.6f);
    parts.push_back(p);
  }
}

struct PlayState : State {
  float t = 0; bool paused = false, done = false, over = false; float doneT = 0;
  UI::Menu pauseMenu;
  PlayState();
  void enter(const Arg& a) override {
    if (a.resume) { paused = true; return; }
    paused = false; done = false; over = false; Main::setCursor(false);
  }
  void pause() { if (!paused && !done) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); Main::setCursor(true); } }
  void input(float) override;
  void update(float dt) override;
  void draw(Canvas& ctx) override;
};

static void levelDone() {
  if (play->done) return;
  play->done = true;
  A::jingle("clear");
  A::say(U::pick(std::vector<std::string>{"Delicious! Level complete.", "Burp! Level complete.", "All you can eat! Level complete."}), {1, 1, true});
  play->doneT = 1.6f;
}
// eat a fish (or the frog)
static void eat(const Species& sp, float fx, float fy, float fr, float fface, bool& dead) {
  dead = true;
  P.chomp = 0.25f; P.mouth = 1;
  // frenzy chain
  P.chain = P.chainT > 0 ? P.chain + 1 : 1; P.chainT = 2.2f;
  int mult = 1;
  if (P.chain >= 10) mult = 3; else if (P.chain >= 5) mult = 2;
  if (P.chain == 5 && SDL_getenv("DD_LOG")) std::fprintf(stderr, "frenzy at %.2f s\n", run->time);
  if (P.chain == 5) { run->frenzies++; run->levelFrenzy++; A::sfx("frenzy"); A::say("Feeding frenzy!", {0.55f, 0.95f, true}); pops.push_back({W / 2, 200, "FEEDING FRENZY!", "#ffe040", 0, 70, true}); }
  if (P.chain == 10) { run->frenzies++; A::sfx("double"); A::say("Double frenzy!", {0.5f, 0.9f, true}); pops.push_back({W / 2, 200, "DOUBLE FRENZY!", "#ff60c0", 0, 80, true}); }
  long long pts = addScore((long long)sp.pts * mult);
  run->eaten++; run->levelEaten++;
  A::sfx(sp.c >= 3 ? "bigChomp" : "chomp");
  std::string text = sp.frog ? "+" + std::to_string(pts) + " FROG!" : sp.bonus ? "+" + std::to_string(pts) + " WHEEE!" : pts ? "+" + std::to_string(pts) : "CHOMP!";
  pops.push_back({fx, fy - 20, text, mult > 1 ? "#ffe040" : "#ffffff", 0, 22.f + sp.c * 4});
  if (U::random() < 0.18f) {
    std::string w = U::pick(std::vector<std::string>{"CHOMP!", "GULP!", "YUM!", "NOM!", "MUNCH!"});
    Pop p{fx + 20, fy - 50, w, "#ff9a40", 0, 30}; p.rot = U::rand(-0.3f, 0.3f);
    pops.push_back(p);
  }
  bubbles(fx, fy, 6 + sp.c * 2);
  Part b; b.k = BONES; b.x = fx; b.y = fy; b.vx = U::rand(-20, 20); b.vy = 40; b.vr = U::rand(-3, 3); b.r = fr; b.life = 1.6f; b.face = fface;
  parts.push_back(b);
  if (sp.frog) A::say(U::pick(std::vector<std::string>{"Frog legs! Fancy!", "Ribbit... gulp!", "What a catch!"}), {1.1f, 1, true});
  else if (sp.bonus) A::say(U::pick(std::vector<std::string>{"Giddy up!", "Yee-haw!", "Bonus snack!"}), {1.3f});
  else if (sp.c >= 3 && U::random() < 0.25f) A::say(U::pick(std::vector<std::string>{"Delicious!", "Burp!", "Tasty!", "Now that's a meal!", "Om nom nom!", "Excuse me."}), {1.1f, 1, false, 3});
  // growth
  P.growth += sp.grow;
  const float* goal = L->goal;
  if (P.stage < 3 && P.growth >= goal[P.stage - 1]) {
    P.stage++; A::sfx("grow"); bubbles(P.x, P.y, 30, 40);
    pops.push_back({P.x, P.y - 80, "GROWTH!", "#60ff90", 0, 56, true});
    A::say(U::pick(std::vector<std::string>{"Growth spurt!", "Bigger is better!", "Look at you, all grown up!", "Size upgrade!"}), {1.1f, 1, true});
  } else if (P.growth >= goal[2]) levelDone();
}
namespace Test { bool god = false; }  // test runs: the diner cannot die (unlike the cheat, the points count)
static void playerDies(const std::string& by) {
  if (P.deadT > 0 || P.inv > 0) return;
  if (cheat || Test::god) { P.inv = 0.6f; A::sfx("boing"); return; }
  if (SDL_getenv("DD_LOG")) std::fprintf(stderr, "death by %s at %.1f s, stage %d\n", by.c_str(), run->time, P.stage);
  P.deadT = 2.2f; P.chain = 0;
  run->lives--;
  A::sfx(by == "mine" ? "boom" : "eaten");
  bubbles(P.x, P.y, 40, 40);
  Part b; b.k = BONES; b.x = P.x; b.y = P.y; b.vy = 30; b.vr = 2; b.r = P.r; b.life = 2; b.face = P.face;
  parts.push_back(b);
  pops.push_back({P.x, P.y - 60, by == "mine" ? "KA-BOOM!" : "CHOMPED!", "#ff5050", 0, 54, true});
  if (run->lives > 0)
    A::say(by == "mine" ? U::pick(std::vector<std::string>{"Kaboom! That was a mine.", "Oops. Explosive snack."})
                        : U::pick(std::vector<std::string>{"You got eaten. Rude!", "Ouch! That's gotta hurt.", "Hey! I was swimming here!", "Somebody had you for lunch."}),
           {1, 1, true});
}
static void skipLevel() {
  if (play->done || P.deadT > 0) return;
  A::say(U::pick(std::vector<std::string>{"Skipping ahead!", "Next course, please!"}), {1, 1, true});
  levelDone();
}
static void gameOver() {
  play->over = true;
  A::jingle("gameover");
  A::say(U::pick(std::vector<std::string>{"Game over. You're fish food.", "Game over. Sleep with the fishes."}), {1, 1, true});
  Main::setState("gameover");
}

/* ---------- the clawed frog ----------
   Sits on the floor, now and then shoots up to gulp air at the surface or to snap a small
   fish, then sinks back down. Only a fully grown diner can eat it, and only while it swims. */
static const float FROG_Y = FLOOR + 12;
static void rise(Frog& fr, const std::string& mode, float tx, float ty, FishP target = nullptr) {
  fr.state = "rise"; fr.mode = mode; fr.tx = tx; fr.ty = ty; fr.target = target; fr.t = 0; fr.kick = 0;
}
static Frog mkFrog(float x, bool walkIn) {
  Frog fr;
  fr.x = x; fr.y = FROG_Y; fr.face = U::random() < 0.5f ? 1.f : -1.f; fr.sitT = U::rand(3, 6); fr.breathT = U::rand(8, 14);
  if (walkIn) { fr.x = fr.face > 0 ? -60 : W + 60; fr.y = FLOOR - 40; float tx = U::rand(250, W - 250); rise(fr, "move", tx, FLOOR - 30); }
  return fr;
}
static bool frogEdible(const Frog& fr) { return P.stage == 3 && fr.state != "sit"; }
static void updateFrogs(float dt, float mouthX, float mouthY) {
  if (frogs.empty()) { frogT -= dt; if (frogT <= 0) frogs.push_back(mkFrog(0, true)); }
  for (auto& fr : frogs) {
    fr.t += dt; fr.snap = std::max(0.f, fr.snap - dt);
    if (fr.state == "sit") {
      fr.y = FROG_Y; fr.vx = fr.vy = 0; fr.rot = 0;
      fr.sitT -= dt; fr.breathT -= dt;
      if (fr.sitT <= 0) {
        FishP prey; float best = 330;
        for (auto& f : fish) {
          if (f->dead || f->sp->c != 1) continue;
          float d = std::hypot(f->x - fr.x, f->y - fr.y);
          if (d < best && f->y < fr.y - 50) { best = d; prey = f; }
        }
        if (prey) { fr.face = prey->x > fr.x ? 1.f : -1.f; rise(fr, "hunt", prey->x, prey->y, prey); A::sfx("splash"); }
        else if (fr.breathT <= 0) { float tx = U::clamp(fr.x + U::rand(-160, 160), 60, W - 60); rise(fr, "air", tx, SURFACE + 14); A::sfx("splash"); }
        else fr.sitT = U::rand(0.8f, 1.6f);
      }
    } else if (fr.state == "rise") {
      if (fr.target) { if (fr.target->dead) fr.target = nullptr; else { fr.tx = fr.target->x; fr.ty = fr.target->y; } }
      if (fr.mode == "hunt" && !fr.target) { fr.state = "sink"; continue; }
      float dx = fr.tx - fr.x, dy = fr.ty - fr.y, d = std::hypot(dx, dy);
      if (d == 0) d = 1;
      fr.kick += dt * 2.6f;  // one leg stroke every ~0.4 s
      float ph = std::fmod(fr.kick, 1.f), push = ph > 0.3f && ph < 0.65f ? 1.6f : 0.55f;
      float spd = (fr.mode == "hunt" ? 430 : fr.mode == "move" ? 220 : 340) * push;
      fr.vx += ((dx / d) * spd - fr.vx) * std::min(1.f, dt * 7); fr.vy += ((dy / d) * spd - fr.vy) * std::min(1.f, dt * 7);
      fr.x += fr.vx * dt; fr.y += fr.vy * dt;
      if (std::fabs(fr.vx) > 25) fr.face = fr.vx > 0 ? 1.f : -1.f;
      fr.rot = std::atan2(fr.vy, std::fabs(fr.vx));
      if (U::random() < dt * 8) { Part p; p.k = BUB; p.x = fr.x - fr.face * 20; p.y = fr.y + 6; p.vy = -50; p.r = U::rand(2, 4); p.life = 0.9f; parts.push_back(p); }
      if (fr.mode == "hunt") {
        float mx = fr.x + std::cos(fr.rot) * fr.face * fr.r * 1.25f, my = fr.y + std::sin(fr.rot) * fr.r * 1.25f;
        Fish& f = *fr.target;
        if (std::hypot(f.x - mx, f.y - my) < f.r + 16) {
          f.dead = true; fr.snap = 0.35f; A::sfx("gulp"); bubbles(f.x, f.y, 8);
          pops.push_back({f.x, f.y - 20, "SNAP!", "#c0c8d0", 0, 26});
          fr.state = "sink";
        } else if (fr.t > 1.8f) fr.state = "sink";
      } else if (d < 18 || fr.t > 4) {
        if (fr.mode == "air") { fr.state = "gulp"; fr.t = 0; A::sfx("bubble"); } else fr.state = "sink";
      }
    } else if (fr.state == "gulp") {
      fr.vx *= 0.9f; fr.vy = 0; fr.y = SURFACE + 14 + std::sin(fr.t * 9) * 2; fr.rot += (-1.2f - fr.rot) * std::min(1.f, dt * 6);
      if (fr.t > 0.6f) { fr.state = "sink"; fr.breathT = U::rand(12, 20); Part p; p.k = BUB; p.x = fr.x; p.y = fr.y - 10; p.vy = -30; p.r = 7; p.life = 0.8f; parts.push_back(p); }
    } else if (fr.state == "sink") {
      fr.vx *= std::pow(0.4f, dt); fr.vy += (75 - fr.vy) * std::min(1.f, dt * 2);
      fr.x += (fr.vx + std::sin(fr.t * 1.7f) * 14) * dt; fr.y += fr.vy * dt;
      fr.rot += (0.15f - fr.rot) * std::min(1.f, dt * 2.5f);
      if (fr.y >= FROG_Y) { fr.y = FROG_Y; fr.state = "sit"; fr.sitT = U::rand(3, 7); }
    }
    fr.x = U::clamp(fr.x, -80, W + 80);
    if (fr.state != "rise" || fr.mode != "move") fr.x = U::clamp(fr.x, 40, W - 40);
    // the fully grown diner can catch it in open water
    if (frogEdible(fr) && P.deadT <= 0 && std::hypot(mouthX - fr.x, mouthY - fr.y) < fr.r * 1.0f + P.r * 0.45f) {
      eat(FROG_SP, fr.x, fr.y, fr.r, fr.face, fr.dead);
      frogT = U::rand(18, 28);
    }
  }
  frogs.erase(std::remove_if(frogs.begin(), frogs.end(), [](const Frog& f) { return f.dead; }), frogs.end());
}
static std::string frogPose(const Frog& fr) {
  if (fr.state == "sit") return "frog_sit";
  if (fr.snap > 0 || (fr.state == "rise" && fr.mode == "hunt" && fr.target && std::hypot(fr.target->x - fr.x, fr.target->y - fr.y) < 110)) return "frog_snap";
  if (fr.state == "rise") return std::fmod(fr.kick, 1.f) < 0.3f ? "frog_kick" : "frog_swim";
  return "frog_float";
}

/* ---------- update ---------- */
static void update(float dt) {
  run->time += dt;
  // player control
  float ax = 0, ay = 0;
  const auto& m = I::mouse;
  if (I::held("left")) ax -= 1;
  if (I::held("right")) ax += 1;
  if (I::held("up")) ay -= 1;
  if (I::held("down")) ay += 1;
  if (I::pad.connected) { ax += I::pad.axes[0]; ay += I::pad.axes[1]; }
  float maxV = (300 - P.stage * 15) * (P.dash > 0 ? 2.1f : 1);
  if (P.deadT > 0) {
    P.deadT -= dt;
    if (P.deadT <= 0) {
      if (run->lives <= 0) { gameOver(); return; }
      P.x = W / 2; P.y = SURFACE + 40; P.vx = P.vy = 0; P.inv = 2.5f;
    }
  } else {
    if (P.stun > 0) { P.stun -= dt; ax = ay = 0; }
    if (I::lastDevice == "mouse" && m.inside && P.stun <= 0) {
      float dx = m.x - P.x, dy = m.y - P.y, d = std::hypot(dx, dy);
      float want = std::min(maxV, d * 4);
      float tx = d > 4 ? (dx / d) * want : 0, ty = d > 4 ? (dy / d) * want : 0;
      P.vx += (tx - P.vx) * std::min(1.f, dt * 6); P.vy += (ty - P.vy) * std::min(1.f, dt * 6);
    } else {
      float l = std::hypot(ax, ay);
      if (l > 1) { ax /= l; ay /= l; }
      P.vx += (ax * maxV - P.vx) * std::min(1.f, dt * 5); P.vy += (ay * maxV - P.vy) * std::min(1.f, dt * 5);
    }
    if ((I::hit("fire") || m.clicked || m.rclicked) && P.dashCool <= 0 && P.stun <= 0) {
      P.dash = 0.3f; P.dashCool = 1.2f; A::sfx("dash"); bubbles(P.x - P.face * P.r, P.y, 10);
      float l = std::hypot(P.vx, P.vy);
      if (l == 0) l = 1;
      P.vx += (P.vx / l) * 300; P.vy += (P.vy / l) * 300;
    }
    P.dash = std::max(0.f, P.dash - dt); P.dashCool = std::max(0.f, P.dashCool - dt);
    P.x = U::clamp(P.x + P.vx * dt, P.r, W - P.r); P.y = U::clamp(P.y + P.vy * dt, SURFACE + P.r * 0.5f, FLOOR - P.r * 0.4f);
    if (std::fabs(P.vx) > 20) P.face = P.vx > 0 ? 1.f : -1.f;
    P.tilt = U::clamp(P.vy / 900, -0.35f, 0.35f) * P.face;
    P.inv = std::max(0.f, P.inv - dt);
  }
  P.r += (STAGE_R[P.stage] - P.r) * std::min(1.f, dt * 4);
  P.chainT -= dt;
  if (P.chainT <= 0) P.chain = 0;
  P.chomp = std::max(0.f, P.chomp - dt);
  P.blinkT -= dt;
  if (P.blinkT < 0) { P.blink = !P.blink; P.blinkT = P.blink ? 0.12f : U::rand(2, 4); }
  P.crown = P.stage == 3;
  P.wagSpeed = 8 + std::hypot(P.vx, P.vy) / 30;
  // mouth opens near something edible
  bool nearFood = false;
  // fish
  if (U::random() < dt / L->spawn) spawnFish(false);
  float mouthX = P.x + P.face * P.r * 0.85f, mouthY = P.y + P.r * 0.1f;
  for (size_t i = 0; i < fish.size(); i++) {
    FishP fp = fish[i];
    Fish& f = *fp;
    if (f.dead) continue;
    f.t += dt;
    const Species& sp = *f.sp;
    float dx = P.x - f.x, dy = P.y - f.y, d = std::hypot(dx, dy);
    bool bigger = sp.c > P.stage, alive = P.deadT <= 0;
    float tvx = f.face * f.speed, tvy = std::sin(f.t * 1.3f + f.ph) * 20;
    f.angry = false;
    if (alive && bigger && d < 300 + sp.c * 30 && U::sign(dx) == f.face && P.inv <= 0) {
      // predator: chase
      float k = f.speed * 1.25f; tvx = (dx / d) * k; tvy = (dy / d) * k; f.angry = true; f.mouth = std::min(1.f, f.mouth + dt * 3);
    } else if (alive && !bigger && d < 170 + P.r && sp.c < 5) {
      // prey: flee
      float k = f.speed * 1.35f; tvx = -(dx / d) * k; tvy = -(dy / d) * k * 0.8f; nearFood = nearFood || d < P.r * 2.5f;
      if (sp.puffer && d < 140 + P.r && f.puffed < 1) { if (f.puffed < 0.05f) A::sfx("puff"); f.puffed = std::min(1.f, f.puffed + dt * 4); }
    } else f.mouth = std::max(0.f, f.mouth - dt * 2);
    if (sp.puffer && f.puffed > 0 && d > 220 + P.r) f.puffed = std::max(0.f, f.puffed - dt * 0.6f);
    if (f.puffed > 0.5f) { tvx *= 0.2f; tvy *= 0.2f; }
    f.vx += (tvx - f.vx) * std::min(1.f, dt * 2.5f); f.vy += (tvy - f.vy) * std::min(1.f, dt * 2.5f);
    f.x += f.vx * dt; f.y = U::clamp(f.y + f.vy * dt, SURFACE + f.r * 0.6f, FLOOR - f.r * 0.5f);
    if (std::fabs(f.vx) > 15) f.face = f.vx > 0 ? 1.f : -1.f;
    f.tilt = U::clamp(f.vy / 600, -0.3f, 0.3f) * f.face;
    f.lookX = dx / (d + 1) * f.face; f.lookY = dy / (d + 1);
    f.blinkT -= dt;
    if (f.blinkT < 0) { f.blink = !f.blink; f.blinkT = f.blink ? 0.12f : U::rand(2, 5); }
    if (f.x < -200 || f.x > W + 200) f.dead = true;
    // collisions with the player
    if (!alive) continue;
    float ew = sp.c == 5 || sp.lng > 0 ? f.r * (sp.lng > 0 ? sp.lng : 1) : f.r;
    if (!bigger && sp.c < 5) {
      float md = std::hypot(mouthX - f.x, mouthY - f.y);
      if (f.puffed > 0.5f && d < P.r + f.r * 1.4f) {
        A::sfx("boing"); P.vx = U::sign(dx) * 320; P.vy = U::sign(dy) * 200; P.stun = 0.4f;
        pops.push_back({f.x, f.y - 30, "BOING!", "#ffd040", 0, 34});
        if (U::random() < 0.4f) A::say(U::pick(std::vector<std::string>{"Too spiky!", "Ouch, prickly!"}), {1.2f});
      } else if (md < f.r * 0.9f + P.r * 0.45f) eat(sp, f.x, f.y, f.r, f.face, f.dead);
    } else if (bigger && P.inv <= 0) {
      float fmx = f.x + f.face * ew * 0.85f, fmy = f.y + f.r * 0.1f;
      if (std::hypot(fmx - P.x, fmy - P.y) < P.r * 0.8f + f.r * 0.35f) { if (SDL_getenv("DD_LOG")) std::fprintf(stderr, "  eaten by %s\n", f.kind.c_str()); f.mouth = 1; f.chomp = 0.3f; playerDies("fish"); f.smile = true; }
    }
  }
  fish.erase(std::remove_if(fish.begin(), fish.end(), [](const FishP& f) { return f->dead; }), fish.end());
  updateFrogs(dt, mouthX, mouthY);
  P.mouth += ((P.chomp > 0 ? (std::sin(P.chomp * 40) > 0 ? 1.f : 0.2f) : nearFood ? 0.7f : 0.1f) - P.mouth) * std::min(1.f, dt * 14);
  // hazards
  for (auto& h : hazards) {
    if (h.kind == "jelly") {
      h.y += std::sin(run->time * 0.8f + h.ph) * 30 * dt - (std::sin(run->time * 3 + h.ph) > 0.6f ? 40 * dt : -12 * dt);
      h.x += std::sin(run->time * 0.3f + h.ph) * 20 * dt;
      h.y = U::clamp(h.y, SURFACE + 40, FLOOR - 80);
      if (P.deadT <= 0 && P.inv <= 0 && P.stun <= 0 && std::hypot(P.x - h.x, P.y - h.y - 10) < P.r * 0.8f + h.r) {
        if (!cheat) { P.stun = 1.4f; P.chain = 0; }
        A::sfx("stun"); P.vx = U::sign(P.x - h.x) * 260; P.vy = 160; P.inv = 1.6f;
        pops.push_back({P.x, P.y - 50, "ZAP!", "#ff80e0", 0, 40});
        A::say(U::pick(std::vector<std::string>{"Ouch, jelly!", "Zzzap! Shocking!", "That stings!"}), {1.2f});
      }
    } else if (h.kind == "mine") {
      auto blast = [&](int n, float v, float r0, float r1, float l0, float l1) {
        for (int i = 0; i < n; i++) { Part p; p.k = FIRE; p.x = h.x; p.y = h.y; p.vx = U::rand(-v, v); p.vy = U::rand(-v, v); p.r = U::rand(r0, r1); p.life = U::rand(l0, l1); parts.push_back(p); }
      };
      if (!h.boom && P.deadT <= 0 && std::hypot(P.x - h.x, P.y - h.y) < P.r * 0.8f + h.r) {
        h.boom = true; blast(30, 300, 6, 16, 0.4f, 0.9f); bubbles(h.x, h.y, 30, 30);
        if (cheat) A::sfx("boom");
        playerDies("mine"); Main::shake = 20; h.respawn = 6;
      }
      // mines also blow up fish swimming into them
      if (!h.boom)
        for (auto& f : fish)
          if (!f->dead && std::hypot(f->x - h.x, f->y - h.y) < f->r * 0.7f + h.r) {
            f->dead = true; h.boom = true; h.respawn = 5; A::sfx("boom"); bubbles(h.x, h.y, 25, 30); blast(20, 250, 6, 14, 0.4f, 0.8f);
            break;
          }
      if (h.boom) { h.respawn -= dt; if (h.respawn <= 0) h.boom = false; }
    }
  }
  // oysters
  for (auto& o : oysters) {
    o.t += dt;
    float target = std::sin(o.t * 0.9f) > 0.2f ? 1.f : 0.f;
    o.open += (target - o.open) * std::min(1.f, dt * 3);
    if (!o.pearl && U::random() < dt * 0.05f) o.pearl = true;
    if (o.pearl && o.open > 0.5f && P.deadT <= 0 && std::hypot(mouthX - o.x, mouthY - (o.y - 6)) < P.r * 0.6f + 12) {
      o.pearl = false; run->levelPearls++;
      long long pts = addScore(500);
      A::sfx("pearl");
      pops.push_back({o.x, o.y - 50, "PEARL +" + std::to_string(pts), "#e8e0ff", 0, 32});
      A::say(U::pick(std::vector<std::string>{"Shiny!", "Ooh, a pearl!", "Treasure!"}), {1.3f});
      for (int i = 0; i < 12; i++) { Part p; p.k = STAR; p.x = o.x; p.y = o.y - 10; p.vx = U::rand(-120, 120); p.vy = U::rand(-200, -40); p.r = U::rand(4, 8); p.life = 0.8f; parts.push_back(p); }
    }
  }
  // particles and popups
  for (auto& p : parts) {
    p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.k == BUB) p.vy -= 40 * dt;
    if (p.k == BONES) p.rot += p.vr * dt;
    if (p.k == FIRE || p.k == STAR) { p.vx *= 0.95f; p.vy *= 0.95f; }
  }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.t >= p.life; }), parts.end());
  for (auto& p : pops) p.t += dt;
  pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& p) { return p.t >= (p.big ? 1.6f : 1); }), pops.end());
  // player bubble trail
  if (U::random() < dt * (2 + std::hypot(P.vx, P.vy) / 60) && P.deadT <= 0) {
    Part p; p.k = BUB; p.x = P.x - P.face * P.r; p.y = P.y; p.vy = -60; p.r = U::rand(2, 4); p.life = 1.2f; parts.push_back(p);
  }
}

/* ---------- drawing ---------- */
static void starShape(Canvas& ctx, float x, float y, float r) {
  ctx.beginPath();
  for (int i = 0; i < 10; i++) { float a = -U::PI / 2 + (i * U::PI) / 5, rr = i % 2 ? r * 0.45f : r; ctx.lineTo(x + std::cos(a) * rr, y + std::sin(a) * rr); }
  ctx.closePath(); ctx.fill();
}
static void drawBones(Canvas& ctx, float x, float y, float rot, float face, float r, float k) {
  ctx.save(); ctx.translate(x, y); ctx.rotate(rot); ctx.scale(face, 1); ctx.globalAlpha(1 - k);
  ctx.strokeStyle("#ffffff"); ctx.lineWidth(std::max(2.f, r * 0.1f)); ctx.lineCap(BL_STROKE_CAP_ROUND);
  ctx.beginPath(); ctx.moveTo(-r, 0); ctx.lineTo(r * 0.5f, 0); ctx.stroke();
  for (int i = 0; i < 4; i++) { float x2 = -r * 0.7f + i * r * 0.35f; ctx.beginPath(); ctx.moveTo(x2, -r * 0.4f); ctx.lineTo(x2, r * 0.4f); ctx.stroke(); }
  ctx.beginPath(); ctx.arc(r * 0.75f, 0, r * 0.3f, 0, TAU); ctx.stroke();
  ctx.fillStyle("#ffffff"); ctx.beginPath(); ctx.arc(r * 0.8f, -r * 0.05f, r * 0.08f, 0, TAU); ctx.fill();
  ctx.beginPath(); ctx.moveTo(-r, 0); ctx.lineTo(-r * 1.3f, -r * 0.35f); ctx.moveTo(-r, 0); ctx.lineTo(-r * 1.3f, r * 0.35f); ctx.stroke();
  ctx.lineCap(BL_STROKE_CAP_BUTT);
  ctx.restore();
}
static Fish mini(float x, float y, float r, float face, float lookX, float lookY, float ph) {
  Fish f;
  f.sp = &PLAYER_SP; f.player = true; f.x = x; f.y = y; f.r = r; f.face = face; f.lookX = lookX; f.lookY = lookY; f.smile = true; f.ph = ph;
  return f;
}
static void drawHUD(Canvas& ctx, float t) {
  ctx.fillStyle("rgba(5,25,60,0.55)"); ctx.fillRect(0, 0, W, 54);
  UI::txt(ctx, "SCORE " + U::fmt((double)run->score), 20, 28, 30, "#ffffff", Align::Left);
  // growth meter with the stage icons
  float gx = 420, gw = 440, gy = 16, gh = 22;
  const float* goal = L->goal;
  ctx.fillStyle("rgba(0,0,0,0.5)"); ctx.beginPath(); ctx.roundRect(gx, gy, gw, gh, 11); ctx.fill();
  float frac = U::clamp(P.growth / goal[2], 0, 1);
  ctx.fillStyle(linear(gx, 0, gx + gw, 0).stop(0, "#60ff90").stop(0.5, "#ffe040").stop(1, "#ff7a30"));
  ctx.beginPath(); ctx.roundRect(gx, gy, std::max(gh, gw * frac), gh, 11); ctx.fill();
  ctx.strokeStyle(OUT); ctx.lineWidth(3); ctx.beginPath(); ctx.roundRect(gx, gy, gw, gh, 11); ctx.stroke();
  for (int s = 0; s < 3; s++) {
    float x = gx + (gw * goal[s]) / goal[2];
    ctx.strokeStyle("#ffffff"); ctx.lineWidth(2); ctx.beginPath(); ctx.moveTo(x, gy); ctx.lineTo(x, gy + gh); ctx.stroke();
    Fish m = mini(x - 10, gy + gh + 2, 7.f + s * 3, 1, 1, 0, (float)s);
    ctx.save(); ctx.globalAlpha(P.stage > s || P.growth >= goal[s] ? 1 : 0.45); drawFish(ctx, m, t); ctx.restore();
  }
  UI::bodyText(ctx, "GROWTH", gx - 14, 28, 18, "#d8f4ff", Align::Right);
  // frenzy meter
  float fx = 880, fw = 150;
  UI::bodyText(ctx, "FRENZY", fx, 28, 18, "#d8f4ff", Align::Left);
  ctx.fillStyle("rgba(0,0,0,0.5)"); ctx.fillRect(fx + 70, 18, fw, 18);
  ctx.fillStyle(P.chain >= 10 ? "#ff60c0" : P.chain >= 5 ? "#ffe040" : "#60c0ff");
  ctx.fillRect(fx + 70, 18, fw * std::min(1.f, P.chain / 10.f) * std::max(0.f, P.chainT / 2.2f) + 0.0001f, 18);
  ctx.strokeStyle(OUT); ctx.lineWidth(2); ctx.strokeRect(fx + 70, 18, fw, 18);
  // lives
  for (int i = 0; i < std::min(6, run->lives); i++) { Fish m = mini(W - 30 - i * 34, 28, 11, -1, 0, 0, (float)i); drawFish(ctx, m, t); }
  UI::bodyText(ctx, "LEVEL " + std::to_string(run->level + 1) + " · " + WORLDS[L->world].name, W / 2, H - 18, 18, "rgba(255,255,255,0.85)");
  if (cheat) {
    ctx.fillStyle("#ffd040"); ctx.beginPath(); ctx.arc(W - 12, H - 12, 4, 0, TAU); ctx.fill();
    UI::bodyText(ctx, "N: skip level", W - 26, H - 12, 15, "rgba(255,208,64,0.85)", Align::Right);
  }
}
static void drawGame(Canvas& ctx, float t) {
  ctx.save();
  if (Main::shake > 0) ctx.translate((U::random() - 0.5f) * Main::shake, (U::random() - 0.5f) * Main::shake);
  drawScene(ctx, L->world, t, false);
  Prof::Scope ps("actors");
  for (auto& o : oysters) Gfx::oyster(ctx, o.x, o.y, o.open, o.pearl, t);
  for (auto& h : hazards) { if (h.kind == "jelly") Gfx::jelly(ctx, h.x, h.y, h.r, h.ph, t); else if (!h.boom) Gfx::mine(ctx, h.x, h.y, h.r, h.ph, t); }
  for (auto& fr : frogs) Gfx::frog(ctx, fr.x, fr.y, fr.r, fr.face, fr.rot, fr.state == "sit", fr.t, frogPose(fr), frogEdible(fr) ? "rgba(90,255,120,0.9)" : nullptr);
  std::vector<FishP> sorted = fish;
  std::stable_sort(sorted.begin(), sorted.end(), [](const FishP& a, const FishP& b) { return a->r < b->r; });
  for (auto& f : sorted) {
    bool big = f->sp->c > P.stage;
    drawFish(ctx, *f, t, f->sp->c >= 5 ? nullptr : big ? "rgba(255,60,60,0.9)" : "rgba(90,255,120,0.9)");
  }
  // player
  if (P.deadT <= 0) {
    if (!(P.inv > 0 && (int)std::floor(t * 12) % 2 == 0)) drawFish(ctx, P, t, cheat ? "rgba(255,220,80,0.9)" : nullptr);
    if (P.inv > 1.5f || play->t < 3) {
      float a = 0.5f + 0.5f * std::sin(t * 8);
      ctx.fillStyle(rgba(255, 255, 255, a)); ctx.beginPath(); ctx.moveTo(P.x, P.y - P.r - 14); ctx.lineTo(P.x - 12, P.y - P.r - 34); ctx.lineTo(P.x + 12, P.y - P.r - 34); ctx.closePath(); ctx.fill();
      ctx.strokeStyle(OUT); ctx.lineWidth(3); ctx.stroke();
    }
    if (P.stun > 0) { ctx.fillStyle("#ffe040"); for (int i = 0; i < 3; i++) { float a = t * 6 + (i * TAU) / 3; starShape(ctx, P.x + std::cos(a) * P.r, P.y - P.r - 10 + std::sin(a) * 8, 7); } }
  }
  // particles
  for (auto& p : parts) {
    float k = p.t / p.life;
    if (p.k == BUB) { ctx.strokeStyle(rgba(255, 255, 255, 0.8f * (1 - k))); ctx.lineWidth(1.5); ctx.beginPath(); ctx.arc(p.x + std::sin(p.t * 8) * 3, p.y, p.r, 0, TAU); ctx.stroke(); }
    else if (p.k == BONES) drawBones(ctx, p.x, p.y, p.rot, p.face, p.r, k);
    else if (p.k == FIRE) { ctx.fillStyle(rgba(255, (int)(150 + U::random() * 100), 40, 1 - k)); ctx.beginPath(); ctx.arc(p.x, p.y, p.r * (1 + k), 0, TAU); ctx.fill(); }
    else if (p.k == STAR) { ctx.fillStyle(rgba(255, 255, 220, 1 - k)); starShape(ctx, p.x, p.y, p.r); }
  }
  // abyss darkness around the player
  if (L->world == 4) {
    ctx.fillStyle(radial(P.x, P.y, P.r * 2, P.x, P.y, 330 + P.stage * 30.f).stop(0, "rgba(0,0,10,0)").stop(1, "rgba(0,0,10,0.8)"));
    ctx.fillRect(0, 0, W, H);
    for (auto& f : fish)
      if (f->sp->lure) {
        float lx = f->x + f->face * f->r * 1.3f, ly = f->y - f->r * 0.75f;
        ctx.fillStyle(radial(lx, ly, 0, lx, ly, 90).stop(0, "rgba(255,255,160,0.35)").stop(1, "rgba(255,255,160,0)"));
        ctx.fillRect(f->x - 150, f->y - 150, 300, 300);
      }
  }
  // popups
  for (auto& p : pops) {
    float k = p.t / (p.big ? 1.6f : 1), sc = k < 0.15f ? 0.5f + k * 3.3f : 1;
    ctx.save(); ctx.translate(p.x, p.y - k * 40); ctx.rotate(p.rot); ctx.scale(sc, sc); ctx.globalAlpha(k > 0.75f ? (1 - k) * 4 : 1);
    UI::txt(ctx, p.text, 0, 0, p.size, p.col.c_str());
    ctx.restore();
  }
  ctx.restore();
  drawHUD(ctx, t);
}

/* ---------- states ---------- */
struct Intro : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0;
    const World& w = WORLDS[L->world];
    A::playSong(w.song); Main::setCursor(false);
    std::string line = run->level == 0 ? "Eat, or be eaten!"
                                       : U::pick(std::vector<std::string>{"Level " + std::to_string(run->level + 1) + ". Dinner time!", "Level " + std::to_string(run->level + 1) + ". All you can eat!",
                                                                          "Level " + std::to_string(run->level + 1) + ". Bon appetit!", std::string("Welcome to the ") + w.name + "!"});
    Main::later(0.3f, [line] { A::say(line, {0.9f, 1, true}); });
  }
  void input(float) override { if (t > 0.6f && (I::hit("confirm") || I::hit("fire") || I::mouse.clicked)) t = 99; }
  void update(float dt) override { t += dt; if (t > 2.8f) Main::setState("play"); }
  void draw(Canvas& ctx) override {
    drawScene(ctx, L->world, t, false);
    float k = std::min(1.f, t * 3);
    ctx.save(); ctx.translate(W / 2, H / 2 - 40); ctx.scale(k, k);
    UI::panel(ctx, -360, -130, 720, 260);
    UI::txt(ctx, "LEVEL " + std::to_string(run->level + 1), 0, -70, 70, "#ffe040");
    std::string name = WORLDS[L->world].name;
    for (auto& c : name) c = (char)std::toupper((unsigned char)c);
    UI::txt(ctx, name, 0, 10, 46, "#ffffff");
    UI::bodyText(ctx, WORLDS[L->world].sub, 0, 70, 24, "#d8f4ff");
    ctx.restore();
  }
};

PlayState::PlayState() {
  auto fixed = [](const char* s) { return std::function<std::string()>([s] { return std::string(s); }); };
  pauseMenu.items = {
    {fixed("RESUME"), [this] { paused = false; Main::setCursor(false); }, nullptr, nullptr},
    {fixed("SKIP LEVEL"), [this] { paused = false; Main::setCursor(false); skipLevel(); }, nullptr, [] { return !cheat; }},
    {fixed("HOW TO PLAY"), [] { Arg a; a.back = "play"; Main::setState("controls", a); }, nullptr, nullptr},
    {fixed("OPTIONS"), [] { Arg a; a.back = "play"; Main::setState("options", a); }, nullptr, nullptr},
    {fixed("QUIT TO TITLE"), [this] { paused = false; Main::setState("title"); }, nullptr, nullptr}};
  pauseMenu.y = 300;
}
void PlayState::input(float) {
  if (paused) {
    if (I::hit("pause") && t > 0) { paused = false; Main::setCursor(false); return; }
    UI::menuInput(pauseMenu);
    return;
  }
  if (I::hit("pause")) pause();
  if (cheat && I::pressed.count("KeyN")) skipLevel();  // cheat: next level
}
void PlayState::update(float dt) {
  if (paused) return;
  t += dt; Main::shake = std::max(0.f, Main::shake - dt * 40);
  if (!over) DD::update(dt);
  if (done && (doneT -= dt) <= 0 && Main::state == "play") Main::setState("levelclear");
}
void PlayState::draw(Canvas& ctx) {
  drawGame(ctx, t);
  if (paused) {
    ctx.fillStyle("rgba(5,20,50,0.65)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "PAUSED", W / 2, 210, 80, "#ffe040");
    UI::menuDraw(ctx, pauseMenu, (float)Main::clock());
  }
}

struct LevelClear : State {
  float t = 0; long long bonus = 0, timeBonus = 0;
  void enter(const Arg&) override {
    t = 0;
    timeBonus = std::max(0LL, (long long)std::round((150 - run->time) * 50 / 10) * 10);
    bonus = timeBonus + run->levelFrenzy * 1000LL;
    addScore(bonus);
    A::playSong("clear"); Main::setCursor(true);
  }
  void input(float) override { if (t > 1 && (I::hit("confirm") || I::hit("fire") || I::mouse.clicked)) next(); }
  void next() {
    if (run->level + 1 >= (int)LEVELS.size()) { run->won = true; Main::setState("ending"); return; }
    startLevel(run->level + 1);
  }
  void update(float dt) override { t += dt; if (t > 7) next(); }
  void draw(Canvas& ctx) override {
    drawScene(ctx, L->world, t + 10, false);
    ctx.fillStyle("rgba(5,20,50,0.4)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "LEVEL COMPLETE!", W / 2, 120, 76, "#ffe040");
    UI::panel(ctx, W / 2 - 330, 190, 660, 330);
    const std::pair<std::string, std::string> rows[5] = {{"Fish eaten", std::to_string(run->levelEaten)}, {"Frenzies", std::to_string(run->levelFrenzy) + " × 1,000"},
                                                         {"Pearls", std::to_string(run->levelPearls)}, {"Speed bonus", U::fmt((double)timeBonus)},
                                                         {"Total bonus", run->cheated ? "no points" : U::fmt((double)bonus)}};
    for (int i = 0; i < 5; i++)
      if (t > 0.3f + i * 0.3f) {
        UI::bodyText(ctx, rows[i].first, W / 2 - 280, 240 + i * 56.f, 30, "#d8f4ff", Align::Left);
        UI::txt(ctx, rows[i].second, W / 2 + 280, 240 + i * 56.f, 34, i == 4 ? "#ffe040" : "#ffffff", Align::Right);
      }
    Fish m = mini(W / 2, 600, 40, 1, 1, 0, 0);
    m.mouth = std::max(0.f, std::sin(t * 6)); m.tilt = std::sin(t * 3) * 0.2f; m.crown = true; m.wagSpeed = 12;
    drawFish(ctx, m, t);
    if (t > 1) UI::bodyText(ctx, "Click or press a button", W / 2, 680, 22, "#d8f4ff");
  }
};
struct GameOver : State {
  float t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(float) override { if (t > 1.5f && (I::hit("confirm") || I::hit("fire") || I::mouse.clicked)) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 8) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawScene(ctx, L->world, t, false);
    ctx.fillStyle("rgba(5,10,30,0.55)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "GAME OVER", W / 2, 230, 100, "#ff6a5a");
    UI::txt(ctx, "SCORE " + U::fmt((double)run->score), W / 2, 340, 48, "#ffffff");
    UI::bodyText(ctx, std::to_string(run->eaten) + " fish eaten · " + std::to_string(run->frenzies) + " frenzies · reached level " + std::to_string(run->level + 1), W / 2, 400, 26, "#d8f4ff");
    drawBones(ctx, W / 2, 520 + std::sin(t * 2) * 10, std::sin(t) * 0.2f, 1, 50, 0);
  }
};
struct Ending : State {
  float t = 0;
  void enter(const Arg&) override {
    t = 0; A::playSong("title"); A::say("Congratulations! You are the king of the deep. Burp!", {0.9f, 1, true}); addScore(25000); Main::setCursor(true);
  }
  void input(float) override { if (t > 2 && (I::hit("confirm") || I::hit("fire") || I::mouse.clicked)) UI::finishRun(); }
  void update(float dt) override { t += dt; if (t > 25) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawScene(ctx, 0, t, true);
    attract(ctx, t);
    UI::txt(ctx, "KING OF THE DEEP!", W / 2, 140, 84, "#ffe040");
    Fish m = mini(W / 2, 360, 90, std::sin(t * 0.5f) > 0 ? 1.f : -1.f, 0, -0.5f, 0);
    m.mouth = std::max(0.f, std::sin(t * 4)) * 0.6f; m.tilt = std::sin(t * 2) * 0.15f; m.crown = true; m.wagSpeed = 10;
    drawFish(ctx, m, t);
    UI::txt(ctx, "FINAL SCORE " + U::fmt((double)run->score), W / 2, 540, 48, "#ffffff");
    UI::bodyText(ctx, "You ate your way through all five worlds. +25,000 bonus", W / 2, 596, 26, "#d8f4ff");
    if (t > 2) UI::bodyText(ctx, "Click or press a button", W / 2, 670, 22, "#d8f4ff");
  }
};

std::string stageLabel() { return run->won ? "ALL" : std::to_string(run->level + 1); }
void onCheat(bool on) { if (on && run) run->cheated = true; }
bool paused() {
  if (Main::state == "play") return play && play->paused;
  return (Main::state == "options" || Main::state == "controls") && UI::fromPlay();
}
void pausePlay() { if (play && Main::state == "play") play->pause(); }

void initGame() {
  initSpecies();
  initLevels();
  for (int i = 0; i < 22; i++) {
    float x = U::random() * W, y = 120 + U::random() * 380, s = 0.4f + U::random() * 0.4f, spd = 20 + U::random() * 40, d = U::random() < 0.5f ? 1.f : -1.f, ph = U::random() * 6;
    bgFish.push_back({x, y, s, spd, d, ph});
  }
  for (int i = 0; i < 40; i++) {
    float x = U::random() * W, y = U::random() * H, r = 2 + U::random() * 5, spd = 30 + U::random() * 60, ph = U::random() * 6;
    ambBubbles.push_back({x, y, r, spd, ph});
  }
  play = new PlayState();
  registerState("intro", new Intro());
  registerState("play", play);
  registerState("levelclear", new LevelClear());
  registerState("gameover", new GameOver());
  registerState("ending", new Ending());
}

/* ---------- test hooks ---------- */
namespace Test {
void level(int n) { if (!run) { run = std::make_unique<Run>(); } startLevel(n); }
void grow(int stage) { P.stage = stage; P.r = STAGE_R[stage]; }
int fishCount() { return (int)fish.size(); }
void autopilot(float dt);
std::string info() {
  if (!run) return "";
  char b[200];
  std::snprintf(b, sizeof b, "level %d, stage %d, growth %.0f/%.0f, lives %d, score %lld, fish %d, eaten %d", run->level + 1, P.stage, P.growth, L ? L->goal[2] : 0.f, run->lives, run->score, (int)fish.size(), run->eaten);
  return b;
}
// a simple autopilot for test runs: chase the nearest edible fish (aiming ahead of it, dashing when close),
// keep away from bigger fish that face the diner and from hazards
void autopilot(float) {
  if (!run || !L || Main::state != "play" || P.deadT > 0) return;
  float bx = W / 2, by = H / 2, best = 1e9f, fx = 0, fy = 0, tvx = 0, tvy = 0;
  for (auto& f : fish) {
    float d = std::max(1.f, std::hypot(f->x - P.x, f->y - P.y));
    if (f->sp->c > P.stage) {
      bool facing = U::sign(P.x - f->x) == f->face;
      if (d < (facing ? 320 : 170) + f->r) { fx += (P.x - f->x) / d; fy += (P.y - f->y) / d; }
    } else if (f->sp->c < 5 && f->puffed < 0.3f && f->x > 20 && f->x < W - 20 && d < best) { best = d; bx = f->x; by = f->y; tvx = f->vx; tvy = f->vy; }
  }
  for (auto& fr : frogs) if (frogEdible(fr)) { float d = std::hypot(fr.x - P.x, fr.y - P.y); if (d < best) { best = d; bx = fr.x; by = fr.y; tvx = fr.vx; tvy = fr.vy; } }
  for (auto& h : hazards) { float d = std::max(1.f, std::hypot(h.x - P.x, h.y - P.y)); if (d < 150 + P.r) { fx += (P.x - h.x) / d * 1.5f; fy += (P.y - h.y) / d * 1.5f; } }
  float lead = std::min(0.5f, best / 400);
  bool flee = fx != 0 || fy != 0;
  I::mouse.x = U::clamp(flee ? P.x + fx * 200 : bx + tvx * lead - P.face * P.r * 0.6f, 30, W - 30);
  I::mouse.y = U::clamp(flee ? P.y + fy * 200 : by + tvy * lead, SURFACE + 20, FLOOR - 20);
  I::mouse.inside = true;
  I::lastDevice = "mouse";
  if (!flee && best < 110 && P.dashCool <= 0) I::mouse.clicked = true;
}
}  // namespace Test
}  // namespace DD
