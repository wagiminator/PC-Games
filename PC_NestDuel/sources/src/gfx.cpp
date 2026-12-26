// NEST DUEL: the painted village, the nest material, the storks and the small effects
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

namespace ND {
std::string dataDir = "data";

namespace Gfx {
static std::map<std::string, Sprite> sprites;
static std::map<std::string, Img> paintings;
static Img tiles[9];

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
  for (int m = 1; m <= 8; m++) readImg(tiles[m], dir + "/tiles/" + MATERIAL[m] + ".png", 1, 1);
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
static BLImage scaledOf(const BLImage& src, int w, int h, bool mirror = false) {
  BLImage out;
  out.create(std::max(1, w), std::max(1, h), BL_FORMAT_PRGB32);
  BLContext g(out);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.fill_all(BLRgba32(0));
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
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
  dx = m.m00 * x + m.m20;
  dy = m.m11 * y + m.m21;
}

/* ---------- the village ---------- */
struct Petal { float x, y, vx, vy, r, rot, vr, ph; };
static std::vector<Petal> petals;
static BLImage bgCache;
static std::string bgName;
static double bgScale = 0;
void scenery(Canvas& ctx, const std::string& name, float t) {
  PROF("scenery");
  const Img& p = painting(name);
  double s = ctx.scale();
  const double over = 1.03;
  int dw = (int)std::lround(W * s * over), dh = (int)std::lround(H * s * over);
  if (bgName != name || bgScale != s) { bgCache = scaledOf(p.img, dw, dh); bgName = name; bgScale = s; }
  double ox = (dw - W * s) * (0.5 + 0.5 * std::sin(t * 0.02)), oy = (dh - H * s) * (0.5 + 0.5 * std::sin(t * 0.015 + 1));
  blitDevice(ctx, bgCache, -ox, -oy);
  // blossom petals drifting over the roofs
  if (petals.empty())
    for (int i = 0; i < 26; i++) petals.push_back({U::rand(W), U::rand(H), U::rand(10, 30), U::rand(14, 30), U::rand(2.5f, 4.5f), U::rand(U::TAU), U::rand(-2, 2), U::rand(U::TAU)});
  ctx.save();
  for (auto& q : petals) {
    ctx.save(); ctx.translate(q.x, q.y); ctx.rotate(q.rot); ctx.scale(1, 0.55f + 0.35f * std::fabs(std::sin(q.ph * 1.7f)));
    ctx.fillStyle(rgba(255, 226, 234, 0.85f));
    ctx.beginPath(); ctx.ellipse(0, 0, q.r, q.r * 0.7f, 0, 0, U::TAU); ctx.fill();
    ctx.restore();
  }
  ctx.restore();
}
static void petalsUpdate(float dt) {
  for (auto& q : petals) {
    q.ph += dt; q.rot += q.vr * dt;
    q.x += (q.vx + std::sin(q.ph) * 18) * dt; q.y += q.vy * dt;
    if (q.y > H + 10) { q.y = -10; q.x = U::rand(W); }
    if (q.x > W + 10) q.x = -10;
  }
}

/* ---------- nest material ---------- */
static BLImage tileCache[9];
static int tileSize = 0;
void tile(Canvas& ctx, int m, float x, float y, float s, float alpha) {
  if (m < 1 || m > 8 || !tiles[m].ok()) return;
  double sc = ctx.scale();
  int ds = (int)std::lround(s * sc);
  if (ds != tileSize) { for (int k = 1; k <= 8; k++) if (tiles[k].ok()) tileCache[k] = scaledOf(tiles[k].img, ds, ds); tileSize = ds; }
  double dx, dy;
  toDevice(ctx, x, y, dx, dy);
  blitDevice(ctx, tileCache[m], dx, dy, alpha);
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
void sprite(Canvas& ctx, const std::string& name, float x, float y, float scale, bool mirror, float alpha) {
  if (alpha <= 0.01f) return;
  const Sprite& s = sprite(name);
  if (!s.img.ok()) return;
  double sc = ctx.scale();
  if (sprCacheScale != sc) { sprCache.clear(); sprCacheScale = sc; }
  int dh = (int)std::lround(s.img.h * scale * sc);
  std::string key = name + (mirror ? "<" : ">") + std::to_string(dh);
  auto it = sprCache.find(key);
  if (it == sprCache.end()) {
    double k = (double)dh / s.img.h;
    SprCache c;
    c.img = scaledOf(s.img.img, (int)std::lround(s.img.w * k), dh, mirror);
    c.ax = (mirror ? s.img.w - s.ax : s.ax) * k;
    c.ay = s.ay * k;
    it = sprCache.emplace(key, std::move(c)).first;
  }
  double dx, dy;
  toDevice(ctx, x, y, dx, dy);
  blitDevice(ctx, it->second.img, dx - it->second.ax, dy - it->second.ay, alpha);
}

/* ---------- effects ---------- */
struct Fx { float x, y, vx, vy, life, max, r, rot, vr; Rgb c; int kind; float tx, ty, x0, y0; int m; };
static std::vector<Fx> fx;
void bits(float x, float y, int m, int n, float tx, float ty) {
  for (int i = 0; i < n; i++) {
    Fx f{};
    f.x0 = x + U::rand(-12, 12); f.y0 = y + U::rand(-8, 8); f.x = f.x0; f.y = f.y0;
    f.tx = tx + U::rand(-30, 30); f.ty = ty + U::rand(-8, 8);
    f.max = U::rand(0.7f, 1.1f); f.r = U::rand(4, 7); f.rot = U::rand(U::TAU); f.vr = U::rand(-8, 8);
    f.c = MATERIAL_COL[m]; f.kind = 1; f.m = m;
    f.vy = U::rand(-260, -160);  // the height of the arc
    fx.push_back(f);
  }
}
void burst(float x, float y, Rgb c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.3f, 1) * speed;
    Fx f{}; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 20; f.max = U::rand(0.4f, 0.8f); f.r = U::rand(1.5f, 3.5f); f.c = c; f.kind = 0;
    fx.push_back(f);
  }
}
void drops(float x0, float x1, float y0, float y1, float dur) {
  int n = (int)((x1 - x0) / 6);
  for (int i = 0; i < n; i++) {
    Fx f{}; f.x = U::rand(x0, x1); f.y = U::rand(y0 - 60, y0); f.vx = -40; f.vy = U::rand(520, 700);
    f.max = U::rand(dur * 0.5f, dur); f.ty = y1; f.kind = 2; f.r = U::rand(10, 18); f.c = Rgb(200, 220, 255);
    f.life = -U::rand(0, dur * 0.5f);
    fx.push_back(f);
  }
}
void fxClear() { fx.clear(); }
void fxUpdate(float dt) {
  petalsUpdate(dt);
  for (size_t i = 0; i < fx.size();) {
    Fx& f = fx[i];
    f.life += dt;
    if (f.life >= f.max) { fx[i] = fx.back(); fx.pop_back(); continue; }
    if (f.life < 0) { i++; continue; }
    if (f.kind == 0) { f.x += f.vx * dt; f.y += f.vy * dt; f.vx *= 0.95f; f.vy = f.vy * 0.95f + 40 * dt; }
    else if (f.kind == 1) {
      // along an arc from the field to the nest
      float k = f.life / f.max, e = k * k * (3 - 2 * k);
      f.x = f.x0 + (f.tx - f.x0) * e;
      f.y = f.y0 + (f.ty - f.y0) * e + f.vy * 4 * k * (1 - k) * 0.5f;
      f.rot += f.vr * dt;
    } else {
      f.x += f.vx * dt; f.y += f.vy * dt;
      if (f.y > f.ty) { f.y = f.ty; f.life = f.max; }
    }
    i++;
  }
}
void fxDraw(Canvas& ctx) {
  ctx.save();
  for (auto& f : fx) {
    if (f.life < 0) continue;
    float k = f.life / f.max, a = 1 - k;
    if (f.kind == 0) {
      ctx.comp(Comp::Lighter);
      glow(ctx, f.x, f.y, f.r * 3.2f, f.c, a * 0.8f);
      ctx.comp(Comp::SourceOver);
    } else if (f.kind == 1) {
      ctx.save(); ctx.translate(f.x, f.y); ctx.rotate(f.rot);
      ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, (1 - k) * 3)));
      ctx.beginPath(); ctx.ellipse(0, 0, f.r * 1.6f, f.r * 0.45f, 0, 0, U::TAU); ctx.fill();
      ctx.restore();
    } else {
      ctx.strokeStyle(rgba(210, 225, 255, 0.55f)); ctx.lineWidth(1.6f);
      ctx.beginPath(); ctx.moveTo(f.x, f.y); ctx.lineTo(f.x + f.vx * 0.02f, f.y - f.r); ctx.stroke();
    }
  }
  ctx.restore();
}
}  // namespace Gfx

/* ---------- the stork ---------- */
void Stork::reset() { pose = prev = "idle"; fade = 1; holdT = 0; idleT = U::rand(3, 6); }
void Stork::show(const char* p, float hold) {
  if (pose != p) { prev = pose; pose = p; fade = 0; }
  holdT = hold;
}
void Stork::update(float dt) {
  t += dt;
  fade = std::min(1.f, fade + dt / 0.12f);
  if (holdT > 0) {
    holdT -= dt;
    if (holdT <= 0) { show("idle", 0); idleT = U::rand(3, 6); }
  } else {
    idleT -= dt;
    if (idleT <= 0) {
      // now and then a rest on one leg, or a look into the nest
      if (pose == "idle") { show(U::random() < 0.5f ? "rest" : "tuck", 0); idleT = U::rand(1.5f, 3); }
      else { show("idle", 0); idleT = U::rand(4, 7); }
    }
  }
}
void Stork::draw(Canvas& ctx, float alpha) {
  const Gfx::Sprite& ref = Gfx::sprite("idle");
  float k = ref.img.h > 0 ? h / ref.img.h : 1;
  if (fade < 1) {
    float f = fade * fade * (3 - 2 * fade);
    Gfx::sprite(ctx, prev, x, y, k, mirror, alpha * (1 - f));
    Gfx::sprite(ctx, pose, x, y, k, mirror, alpha * f);
  } else Gfx::sprite(ctx, pose, x, y, k, mirror, alpha);
}
}  // namespace ND
