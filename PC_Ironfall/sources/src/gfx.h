// IRONFALL (native): pictures (assets.js), sprite drawing, particles and explosions (gfx.js)
#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <vector>
#include "canvas.h"

namespace IR {
/* ---------- layers drawn by the graphics card ----------
   The backdrops and the painted pieces of the map lie behind the picture that the CPU draws. Without a graphics card
   (software renderer, test runs) the same calls draw into the picture itself. Coordinates follow the canvas's transform. */
namespace Back {
extern bool gpu;
void init(SDL_Renderer* r);
void begin(Canvas* main);                                                           // start of a frame
void image(Canvas& g, const Img& im, double x, double y, double w, double h);       // pixel art, never smoothed
void rect(Canvas& g, BLRgba32 c, double x, double y, double w, double h);
void glow(Canvas& g, uint32_t rgb, double x, double y, double r, double a);
void forget(uint64_t id);
void present(SDL_Renderer* r, const SDL_FRect& dst, double scale);
void reset();                                                                       // the graphics card has lost its pictures
uint64_t newId();
}

/* ---------- pictures ---------- */
namespace As {
constexpr double PX = 1.6;  // world pixels of one sprite pixel
struct Sprite { int page, x, y, w, h; double ax, ay; };
bool load(const std::string& dir);
const Sprite* find(const std::string& name);
const Img& page(int i);
const Img* img(const std::string& name);  // backdrops, textures and pictures, or null
extern std::vector<double> WAIST;
}

struct Tint { uint32_t rgb; double a; const char* key; bool color; };  // color: blend mode "color", otherwise "hue"

namespace Gfx {
struct Snap { double k = 1, x = 0, y = 0; };
extern Snap snap;           // device pixels per world pixel and the camera, set by the game before drawing
struct Op {
  double rot = 0, scale = 1, alpha = 1, white = 0;
  bool flip = false;
  const Tint* tint = nullptr;
  Op& R(double v) { rot = v; return *this; }
  Op& S(double v) { scale = v; return *this; }
  Op& A(double v) { alpha = v; return *this; }
  Op& F(bool v) { flip = v; return *this; }
  Op& Wh(double v) { white = v; return *this; }
  Op& Ti(const Tint* t) { tint = t; return *this; }
};
// a sprite with its anchor (feet of walkers, centre of flyers) at x, y
void spr(Canvas& g, const std::string& name, double x, double y, const Op& o = Op());
void glowAt(Canvas& g, uint32_t rgb, double x, double y, double r, double a = 1, bool hot = false);
void bolt(Canvas& g, double x0, double y0, double x1, double y1, uint32_t rgb, double width, double jag, double seed);
void noAlpha(BLImage& im);
const BLImage& glowImg(uint32_t rgb, bool hot);
}

/* ---------- particles ---------- */
namespace Fx {
enum Kind : uint8_t { glowK, smoke, boom, spark, debris, ring, shaker, dust, bubbleK, drop, textK, shell };
struct P {
  Kind k = glowK;
  double x = 0, y = 0, vx = 0, vy = 0, life = 0.5, max = 0.5, drag = 0, g = 0, size = 0, size2 = 0, a = 0, w = 0, rot = 0, vr = 0, s = 0, st = 0, r = 0, sc = 1, delay = 0, amount = 0, ph = 0;
  uint32_t rgb = 0, col = 0;
  bool hot = false;
  std::string txt;
};
struct Ex { int64_t rgb = -1; int64_t debris = -1; double sc = 0, delay = 0; };  // options of an explosion
extern std::vector<P> list;
extern double shake, flash;
extern uint32_t flashRGB;
void clear();
void add(P p);
void glow(double x, double y, double size, double size2, uint32_t rgb, double life, bool hot = false, double a = 0, double delay = 0);
void explode(double x, double y, double size, const Ex& o = Ex());
void chain(double x, double y, double w, double h, int count, double dur, double size = 36, const Ex& o = Ex());
void hitSpark(double x, double y, uint32_t rgb = 0xffe696, int n = 4);
void dustAt(double x, double y, int n = 6, uint32_t rgb = 0xb4aa96);
void bubble(double x, double y, int n = 3);
void splash(double x, double y, uint32_t rgb, int n = 14);
void text(double x, double y, const std::string& s, uint32_t rgb = 0xfff0a0, double size = 16);
void shellOut(double x, double y, double dir);
void smokeAt(double x, double y, double vx, double vy, double size, double size2, double life, double drag);
void update(double dt);
void draw(Canvas& g);
inline void addShake(double v) { shake = std::max(shake, v); }
}
}  // namespace IR
