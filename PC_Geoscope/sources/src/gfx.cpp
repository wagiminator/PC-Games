// GEOSCOPE: paintings, specimen pictures and small effects
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "game.h"
#include "prof.h"

namespace GEO {
std::string dataDir = "data";
std::string Gfx::hex(Rgb c) { char b[16]; std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b); return b; }

namespace Gfx {
static std::map<std::string, Img> images;
static void readImg(Img& im, const std::string& path) {
  if (im.img.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing picture %s\n", path.c_str()); im.w = im.h = -1; return; }
  im.img.convert(BL_FORMAT_PRGB32);
  im.w = (float)im.img.width(); im.h = (float)im.img.height();
}
void init(const std::string& dir) { dataDir = dir; }
const Img& painting(const std::string& name) {
  Img& im = images["bg/" + name];
  if (im.w == 0) readImg(im, dataDir + "/bg/" + name + ".jpg");
  return im;
}
const Img& specimen(const std::string& id) {
  Img& im = images["spec/" + id];
  if (im.w == 0) readImg(im, dataDir + "/spec/" + id + ".png");
  return im;
}

/* ---------- pictures prepared at the size of the screen, then copied at whole pixels ---------- */
static BLImage scaledOf(const BLImage& src, int w, int h) {
  BLImage out;
  out.create(std::max(1, w), std::max(1, h), BL_FORMAT_PRGB32);
  BLContext g(out);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.fill_all(BLRgba32(0));
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  // two halving steps keep large pictures sharp when they are drawn small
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
struct Scaled { int w = 0, h = 0; BLImage img; };
static std::map<const Img*, std::vector<Scaled>> scaledCache;
static const BLImage& scaled(const Img& im, int w, int h) {
  auto& v = scaledCache[&im];
  for (auto& s : v) if (s.w == w && s.h == h) return s.img;
  if (v.size() > 6) v.erase(v.begin());
  // very large reductions in steps (a plain bilinear blit would alias)
  BLImage src = im.img;
  int sw = (int)im.w, sh = (int)im.h;
  while (sw > w * 2 && sh > h * 2) { sw /= 2; sh /= 2; src = scaledOf(src, sw, sh); }
  v.push_back({w, h, scaledOf(src, w, h)});
  return v.back().img;
}
void forget(const Img* im) { scaledCache.erase(im); }
void scenery(Canvas& ctx, const std::string& name, float dim, float t, bool drift) {
  PROF("scenery");
  const Img& p = painting(name);
  if (!p.ok()) { ctx.fillStyle("#1c2230"); ctx.fillRect(0, 0, W, H); return; }
  double s = ctx.scale();
  const double over = drift ? 1.03 : 1.0;
  int dw = (int)std::lround(W * s * over), dh = (int)std::lround(H * s * over);
  const BLImage& b = scaled(p, dw, dh);
  double ox = drift ? (dw - W * s) * (0.5 + 0.5 * std::sin(t * 0.02)) : 0, oy = drift ? (dh - H * s) * (0.5 + 0.5 * std::sin(t * 0.015 + 1)) : 0;
  blitDevice(ctx, b, -ox, -oy);
  if (dim > 0) { ctx.fillStyle(rgba(10, 12, 18, dim)); ctx.fillRect(0, 0, W, H); }
}
void picture(Canvas& ctx, const Img& im, float cx, float cy, float maxW, float maxH, float alpha) {
  if (!im.ok() || alpha <= 0.01f) return;
  float k = std::min(maxW / im.w, maxH / im.h);
  float w = im.w * k, h = im.h * k;
  double s = ctx.scale();
  const BLMatrix2D& m = ctx.c.final_transform();
  int dw = std::max(1, (int)std::lround(w * s)), dh = std::max(1, (int)std::lround(h * s));
  const BLImage& b = scaled(im, dw, dh);
  double x = m.m00 * (cx - w / 2) + m.m20, y = m.m11 * (cy - h / 2) + m.m21;
  blitDevice(ctx, b, x, y, alpha);
}
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a) {
  if (a <= 0.003f || r <= 0) return;
  ctx.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(c.r, c.g, c.b, a)).stop(0.45, rgba(c.r, c.g, c.b, a * 0.35f)).stop(1, rgba(c.r, c.g, c.b, 0)));
  ctx.fillRect(x - r, y - r, r * 2, r * 2);
}

/* ---------- effects ---------- */
struct Fx { float x, y, vx, vy, life, max, r; Rgb c; int kind; std::string s; float size; };
static std::vector<Fx> fx;
void burst(float x, float y, Rgb c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.3f, 1) * speed;
    Fx f{}; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 20; f.max = U::rand(0.5f, 0.9f); f.r = U::rand(1.5f, 3.5f); f.c = c; f.kind = 0;
    fx.push_back(f);
  }
}
void floatText(float x, float y, const std::string& s, Rgb c, float size) {
  Fx f{}; f.x = x; f.y = y; f.vy = -30; f.max = 1.7f; f.c = c; f.kind = 2; f.s = s; f.size = size;
  fx.push_back(f);
}
void fxClear() { fx.clear(); }
void fxUpdate(float dt) {
  for (size_t i = 0; i < fx.size();) {
    Fx& f = fx[i];
    f.life += dt;
    if (f.life >= f.max) { fx[i] = fx.back(); fx.pop_back(); continue; }
    if (f.kind == 0) { f.x += f.vx * dt; f.y += f.vy * dt; f.vx *= 0.95f; f.vy = f.vy * 0.95f + 40 * dt; }
    else { f.y += f.vy * dt; f.vy *= 0.97f; }
    i++;
  }
}
void fxDraw(Canvas& ctx) {
  ctx.save();
  for (auto& f : fx) {
    float a = 1 - f.life / f.max;
    if (f.kind == 0) { ctx.comp(Comp::Lighter); glow(ctx, f.x, f.y, f.r * 3.2f, f.c, a * 0.8f); ctx.comp(Comp::SourceOver); }
    else {
      ctx.save();
      ctx.font(800, f.size, Family::Sans); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
      ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(4); ctx.strokeStyle(rgba(20, 20, 24, std::min(0.8f, a * 2)));
      ctx.strokeText(f.s, f.x, f.y); ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, a * 2.5f))); ctx.fillText(f.s, f.x, f.y);
      ctx.restore();
    }
  }
  ctx.restore();
}
}  // namespace Gfx
}  // namespace GEO
