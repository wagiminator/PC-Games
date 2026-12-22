// DREAMHOP (native): drawing - sprites, particles, lettering, the parallax scenery and the ground (counterpart of gfx.js)
#pragma once
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "assets.h"
#include "canvas.h"
#include "rules.h"

struct SDL_Renderer;
struct SDL_FRect;

namespace DH {
/* The large calm pictures behind everything (skies, hills, title, story, map) are handed to the graphics card and lie
   under the picture that the processor draws. Without a graphics card (test runs) they are painted like the rest. */
namespace Back {
extern bool gpu;
uint64_t newId();
void init(SDL_Renderer* r);
void begin(Canvas* main);          // start of a frame
void image(Canvas& g, const Img& im, double x, double y, double w, double h, double alpha = 1);
void upload(Img& im, bool drop);   // onto the graphics card at once; drop: frees the copy in the main memory
void forget(uint64_t id);
void present(SDL_Renderer* r, const SDL_FRect& dst);
void shutdown();
void reset();                      // the graphics card has lost its pictures
}

namespace Gfx {
// how a sprite is drawn, written like Op().S(1.1).R(rot).A(alpha)
struct Op {
  double sx = 1, sy = 1, s = 1, rot = 0, a = 1;
  Op& X(double v) { sx = v; return *this; }
  Op& Y(double v) { sy = v; return *this; }
  Op& S(double v) { s = v; return *this; }
  Op& R(double v) { rot = v; return *this; }
  Op& A(double v) { a = v; return *this; }
};
void spr(Canvas& g, int id, double x, double y);
void spr(Canvas& g, int id, double x, double y, const Op& o);
inline void spr(Canvas& g, const std::string& n, double x, double y) { spr(g, As::find(n), x, y); }
inline void spr(Canvas& g, const std::string& n, double x, double y, const Op& o) { spr(g, As::find(n), x, y, o); }
inline int fr(const std::string& n, double t, double fps = 12) { return As::frame(n, t, fps); }
void size(int id, double& w, double& h);
// the shape of a sprite in one colour (hit, frozen)
void flash(Canvas& g, int id, double x, double y, const Op& o, uint32_t rgb = 0xFFFFFF, double a = 0.8);
void dropFlashes();
void glow(Canvas& g, double x, double y, double r, uint32_t rgb, double a = 1);
// lettering in Lilita One with a dark outline
void text(Canvas& g, const std::string& s, double x, double y, double size, const char* col = "#ffffff", Align align = Align::Center, double a = 1, const char* out = "#3a1450");

/* ---------- particles ---------- */
enum class PK { Spark, Star, Puff, Spr, Ring, Bit, Drop, Bub, Piece, Text };
struct Part {
  PK k = PK::Spark;
  double x = 0, y = 0, vx = 0, vy = 0, g = 0, t = 0, l = 0.6, r = 0, vr = 0, s = 1;
  std::string n, tx;             // sprite, text
  uint32_t c = 0; bool hasC = false;
  double an = 0, grow = 0; bool flat = false;
  double _x = NaN, _y = NaN;
};
extern std::vector<Part> parts;
void add(const Part& p);
void fx(const std::string& n, double x, double y, double a = NaN);
void fxText(double x, double y, const std::string& s);
void updateParts(double dt);
void drawParts(Canvas& g, BLRgba32 bitCol);

/* ---------- colour moods of the fifteen levels ---------- */
struct Mood { const char* haze; const char* hills[3]; const char* tint; double tintA; const char* air; bool dusk; };
extern const Mood MOOD[15];
extern const char* const LIQ[5][2];
extern const std::vector<std::vector<std::string>> SMALL;

/* ---------- scenery: painted sky and layers of hills, landmarks and plants ---------- */
struct Scene {
  int n = 0, wi = 0;
  const Mood* mood = nullptr;
  bool tall = false, air = false;
  double res = 1;  // pixels per logical pixel of the layers
  struct Layer { Img im; double f; };
  std::vector<Layer> layers;
  Img front;
  struct Mote { double x, y, d, ph, q; };
  std::vector<Mote> motes;
  std::shared_ptr<Level> lv;
  ~Scene();
  void back(Canvas& g, double cx, double cy, double t, double prog) const;
  void airDraw(Canvas& g, double cx, double cy, double t) const;
  void frontDraw(Canvas& g, double cx, double cy) const;
};
// the pictures a scene is painted from: taken by the main thread, so that another thread can paint
struct Snapshot { std::vector<BLImage> pages; BLImage tex, cap; };
Snapshot snapshot(int world);
std::unique_ptr<Scene> buildScene(std::shared_ptr<Level> lv, const Snapshot& snap, double res);

/* ---------- the ground: painted into chunks that are kept ---------- */
class Ground {
 public:
  Ground(std::shared_ptr<Level> lv);
  void draw(Canvas& g, double cx, double cy);
  void ledge(Canvas& g, double x, double y, int n);
  void dirty(int c, int r);
 private:
  struct Chunk { BLImage img; bool any = false; uint64_t used = 0; };
  std::shared_ptr<Level> lv;
  int wi, w, h;
  double sc = 0;
  std::vector<uint8_t> depth, seen;
  std::unordered_map<int64_t, Chunk> chunks;
  uint64_t clock = 0;
  int wait = 0;
  int id(int c, int r) const;
  void capPattern(BLPattern& p, double y) const;
  void capStrip(BLContext& g, double x, double x1, double y, double sl = 0) const;
  Chunk paint(int cx, int cy) const;
  Chunk& get(int x, int y);
};
}  // namespace Gfx
}  // namespace DH
