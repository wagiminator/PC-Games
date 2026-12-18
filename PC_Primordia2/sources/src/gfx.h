// PRIMORDIA 2 (native): sprites, glow, parallax backgrounds, walls, particles – the counterpart of assets.js and gfx.js
#pragma once
#include <array>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include "canvas.h"

// rock walls left and right of the playfield, given as width at a world coordinate
struct WallDef { float base, amp, scale; };
struct Walls {
  std::shared_ptr<U::Noise1> nl, nr;
  WallDef wd{};
  float raw(const U::Noise1& n, float w) const { return std::max(0.f, wd.base + (U::fbm(n, w / wd.scale, 3) - 0.5f) * 2.6f * wd.amp); }
  void both(float w, float& l, float& r) const;
  float L(float w) const { float l, r; both(w, l, r); return l; }
  float R(float w) const { float l, r; both(w, l, r); return r; }
};
Walls makeWalls(int seed, WallDef wd);

namespace Gfx {
constexpr float TW = 720, TH = 1024;

struct Theme {
  std::string deco;
  Rgb edge, spark;
  int seed = 0;
  std::vector<float> par;  // parallax factors of the layers (bitmap themes: 0.3 / 0.62)
  std::function<void(Canvas&, float, float)> under, fore;
};
struct Tiles {
  bool loaded = false;
  uint64_t used = 0;
  std::map<std::string, std::array<float, 2>> parts;  // what is on disk: part -> logical size
  Img far, mid, tex;
  std::vector<Img> more;
  bool bmp = true;
  BLPattern pat;
  bool patOk = false;
};

extern std::unordered_map<std::string, Img> spr, white, bg;
extern std::map<std::string, Theme> THEMES;
extern std::map<std::string, Tiles> tiles;
// the layers of an age, loaded when needed; only the two ages used last stay in memory
Tiles& tileSet(const std::string& key);
// how many ages stay loaded (2 while playing, all 8 for the flight in the ending)
void keepTiles(int n);
extern std::map<std::string, std::vector<Img>> deco;
extern Img smoke, vignette;
// dark screens in the side panels (x, y, w, h), from top to bottom
extern std::vector<std::array<float, 4>> PANEL_L, PANEL_R;

bool init(const std::string& dataDir);
// loading progress for the loading bar
extern int loadDone, loadTotal;

const Img& glow(Rgb rgb, bool hot = false);
void lamp(Canvas& g, float x, float y, float r, Rgb rgb);
bool has(const std::string& key);
const Img* get(const std::string& key, bool white = false);
void draw(Canvas& ctx, const std::string& key, float x, float y, float rot = 0, float scale = 1, bool white = false, float alpha = 1);
bool drawAt(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale = 1, bool white = false, float rot = 0, bool flipX = false);
void boss(Canvas& ctx, const std::string& key, float x, float y, float ax = 0.5f, float ay = 0.5f, float scale = 1, float flash = 0, float rot = 0);
void segment(Canvas& ctx, const std::string& key, float x1, float y1, float x2, float y2, float thick, float a0 = 0, float a1 = 1, float flash = 0);
void glowAt(Canvas& ctx, Rgb rgb, float x, float y, float r, float a = 1, bool hot = false);

void drawBackground(Canvas& ctx, const std::string& key, float dist, float t);
void drawWalls(Canvas& ctx, const std::string& key, float dist, const Walls& walls, float t);
void drawForeground(Canvas& ctx, const std::string& key, float dist, float t);
}  // namespace Gfx

/* ---------- particles ---------- */
namespace Fx {
enum Kind : uint8_t { GLOW, SPARK, DEBRIS, SMOKE, BUBBLE, RING, TEXT };
struct P {
  Kind k = GLOW;
  float x = 0, y = 0, vx = 0, vy = 0, life = 0.5f, max = 0.5f, drag = 0, g = 0;
  float size = 0, size2 = 0, a = 1, w = 1, rot = 0, vr = 0, s = 0, st = 0, r = 0, p = 0, delay = 0;
  bool hot = false;
  Rgb rgb;
  std::string text;
  float tsize = 16;
};
extern std::vector<P> list;
extern float shake, flash;
extern Rgb flashRGB;
constexpr size_t MAX = 1400;

void clear();
void add(P p);
void glow(float x, float y, float size, float size2, Rgb rgb, float life, bool hot = false, float a = 1, float vx = 0, float vy = 0, float drag = 0);
struct ExplodeOpt { bool tint = false; Rgb rgb; bool noShake = false; };
void explode(float x, float y, float size, ExplodeOpt o = {});
void hitSpark(float x, float y, Rgb rgb = Rgb(255, 230, 150), int n = 4);
void bubbles(float x, float y, int n = 1, float spread = 4);
void text(float x, float y, const std::string& s, Rgb rgb = Rgb(255, 240, 160), float size = 16);
void update(float dt);
void draw(Canvas& ctx);
}  // namespace Fx
