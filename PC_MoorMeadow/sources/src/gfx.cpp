// MOOR MEADOW: paintings, sprites and the small effects
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include "paths.h"
#include "game.h"
#include "prof.h"

namespace MM {
std::string dataDir = "data";

namespace Gfx {
static std::map<std::string, Sprite> sprites;
static std::map<std::string, Img> paintings;

static void readImg(Img& im, const std::string& path, float w, float h) {
  if (im.img.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing picture %s\n", path.c_str()); return; }
  im.img.convert(BL_FORMAT_PRGB32);
  im.w = w; im.h = h;
}
void init(const std::string& dir) {
  dataDir = dir;
  std::ifstream f(osPath(dir + "/spr/index.txt"));
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string name;
    float w, h, ax, ay;
    if (!(in >> name >> w >> h >> ax >> ay)) continue;
    Sprite& s = sprites[name];
    readImg(s.img, dir + "/spr/" + name + ".png", w, h);
    s.ax = ax; s.ay = ay;
  }
}
const Sprite& sprite(const std::string& name) {
  static Sprite none;
  auto it = sprites.find(name);
  return it == sprites.end() ? none : it->second;
}
const Img& painting(const std::string& name) {
  Img& im = paintings[name];
  if (!im.ok()) readImg(im, dataDir + "/bg/" + name + ".jpg", W, H);
  return im;
}

/* ---------- pictures prepared at the size of the screen, then copied at whole pixels ---------- */
static BLImage scaledOf(const BLImage& src, int w, int h, bool mirror = false, float rot = 0) {
  BLImage out;
  int W2 = rot != 0 ? h : w, H2 = rot != 0 ? w : h;
  out.create(std::max(1, W2), std::max(1, H2), BL_FORMAT_PRGB32);
  BLContext g(out);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.fill_all(BLRgba32(0));
  g.set_comp_op(BL_COMP_OP_SRC_OVER);
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  if (rot != 0) { g.translate(W2 / 2.0, H2 / 2.0); g.rotate(rot); g.translate(-w / 2.0, -h / 2.0); }
  if (mirror) { g.translate(w, 0); g.scale(-1, 1); }
  g.blit_image(BLRect(0, 0, w, h), src);
  g.end();
  return out;
}
static void blitDevice(Canvas& ctx, const BLImage& im, double x, double y, double alpha = 1) {
  ctx.c.save();
  ctx.c.reset_transform();
  ctx.c.set_global_alpha(alpha * ctx.globalAlpha());
  ctx.c.blit_image(BLPointI((int)std::floor(x + 0.5), (int)std::floor(y + 0.5)), im);
  ctx.c.restore();
}
static void toDevice(Canvas& ctx, float x, float y, double& dx, double& dy) {
  const BLMatrix2D& m = ctx.c.final_transform();
  dx = m.m00 * x + m.m10 * y + m.m20;
  dy = m.m01 * x + m.m11 * y + m.m21;
}

/* ---------- a painting filling the screen, drifting very slowly ---------- */
static std::map<std::string, std::pair<double, BLImage>> bgCache;
void scenery(Canvas& ctx, const std::string& name, float t, float dim) {
  PROF("scenery");
  const Img& p = painting(name);
  if (!p.ok()) return;
  double s = ctx.scale();
  const double over = 1.03;
  int dw = (int)std::lround(W * s * over), dh = (int)std::lround(H * s * over);
  auto& c = bgCache[name];
  if (c.first != s) { c.second = scaledOf(p.img, dw, dh); c.first = s; }
  double ox = (dw - W * s) * (0.5 + 0.5 * std::sin(t * 0.02)), oy = (dh - H * s) * (0.5 + 0.5 * std::sin(t * 0.015 + 1));
  blitDevice(ctx, c.second, -ox, -oy);
  if (dim > 0) { ctx.fillStyle(rgba(12, 16, 20, dim)); ctx.fillRect(0, 0, W, H); }
}

void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a) {
  if (a <= 0.003f || r <= 0) return;
  ctx.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(c.r, c.g, c.b, a)).stop(0.45, rgba(c.r, c.g, c.b, a * 0.35f)).stop(1, rgba(c.r, c.g, c.b, 0)));
  ctx.fillRect(x - r, y - r, r * 2, r * 2);
}

/* ---------- sprites at the size of the screen ---------- */
struct SprCache { BLImage img; double ax = 0, ay = 0; };
static std::map<std::string, SprCache> sprCache;
static double sprCacheScale = 0;
static const SprCache* cached(Canvas& ctx, const std::string& name, float h, bool mirror, float rot) {
  const Sprite& s = sprite(name);
  if (!s.img.ok()) return nullptr;
  double sc = ctx.scale();
  if (sprCacheScale != sc) { sprCache.clear(); sprCacheScale = sc; }
  int dh = std::max(2, (int)std::lround(h * sc));
  int ri = (int)std::lround(rot / (U::TAU / 32)) & 31;  // turned in steps of 1/32 of a circle
  char key[96];
  std::snprintf(key, sizeof key, "%s|%d|%d|%d", name.c_str(), dh, (int)mirror, ri);
  auto it = sprCache.find(key);
  if (it == sprCache.end()) {
    double k = (double)dh / s.img.h;
    int dw = std::max(2, (int)std::lround(s.img.w * k));
    SprCache c;
    if (ri == 0) {
      c.img = scaledOf(s.img.img, dw, dh, mirror);
      c.ax = (mirror ? s.img.w - s.ax : s.ax) * k;
      c.ay = s.ay * k;
    } else {
      // turned around the anchor: a square picture with the anchor in the middle
      double ax = (mirror ? s.img.w - s.ax : s.ax) * k, ay = s.ay * k;
      double R = std::ceil(std::max({std::hypot(ax, ay), std::hypot(dw - ax, ay), std::hypot(ax, dh - ay), std::hypot(dw - ax, dh - ay)}));
      int n = (int)(R * 2 + 2);
      c.img.create(n, n, BL_FORMAT_PRGB32);
      BLContext g(c.img);
      g.set_comp_op(BL_COMP_OP_SRC_COPY); g.fill_all(BLRgba32(0)); g.set_comp_op(BL_COMP_OP_SRC_OVER);
      g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
      g.translate(n / 2.0, n / 2.0); g.rotate(ri * U::TAU / 32); g.translate(-ax, -ay);
      if (mirror) { g.translate(dw, 0); g.scale(-1, 1); }
      g.blit_image(BLRect(0, 0, dw, dh), s.img.img);
      g.end();
      c.ax = n / 2.0; c.ay = n / 2.0;
    }
    it = sprCache.emplace(key, std::move(c)).first;
  }
  return &it->second;
}
void sprite(Canvas& ctx, const std::string& name, float x, float y, float h, bool mirror, float alpha) {
  if (alpha <= 0.01f) return;
  const SprCache* c = cached(ctx, name, h, mirror, 0);
  if (!c) return;
  double dx, dy;
  toDevice(ctx, x, y, dx, dy);
  blitDevice(ctx, c->img, dx - c->ax, dy - c->ay, alpha);
}
void spriteRot(Canvas& ctx, const std::string& name, float x, float y, float h, float rot, float alpha) {
  if (alpha <= 0.01f) return;
  rot = std::fmod(rot, U::TAU); if (rot < 0) rot += U::TAU;
  const SprCache* c = cached(ctx, name, h, false, rot);
  if (!c) return;
  double dx, dy;
  toDevice(ctx, x, y, dx, dy);
  blitDevice(ctx, c->img, dx - c->ax, dy - c->ay, alpha);
}

/* ---------- effects ---------- */
struct Fx { float x, y, vx, vy, life, max, r, rot, vr; Rgb c; int kind; std::string s; };
static std::vector<Fx> fx;
void burst(float x, float y, Rgb c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.3f, 1) * speed;
    Fx f{}; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 20; f.max = U::rand(0.5f, 0.9f); f.r = U::rand(1.5f, 3.5f); f.c = c; f.kind = 0;
    fx.push_back(f);
  }
}
void flecks(float x, float y, Rgb c, int n) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(-U::PI * 0.9f, -U::PI * 0.1f), v = U::rand(40, 110);
    Fx f{}; f.x = x + U::rand(-6, 6); f.y = y + U::rand(-4, 4); f.vx = std::cos(a) * v; f.vy = std::sin(a) * v; f.max = U::rand(0.5f, 0.8f);
    f.r = U::rand(2, 3.5f); f.rot = U::rand(U::TAU); f.vr = U::rand(-10, 10); f.c = c; f.kind = 1;
    fx.push_back(f);
  }
}
void floatText(float x, float y, const std::string& s, Rgb c) {
  Fx f{}; f.x = x; f.y = y; f.vy = -26; f.max = 1.6f; f.c = c; f.kind = 2; f.s = s;
  fx.push_back(f);
}
void fxClear() { fx.clear(); }
void fxUpdate(float dt) {
  for (size_t i = 0; i < fx.size();) {
    Fx& f = fx[i];
    f.life += dt;
    if (f.life >= f.max) { fx[i] = fx.back(); fx.pop_back(); continue; }
    if (f.kind == 0) { f.x += f.vx * dt; f.y += f.vy * dt; f.vx *= 0.95f; f.vy = f.vy * 0.95f + 40 * dt; }
    else if (f.kind == 1) { f.x += f.vx * dt; f.y += f.vy * dt; f.vy += 300 * dt; f.rot += f.vr * dt; }
    else { f.y += f.vy * dt; f.vy *= 0.97f; }
    i++;
  }
}
void fxDraw(Canvas& ctx) {
  ctx.save();
  for (auto& f : fx) {
    float k = f.life / f.max, a = 1 - k;
    if (f.kind == 0) {
      ctx.comp(Comp::Lighter);
      glow(ctx, f.x, f.y, f.r * 3.2f, f.c, a * 0.8f);
      ctx.comp(Comp::SourceOver);
    } else if (f.kind == 1) {
      ctx.save(); ctx.translate(f.x, f.y); ctx.rotate(f.rot);
      ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, a * 2.5f)));
      ctx.fillRect(-f.r, -f.r * 0.5f, f.r * 2, f.r);
      ctx.restore();
    } else {
      char col[40]; std::snprintf(col, sizeof col, "rgba(%d,%d,%d,%.2f)", f.c.r, f.c.g, f.c.b, std::min(1.f, a * 2.5f));
      ctx.save();
      ctx.font(800, 18, Family::Sans); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
      ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(4); ctx.strokeStyle(rgba(20, 24, 18, std::min(0.8f, a * 2)));
      ctx.strokeText(f.s, f.x, f.y); ctx.fillStyle(col); ctx.fillText(f.s, f.x, f.y);
      ctx.restore();
    }
  }
  ctx.restore();
}
}  // namespace Gfx
}  // namespace MM
