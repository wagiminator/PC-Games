// HELIX DIVER (native): sprites, the backgrounds inside the body, the vessel walls and the particles (counterpart of
// assets.js and gfx.js)
#pragma once
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include "canvas.h"

// floor and ceiling of a stage as functions of the world x (the ceiling may be missing)
struct Terr {
  std::function<float(float)> floor, ceil;
};

namespace Gfx {
struct Theme {
  std::string key, deco, speck = "blood";
  Rgb edge, plank;
  int seed = 0;
  bool cells = false, beat = false, embed = false;
  std::map<std::string, std::string> cellMap;  // drifting cells drawn with other sprites (air bubbles, dust ...)
  BLRgba32 haze;
};
// the layers of a theme, loaded when they are needed (the haze baked in, the rock texture made into two tiles)
struct Layers {
  bool loaded = false;
  uint64_t used = 0;
  Img far, mid, patFloor, patCeil;
};

extern std::unordered_map<std::string, Img> spr, white, bg;
extern std::map<std::string, Theme> THEMES;
extern std::map<std::string, std::vector<Img>> deco;
extern Img smoke, vignette, vignetteRed;
extern float bpm;
extern int loadDone, loadTotal;

bool init(const std::string& dataDir);
Layers& layers(const std::string& theme);
// a full-screen picture (title, shop, ending), loaded on first use
const Img* picture(const std::string& key);
void setHull(int i);

// the heartbeat: "lub-dub" at bpm beats a minute, 0..1
float beat(float t);

const Img& glow(Rgb rgb, bool hot = false);
bool has(const std::string& key);
const Img* get(const std::string& key, bool white = false);
const Img* dark(const std::string& key, float a = 0.45f);
void draw(Canvas& ctx, const std::string& key, float x, float y, float rot = 0, float scale = 1, bool white = false, float alpha = 1);
bool drawAt(Canvas& ctx, const std::string& key, float x, float y, float ax, float ay, float scale = 1, bool white = false, float rot = 0, bool flipX = false);
void boss(Canvas& ctx, const std::string& key, float x, float y, float ax = 0.5f, float ay = 0.5f, float scale = 1, float flash = 0, float rot = 0);
void segment(Canvas& ctx, const std::string& key, float x1, float y1, float x2, float y2, float thick, float a0, float a1, float flash = 0, bool dark = false);
void glowAt(Canvas& ctx, Rgb rgb, float x, float y, float r, float a = 1, bool hot = false);

void drawBackground(Canvas& ctx, const Theme& th, float camX, float t);
void drawTerrain(Canvas& ctx, const Theme& th, float camX, const Terr& terr, float t, const std::function<void(Canvas&)>& under = nullptr);
void drawOverlay(Canvas& ctx, const Theme& th, float camX = 0, float t = 0);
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
extern std::string speck;  // what the specks of a burst look like: "blood", "air", "bile", "lymph"
constexpr size_t MAX = 1300;

void clear();
void add(P p);
void glow(float x, float y, float size, float size2, Rgb rgb, float life, bool hot = false, float a = 1, float vx = 0, float vy = 0, float drag = 0);
struct ExplodeOpt { bool tint = false; Rgb rgb; bool shake = true; };
void explode(float x, float y, float size, ExplodeOpt o = {});
inline ExplodeOpt tinted(Rgb c, bool shake = true) { ExplodeOpt o; o.tint = true; o.rgb = c; o.shake = shake; return o; }
void hitSpark(float x, float y, Rgb rgb = Rgb(255, 230, 150), int n = 4);
void bubbles(float x, float y, int n = 1, float spread = 4);
void bubble(float x, float y, float vx, float vy, float r, float life, float drag, float ph);
void smokePuff(float x, float y, float vx, float vy, float size, float size2, float life, float drag = 0);
void ring(float x, float y, float size, float size2, float life, Rgb rgb, float w);
void spark(float x, float y, float vx, float vy, float life, float drag, Rgb rgb, float w);
void text(float x, float y, const std::string& s, Rgb rgb = Rgb(255, 240, 160), float size = 16);
void update(float dt);
void draw(Canvas& ctx);
}  // namespace Fx
