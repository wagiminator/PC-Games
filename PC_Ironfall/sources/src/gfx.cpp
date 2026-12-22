#include "gfx.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <future>
#include <map>
#include "gen_atlas.h"
#define SIMPLEWEBP_IMPLEMENTATION
#define SIMPLEWEBP_DISABLE_STDIO
#include "simplewebp.h"

namespace IR {
using U::clamp;
using U::rand;
using U::TAU;

/* ---------- layers drawn by the graphics card ---------- */
namespace Back {
bool gpu = false;
static SDL_Renderer* ren = nullptr;
static Canvas* mainCanvas = nullptr;
struct Tex { SDL_Texture* t = nullptr; uint64_t used = 0; };
static std::unordered_map<uint64_t, Tex> texs;
struct Item { int kind; uint64_t id; double x, y, w, h; BLRgba32 c; float a; };  // 0 picture, 1 rectangle, 2 light; in pixels of the frame
static std::vector<Item> list;
static uint64_t frameNo = 0;
static std::atomic<uint64_t> ids{0};
uint64_t newId() { return ++ids; }
void init(SDL_Renderer* r) {
  ren = r;
  const char* name = SDL_GetRendererName(r);
  gpu = name && std::strcmp(name, "software") != 0;
}
void begin(Canvas* m) {
  mainCanvas = m;
  list.clear();
  if (++frameNo % 60 == 0) for (auto it = texs.begin(); it != texs.end();) { if (it->second.used + 600 < frameNo) { SDL_DestroyTexture(it->second.t); it = texs.erase(it); } else ++it; }
}
static Tex* make(uint64_t id, const BLImage& im) {
  auto it = texs.find(id);
  if (it != texs.end()) { it->second.used = frameNo; return &it->second; }
  BLImageData d;
  im.get_data(&d);
  SDL_Texture* t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, d.size.w, d.size.h);
  if (!t) return nullptr;
  SDL_UpdateTexture(t, nullptr, d.pixel_data, (int)d.stride);
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
  SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
  Tex& e = texs[id];
  e.t = t; e.used = frameNo;
  return &e;
}
static bool onCard(Canvas& g) { return gpu && ren && &g == mainCanvas; }
static Item place(Canvas& g, int kind, uint64_t id, double x, double y, double w, double h) {
  const BLMatrix2D& m = g.c.user_transform();
  return {kind, id, m.m00 * x + m.m20, m.m11 * y + m.m21, w * m.m00, h * m.m11, BLRgba32(0), (float)g.globalAlpha()};
}
void image(Canvas& g, const Img& im, double x, double y, double w, double h) {
  if (!im.ok()) return;
  if (gpu && !ren) return;  // (test runs that measure the drawing without these layers)
  if (onCard(g)) { if (make(im.id, im.img)) list.push_back(place(g, 0, im.id, x, y, w, h)); return; }
  g.smoothing(false);
  g.drawImage(im, x, y, w, h);
}
void rect(Canvas& g, BLRgba32 c, double x, double y, double w, double h) {
  if (gpu && !ren) return;
  if (onCard(g)) { Item i = place(g, 1, 0, x, y, w, h); i.c = c; list.push_back(i); return; }
  g.c.fill_rect(BLRect(x, y, w, h), c);
}
void glow(Canvas& g, uint32_t rgb, double x, double y, double r, double a) {
  if (gpu && !ren) return;
  if (onCard(g)) {
    const uint64_t id = (1ull << 63) | rgb;
    if (make(id, Gfx::glowImg(rgb, false))) { Item i = place(g, 2, id, x - r, y - r, r * 2, r * 2); i.a *= (float)a; list.push_back(i); }
    return;
  }
  Gfx::glowAt(g, rgb, x, y, r, a);
}
void forget(uint64_t id) { auto it = texs.find(id); if (it != texs.end()) { SDL_DestroyTexture(it->second.t); texs.erase(it); } }
void reset() { for (auto& [k, t] : texs) SDL_DestroyTexture(t.t); texs.clear(); }
void present(SDL_Renderer* r, const SDL_FRect& dst, double scale) {
  if (list.empty()) return;
  SDL_Rect clip{(int)dst.x, (int)dst.y, (int)dst.w, (int)dst.h};
  SDL_SetRenderClipRect(r, &clip);
  const double k = dst.w / (U::W * scale);
  SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
  for (auto& i : list) {
    // whole pixels, so that neighbouring pieces meet without a gap
    const float x0 = (float)std::round(dst.x + i.x * k), y0 = (float)std::round(dst.y + i.y * k), x1 = (float)std::round(dst.x + (i.x + i.w) * k), y1 = (float)std::round(dst.y + (i.y + i.h) * k);
    SDL_FRect q{x0, y0, std::max(1.f, x1 - x0), std::max(1.f, y1 - y0)};
    if (i.kind == 1) { SDL_SetRenderDrawColor(r, (Uint8)i.c.r(), (Uint8)i.c.g(), (Uint8)i.c.b(), (Uint8)i.c.a()); SDL_RenderFillRect(r, &q); continue; }
    auto it = texs.find(i.id);
    if (it == texs.end()) continue;
    SDL_SetTextureColorModFloat(it->second.t, i.a, i.a, i.a);
    SDL_SetTextureAlphaModFloat(it->second.t, i.a);
    SDL_RenderTexture(r, it->second.t, nullptr, &q);
  }
  SDL_SetRenderClipRect(r, nullptr);
}
}  // namespace Back

/* ---------- pictures ---------- */
namespace As {
std::vector<double> WAIST(std::begin(GEN_WAIST), std::end(GEN_WAIST));
static std::unordered_map<std::string, Sprite> sprites;
static std::unordered_map<std::string, Img> imgs;
static Img pages[2];

// a WebP file -> Blend2D's premultiplied pixels
static bool decode(const std::string& file, Img& out) {
  size_t size = 0;
  void* data = SDL_LoadFile(file.c_str(), &size);
  if (!data) return false;
  simplewebp* wp = nullptr;
  bool ok = false;
  if (simplewebp_load_from_memory(data, size, nullptr, &wp) == SIMPLEWEBP_NO_ERROR) {
    size_t w = 0, h = 0;
    simplewebp_get_dimensions(wp, &w, &h);
    std::vector<uint8_t> px(w * h * 4);
    if (simplewebp_decode(wp, px.data(), nullptr) == SIMPLEWEBP_NO_ERROR) {
      bool opaque = true;
      for (size_t i = 3; i < px.size() && opaque; i += 4) opaque = px[i] == 255;
      BLImageData d;
      out.img.create((int)w, (int)h, opaque ? BL_FORMAT_XRGB32 : BL_FORMAT_PRGB32);
      out.img.make_mutable(&d);
      for (size_t y = 0; y < h; y++) {
        const uint8_t* s = &px[y * w * 4];
        uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
        for (size_t x = 0; x < w; x++, s += 4) {
          uint32_t a = s[3];
          auto m = [&](uint32_t v) { v = v * a + 128; return (v + (v >> 8)) >> 8; };
          o[x] = a == 255 ? 0xFF000000u | (uint32_t)s[0] << 16 | (uint32_t)s[1] << 8 | s[2] : a << 24 | m(s[0]) << 16 | m(s[1]) << 8 | m(s[2]);
        }
      }
      out.w = (float)w; out.h = (float)h; out.pix = true; out.id = Back::newId();
      ok = true;
    }
    simplewebp_unload(wp);
  }
  SDL_free(data);
  return ok;
}
bool load(const std::string& dir) {
  for (auto& f : GEN_FR) sprites[f.n] = {f.page, f.x, f.y, f.w, f.h, f.ax, f.ay};
  std::vector<std::string> names = {"title", "end1", "end2", "logo"};
  for (int i = 0; i < 6; i++) { names.push_back("mid" + std::to_string(i)); for (char c : {'A', 'B', 'C', 'D'}) names.push_back("tex" + std::to_string(i) + c); }
  for (int i = 0; i < 11; i++) names.push_back("far" + std::to_string(i));
  for (auto& n : names) imgs[n];
  std::vector<std::pair<std::string, Img*>> jobs = {{"atlas0", &pages[0]}, {"atlas1", &pages[1]}};
  for (auto& n : names) jobs.push_back({n, &imgs[n]});
  std::atomic<size_t> next{0};
  std::atomic<bool> good{true};
  auto work = [&] { for (size_t i; (i = next++) < jobs.size();) if (!decode(dir + "/" + jobs[i].first + ".webp", *jobs[i].second)) { std::fprintf(stderr, "picture missing: %s\n", jobs[i].first.c_str()); good = false; } };
  std::vector<std::future<void>> th;
  for (int i = 0; i < 3; i++) th.push_back(std::async(std::launch::async, work));
  work();
  for (auto& t : th) t.get();
  return good;
}
const Sprite* find(const std::string& name) { auto it = sprites.find(name); return it == sprites.end() ? nullptr : &it->second; }
const Img& page(int i) { return pages[i]; }
const Img* img(const std::string& name) { auto it = imgs.find(name); return it != imgs.end() && it->second.ok() ? &it->second : nullptr; }
}  // namespace As

/* ---------- sprites ---------- */
namespace Gfx {
Snap snap;
void noAlpha(BLImage& im) {
  BLImageData d;
  im.make_mutable(&d);
  for (int y = 0; y < d.size.h; y++) { uint32_t* r = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride); for (int x = 0; x < d.size.w; x++) r[x] &= 0xFFFFFFu; }
}
const BLImage& glowImg(uint32_t rgb, bool hot) {
  static std::unordered_map<uint32_t, BLImage> cache;
  const uint32_t key = rgb | (hot ? 1u << 24 : 0);
  auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  BLImage im(64, 64, BL_FORMAT_PRGB32);
  BLContext c(im);
  c.clear_all();
  BLGradient l(BLRadialGradientValues(32, 32, 32, 32, 32, 0));
  auto stop = [&](double o, uint32_t col, double a) { l.add_stop(o, BLRgba32((uint32_t)std::lround(a * 255) << 24 | col)); };
  if (hot) { stop(0, 0xFFFFFF, 1); stop(0.14, rgb, 1); stop(0.42, rgb, 0.35); stop(1, rgb, 0); }
  else { stop(0, rgb, 1); stop(0.22, rgb, 0.7); stop(0.55, rgb, 0.2); stop(1, rgb, 0); }
  c.fill_all(l);
  c.end();
  noAlpha(im);
  return cache.emplace(key, im).first->second;
}
void glowAt(Canvas& g, uint32_t rgb, double x, double y, double r, double a, bool hot) {
  if (a <= 0.003 || r <= 0) return;
  g.c.set_comp_op(BL_COMP_OP_PLUS);
  g.c.set_global_alpha(g.globalAlpha() * std::min(1.0, a));
  g.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
  g.c.blit_image(BLRect(x - r, y - r, r * 2, r * 2), glowImg(rgb, hot));
  g.c.set_global_alpha(g.globalAlpha());
  g.c.set_comp_op(BL_COMP_OP_SRC_OVER);
}

// blend modes "hue" and "color" of the canvas (W3C compositing, non-separable modes)
struct F3 { double r, g, b; };
static double lum(const F3& c) { return 0.3 * c.r + 0.59 * c.g + 0.11 * c.b; }
static F3 clipColor(F3 c) {
  const double l = lum(c), n = std::min({c.r, c.g, c.b}), x = std::max({c.r, c.g, c.b});
  if (n < 0) { c.r = l + (c.r - l) * l / (l - n); c.g = l + (c.g - l) * l / (l - n); c.b = l + (c.b - l) * l / (l - n); }
  if (x > 1) { c.r = l + (c.r - l) * (1 - l) / (x - l); c.g = l + (c.g - l) * (1 - l) / (x - l); c.b = l + (c.b - l) * (1 - l) / (x - l); }
  return c;
}
static F3 setLum(const F3& c, double l) { const double d = l - lum(c); return clipColor({c.r + d, c.g + d, c.b + d}); }
static double sat(const F3& c) { return std::max({c.r, c.g, c.b}) - std::min({c.r, c.g, c.b}); }
static F3 setSat(const F3& c, double s) {
  const double mn = std::min({c.r, c.g, c.b}), mx = std::max({c.r, c.g, c.b});
  if (mx <= mn) return {0, 0, 0};
  auto f = [&](double v) { return (v - mn) * s / (mx - mn); };
  return {f(c.r), f(c.g), f(c.b)};
}
// white: 1 = the silhouette, less = glaring
static const BLImage& variant(const std::string& name, const As::Sprite& f, double white, const Tint* tint) {
  static std::unordered_map<std::string, BLImage> cache;
  const std::string key = name + "|" + (white > 0 ? (white < 1 ? "h" : "w") : tint->key);
  auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  BLImage im(f.w, f.h, BL_FORMAT_PRGB32);
  BLImageData s, d;
  As::page(f.page).img.get_data(&s);
  im.make_mutable(&d);
  for (int y = 0; y < f.h; y++) {
    const uint32_t* a = (const uint32_t*)((const uint8_t*)s.pixel_data + (intptr_t)(f.y + y) * s.stride) + f.x;
    uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride);
    for (int x = 0; x < f.w; x++) {
      const uint32_t p = a[x], al = p >> 24;
      if (!al) { o[x] = 0; continue; }
      const double k = 1.0 / al;
      F3 c{((p >> 16) & 255) * k, ((p >> 8) & 255) * k, (p & 255) * k};
      if (white >= 1) c = {1, 1, 1};
      else if (white > 0) { const double q = 0.42; c = {c.r * (1 - q) + q, c.g * (1 - q) + q * 235 / 255, c.b * (1 - q) + q * 200 / 255}; }
      else {
        const F3 t{((tint->rgb >> 16) & 255) / 255.0, ((tint->rgb >> 8) & 255) / 255.0, (tint->rgb & 255) / 255.0};
        const F3 b = tint->color ? setLum(t, lum(c)) : setLum(setSat(t, sat(c)), lum(c));
        c = {c.r + (b.r - c.r) * tint->a, c.g + (b.g - c.g) * tint->a, c.b + (b.b - c.b) * tint->a};
      }
      auto u = [&](double v) { return (uint32_t)std::lround(clamp(v, 0, 1) * al); };
      o[x] = al << 24 | u(c.r) << 16 | u(c.g) << 8 | u(c.b);
    }
  }
  return cache.emplace(key, im).first->second;
}
void spr(Canvas& g, const std::string& name, double x, double y, const Op& o) {
  const As::Sprite* f = As::find(name);
  if (!f) return;
  const double s = As::PX * o.scale, w = f->w * s, h = f->h * s, ax = f->ax * s, ay = f->ay * s;
  const BLImage* src = &As::page(f->page).img;
  BLRectI area(f->x, f->y, f->w, f->h);
  if (o.white > 0 || o.tint) { src = &variant(name, *f, o.white, o.tint); area = BLRectI(0, 0, f->w, f->h); }
  x = snap.x + U::round((x - snap.x) * snap.k) / snap.k; y = snap.y + U::round((y - snap.y) * snap.k) / snap.k;
  g.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
  if (o.alpha != 1) g.c.set_global_alpha(g.globalAlpha() * o.alpha);
  if (o.rot || o.flip) {
    const BLMatrix2D m = g.c.user_transform();
    g.c.translate(x, y);
    if (o.rot) g.c.rotate(o.rot);
    if (o.flip) g.c.scale(-1, 1);
    g.c.blit_image(BLRect(-ax, -ay, w, h), *src, area);
    g.c.set_transform(m);
  } else g.c.blit_image(BLRect(x - ax, y - ay, w, h), *src, area);
  if (o.alpha != 1) g.c.set_global_alpha(g.globalAlpha());
}
// jagged lightning between two points
void bolt(Canvas& g, double x0, double y0, double x1, double y1, uint32_t rgb, double width, double jag, double seed) {
  const double len = U::hypot(x1 - x0, y1 - y0);
  const int n = std::max(3, (int)std::floor(len / 22));
  const double nx = -(y1 - y0) / (len ? len : 1), ny = (x1 - x0) / (len ? len : 1);
  U::Rng r((uint32_t)(int32_t)(seed * 1e9));
  BLPath p;
  p.move_to(x0, y0);
  for (int i = 1; i < n; i++) { const double f = (double)i / n, o = (r() * 2 - 1) * jag * std::sin(f * U::PI); p.line_to(x0 + (x1 - x0) * f + nx * o, y0 + (y1 - y0) * f + ny * o); }
  p.line_to(x1, y1);
  g.save();
  g.comp(Comp::Lighter); g.lineJoin(BL_STROKE_JOIN_ROUND); g.lineCap(BL_STROKE_CAP_ROUND);
  const double al = g.globalAlpha();
  struct { double w, a; uint32_t c; } L[] = {{width * 4, 0.18, rgb}, {width * 1.8, 0.5, rgb}, {width * 0.6, 1, 0xFFFFFF}};
  (void)al;  // (the browser version sets the strength outright)
  for (auto& l : L) { g.globalAlpha(l.a); g.lightStroke(l.c); g.lineWidth(l.w); g.c.stroke_path(p); }
  g.restore();
}
static const BLImage& smokeImg() {
  static BLImage im;
  if (!im.is_empty()) return im;
  im.create(64, 64, BL_FORMAT_PRGB32);
  BLContext c(im);
  c.clear_all();
  for (int i = 0; i < 7; i++) {
    const double x = 32 + U::wild(-9, 9), y = 32 + U::wild(-9, 9), r = U::wild(12, 22);
    BLGradient l(BLRadialGradientValues(x, y, x, y, r, 0));
    l.add_stop(0, BLRgba32(70, 66, 72, 107)); l.add_stop(0.6, BLRgba32(55, 52, 58, 51)); l.add_stop(1, BLRgba32(40, 40, 46, 0));
    c.fill_circle(BLCircle(x, y, r), l);
  }
  c.end();
  return im;
}
}  // namespace Gfx

/* ---------- particles ---------- */
namespace Fx {
std::vector<P> list;
double shake = 0, flash = 0;
uint32_t flashRGB = 0xFFFFFF;
static constexpr size_t MAX = 2200;
static const uint32_t FIRE[5] = {0xfffad7, 0xffd66e, 0xff9632, 0xff601e, 0xdc3214};
static uint32_t fire(int n) { return FIRE[(int)std::floor(U::random() * n)]; }

void clear() { list.clear(); shake = 0; flash = 0; }
void add(P p) { if (list.size() >= MAX) return; if (!p.life) p.life = 0.5; p.max = p.life; list.push_back(std::move(p)); }
void glow(double x, double y, double size, double size2, uint32_t rgb, double life, bool hot, double a, double delay) {
  P p; p.k = glowK; p.x = x; p.y = y; p.size = size; p.size2 = size2; p.rgb = rgb; p.life = life; p.hot = hot; p.a = a; p.delay = delay;
  add(p);
}
void smokeAt(double x, double y, double vx, double vy, double size, double size2, double life, double drag) {
  P p; p.k = smoke; p.x = x; p.y = y; p.vx = vx; p.vy = vy; p.size = size; p.size2 = size2; p.life = life; p.drag = drag;
  add(p);
}
// (every random number is drawn in the order of the browser version, so that both can be compared step by step)
void explode(double x, double y, double size, const Ex& o) {
  const double n = std::min(70.0, 6 + std::floor(size * 0.7)), d0 = o.delay;
  const bool tinted = o.rgb >= 0;
  const uint32_t tint = (uint32_t)o.rgb;
  glow(x, y, size * 2.2, size * 3.4, 0xfffff0, 0.16, true, 0, d0);
  glow(x, y, size * 5, size * 6.5, tinted ? tint : 0xffaa5a, 0.38, false, 0.35, d0);
  if (size > 7) {
    const int big = size > 34 ? 2 : 1, m = size > 60 ? 7 : size > 34 ? 4 : size > 22 ? 2 : 0;
    { P p; p.k = boom; p.x = x; p.y = y; p.life = 0.55; p.sc = o.sc ? o.sc : size > 60 ? 4 : size > 34 ? 3 : size > 18 ? 2 : 1; p.delay = d0; add(p); }
    for (int i = 0; i < m; i++) {
      const double a = rand(TAU), q = size * rand(0.7, 1.7);
      P p; p.k = boom; p.x = x + std::cos(a) * q; p.y = y + std::sin(a) * q; p.vx = std::cos(a) * 60; p.vy = std::sin(a) * 60 - 30;
      p.life = rand(0.4, 0.6); p.sc = U::randi(1, big + 1); p.delay = d0 + rand(0.03, 0.28);
      add(p);
    }
  }
  for (int i = 0; i < n * 0.2; i++) {
    const double a = rand(TAU), sp = rand(0.2, 1) * size * 3.2;
    P p; p.k = glowK; p.x = x + std::cos(a) * size * 0.2; p.y = y + std::sin(a) * size * 0.2;
    p.size = rand(0.35, 0.8) * size; p.size2 = rand(0.9, 1.7) * size;
    p.rgb = tinted && U::random() < 0.5 ? tint : fire(5);
    p.life = rand(0.35, 0.95); p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp - size * 0.6; p.drag = 3.2; p.hot = U::random() < 0.4; p.delay = d0;
    add(p);
  }
  for (int i = 0; i < n; i++) {
    const double a = rand(TAU), sp = rand(5.0, 15.0) * std::min(size, 50.0);
    P p; p.k = spark; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp; p.life = rand(0.25, 0.7); p.drag = 3.5; p.g = 500; p.rgb = fire(3); p.w = rand(1.2, 2.8); p.delay = d0;
    add(p);
  }
  if (size > 14) for (int i = 0; i < std::min(18.0, size / 4.5); i++) {
    const double a = rand(U::PI, TAU), sp = rand(120.0, 380.0) * std::min(2.0, size / 40 + 0.5);
    P p; p.k = debris; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp - 80; p.life = rand(1.0, 2.2); p.drag = 0.6; p.g = 900; p.rot = rand(TAU); p.vr = rand(-12.0, 12.0);
    p.s = rand(2.5, 6.0) * std::min(2.0, size / 30 + 0.6); p.st = 0; p.col = o.debris >= 0 ? (uint32_t)o.debris : 0x3a3a44; p.delay = d0;
    add(p);
  }
  for (int i = 0; i < n * 0.16; i++) {
    const double a = rand(TAU), sp = rand(10.0, 70.0);
    P p; p.k = smoke; p.x = x + rand(-size, size) * 0.4; p.y = y + rand(-size, size) * 0.4; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp - 30;
    p.size = size * rand(0.5, 0.8); p.size2 = size * rand(1.6, 2.8); p.life = rand(0.9, 1.9); p.drag = 1.5; p.delay = d0 + 0.08;
    add(p);
  }
  { P p; p.k = ring; p.x = x; p.y = y; p.size = size * 0.3; p.size2 = size * 3.6; p.life = 0.5; p.rgb = 0xffe6be; p.w = std::max(2.0, size * 0.12); p.delay = d0; add(p); }
  if (size > 40) { P p; p.k = ring; p.x = x; p.y = y; p.size = size * 0.2; p.size2 = size * 6.5; p.life = 0.9; p.rgb = 0xffbe78; p.w = size * 0.09; p.delay = d0; add(p); }
  if (!d0) {
    addShake(std::min(30.0, size * 0.17));
    if (size > 45) { flash = std::max(flash, std::min(0.55, size / 300)); flashRGB = 0xfff0dc; }
  }
}
// chain of explosions over an area (big enemies and bosses)
void chain(double x, double y, double w, double h, int count, double dur, double size, const Ex& o) {
  for (int i = 0; i < count; i++) {
    Ex e = o;
    e.delay = ((double)i / count) * dur;
    const double ex = x + rand(-w / 2, w / 2), ey = y + rand(-h / 2, h / 2), es = size * rand(0.6, 1.3);
    explode(ex, ey, es, e);
  }
  P p; p.k = shaker; p.x = x; p.y = y; p.life = dur; p.amount = std::min(18.0, size * 0.3);
  add(p);
}
void hitSpark(double x, double y, uint32_t rgb, int n) {
  for (int i = 0; i < n; i++) {
    const double a = rand(TAU), sp = rand(150.0, 420.0);
    P p; p.k = spark; p.x = x; p.y = y; p.vx = std::cos(a) * sp; p.vy = std::sin(a) * sp; p.life = rand(0.1, 0.25); p.drag = 6; p.rgb = rgb; p.w = 1.5;
    add(p);
  }
  glow(x, y, 10, 20, rgb, 0.1, true);
}
void dustAt(double x, double y, int n, uint32_t rgb) {
  for (int i = 0; i < n; i++) { P p; p.k = dust; p.x = x + rand(-10.0, 10.0); p.y = y; p.vx = rand(-90.0, 90.0); p.vy = rand(-60.0, -10.0); p.r = rand(3.0, 7.0); p.life = rand(0.3, 0.6); p.drag = 3; p.rgb = rgb; add(p); }
}
// air bubbles rise, wobble and burst
void bubble(double x, double y, int n) {
  static const int S[5] = {1, 1, 2, 2, 3};
  for (int i = 0; i < n; i++) {
    P p; p.k = bubbleK; p.x = x + rand(-8.0, 8.0); p.y = y + rand(-8.0, 8.0); p.vx = rand(-20.0, 20.0); p.vy = -rand(50.0, 120.0); p.life = rand(0.8, 2.2); p.g = -60; p.drag = 0.6;
    p.size = S[(int)std::floor(U::random() * 5)]; p.ph = rand(6.0);
    add(p);
  }
}
void splash(double x, double y, uint32_t rgb, int n) {
  for (int i = 0; i < n; i++) { P p; p.k = drop; p.x = x + rand(-12.0, 12.0); p.y = y; p.vx = rand(-160.0, 160.0); p.vy = rand(-420.0, -120.0); p.r = rand(2.0, 4.5); p.life = rand(0.5, 0.9); p.g = 1100; p.rgb = rgb; add(p); }
  glow(x, y, 20, 50, rgb, 0.35, false, 0.6);
}
void text(double x, double y, const std::string& s, uint32_t rgb, double size) { P p; p.k = textK; p.x = x; p.y = y; p.vy = -55; p.life = 0.9; p.txt = s; p.rgb = rgb; p.size = size; p.drag = 1.5; add(p); }
void shellOut(double x, double y, double dir) { P p; p.k = shell; p.x = x; p.y = y; p.vx = -dir * rand(60.0, 140.0); p.vy = rand(-260.0, -160.0); p.life = 0.6; p.g = 1200; p.rot = rand(TAU); p.vr = rand(-20.0, 20.0); add(p); }

void update(double dt) {
  for (int i = (int)list.size() - 1; i >= 0; i--) {
    P& p = list[(size_t)i];
    if (p.delay > 0) { p.delay -= dt; if (p.delay <= 0 && p.k == glowK && p.hot && p.size > 60) addShake(6); continue; }
    p.life -= dt;
    if (p.life <= 0) { if ((size_t)i + 1 != list.size()) list[(size_t)i] = std::move(list.back()); list.pop_back(); continue; }
    if (p.k == shaker) { addShake(p.amount * (p.life / p.max)); continue; }
    if (p.drag) { const double d = std::max(0.0, 1 - p.drag * dt); p.vx *= d; p.vy *= d; }
    if (p.g) p.vy += p.g * dt;
    if (p.k == smoke) p.vy -= 18 * dt;
    p.x += p.vx * dt; p.y += p.vy * dt;
    if (p.k == debris || p.k == shell) {
      p.rot += p.vr * dt;
      if (p.k == debris) {
        p.st -= dt;
        if (p.st <= 0 && p.life > 0.3) {
          p.st = 0.09;
          const double x = p.x, y = p.y, s = p.s;  // (adding may move the list)
          smokeAt(x, y, 0, -10, s * 1.2, s * 3.5, 0.6, 1);
          glow(x, y, s * 1.6, s * 0.6, 0xff8c32, 0.2);
        }
      }
    }
  }
  shake = std::max(0.0, shake - dt * 40);
  flash = std::max(0.0, flash - dt * 1.6);
}

static inline BLRgba32 solid(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }
void draw(Canvas& g) {
  g.c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST);
  // nothing outside the view needs to be drawn
  const BLMatrix2D m = g.c.final_transform();
  const double W = U::W * g.scale(), H = U::H * g.scale();
  auto out = [&](double x, double y, double r) { const double X = m.m00 * x + m.m20, Y = m.m11 * y + m.m21, R = r * m.m00; return X + R < 0 || X - R > W || Y + R < 0 || Y - R > H; };
  for (const P& p : list) {
    if (p.delay > 0) continue;
    const double f = p.life / p.max;
    switch (p.k) {
      case smoke: {
        const double s = U::lerp(p.size2, p.size, f);
        if (out(p.x, p.y, s)) break;
        g.globalAlpha(std::min(1.0, f * 1.4) * 0.85);
        g.c.blit_image(BLRect(p.x - s, p.y - s, s * 2, s * 2), Gfx::smokeImg());
        break;
      }
      case debris: {
        g.globalAlpha(std::min(1.0, f * 3));
        const double q = std::max(1.0, U::round(p.s / 1.6)) * 1.6, w = std::fabs(std::cos(p.rot)) * q + 1.6, h = std::fabs(std::sin(p.rot)) * q + 1.6;
        g.fillStyle(solid(0x0a0a0e)); g.fillRect(p.x - w - 1.6, p.y - h - 1.6, w * 2 + 3.2, h * 2 + 3.2);
        g.fillStyle(solid(p.col)); g.fillRect(p.x - w, p.y - h, w * 2, h * 2);
        g.fillStyle(rgba(255, (int)(120 + 100 * f), 40, (float)f)); g.fillRect(p.x - w, p.y - h, w, h);
        break;
      }
      case shell:
        g.globalAlpha(std::min(1.0, f * 3));
        g.save(); g.translate(p.x, p.y); g.rotate(p.rot); g.fillStyle(solid(0xe8c060)); g.fillRect(-3, -1.5, 6, 3); g.restore();
        break;
      case dust: {
        g.globalAlpha(f * 0.5); g.fillStyle(solid(p.rgb));
        const double q = U::round(p.r * (2 - f) / 1.6) * 1.6; g.fillRect(p.x - q, p.y - q * 0.7, q * 2, q * 1.4);
        break;
      }
      case drop: g.globalAlpha(std::min(1.0, f * 2)); g.fillStyle(solid(p.rgb)); g.fillRect(p.x - p.r, p.y - p.r, p.r * 2, p.r * 2); break;
      case bubbleK: {
        const double q = p.size * 1.6, bx = p.x + std::sin((p.life + p.ph) * 7) * 3;
        g.globalAlpha(std::min(1.0, f * 3) * 0.8); g.fillStyle(solid(0x9fe8ff));
        if (p.size == 1) g.fillRect(bx, p.y, q, q);
        else { g.fillRect(bx - q, p.y - q - 1.6, q * 2, 1.6); g.fillRect(bx - q, p.y + q, q * 2, 1.6); g.fillRect(bx - q - 1.6, p.y - q, 1.6, q * 2); g.fillRect(bx + q, p.y - q, 1.6, q * 2); g.fillStyle(solid(0xffffff)); g.fillRect(bx - q * 0.6, p.y - q * 0.6, 1.6, 1.6); }
        break;
      }
      case textK: {
        // the numbers in the game's own font, on whole pixels of the screen
        const double x = (m.m00 * p.x + m.m20) / g.scale(), y = (m.m11 * p.y + m.m21) / g.scale();
        g.save(); g.resetTransform(); g.globalAlpha(std::min(1.0, f * 2));
        g.font(400, 16); g.textAlign(Align::Center); g.textBaseline(Baseline::Alphabetic);
        g.fillStyle(rgba(0, 0, 0, 0.7f)); g.fillText(p.txt, x + 2, y + 10); g.fillStyle(solid(p.rgb)); g.fillText(p.txt, x, y + 8);
        g.restore();
        break;
      }
      default: break;
    }
  }
  g.globalAlpha(1);
  for (const P& p : list) if (p.k == boom && !(p.delay > 0)) Gfx::spr(g, "boom" + std::to_string(std::min(14, (int)std::floor((1 - p.life / p.max) * 15))), p.x, p.y, Gfx::Op().S(p.sc));
  g.comp(Comp::Lighter);
  for (const P& p : list) {
    if (p.delay > 0) continue;
    const double f = p.life / p.max;
    if (p.k == glowK) {
      const double s = U::lerp(p.size2, p.size, f);
      if (s <= 0 || out(p.x, p.y, s)) continue;
      g.globalAlpha(f * (p.a ? p.a : 1));
      g.c.blit_image(BLRect(p.x - s, p.y - s, s * 2, s * 2), Gfx::glowImg(p.rgb, p.hot));
    } else if (p.k == spark) {
      if (out(p.x, p.y, 60)) continue;
      g.globalAlpha(f); g.lightStroke(p.rgb); g.lineWidth(p.w);
      g.c.stroke_line(BLLine(p.x, p.y, p.x - p.vx * 0.03, p.y - p.vy * 0.03));
    } else if (p.k == ring) {
      const double s = U::lerp(p.size2, p.size, f * f);
      if (s <= 0 || out(p.x, p.y, s + p.w)) continue;
      g.globalAlpha(f * 0.8); g.lightStroke(p.rgb); g.lineWidth(p.w * f + 0.5);
      g.c.stroke_circle(BLCircle(p.x, p.y, s));
    }
  }
  g.globalAlpha(1);
  g.comp(Comp::SourceOver);
}
}  // namespace Fx
}  // namespace IR
