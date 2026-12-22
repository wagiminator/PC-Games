#include "gfx.h"
#include <SDL3/SDL.h>
#include <atomic>
#include <cstring>
#include <map>

namespace DH {
using U::clamp;
using U::TAU;

/* ---------- pictures on the graphics card ---------- */
namespace Back {
bool gpu = false;
static SDL_Renderer* ren = nullptr;
static Canvas* mainCanvas = nullptr;
static std::atomic<uint64_t> ids{0};
struct Tex { SDL_Texture* t = nullptr; uint64_t used = 0; bool fixed = false; };
static std::unordered_map<uint64_t, Tex> texs;
struct Item { uint64_t id; double x, y, w, h, a; };
static std::vector<Item> list;
static uint64_t frameNo = 0;
uint64_t newId() { return ++ids; }
void init(SDL_Renderer* r) {
  ren = r;
  const char* name = SDL_GetRendererName(r);
  gpu = name && std::strcmp(name, "software") != 0;
}
void begin(Canvas* m) {
  mainCanvas = m;
  list.clear();
  if (++frameNo % 60 == 0) for (auto it = texs.begin(); it != texs.end();) { if (!it->second.fixed && it->second.used + 300 < frameNo) { SDL_DestroyTexture(it->second.t); it = texs.erase(it); } else ++it; }
}
static Tex* make(const Img& im) {
  auto it = texs.find(im.id);
  if (it != texs.end()) return &it->second;
  if (!im.ok()) return nullptr;
  BLImageData d;
  im.img.get_data(&d);
  SDL_Texture* t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, d.size.w, d.size.h);
  if (!t) return nullptr;
  SDL_UpdateTexture(t, nullptr, d.pixel_data, (int)d.stride);
  SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
  SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
  Tex& e = texs[im.id];
  e.t = t; e.used = frameNo;
  return &e;
}
void upload(Img& im, bool drop) { if (!gpu || !ren) return; Tex* t = make(im); if (t) { t->fixed = drop; if (drop) im.img.reset(); } }
void image(Canvas& g, const Img& im, double x, double y, double w, double h, double alpha) {
  if (gpu && !ren) return;  // (test runs that measure the drawing without the large pictures)
  if (gpu && &g == mainCanvas) { Tex* t = make(im); if (t) { t->used = frameNo; list.push_back({im.id, x, y, w, h, alpha}); return; } }
  if (alpha < 1) { g.save(); g.globalAlpha(g.globalAlpha() * alpha); g.drawImage(im, x, y, w, h); g.restore(); } else g.drawImage(im, x, y, w, h);
}
void forget(uint64_t id) { auto it = texs.find(id); if (it != texs.end()) { SDL_DestroyTexture(it->second.t); texs.erase(it); } }
void reset() { shutdown(); }
void shutdown() { for (auto& [k, t] : texs) SDL_DestroyTexture(t.t); texs.clear(); }
void present(SDL_Renderer* r, const SDL_FRect& dst) {
  if (list.empty()) return;
  SDL_Rect clip{(int)dst.x, (int)dst.y, (int)dst.w, (int)dst.h};
  SDL_SetRenderClipRect(r, &clip);
  const double k = dst.w / U::W;
  for (auto& i : list) {
    auto it = texs.find(i.id);
    if (it == texs.end()) continue;
    float a = (float)i.a;
    SDL_SetTextureColorModFloat(it->second.t, a, a, a);
    SDL_SetTextureAlphaModFloat(it->second.t, a);
    SDL_FRect q{(float)(dst.x + i.x * k), (float)(dst.y + i.y * k), (float)(i.w * k), (float)(i.h * k)};
    SDL_RenderTexture(r, it->second.t, nullptr, &q);
  }
  SDL_SetRenderClipRect(r, nullptr);
}
}  // namespace Back

namespace Gfx {
static constexpr double D = As::D;
static constexpr double W = U::W, H = U::H;

/* ---------- sprites ---------- */
// draws a sprite with its anchor at x, y
void spr(Canvas& g, int id, double x, double y) {
  if (id < 0) return;
  const As::Sprite& f = As::sprite(id);
  const Img* p = As::page(f.page);
  if (!p) return;
  g.c.blit_image(BLRect(x - f.ax / D, y - f.ay / D, f.w / D, f.h / D), p->img, BLRectI(f.x, f.y, f.w, f.h));
}
void spr(Canvas& g, int id, double x, double y, const Op& o) {
  if (id < 0 || o.a <= 0) return;
  const As::Sprite& f = As::sprite(id);
  const Img* p = As::page(f.page);
  if (!p) return;
  BLMatrix2D m = g.c.user_transform();
  g.c.translate(x, y);
  if (o.rot) g.c.rotate(o.rot);
  g.c.scale(o.sx * o.s, o.sy * o.s);
  if (o.a < 1) g.c.set_global_alpha(g.globalAlpha() * o.a);
  g.c.blit_image(BLRect(-f.ax / D, -f.ay / D, f.w / D, f.h / D), p->img, BLRectI(f.x, f.y, f.w, f.h));
  g.c.set_transform(m);
  if (o.a < 1) g.c.set_global_alpha(g.globalAlpha());
}
void size(int id, double& w, double& h) { if (id < 0) { w = h = 1; return; } const As::Sprite& f = As::sprite(id); w = f.w / D; h = f.h / D; }

static std::unordered_map<uint64_t, BLImage> shapes;
void dropFlashes() { shapes.clear(); }
void flash(Canvas& g, int id, double x, double y, const Op& o, uint32_t rgb, double a) {
  if (id < 0) return;
  const As::Sprite& f = As::sprite(id);
  const Img* p = As::page(f.page);
  if (!p || a <= 0) return;
  uint64_t key = (uint64_t)id << 32 | rgb;
  auto it = shapes.find(key);
  if (it == shapes.end()) {
    if (shapes.size() > 160) shapes.clear();
    BLImage im(f.w, f.h, BL_FORMAT_PRGB32);
    BLContext c(im);
    c.clear_all();
    c.blit_image(BLPointI(0, 0), p->img, BLRectI(f.x, f.y, f.w, f.h));
    c.set_comp_op(BL_COMP_OP_SRC_IN);
    c.fill_all(BLRgba32(0xFF000000u | rgb));
    c.end();
    it = shapes.emplace(key, im).first;
  }
  BLMatrix2D m = g.c.user_transform();
  g.c.translate(x, y);
  if (o.rot) g.c.rotate(o.rot);
  g.c.scale(o.sx * o.s, o.sy * o.s);
  g.c.set_global_alpha(g.globalAlpha() * a);
  g.c.blit_image(BLRect(-f.ax / D, -f.ay / D, f.w / D, f.h / D), it->second);
  g.c.set_transform(m);
  g.c.set_global_alpha(g.globalAlpha());
}

// Light: added to what lies below. The pictures carry no alpha, so that the light also adds to what the graphics card
// has drawn under this picture.
static void noAlpha(BLImage& im) {
  BLImageData d;
  im.make_mutable(&d);
  for (int y = 0; y < d.size.h; y++) { uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride); for (int x = 0; x < d.size.w; x++) row[x] &= 0xFFFFFF; }
}
void glow(Canvas& g, double x, double y, double r, uint32_t rgb, double a) {
  if (a <= 0 || r <= 0) return;
  static std::unordered_map<uint32_t, BLImage> glows;
  auto it = glows.find(rgb);
  if (it == glows.end()) {
    BLImage im(128, 128, BL_FORMAT_PRGB32);
    BLContext c(im);
    c.clear_all();
    BLGradient l(BLRadialGradientValues(64, 64, 64, 64, 64, 0));
    l.add_stop(0, BLRgba32(0xFF000000u | rgb)); l.add_stop(0.35, BLRgba32(89u << 24 | rgb)); l.add_stop(1, BLRgba32(rgb));
    c.fill_all(l);
    c.end();
    noAlpha(im);
    it = glows.emplace(rgb, im).first;
  }
  g.c.set_comp_op(BL_COMP_OP_PLUS);
  g.c.set_global_alpha(g.globalAlpha() * std::min(1.0, a));
  g.c.blit_image(BLRect(x - r, y - r, r * 2, r * 2), it->second);
  g.c.set_global_alpha(g.globalAlpha());
  g.c.set_comp_op(BL_COMP_OP_SRC_OVER);
}

/* ---------- lettering ---------- */
void text(Canvas& g, const std::string& s, double x, double y, double size, const char* col, Align align, double a, const char* out) {
  if (a <= 0 || s.empty()) return;
  double al = g.globalAlpha();
  g.globalAlpha(al * a);
  g.font(400, size, Family::Logo); g.textAlign(align); g.textBaseline(Baseline::Middle); g.lineJoin(BL_STROKE_JOIN_ROUND);
  g.strokeStyle(out);
  double lw = std::max(4.0, size * 0.2);
  g.lineWidth(lw); g.strokeText(s, x, y + size * 0.05);
  g.lineWidth(lw * 0.75); g.strokeText(s, x, y);
  g.fillStyle(col); g.fillText(s, x, y);
  g.globalAlpha(al);
}

/* ---------- particles ---------- */
std::vector<Part> parts;
void add(const Part& p) { if (parts.size() < 420) parts.push_back(p); }
static double R(double a, double b) { return a + U::random() * (b - a); }
static Part P(PK k, double x, double y) { Part p; p.k = k; p.x = x; p.y = y; return p; }
void fxText(double x, double y, const std::string& s) { Part p = P(PK::Text, x, y); p.vy = -70; p.l = s.size() > 6 ? 1.5 : 0.9; p.tx = s; add(p); }
void fx(const std::string& n, double x, double y, double a) {
  auto ring = [&](double x, double y, double l, double s, uint32_t c, bool flat = false) { Part p = P(PK::Ring, x, y); p.l = l; p.s = s; p.c = c; p.hasC = true; p.flat = flat; add(p); };
  auto spark = [&](double x, double y, double vx, double vy, double l, uint32_t c, double gr = 0) { Part p = P(PK::Spark, x, y); p.vx = vx; p.vy = vy; p.g = gr; p.l = l; p.c = c; p.hasC = true; add(p); };
  if (n == "gem") for (int i = 0; i < 7; i++) { double vx = R(-170, 170), vy = R(-240, 60), l = R(0.3, 0.6); spark(x, y, vx, vy, l, 0x9af6ff, 500); }
  else if (n == "popgem") { Part p = P(PK::Spr, x, y - 30); p.n = "gem"; p.an = 24; p.vy = -620; p.g = 1500; p.l = 0.55; add(p); }
  else if (n == "spark") for (int i = 0; i < 5; i++) { double vx = R(-160, 160), vy = R(-160, 160), l = R(0.2, 0.45); spark(x, y, vx, vy, l, 0xffe88a); }
  else if (n == "star" || n == "die") {
    for (int i = 0; i < 22; i++) { double q = (i / 22.0) * TAU; Part p = P(PK::Star, x, y); p.vx = std::cos(q) * R(120, 380); p.vy = std::sin(q) * R(120, 380); p.l = R(0.6, 1.1); p.s = R(0.4, 1); p.vr = R(-6, 6); add(p); }
    ring(x, y, 0.5, 170, 0xffe88a);
  }
  else if (n == "power") {
    for (int i = 0; i < 18; i++) { Part p; p.k = PK::Star; p.x = x + R(-40, 40); p.y = y + R(-50, 50); p.vy = R(-220, -60); p.l = R(0.5, 1); p.s = R(0.3, 0.8); p.vr = R(-5, 5); add(p); }
    ring(x, y, 0.45, 120, 0xffbef0);
  }
  else if (n == "dust") for (int i = 0, m = undef(a) || !a ? 4 : (int)a; i < m; i++) { Part p; p.k = PK::Puff; p.x = x + R(-18, 18); p.y = y - R(0, 10); p.vx = R(-110, 110); p.vy = R(-90, -10); p.l = R(0.3, 0.6); p.s = R(0.35, 0.8); p.r = R(0, 6); add(p); }
  else if (n == "jump") for (int i = 0; i < 3; i++) { Part p; p.k = PK::Puff; p.x = x + R(-14, 14); p.y = y - 4; p.vx = R(-90, 90); p.vy = R(-30, 10); p.l = 0.32; p.s = R(0.3, 0.55); p.r = R(0, 6); add(p); }
  else if (n == "land") for (int i = 0; i < (a > 950 ? 8 : 4); i++) { Part p = P(PK::Puff, x, y - 4); p.vx = (i % 2 ? 1 : -1) * R(60, 220); p.vy = R(-50, 0); p.l = R(0.3, 0.5); p.s = R(0.3, 0.7); p.r = R(0, 6); add(p); }
  else if (n == "shock") {
    for (int d : {-1, 1}) for (int i = 0; i < 6; i++) { Part p = P(PK::Puff, x, y - 6); p.vx = d * R(120, 420); p.vy = R(-80, 0); p.l = R(0.3, 0.6); p.s = R(0.4, 0.9); p.r = R(0, 6); add(p); }
    ring(x, y, 0.3, 130, 0xffffff);
  }
  else if (n == "smash") for (int i = 0; i < 9; i++) {
    Part p; p.k = PK::Bit; p.x = x + R(-24, 24); p.y = y + R(-24, 24); p.vx = R(-260, 260); p.vy = R(-520, -80); p.g = 1900; p.l = R(0.6, 1); p.s = R(8, 20); p.r = R(0, 6); p.vr = R(-12, 12);
    if (a == T::CRUMB) { p.c = 0xb9753a; p.hasC = true; } else if (a == T::BRICK) { p.c = 0x5d86c4; p.hasC = true; }
    add(p);
  }
  else if (n == "pow") {
    { Part p = P(PK::Spr, x, y); p.n = "q_boom"; p.l = 0.26; p.grow = 1; p.r = R(-0.4, 0.4); add(p); }
    for (int i = 0; i < 8; i++) { double q = R(0, TAU); Part p = P(PK::Star, x, y); p.vx = std::cos(q) * R(160, 330); p.vy = std::sin(q) * R(160, 330); p.l = R(0.35, 0.6); p.s = R(0.35, 0.7); p.vr = R(-8, 8); add(p); }
  }
  else if (n == "boom") {
    { Part p = P(PK::Spr, x, y); p.n = "q_boom"; p.l = 0.3; p.grow = 1.5; p.r = R(-1, 1); add(p); }
    for (int i = 0; i < 6; i++) { Part p = P(PK::Puff, x, y); p.vx = R(-200, 200); p.vy = R(-200, 120); p.l = R(0.4, 0.8); p.s = R(0.5, 1.2); p.r = R(0, 6); add(p); }
  }
  else if (n == "hurt") for (int i = 0; i < 10; i++) { double q = R(0, TAU); Part p = P(PK::Star, x, y); p.vx = std::cos(q) * 260; p.vy = std::sin(q) * 260; p.l = 0.5; p.s = 0.6; p.vr = 8; add(p); }
  else if (n == "splash") {
    for (int i = 0; i < std::min(16.0, 5 + (undef(a) ? 0 : a) / 70); i++) { Part p; p.k = PK::Drop; p.x = x + R(-24, 24); p.y = y; p.vx = R(-190, 190); p.vy = R(-520, -140); p.g = 1500; p.l = R(0.4, 0.8); p.s = R(3, 8); add(p); }
    ring(x, y, 0.4, 90, 0xdcfaff, true);
  }
  else if (n == "bigsplash") for (int i = 0; i < 70; i++) { Part p; p.k = PK::Drop; p.x = x + R(-190, 190); p.y = y; p.vx = R(-420, 420); p.vy = R(-1300, -300); p.g = 1800; p.l = R(0.9, 1.7); p.s = R(6, 24); p.c = 0x6a3414; p.hasC = true; add(p); }
  else if (n == "bubbles") for (int i = 0; i < 5; i++) { Part p; p.k = PK::Bub; p.x = x + R(-20, 20); p.y = y + R(-20, 20); p.vx = R(-40, 40); p.vy = R(-120, -50); p.l = R(0.7, 1.4); p.s = R(3, 9); add(p); }
  else if (n == "warp") for (int i = 0; i < 26; i++) { double q = R(0, TAU), d = R(40, 130); Part p = P(PK::Star, x + std::cos(q) * d, y - 40 + std::sin(q) * d); p.vx = -std::cos(q) * d * 2.2; p.vy = -std::sin(q) * d * 2.2; p.l = 0.45; p.s = R(0.3, 0.7); p.vr = 9; add(p); }
  else if (n == "glow") {
    for (int i = 0; i < 24; i++) { double q = (i / 24.0) * TAU, vx = std::cos(q) * R(200, 700), vy = std::sin(q) * R(200, 700), l = R(0.4, 0.8); spark(x, y, vx, vy, l, 0xfff0a0); }
    ring(x, y, 0.7, 420, 0xfff0a0);
  }
  else if (n == "flipg") { ring(x, y, 0.4, 150, 0xff78e6); for (int i = 0; i < 12; i++) { double px = x + R(-30, 30), vy = R(-300, 300); spark(px, y, 0, vy, 0.4, 0xff9af0); } }
  else if (n == "puff") { Part p = P(PK::Puff, x, y); p.l = 0.3; p.s = 0.6; add(p); }
  else if (n == "piece") { Part p = P(PK::Piece, x, y); p.vy = -260; p.l = 2.6; add(p); fx("star", x, y); }
  else if (n == "cartoff") { Part p = P(PK::Spr, x, y); p.n = "minecart"; p.vx = 260; p.vy = -300; p.g = 1700; p.l = 1.4; p.vr = 5; add(p); }
}
void updateParts(double dt) {
  for (int i = (int)parts.size() - 1; i >= 0; i--) {
    Part& p = parts[i];
    p.t += dt;
    if (p.t >= p.l) { if (i != (int)parts.size() - 1) parts[i] = std::move(parts.back()); parts.pop_back(); continue; }
    p.vy += p.g * dt; p.x += p.vx * dt; p.y += p.vy * dt; p.r += p.vr * dt;
    if (p.k == PK::Puff || p.k == PK::Bub) { p.vx *= 0.95; p.vy *= 0.97; }
  }
}
void drawParts(Canvas& g, BLRgba32 bitCol) {
  static const int STAR = As::find("q_star"), PUFF = As::find("q_puff"), GEAR = As::find("gear");
  auto rgb = [](uint32_t c) { return BLRgba32(0xFF000000u | c); };
  for (const Part& p : parts) {
    const double f = p.t / p.l, a = 1 - f;
    switch (p.k) {
      case PK::Spark: g.globalAlpha(a); g.strokeStyle(rgb(p.c)); g.lineWidth(3); g.lineCap(BL_STROKE_CAP_ROUND); g.beginPath(); g.moveTo(p.x, p.y); g.lineTo(p.x - p.vx * 0.035, p.y - p.vy * 0.035); g.stroke(); g.globalAlpha(1); break;
      case PK::Star: spr(g, STAR, p.x, p.y, Op().S(p.s * (f < 0.2 ? f * 5 : 1)).R(p.r).A(std::min(1.0, a * 2))); break;
      case PK::Puff: spr(g, PUFF, p.x, p.y, Op().S(p.s * (0.6 + f * 0.8)).R(p.r).A(a * 0.85)); break;
      case PK::Spr: spr(g, p.an ? fr(p.n, p.t, p.an) : As::find(p.n), p.x, p.y, Op().S(p.grow ? (0.4 + std::min(1.0, f * 3) * 0.7) * p.grow : 1).R(p.r).A(std::min(1.0, a * 3))); break;
      case PK::Ring: g.globalAlpha(a); g.strokeStyle(rgb(p.c)); g.lineWidth(2 + a * 9); g.beginPath(); g.ellipse(p.x, p.y, p.s * std::sqrt(f), p.s * std::sqrt(f) * (p.flat ? 0.3 : 1), 0, 0, TAU); g.stroke(); g.globalAlpha(1); break;
      case PK::Bit: g.save(); g.translate(p.x, p.y); g.rotate(p.r); g.globalAlpha(std::min(1.0, a * 3)); g.fillStyle(p.hasC ? rgb(p.c) : bitCol); g.strokeStyle("#2a1330"); g.lineWidth(3); g.beginPath(); g.roundRect(-p.s / 2, -p.s / 2, p.s, p.s, 3); g.fill(); g.stroke(); g.restore(); break;
      case PK::Drop: g.globalAlpha(std::min(1.0, a * 2)); g.fillStyle(p.hasC ? rgb(p.c) : BLRgba32(0xFFbff4ffu)); g.beginPath(); g.arc(p.x, p.y, p.s, 0, TAU); g.fill(); g.globalAlpha(1); break;
      case PK::Bub: g.globalAlpha(std::min(1.0, a * 2) * 0.8); g.strokeStyle("#e0ffff"); g.lineWidth(2); g.beginPath(); g.arc(p.x, p.y, p.s, 0, TAU); g.stroke(); g.globalAlpha(1); break;
      case PK::Piece: { double y = p.y + 60 * f; glow(g, p.x, y, 170, 0xffe278, std::min(1.0, a * 3)); spr(g, GEAR, p.x, y, Op().S(0.62).R(p.t * 2).A(std::min(1.0, a * 4))); break; }
      case PK::Text: { double s = p.t < 0.12 ? 0.6 + p.t * 5 : 1.15 - std::min(0.15, (p.t - 0.12) * 1.5); text(g, p.tx, p.x, p.y, 30 * s, "#fff6b0", Align::Center, std::min(1.0, a * 3)); break; }
    }
  }
}

/* ---------- colour moods of the fifteen levels ----------
   haze: colour of the distance, hills: near to far, tint: light over the scene */
const Mood MOOD[15] = {
  {"#ffe9b8", {"#6fb544", "#8fc968", "#b9dc9a"}, nullptr, 0, "leaves", false},
  {"#c77aa8", {"#4a5f8a", "#6b6da6", "#946fae"}, "#5a3a90", 0.2, "fireflies", true},
  {"#c98a70", {"#566b3c", "#7a7a50", "#a07a62"}, "#ff9a50", 0.08, "wind", false},
  {"#2c2a66", {"#1c1a48", "#26235c", "#322f74"}, "#101040", 0.2, "spores", false},
  {"#8a6ad0", {"#3b2a78", "#5a3f9c", "#7a5abc"}, nullptr, 0, "glitter", false},
  {"#1c86a0", {"#0f4a68", "#146480", "#1a7a94"}, "#0a5a90", 0.16, "bubbles", false},
  {"#ffe0ea", {"#f39ac0", "#f7b6d2", "#fbd2e2"}, nullptr, 0, "sugar", false},
  {"#ffc070", {"#8a4a24", "#b06a34", "#d08a4c"}, "#ff7a20", 0.1, "embers", false},
  {"#ffd6ec", {"#f08ac0", "#f4aad0", "#f8c8e2"}, nullptr, 0, "sugar", false},
  {"#33407c", {"#4a3868", "#4a4a80", "#46548e"}, "#2a2a78", 0.14, "dust", false},
  {"#f0cdb8", {"#5f8f8c", "#86aaa2", "#b0c2b4"}, nullptr, 0, "dust", false},
  {"#b08a48", {"#5a3420", "#7a5028", "#9a6c34"}, "#ffb040", 0.08, "dust", false},
  {"#8a7ad8", {"#6f5fc0", "#8f80d8", "#b0a4ec"}, nullptr, 0, "stars", false},
  {"#8f80c0", {"#7a6cc0", "#9a8cd4", "#beb0e8"}, nullptr, 0, "stars", false},
  {"#4a6a52", {"#2a2a44", "#3a3f58", "#4c5a62"}, "#301860", 0.16, "embers2", false},
};
const char* const LIQ[5][2] = {{"#8a5cd0", "#4a2a90"}, {"#6ad0ff", "#2060a0"}, {"#8a4a20", "#4a2208"}, {"#7ae0c0", "#208a80"}, {"#a050e0", "#401080"}};
static const std::vector<std::vector<std::string>> BIG = {{"windmill", "oak", "pillows", "hay", "shroom"}, {"crystal", "glowshroom", "mine", "pillar", "arch"}, {"cake", "cotton", "ginger", "icecream", "lollies"}, {"tower2", "teddy", "top", "dollhouse", "rocket"}, {"nightower", "clocktree", "moonpole", "mirror", "gate"}};
const std::vector<std::vector<std::string>> SMALL = {{"rose", "sunfl", "toads", "grass", "fence", "berry", "daisy", "bell", "grass", "daisy"}, {"gshroom", "pinkc", "crate", "stalag", "fern", "gold", "lantern", "moss", "gshroom", "moss"}, {"gumdrop", "canes", "cupcake", "chocrock", "macaron", "jello", "liquo", "wafer"}, {"cubes", "cactus", "pencils", "marbles", "yoyo", "duck", "car", "rings"}, {"bloom", "swirl", "streetlamp", "starcry", "melt", "thorn", "oldpil", "bloom"}};
static BLRgba32 mix(BLRgba32 a, BLRgba32 b, double f) {
  auto m = [&](uint32_t v, uint32_t w) { return (uint32_t)jsRound(v + ((double)w - v) * f); };
  return BLRgba32(m(a.r(), b.r()), m(a.g(), b.g()), m(a.b(), b.b()), 255);
}

/* ---------- scenery ---------- */
static const double LW = 2816;  // width of a layer, repeated
Snapshot snapshot(int world) {
  Snapshot s;
  s.pages.resize(18);
  for (int i = 0; i < 18; i++) if (const Img* p = As::page(i)) s.pages[i] = p->img;
  if (const Img* t = As::img("tex" + std::to_string(world + 1))) s.tex = t->img;
  if (const Img* t = As::img("cap" + std::to_string(world + 1))) s.cap = t->img;
  return s;
}
namespace {
// Sprites of the distance are drawn at a fraction of their size: a copy that is halved step by step keeps them calm
// where plain interpolation would skip picture points.
struct Painter {
  const Snapshot& snap;
  double res;
  std::map<std::pair<int, int>, BLImage> small;
  static BLImage half(const BLImage& s) {
    int w = (s.width() + 1) / 2, h = (s.height() + 1) / 2;
    BLImage o(w, h, BL_FORMAT_PRGB32);
    BLImageData a, b;
    s.get_data(&a);
    o.make_mutable(&b);
    for (int y = 0; y < h; y++) {
      const uint32_t* r0 = (const uint32_t*)((const uint8_t*)a.pixel_data + (intptr_t)(y * 2) * a.stride);
      const uint32_t* r1 = y * 2 + 1 < a.size.h ? (const uint32_t*)((const uint8_t*)r0 + a.stride) : nullptr;
      uint32_t* q = (uint32_t*)((uint8_t*)b.pixel_data + (intptr_t)y * b.stride);
      for (int x = 0; x < w; x++) {
        bool in = x * 2 + 1 < a.size.w;
        uint32_t p[4] = {r0[x * 2], in ? r0[x * 2 + 1] : 0, r1 ? r1[x * 2] : 0, in && r1 ? r1[x * 2 + 1] : 0}, v = 0;
        for (int sh = 0; sh < 32; sh += 8) { uint32_t t = 2; for (uint32_t c : p) t += c >> sh & 255; v |= (t >> 2) << sh; }
        q[x] = v;
      }
    }
    return o;
  }
  void spr(BLContext& g, const std::string& n, double x, double y, double s, double sx) {
    int id = As::find(n);
    if (id < 0) return;
    const As::Sprite& f = As::sprite(id);
    if (snap.pages[f.page].is_empty()) return;
    double net = s / D * res;  // picture points -> points of the layer
    int lv = 0;
    while (lv < 3 && net * (1 << lv) < 0.6) lv++;
    g.save();
    g.translate(x, y); g.scale(sx * s, s);
    BLRect dst(-f.ax / D, -f.ay / D, f.w / D, f.h / D);
    if (!lv) g.blit_image(dst, snap.pages[f.page], BLRectI(f.x, f.y, f.w, f.h));
    else {
      for (int i = 1; i <= lv; i++) if (!small.count({id, i})) {
        if (i > 1) { small[{id, i}] = half(small[{id, i - 1}]); continue; }
        BLImage cut(f.w, f.h, BL_FORMAT_PRGB32);
        BLContext c(cut);
        c.set_comp_op(BL_COMP_OP_SRC_COPY);
        c.blit_image(BLPointI(0, 0), snap.pages[f.page], BLRectI(f.x, f.y, f.w, f.h));
        c.end();
        small[{id, 1}] = half(cut);
      }
      const BLImage& q = small[{id, lv}];
      // (odd sizes: the last row of the halved copy stands for half a point more)
      double k = (double)(1 << lv);
      g.blit_image(BLRect(dst.x, dst.y, q.width() * k / D, q.height() * k / D), q);
    }
    g.restore();
  }
};
}  // namespace
Scene::~Scene() { for (auto& l : layers) Back::forget(l.im.id); }

std::unique_ptr<Scene> buildScene(std::shared_ptr<Level> lvp, const Snapshot& snap, double res) {
  const Level& lv = *lvp;
  auto out = std::make_unique<Scene>();
  Scene& S = *out;
  S.lv = lvp; S.n = lv.n; S.wi = lv.def.world; S.mood = &MOOD[lv.n]; S.res = res;
  const Mood& mood = *S.mood;
  const int wi = S.wi;
  S.tall = lv.def.tower;
  S.air = lv.def.grav || lv.def.fly || S.tall;
  const bool air = S.air;
  U::Rng rng(900 + lv.n * 31);
  Painter pt{snap, res, {}};
  const As::Cap cap = As::CAP[wi];
  auto width = [&](const std::string& n) { double w, h; size(As::find(n), w, h); return w; };

  // a piece of ground floating in the air, with crumbs below
  auto island = [&](BLContext& g, double X, double y, double w, double k) {
    const double a = w * 0.66, d = std::min(150.0, w * 0.5) * (0.8 + k * 0.3);
    BLPath p;
    p.move_to(X - a, y); p.line_to(X + a, y); p.cubic_to(X + a * 1.02, y + d * 0.42, X + a * 0.62, y + d * 0.4, X + a * 0.42, y + d * 0.72); p.cubic_to(X + a * 0.26, y + d, X + a * 0.02, y + d * 0.86, X - a * 0.12, y + d * 1.02);
    p.cubic_to(X - a * 0.34, y + d * 0.9, X - a * 0.4, y + d * 0.52, X - a * 0.64, y + d * 0.5); p.cubic_to(X - a * 0.94, y + d * 0.44, X - a * 1.02, y + d * 0.3, X - a, y); p.close();
    g.set_stroke_join(BL_STROKE_JOIN_ROUND); g.set_stroke_width(7 * k + 2); g.stroke_path(p, BLRgba32(0xFF1c1038u));
    BLPattern q(snap.tex, BL_EXTEND_MODE_REPEAT, BLMatrix2D::make_scaling(0.5 * k + 0.15));
    g.fill_path(p, q);
    BLGradient l(BLLinearGradientValues(0, y, 0, y + d));
    l.add_stop(0, BLRgba32(20, 0, 40, 0)); l.add_stop(1, BLRgba32(20, 0, 40, 153));
    g.fill_path(p, l);
    const double s = (0.5 * k + 0.3) / D, hh = cap.h * s;
    BLMatrix2D m(s, 0, 0, s, X - a - 6, y - cap.y * s);
    BLPattern c(snap.cap, BL_EXTEND_MODE_REPEAT_X_PAD_Y, m);
    BLPath r;
    Canvas::addRoundRect(r, X - a - 6, y - cap.y * s, a * 2 + 12, hh, 0, 0, 12, 12);
    g.fill_path(r, c);
  };
  // one layer: hills with things standing on them, dipped into the haze of the distance
  auto layer = [&](double f, double base, double amp, double scale, double haze, BLRgba32 col, const std::vector<std::string>& list, double gap, bool small = false) {
    Scene::Layer L;
    L.f = f;
    L.im.w = (float)LW; L.im.h = (float)H; L.im.id = Back::newId();
    L.im.img.create((int)std::lround(LW * res), (int)std::lround(H * res), BL_FORMAT_PRGB32);
    BLContext g(L.im.img);
    g.clear_all();
    g.scale(res, res);
    double ph[3];
    for (double& v : ph) v = rng() * TAU;
    auto y = [&](double x) { return base + (std::sin((x / LW) * TAU * 2 + ph[0]) * 0.55 + std::sin((x / LW) * TAU * 5 + ph[1]) * 0.3 + std::sin((x / LW) * TAU * 9 + ph[2]) * 0.15) * amp; };
    double x = rng() * gap;
    std::string last;
    struct Th { std::string n; double x, s, f; };
    std::vector<Th> things;
    while (x < LW - 60) {
      std::string nme;
      do nme = list[(size_t)std::floor(rng() * list.size())]; while (nme == last && list.size() > 1);
      last = nme;
      double s = scale * (0.8 + rng() * 0.4), fl2 = rng() < 0.5 && nme != "windmill" ? -1 : 1;
      things.push_back({nme, x, s, fl2});
      x += gap * (0.6 + rng() * 0.8);
    }
    auto stand = [&] { for (auto& t : things) for (double o : {0.0, LW, -LW}) { double X = t.x + o; if (X < -400 || X > LW + 400) continue; pt.spr(g, "d_" + t.n, X, y(t.x) + 14 * scale, t.s, t.f); } };
    if (air) {  // no ground in the sky: every landmark stands on its own floating island
      for (auto& th : things) { const double yy = 200 + rng() * (H - 330), w = width("d_" + th.n) * th.s; for (double o : {0.0, LW, -LW}) { double X = th.x + o; if (X < -w * 2 || X > LW + w * 2) continue; island(g, X, yy, w, scale); pt.spr(g, "d_" + th.n, X, yy + 4, th.s, th.f); } }
    } else {
      if (!small) stand();
      BLGradient gr(BLLinearGradientValues(0, base - amp, 0, H));
      gr.add_stop(0, col); gr.add_stop(1, mix(css(small ? "#20183a" : mood.haze), css(mood.hills[0]), small ? 0.55 : 0.35));
      BLPath p, top;
      p.move_to(0, H);
      for (double q = 0; q <= LW; q += 16) { p.line_to(q, y(q)); if (q == 0) top.move_to(q, y(q) + 3); else top.line_to(q, y(q) + 3); }
      p.line_to(LW, H); p.close();
      g.fill_path(p, gr);
      g.set_stroke_caps(BL_STROKE_CAP_BUTT); g.set_stroke_join(BL_STROKE_JOIN_MITER_CLIP); g.set_stroke_width(5 * scale + 2);
      g.stroke_path(top, BLRgba32(255, 255, 255, 71));
      if (small) stand();
    }
    if (haze) { g.set_comp_op(BL_COMP_OP_SRC_ATOP); g.set_global_alpha(haze); g.fill_rect(BLRect(0, 0, LW, H), css(mood.haze)); }
    g.end();
    S.layers.push_back(std::move(L));
  };
  const auto &B = BIG[wi], &Q = SMALL[wi];
  auto hill = [&](int i) { return css(mood.hills[i]); };
  if (lv.def.sea) { layer(0.16, 560, 60, 0.42, 0.72, hill(2), {"crystal", "arch", "pillar"}, 520); layer(0.4, 620, 50, 0.66, 0.5, hill(1), {"glowshroom", "crystal", "arch"}, 640); }
  else if (air) { layer(0.1, 0, 0, 0.28, 0.8, hill(2), B, 560); layer(0.24, 0, 0, 0.42, 0.66, hill(1), B, 900); }
  else { layer(0.12, 500, 50, 0.36, 0.66, hill(2), B, 420); layer(0.26, 560, 60, 0.56, 0.42, hill(1), B, 620); layer(0.46, 640, 50, 0.8, 0.32, hill(0), B, 980); layer(0.66, 690, 26, 1.0, 0.08, mix(hill(0), css("#201030"), 0.25), Q, 190, true); }

  // dark blurred things right in front of the eye (blurred, so half the resolution is enough)
  if (!air) {
    const double k = 0.5;
    S.front.w = (float)LW; S.front.h = 420;
    S.front.img.create((int)(LW * k), (int)(420 * k), BL_FORMAT_PRGB32);
    BLContext g(S.front.img);
    g.clear_all();
    g.scale(k, k);
    Painter fp{snap, k, {}};
    double fx = 200;
    while (fx < LW - 200) { const std::string& nm = Q[(size_t)std::floor(rng() * Q.size())]; double s = 2.1 + rng() * 0.8, sx = rng() < 0.5 ? -1 : 1; fp.spr(g, "d_" + nm, fx, 425, s, sx); fx += 620 + rng() * 700; }
    g.end();
    // three box blurs, together as wide as the browser's blur(5px)
    BLImageData d;
    S.front.img.make_mutable(&d);
    const int w = d.size.w, h = d.size.h, r = 2;
    std::vector<uint32_t> tmp((size_t)w * h);
    auto row = [&](int y) { return (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)y * d.stride); };
    for (int pass = 0; pass < 3; pass++) {
      auto box = [&](auto rd, auto wr, int n) {
        int sum[4] = {0, 0, 0, 0};
        auto acc = [&](int i, int sgn) { if (i < 0 || i >= n) return; uint32_t v = rd(i); for (int c = 0; c < 4; c++) sum[c] += sgn * (int)(v >> (c * 8) & 255); };
        for (int i = 0; i < r; i++) acc(i, 1);
        for (int i = 0; i < n; i++) { acc(i + r, 1); acc(i - r - 1, -1); uint32_t v = 0; for (int c = 0; c < 4; c++) v |= (uint32_t)((sum[c] + r) / (2 * r + 1)) << (c * 8); wr(i, v); }
      };
      for (int y = 0; y < h; y++) { uint32_t* p = row(y); box([&](int i) { return p[i]; }, [&](int i, uint32_t v) { tmp[(size_t)y * w + i] = v; }, w); }
      for (int x = 0; x < w; x++) box([&](int i) { return tmp[(size_t)i * w + x]; }, [&](int i, uint32_t v) { row(i)[x] = v; }, h);
    }
    BLContext g2(S.front.img);
    g2.set_comp_op(BL_COMP_OP_SRC_ATOP);
    g2.fill_all(BLRgba32(24, 10, 44, 184));
    g2.end();
  }
  for (int i = 0; i < 46; i++) { Scene::Mote m; m.x = rng() * 1400; m.y = rng() * 800; m.d = 0.3 + rng() * 0.9; m.ph = rng() * TAU; m.q = rng(); S.motes.push_back(m); }
  return out;
}

void Scene::back(Canvas& g, double cx, double cy, double t, double prog) const {
  const Img* sky = As::img("sky" + std::to_string(lv->def.sky));
  const double wpx = lv->rooms[0].x1 * TS, H0 = lv->h * TS - H;
  if (sky) {
    if (tall) { double h = sky->h * (W / sky->w), f = clamp(cy / H0, 0, 1); Back::image(g, *sky, 0, -(h - H) * f, W, h); }
    else { double sc = (H * 1.14) / sky->h, w = sky->w * sc, f = clamp(cx / std::max(1.0, wpx - W), 0, 1), v = clamp(cy / std::max(1.0, H0), 0, 1); Back::image(g, *sky, -(w - W) * f, -(H * 0.14) * v, w, H * 1.14); }
  } else { g.fillStyle(mood->haze); g.fillRect(0, 0, W, H); }
  const double vy = H0 - cy;
  for (auto& l : layers) {
    double x = -std::fmod(cx * l.f + (air ? t * 14 * l.f : 0), LW);
    if (x > 0) x -= LW;
    const double y = air ? std::sin(t * 0.4 + l.f * 9) * 8 : std::max(-30.0, vy * l.f * 0.55);
    Back::image(g, l.im, x, y, LW, H);
    if (x + LW < W) Back::image(g, l.im, x + LW, y, LW, H);
  }
  if (mood->dusk && prog > 0.2) {
    const double a = std::min(1.0, (prog - 0.2) * 1.5);
    g.fillStyle(rgba(16, 14, 60, (float)(a * 0.5))); g.fillRect(0, 0, W, H);
    g.fillStyle("#fff8d0");
    for (int i = 0; i < 70; i++) { g.globalAlpha(a * (0.4 + 0.6 * std::fabs(std::sin(t * 1.4 + i)))); g.fillRect(U::hash(i, 3) * W, U::hash(i, 5) * 330, 2.5, 2.5); }
    g.globalAlpha(1);
  }
}
// what floats in the air
void Scene::airDraw(Canvas& g, double cx, double cy, double t) const {
  const std::string k = mood->air;
  const bool wind = k == "wind", leaves = wind || k == "leaves", embers = k == "embers" || k == "embers2", bubbles = k == "bubbles", sugar = k == "sugar", glows = k == "fireflies" || k == "spores", stars = k == "glitter" || k == "stars";
  for (auto& m : motes) {
    const double d = m.d, ph = m.ph;
    double x = m.x - cx * d * 0.9, y = m.y - cy * d * 0.7;
    if (leaves) { double v = wind ? 330 : 70; x += t * v * d; y += t * 30 * d + std::sin(t * 2 + ph) * 26; }
    else if (embers) { y -= t * 60 * d; x += std::sin(t + ph) * 30; }
    else if (bubbles) { y -= t * 50 * d; x += std::sin(t * 2 + ph) * 10; }
    else if (sugar) { y += t * 38 * d; x += std::sin(t + ph) * 30; }
    else { x += std::sin(t * 0.5 + ph) * 40; y += std::cos(t * 0.4 + ph) * 30; }
    x = std::fmod(std::fmod(x, 1400) + 1400, 1400) - 60; y = std::fmod(std::fmod(y, 800) + 800, 800) - 40;
    if (leaves) { g.save(); g.translate(x, y); g.rotate(t * 2 * d + ph); g.globalAlpha(0.75); g.fillStyle(m.q < 0.5 ? "#ffd0e0" : m.q < 0.8 ? "#d6f0a0" : "#ffe08a"); g.beginPath(); g.ellipse(0, 0, 7 * d + 2, 3 * d + 1.5, 0, 0, TAU); g.fill(); g.restore(); }
    else if (glows) glow(g, x, y, 14 * d + 5, k == "spores" ? 0x78f0ff : 0xfff082, 0.35 + 0.5 * std::sin(t * 2 + ph * 3));
    else if (stars) { double a = std::fabs(std::sin(t * 1.6 + ph * 4)); g.globalAlpha(a); g.fillStyle(m.q < 0.5 ? "#ffffff" : "#ffd6ff"); double s = 2 + d * 4 * a; g.beginPath(); g.moveTo(x - s, y); g.quadraticCurveTo(x, y, x, y - s); g.quadraticCurveTo(x, y, x + s, y); g.quadraticCurveTo(x, y, x, y + s); g.quadraticCurveTo(x, y, x - s, y); g.fill(); g.globalAlpha(1); }
    else if (bubbles) { g.globalAlpha(0.5); g.strokeStyle("#d8ffff"); g.lineWidth(1.6); g.beginPath(); g.arc(x, y, 3 + d * 6, 0, TAU); g.stroke(); g.globalAlpha(1); }
    else {
      double r = 1.5 + d * 2;
      if (sugar) { g.globalAlpha(0.85); g.fillStyle("#ffffff"); r = 1.5 + d * 2.5; }
      else if (embers) { g.globalAlpha(0.5 + 0.5 * std::sin(t * 5 + ph)); g.fillStyle(k == "embers" ? "#ffd070" : "#c890ff"); r = 1.5 + d * 2.4; }
      else { g.globalAlpha(0.28); g.fillStyle("#fff4d0"); }
      g.beginPath(); g.arc(x, y, r, 0, TAU); g.fill(); g.globalAlpha(1);
    }
  }
}
void Scene::frontDraw(Canvas& g, double cx, double cy) const {
  if (air || !front.ok()) return;
  const double y = H - 250 + (lv->h * TS - H - cy) * 1.3;
  if (y > H) return;
  const double x = -std::fmod(cx * 1.38, LW);
  g.drawImage(front, x, y, LW, 420);
  if (x + LW < W) g.drawImage(front, x + LW, y, LW, 420);
}

/* ---------- the ground ---------- */
static const BLRgba32 LINE[5] = {BLRgba32(0xFF2f1a16u), BLRgba32(0xFF15123au), BLRgba32(0xFF5a1c24u), BLRgba32(0xFF2c1a34u), BLRgba32(0xFF17103au)};
static const int N = 4;      // tiles per chunk
static const double BL = 3;  // a little border around each
static bool full(int t) { return t == T::ROCK || t == T::STONE || t == T::CONVR || t == T::CONVL || t == T::ICE; }
static bool body(int t) { return full(t) || slopeOf(t); }

Ground::Ground(std::shared_ptr<Level> l) : lv(l), wi(l->def.world), w(l->w), h(l->h) {
  // how deep inside the ground a tile lies: gives soft dark cores
  depth.assign((size_t)w * h, 9);
  std::vector<int> q;
  for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) if (!full(lv->map[(size_t)r * w + c])) { depth[(size_t)r * w + c] = 0; q.push_back(r * w + c); }
  for (size_t i = 0; i < q.size(); i++) {
    int k = q[i], d = depth[k] + 1, c = k % w;
    if (d > 6) continue;
    for (int j : {c > 0 ? k - 1 : -1, c < w - 1 ? k + 1 : -1, k - w, k + w}) if (j >= 0 && j < w * h && depth[j] > d) { depth[j] = (uint8_t)d; q.push_back(j); }
  }
  seen = C::s->map;
}
int Ground::id(int c, int r) const {
  const auto& m = C::s->map;
  if (c < 0 || c >= w) return T::ROCK;
  if (r < 0) return m[c] == T::ROCK ? T::ROCK : 0;
  if (r >= h) r = h - 1;
  return m[(size_t)r * w + c];
}
// the edge of the ground as a pattern whose surface lies at y
void Ground::capPattern(BLPattern& p, double y) const {
  const Img* cap = As::img("cap" + std::to_string(wi + 1));
  if (!cap) return;
  p.create(cap->img, BL_EXTEND_MODE_REPEAT_X_PAD_Y, BLMatrix2D(1 / D, 0, 0, 1 / D, 0, y - As::CAP[wi].y / D));
}
// the edge along a level or sloping line
void Ground::capStrip(BLContext& g, double x, double x1, double y, double sl) const {
  BLPattern p;
  capPattern(p, 0);
  BLMatrix2D m = g.user_transform();
  g.apply_transform(BLMatrix2D(1, sl, 0, 1, 0, y - sl * x));
  g.fill_rect(BLRect(x, -As::CAP[wi].y / D, x1 - x + 0.4, As::CAP[wi].h / D), p);
  g.set_transform(m);
}
Ground::Chunk Ground::paint(int cx, int cy) const {
  Chunk out;
  const int X0 = cx * N, Y0 = cy * N;
  BLPath path;
  struct TileP { int c, r; BLPath p; bool l, t, rr, b; };
  std::vector<TileP> tilesP;
  for (int r = Y0 - 1; r <= Y0 + N; r++) for (int c = X0 - 1; c <= X0 + N; c++) {
    const int t = id(c, r);
    const double x = c * TS, y = r * TS;
    if (!body(t)) continue;
    out.any = true;
    if (full(t)) {
      const bool U1 = body(id(c, r - 1)), D1 = body(id(c, r + 1)), L1 = body(id(c - 1, r)), R1 = body(id(c + 1, r));
      const double q = 16;
      BLPath tp;
      Canvas::addRoundRect(tp, x - (L1 ? 0.6 : 0), y - (U1 ? 0.6 : 0), TS + (R1 ? 1.2 : L1 ? 0.6 : 0), TS + (D1 ? 1.2 : 0.6), !U1 && !L1 ? q : 0, !U1 && !R1 ? q : 0, !D1 && !R1 ? q : 0, !D1 && !L1 ? q : 0);
      path.add_path(tp);
      if (!L1 || !R1 || !D1) tilesP.push_back({c, r, tp, L1, U1, R1, D1});
    } else { const Slope& s = *slopeOf(t); path.move_to(x - 0.6, y + TS + 0.6); path.line_to(x - 0.6, y + TS - s.a * TS); path.line_to(x + TS + 0.6, y + TS - s.b * TS); path.line_to(x + TS + 0.6, y + TS + 0.6); path.close(); }
  }
  if (!out.any) return out;
  const int px = (int)std::lround((N * TS + BL * 2) * sc);
  out.img.create(px, px, BL_FORMAT_PRGB32);
  BLContext g(out.img);
  g.clear_all();
  g.set_transform(BLMatrix2D(sc, 0, 0, sc, (BL - X0 * TS) * sc, (BL - Y0 * TS) * sc));
  g.set_stroke_join(BL_STROKE_JOIN_ROUND); g.set_stroke_width(9); g.stroke_path(path, LINE[wi]);
  if (const Img* tex = As::img("tex" + std::to_string(wi + 1))) g.fill_path(path, BLPattern(tex->img, BL_EXTEND_MODE_REPEAT, BLMatrix2D::make_scaling(0.625)));
  // darker towards the inside
  {
    const int M = N + 4;
    BLImage dark(M, M, BL_FORMAT_PRGB32);
    BLImageData d;
    dark.make_mutable(&d);
    for (int r = 0; r < M; r++) for (int c = 0; c < M; c++) {
      const int C1 = X0 + c - 2, R1 = Y0 + r - 2, dd = C1 < 0 || C1 >= w ? 4 : R1 < 0 || R1 >= h ? 5 : depth[(size_t)R1 * w + C1];
      const uint32_t a = (uint32_t)std::min(190, std::max(0, dd - 1) * 42);
      ((uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)r * d.stride))[c] = a << 24 | (14 * a / 255) << 16 | 24 * a / 255;
    }
    g.fill_path(path, BLPattern(dark, BL_EXTEND_MODE_PAD, BLMatrix2D(TS, 0, 0, TS, (X0 - 2) * TS, (Y0 - 2) * TS)));
  }
  // light from the left, shade on the right and below
  for (auto& t : tilesP) {
    const double x = t.c * TS, y = t.r * TS;
    auto shade = [&](double x0, double y0, double x1, double y1, BLRgba32 a, BLRgba32 b) { BLGradient l(BLLinearGradientValues(x0, y0, x1, y1)); l.add_stop(0, a); l.add_stop(1, b); g.fill_path(t.p, l); };
    if (!t.l) shade(x, 0, x + 16, 0, BLRgba32(255, 255, 255, 77), BLRgba32(255, 255, 255, 0));
    if (!t.rr) shade(x + TS - 26, 0, x + TS, 0, BLRgba32(20, 0, 40, 0), BLRgba32(20, 0, 40, 128));
    if (!t.b) shade(0, y + TS - 26, 0, y + TS, BLRgba32(20, 0, 40, 0), BLRgba32(20, 0, 40, 128));
  }
  for (int r = Y0 - 1; r <= Y0 + N; r++) for (int c = X0 - 1; c <= X0 + N; c++) {
    const int t = id(c, r);
    if (const Slope* s = slopeOf(t)) { const double x = c * TS; capStrip(g, x - 0.5, x + TS + 0.5, (r + 1) * TS - s->a * TS, s->a - s->b); }
    else if (full(t) && !body(id(c, r - 1))) { const bool L1 = body(id(c - 1, r)), R1 = body(id(c + 1, r)); capStrip(g, c * TS - (L1 ? 0.3 : 7), (c + 1) * TS + (R1 ? 0.3 : 7), r * TS); }
  }
  g.end();
  return out;
}
// one-way ledges are thin pieces of turf
void Ground::ledge(Canvas& g, double x, double y, int n) {
  g.beginPath(); g.roundRect(x - 5, y + 2, n * TS + 10, 34, 6, 6, 18, 18);
  g.strokeStyle(LINE[wi]); g.lineJoin(BL_STROKE_JOIN_MITER_CLIP); g.lineWidth(7); g.stroke(); g.fillStyle(LINE[wi]); g.fill();
  BLPattern p;
  capPattern(p, y);
  const double top = As::CAP[wi].y / D;
  g.beginPath(); g.roundRect(x - 5, y - top, n * TS + 10, 36 + top, 0, 0, 18, 18);
  g.fillStyle(p); g.fill();
}
static int64_t key(int x, int y) { return (int64_t)x << 32 | (uint32_t)y; }
void Ground::dirty(int c, int r) {
  // only what belongs to the ground is painted here: blocks that come and go change nothing
  const size_t i = (size_t)r * w + c;
  const int was = seen[i], now = C::s->map[i];
  seen[i] = (uint8_t)now;
  if (!body(was) && !body(now)) return;
  const int D4[5][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (auto& d : D4) chunks.erase(key(fl((c + d[0]) / (double)N), fl((r + d[1]) / (double)N)));
}
Ground::Chunk& Ground::get(int x, int y) {
  auto it = chunks.find(key(x, y));
  if (it == chunks.end()) {
    if (chunks.size() > 72) {
      // the oldest third goes
      std::vector<uint64_t> u;
      for (auto& [k, c] : chunks) u.push_back(c.used);
      std::nth_element(u.begin(), u.begin() + 24, u.end());
      const uint64_t lim = u[24];
      for (auto i = chunks.begin(); i != chunks.end();) if (i->second.used < lim) i = chunks.erase(i); else ++i;
    }
    it = chunks.emplace(key(x, y), paint(x, y)).first;
  }
  it->second.used = ++clock;
  return it->second;
}
void Ground::draw(Canvas& g, double cx, double cy) {
  if (g.scale() != sc) { sc = g.scale(); chunks.clear(); }
  const double Q = N * TS;
  const int x0 = fl(cx / Q), x1 = fl((cx + W) / Q), y0 = fl(cy / Q), y1 = fl((cy + H) / Q);
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { Chunk& c = get(x, y); if (c.any) g.c.blit_image(BLRect(x * Q - BL, y * Q - BL, c.img.width() / sc, c.img.height() / sc), c.img); }
  // paints one piece at a time in advance, so that nothing stutters later
  if (++wait % 3) return;
  const int A[4][4] = {{x1 + 1, x1 + 2, y0, y1}, {x0 - 1, x0 - 1, y0, y1}, {x0, x1, y1 + 1, y1 + 1}, {x0, x1, y0 - 1, y0 - 1}};
  for (auto& a : A) for (int x = a[0]; x <= a[1]; x++) for (int y = a[2]; y <= a[3]; y++) if (!chunks.count(key(x, y))) { get(x, y); return; }
}
}  // namespace Gfx
}  // namespace DH
