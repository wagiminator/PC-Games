// IRONFALL (native): the look of the six worlds - backdrops, tiles, liquids and drifting particles (themes.js).
// Tiles are painted once into pieces of the map in sprite pixels: 25 sprite pixels per tile.
#include <cstring>
#include "game.h"
#include "theme.h"

namespace IR { namespace Theme {
using Gfx::glowAt;
using U::clamp;
using U::rand;
using U::TAU;
static constexpr int S = 25, CH = 16, N = CH * S;
static inline int fl(double v) { return (int)std::floor(v); }
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }
static inline BLRgba32 cola(uint32_t rgb, double a) { return BLRgba32((uint32_t)std::lround(clamp(a, 0, 1) * 255) << 24 | rgb); }
static double hash(int x, int y, int s = 0) { return U::hash(x * 7919 + y * 104729, s + 17); }

const ThemeDef THEMES[6] = {
  {0x6a4a3a, 0x1a0e0a, 0xffc88a, {0x1f5a4a, 0x2f9a7a, 0x62e0b0, 0xc0ffe0}, "grass", {0x3cdcc8, 0x0d4a50, 0x1c8a8a, 0x8affe8}, "pollen", BLRgba32(60, 20, 30, 26)},
  {0x4a5688, 0x080a18, 0xc8d8ff, {0x3a2a6a, 0x6a4ac0, 0xb08aff, 0xf0e0ff}, "crystal", {0x7882ff, 0x141448, 0x3034a0, 0xb8c0ff}, "sparkle", BLRgba32(20, 20, 70, 26)},
  {0x8a2a3a, 0x180408, 0xffb0a8, {0x5a1024, 0xa02a40, 0xe85a6a, 0xffc0b0}, "flesh", {0x96ff3c, 0x1c4a08, 0x4a9a14, 0xd0ff80}, "spore", BLRgba32(60, 0, 20, 26)},
  {0x5a646c, 0x0a0c0e, 0xf0f4f8, {0x22262a, 0xe0a820, 0xffe070, 0xffffff}, "hazard", {0xff8c1e, 0x7a1a00, 0xe05a00, 0xffe070}, "ember", BLRgba32(50, 20, 0, 26)},
  {0x2c4a80, 0x02040c, 0xa8d8ff, {0x0a2038, 0x1470a0, 0x40e0ff, 0xe0ffff}, "neon", {0xff3cdc, 0x3c0036, 0xa01090, 0xffa0f0}, "data", BLRgba32(0, 10, 50, 26)},
  {0x2a6a80, 0x04141c, 0xb8f8ff, {0x7a2a3a, 0xd85a50, 0xff9a78, 0xffe0c0}, "flesh", {0x5ac8ff, 0x0a3448, 0x1a6a88, 0xb0f0ff}, "bubble", BLRgba32(0, 40, 60, 26)},
};
static bool is(const char* a, const char* b) { return !std::strcmp(a, b); }

/* ---------- small parts painted per world ---------- */
struct Parts { bool ready = false; const Img* tex[4]; BLImage topc[8], plank[4]; Img liq[8], liqBody; };
static Parts parts[6];
struct Cv {  // a small picture and its context, in sprite pixels
  BLImage im; BLContext c;
  Cv(int w, int h) : im(w, h, BL_FORMAT_PRGB32), c(im) { c.clear_all(); c.set_pattern_quality(BL_PATTERN_QUALITY_NEAREST); }
  void r(double x, double y, double w, double h, uint32_t rgb) { c.fill_rect(BLRect(x, y, w, h), col(rgb)); }
  void r(double x, double y, double w, double h, uint32_t rgb, double a) { c.fill_rect(BLRect(x, y, w, h), cola(rgb, a)); }
  BLImage& done() { c.end(); return im; }
};
static Img asImg(BLImage& b) { Img i; i.img = b; i.w = (float)b.width(); i.h = (float)b.height(); i.pix = true; i.id = Back::newId(); return i; }
static Parts& build(int i) {
  Parts& p = parts[i];
  if (p.ready) return p;
  p.ready = true;
  const ThemeDef& th = THEMES[i];
  static const Img none;
  for (int k = 0; k < 4; k++) { p.tex[k] = As::img("tex" + std::to_string(i) + (char)('A' + k)); if (!p.tex[k]) p.tex[k] = &none; }
  // eight variants of the edge on top of the ground, 25 x 14, the ground line is at y = 6
  for (int v = 0; v < 8; v++) {
    Cv g(S, 14);
    U::Rng r((uint32_t)(311 + v * 97 + i * 13));
    const uint32_t d = th.top[0], m = th.top[1], l = th.top[2], h = th.top[3];
    if (is(th.kind, "grass") || is(th.kind, "flesh")) {
      for (int x = 0; x < S; x++) { const int k = 3 + fl(r() * 3) + (std::sin(x * 0.8 + v) > 0.4 ? 1 : 0); g.r(x, 6, 1, k, m); g.r(x, 5, 1, 2, l); if (r() < 0.45) g.r(x, 5, 1, 1, h); g.r(x, 6 + k, 1, 1, d); }
      for (int q = 0; q < 6; q++) { const int x = fl(r() * S), k = 2 + fl(r() * (is(th.kind, "grass") ? 4 : 2)); g.r(x, 6 - k, 1, k, m); g.r(x, 6 - k, 1, 1, r() < 0.4 ? h : l); }
    } else if (is(th.kind, "crystal")) {
      g.r(0, 5, S, 1, l); g.r(0, 6, S, 2, m); g.r(0, 8, S, 1, d);
      for (int q = 0; q < 3; q++) if (r() < 0.65) { const int x = 2 + fl(r() * (S - 6)), k = 3 + fl(r() * 3); for (int y = 0; y < k; y++) { const int w = std::min(3, 1 + (y >> 1)); g.r(x - (w >> 1), 6 - k + y, w, 1, y == 0 ? h : l); g.r(x + (w >> 1), 6 - k + y, 1, 1, m); } }
      for (int q = 0; q < 4; q++) { const int x = fl(r() * S), y = 6 + fl(r() * 2); g.r(x, y, 1, 1, h); }
    } else if (is(th.kind, "hazard")) {
      g.r(0, 5, S, 1, 0xc8d0d8); g.r(0, 6, S, 5, d);
      for (int x = -5; x < S; x += 5) for (int y = 0; y < 4; y++) for (int q = 0; q < 3; q++) { const int xx = x + q + (3 - y); if (xx >= 0 && xx < S) g.r(xx, 6 + y, 1, 1, y == 0 ? l : m); }
      g.r(0, 10, S, 1, 0x0a0a0c);
    } else {
      g.r(0, 5, S, 1, d); g.r(0, 6, S, 1, l); g.r(0, 7, S, 1, m); g.r(0, 8, S, 2, d);
      for (int q = 0; q < 3; q++) g.r(fl(r() * (S - 4)), 6, 3, 1, h);
    }
    p.topc[v] = g.done();
  }
  // ledges: a plank cut from the block texture, with bevels, end caps and struts
  for (int e = 0; e < 4; e++) {
    Cv g(S, 14);
    const bool L = e & 1, R = e & 2;
    if (p.tex[1]->ok()) g.c.blit_image(BLPointI(0, 0), p.tex[1]->img, BLRectI(40, 60, S, 8));
    g.c.set_comp_op(BL_COMP_OP_SCREEN); g.r(0, 0, S, 8, 0x78828c, 0.35); g.c.set_comp_op(BL_COMP_OP_SRC_OVER);
    g.r(0, 0, S, 1, th.lit); g.r(0, 1, S, 1, th.top[2]);
    g.r(0, 6, S, 1, 0, 0.45); g.r(0, 7, S, 1, th.edge);
    if (L) { g.r(0, 0, 1, 8, th.edge); g.r(1, 1, 1, 5, th.lit); }
    if (R) g.r(S - 1, 0, 1, 8, th.edge);
    for (int k = 0; k < 5; k++) { if (L) g.r(3 + k, 8 + k, 2, 1, th.edge); if (R) g.r(S - 5 - k, 8 + k, 2, 1, th.edge); }
    g.r(6, 3, 1, 1, th.lit); g.r(18, 3, 1, 1, th.lit);
    p.plank[e] = g.done();
  }
  // liquid: eight phases of the surface, one tile of the body
  const Liquid& L = th.liquid;
  for (int f = 0; f < 8; f++) {
    Cv g(S, S);
    for (int x = 0; x < S; x++) {
      const int y = 5 + (int)U::round(std::sin(((double)x / S + f / 8.0) * TAU) * 1.6);
      g.r(x, y, 1, S - y, L.b); g.r(x, y, 1, 1, L.c); g.r(x, y + 1, 1, 2, L.rgb, 0.5);
      for (int q = y + 4; q < S; q++) if ((q + x * (q % 2 ? 1 : 3)) % std::max(1, 8 - ((q - y) >> 1)) == 0 || q > y + 14) g.r(x, q, 1, 1, L.a);
    }
    p.liq[f] = asImg(g.done());
  }
  { Cv g(S, S); g.r(0, 0, S, S, L.a); for (int q = 0; q < 14; q++) g.r((q * 11) % S, (q * 7) % S, 1, 1, L.b); p.liqBody = asImg(g.done()); }
  return p;
}

/* ---------- pieces of the map ---------- */
static bool open(int id) { return id == 0 || (id >= 3 && id <= 6) || (id >= 8 && id <= 11); }
// the deeper the rock, the darker: a smooth, dithered fall-off in six steps
static void shadeRock(const Level& lv, BLImage& im, int x0, int y0) {
  static const int BAY[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  const int w = lv.w, h = lv.h;
  auto dep = [&](int x, int y) { return (double)lv.depth[(size_t)std::min(std::max(y, 0), h - 1) * w + std::min(std::max(x, 0), w - 1)]; };
  BLImageData d;
  im.make_mutable(&d);
  for (int y = 0; y < CH; y++) for (int x = 0; x < CH; x++) {
    const int mx = x0 + x, my = y0 + y;
    if (mx >= w || my >= h) continue;
    const int id = lv.tiles[(size_t)my * w + mx];
    if (id != 1 && id != 2) continue;
    if (dep(mx, my) < 1.05 && dep(mx + 1, my) < 1.5 && dep(mx - 1, my) < 1.5 && dep(mx, my + 1) < 1.5) continue;
    for (int half = 0; half < 4; half++) {
      // a quarter of the tile lies between the same four middles of tiles
      const int hx = half & 1, hy = half >> 1, x1 = mx + (hx ? 0 : -1), y1 = my + (hy ? 0 : -1);
      const double a = dep(x1, y1), b = dep(x1 + 1, y1), c = dep(x1, y1 + 1), e = dep(x1 + 1, y1 + 1);
      for (int q = hy ? S / 2 : 0; q < (hy ? S : S / 2); q++) {
        const double fy = (q + 0.5) / S - 0.5, v = fy < 0 ? fy + 1 : fy;
        uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (intptr_t)(y * S + q) * d.stride);
        for (int p = hx ? S / 2 : 0; p < (hx ? S : S / 2); p++) {
          const double fx = (p + 0.5) / S - 0.5, u = fx < 0 ? fx + 1 : fx, dd = (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + e * u) * v;
          const int X = x * S + p, Y = y * S + q, k = std::min(6, fl(std::max(0.0, dd - 1.05) * 1.7 + BAY[(Y & 3) * 4 + (X & 3)] / 16.0));
          if (!k) continue;
          const uint32_t al = (uint32_t)k * 38, o = row[X], inv = 255 - al;
          auto m = [&](int s, uint32_t c8) { const uint32_t z = ((o >> s) & 255) * inv + c8 * al + 127; return (z / 255) << s; };
          row[X] = m(16, 4) | m(8, 2) | m(0, 8) | (((o >> 24) * inv + 255 * al + 127) / 255) << 24;
        }
      }
    }
  }
}
static BLImage paint(const Level& lv, int cx, int cy) {
  const ThemeDef& th = THEMES[lv.theme];
  const Parts& pt = build(lv.theme);
  Cv g(N, N);
  BLContext& c = g.c;
  const int w = lv.w, h = lv.h, x0 = cx * CH, y0 = cy * CH;
  const auto &t = lv.tiles, &bk = lv.back;
  auto at = [&](int x, int y) -> int { return x < 0 || x >= w || y >= h ? 1 : y < 0 ? (lv.roof ? 1 : 0) : t[(size_t)y * w + x]; };
  auto bat = [&](int x, int y) -> int { return x < 0 || x >= w || y < 0 || y >= h ? 1 : bk[(size_t)y * w + x]; };
  auto tex = [&](int k, int mx, int my, int X, int Y) { if (pt.tex[k]->ok()) c.blit_image(BLPointI(X, Y), pt.tex[k]->img, BLRectI((mx & 7) * S, (my & 7) * S, S, S)); };
  // back walls
  for (int y = -1; y <= CH; y++) for (int x = -1; x <= CH; x++) {
    const int mx = x0 + x, my = y0 + y;
    if (mx < 0 || my < 0 || mx >= w || my >= h) continue;
    const int b = bk[(size_t)my * w + mx], id = t[(size_t)my * w + mx];
    if (!b || id == 1 || id == 2) continue;
    const int X = x * S, Y = y * S;
    tex(b + 1, mx, my, X, Y);
    // frayed rim where the wall ends in front of the open view
    static const int DIR[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (auto& q4 : DIR) {
      const int dx = q4[0], dy = q4[1], nb = at(mx + dx, my + dy);
      if (bat(mx + dx, my + dy) || nb == 1 || nb == 2) continue;
      for (int q = 0; q < S; q++) {
        const int k = 1 + fl(hash(mx * 25 + q, my * 25 + dx * 3 + dy) * 4);
        if (dx) { c.clear_rect(BLRect(dx < 0 ? X : X + S - k, Y + q, k, 1)); g.r(dx < 0 ? X + k : X + S - k - 2, Y + q, 2, 1, th.edge); }
        else { c.clear_rect(BLRect(X + q, dy < 0 ? Y : Y + S - k, 1, k)); g.r(X + q, dy < 0 ? Y + k : Y + S - k - 2, 1, 2, th.edge); }
      }
    }
  }
  // shade under ceilings and beside walls
  for (int y = -1; y <= CH; y++) for (int x = -1; x <= CH; x++) {
    const int mx = x0 + x, my = y0 + y;
    if (mx < 0 || my < 0 || mx >= w || my >= h || !bk[(size_t)my * w + mx] || !open(at(mx, my))) continue;
    const int X = x * S, Y = y * S;
    if (P::solid(at(mx, my - 1))) for (int q = 0; q < 5; q++) g.r(X, Y + q * 3, S, 3, 0, 0.5 - q * 0.09);
    if (P::solid(at(mx - 1, my))) for (int q = 0; q < 3; q++) g.r(X + q * 3, Y, 3, S, 0, 0.36 - q * 0.1);
    if (P::solid(at(mx + 1, my))) for (int q = 0; q < 3; q++) g.r(X + S - 3 - q * 3, Y, 3, S, 0, 0.36 - q * 0.1);
  }
  auto put = [&](const As::Sprite& f, int X, int Y) { c.blit_image(BLPointI(X, Y), As::page(f.page).img, BLRectI(f.x, f.y, f.w, f.h)); };
  // scenery
  for (auto& q : lv.deco) {
    const As::Sprite* f = As::find("d" + std::to_string(lv.stage->world) + "_" + std::to_string(q.k));
    if (!f) continue;
    const int X = (int)U::round((q.x - x0) * S - f->ax), Y = (int)U::round((q.y - y0) * S - f->ay) + (q.k < 8 ? 1 : -1);
    if (X > N || Y > N || X + f->w < 0 || Y + f->h < 0) continue;
    put(*f, X, Y);
  }
  // tiles
  static const As::Sprite* spikes = As::find("spikes"); static const As::Sprite* crack = As::find("crack"); static const As::Sprite* prize = As::find("prize"); static const As::Sprite* used = As::find("used");
  for (int y = 0; y < CH; y++) for (int x = 0; x < CH; x++) {
    const int mx = x0 + x, my = y0 + y, X = x * S, Y = y * S;
    if (mx >= w || my >= h) { if (mx < w || my >= h) g.r(X, Y, S, S, th.edge); continue; }
    const int id = t[(size_t)my * w + mx];
    if (!id) continue;
    if (id == 1 || id == 2) {
      tex(id - 1, mx, my, X, Y);
      if (open(at(mx, my + 1))) {
        g.r(X, Y + S - 6, S, 3, 0, 0.38); g.r(X, Y + S - 3, S, 2, 0, 0.6); g.r(X, Y + S - 1, S, 1, th.edge);
        if (lv.stage->world < 3) for (int q = 0; q < S; q++) { const int k = fl(hash(mx * 25 + q, my, 3) * 3); if (k) g.r(X + q, Y + S - 1 - k, 1, k, th.edge); }
      }
      if (open(at(mx - 1, my))) { g.r(X + 1, Y, 2, S, th.lit, 0.35); g.r(X, Y, 1, S, th.edge); }
      if (open(at(mx + 1, my))) { g.r(X + S - 4, Y, 3, S, 0, 0.45); g.r(X + S - 1, Y, 1, S, th.edge); }
      if (at(mx, my - 1) == 3 - id) g.r(X, Y, S, 2, 0, 0.45);
      if (at(mx - 1, my) == 3 - id) g.r(X, Y, 2, S, 0, 0.45);
    } else if (id == 3 || id == 11) {
      auto same = [&](int q) { return q == 3 || q == 11; };
      c.blit_image(BLPointI(X, Y), pt.plank[(same(at(mx - 1, my)) ? 0 : 1) | (same(at(mx + 1, my)) ? 0 : 2)]);
      if (id == 11) { static const int M[6][4] = {{4, 0, 1, 3}, {5, 3, 1, 4}, {12, 0, 1, 2}, {11, 2, 1, 4}, {19, 0, 1, 4}, {20, 4, 1, 3}}; for (auto& m : M) g.r(X + m[0], Y + m[1], m[2], m[3], th.edge); g.r(X, Y + 2, S, 3, 0xff7828, 0.35); }
    } else if (id == 4) {
      if (!P::solid(at(mx, my + 1)) && P::solid(at(mx, my - 1))) {
        // hanging spikes: upside down
        c.save(); c.translate(X, Y + spikes->h); c.scale(1, -1); c.blit_image(BLRect(0, 0, spikes->w, spikes->h), As::page(spikes->page).img, BLRectI(spikes->x, spikes->y, spikes->w, spikes->h)); c.restore();
      } else put(*spikes, X, Y + S - spikes->h + 1);
    } else if (id == 7) { put(*crack, X, Y); c.set_comp_op(BL_COMP_OP_MULTIPLY); g.r(X, Y, S, S, th.rock, 0.55); c.set_comp_op(BL_COMP_OP_SRC_OVER); }
    else if (id == 8) put(*prize, X, Y);
    else if (id == 9) put(*used, X, Y);
  }
  c.flush(BL_CONTEXT_FLUSH_SYNC);
  c.end();
  shadeRock(lv, g.im, x0, y0);
  // the edge of the ground lies over everything
  c.begin(g.im);
  for (int y = 0; y <= CH; y++) for (int x = 0; x < CH; x++) {
    const int mx = x0 + x, my = y0 + y;
    if (mx >= w || my >= h) continue;
    const int id = t[(size_t)my * w + mx], up = at(mx, my - 1);
    if ((id == 1 || (id == 2 && lv.stage->world > 2)) && open(up) && up != 8) c.blit_image(BLPointI(x * S, y * S - 6), pt.topc[fl(hash(mx, my) * 8)]);
    else if (id == 2 && open(up)) { g.r(x * S, y * S, S, 1, th.lit); g.r(x * S, y * S + 1, S, 2, th.lit, 0.5); }
  }
  return g.done();
}
struct Piece { Img im; uint64_t used = 0; };
static std::unordered_map<int, Piece> pieces;
static uint64_t clock_ = 0;
static double lastCx = -1, lastCy = -1;
static void drop(std::unordered_map<int, Piece>::iterator it) { Back::forget(it->second.im.id); pieces.erase(it); }
void dirty(int x, int y) { for (int dy : {-1, 1}) for (int dx : {-1, 1}) { auto it = pieces.find(fl((x + dx) / (double)CH) + fl((y + dy) / (double)CH) * 1000); if (it != pieces.end()) drop(it); } }
void reset() { while (!pieces.empty()) drop(pieces.begin()); lastCx = lastCy = -1; }
static const Img& piece(const Level& lv, int cx, int cy) {
  const int k = cx + cy * 1000;
  auto it = pieces.find(k);
  if (it == pieces.end()) {
    if (pieces.size() > 40) { auto o = pieces.begin(); for (auto q = pieces.begin(); q != pieces.end(); ++q) if (q->second.used < o->second.used) o = q; drop(o); }
    BLImage b = paint(lv, cx, cy);
    it = pieces.emplace(k, Piece{asImg(b), 0}).first;
  }
  it->second.used = ++clock_;
  return it->second.im;
}

/* ---------- backdrops (in screen pixels, one sprite pixel = 2) ---------- */
void drawBackground(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh) {
  (void)vw;
  const Img *far = As::img("far" + std::to_string(lv.stage->far)), *mid = As::img("mid" + std::to_string(lv.stage->world));
  const double W = U::W, H = U::H, fy = clamp(camY / std::max(1.0, lv.h * T - vh), 0, 1);
  auto row = [&](const Img& im, double speed, double lift, double over) {
    const double w = im.w * 2, h = im.h * 2, ox = -std::fmod(std::fmod(camX * speed, w) + w, w), oy = U::round(-(h - H) * fy + lift);
    for (double x = U::round(ox) - w; x < W; x += w) if (x + w > 0) Back::image(g, im, x, oy, w + over, h);
  };
  if (far) row(*far, 0.16, 0, 1); else Back::rect(g, BLRgba32(5, 6, 12), 0, 0, W, H);
  if (mid) row(*mid, 0.42, lv.stage->world == 0 ? (1 - fy) * 260 : 0, 0);
  Back::rect(g, THEMES[lv.theme].fog, 0, 0, W, H);
}

/* ---------- tiles ---------- */
void drawTiles(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh) {
  const double C = CH * T;
  const int x0 = fl(camX / C), x1 = fl((camX + vw) / C), y0 = fl(camY / C), y1 = fl((camY + vh) / C);
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    if (x < 0 || y < 0 || x * CH >= lv.w || y * CH >= lv.h) { if (y >= 0 || lv.roof) Back::rect(g, col(THEMES[lv.theme].edge), x * C - 1, y * C - 1, C + 2, C + 2); continue; }
    Back::image(g, piece(lv, x, y), x * C, y * C, C, C);
  }
  // paint the next piece in the direction of travel before it is needed
  const double px = lastCx < 0 ? 0 : camX - lastCx, py = lastCy < 0 ? 0 : camY - lastCy;
  lastCx = camX; lastCy = camY;
  const int nx = px > 0.5 ? x1 + 1 : px < -0.5 ? x0 - 1 : -1, ny = py > 0.5 ? y1 + 1 : py < -0.5 ? y0 - 1 : -1;
  auto want = [&](int x, int y) { if (x < 0 || y < 0 || x * CH >= lv.w || y * CH >= lv.h || pieces.count(x + y * 1000)) return false; piece(lv, x, y); return true; };
  if (nx >= 0) for (int y = y0; y <= y1; y++) if (want(nx, y)) return;
  if (ny >= 0) for (int x = x0; x <= x1; x++) if (want(x, ny)) return;
}
// tiles that move or change: belts, gates, false walls (in front of the player), glowing blocks
void drawLive(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t, bool front, const Player& p) {
  const Parts& pt = build(lv.theme);
  const int w = lv.w, x0 = std::max(0, fl(camX / T)), x1 = std::min(w - 1, fl((camX + vw) / T)), y0 = std::max(0, fl(camY / T)), y1 = std::min(lv.h - 1, fl((camY + vh) / T));
  g.smoothing(false);
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    const int id = lv.tiles[(size_t)y * w + x];
    if (id < 4) continue;
    const double X = x * T, Y = y * T;
    auto tile = [&](const Img& im) { g.c.blit_image(BLRect(X, Y, T + 0.3, T + 0.3), im.img, BLRectI((x & 7) * S, (y & 7) * S, S, S)); };
    if (front) {
      if (id == 5) g.c.blit_image(BLRect(X, Y, T + 0.3, T + 0.3), pt.liq[fl(t * 7) & 7].img);
      else if (id == 6) g.c.blit_image(BLRect(X, Y, T + 0.3, T + 0.3), pt.liqBody.img);
      else if (id == 15) { const double d = U::hypot(p.x - X - 20, p.y - 35 - Y - 20), a = clamp((d - 50) / 90, 0.12, 1); g.globalAlpha(a); tile(*pt.tex[0]); g.fillStyle(rgba(0, 0, 0, 0.18f)); g.fillRect(X, Y, T, T); g.globalAlpha(1); }
      continue;
    }
    if (id == 13 || id == 14) {
      const int o = fl(t * 40) % 10, d = id == 14 ? 1 : -1;
      tile(*pt.tex[1]); g.fillStyle(col(0x0a0c10)); g.fillRect(X, Y, T + 0.3, 16); g.fillStyle(col(0x59636e)); g.fillRect(X, Y, T + 0.3, 3.2); g.fillStyle(col(0x2a3038)); g.fillRect(X, Y + 11.2, T + 0.3, 1.6);
      g.fillStyle(col(0xc8d0d8)); for (int q = -1; q < 3; q++) { const double xx = q * 16 + (d > 0 ? o : 16 - o) * 1.6; if (xx >= 0 && xx < T - 3) g.fillRect(X + xx, Y, 3.2, 4.8); }
      g.fillStyle(col(0xffd040)); for (int q = 0; q < 2; q++) { const double cx = X + 10 + q * 20; g.fillRect(cx - 1.6 * d, Y + 6.4, 1.6, 3.2); g.fillRect(cx, Y + 7.2, 1.6, 1.6); }
    } else if (id == 12) { Gfx::spr(g, "crate", X + 20, Y + 20); g.fillStyle(rgba(255, 60, 40, (float)(0.16 + 0.1 * std::sin(t * 6)))); g.fillRect(X, Y, T, T); }
    else if (id == 8) glowAt(g, 0xffd25a, X + 20, Y + 20, 26 + 4 * std::sin(t * 5 + x), 0.35);
  }
}

/* ---------- waterfalls, fans, force fields ---------- */
void drawFalls(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t) {
  const uint32_t rgb = THEMES[lv.theme].liquid.rgb;
  for (auto& f : lv.falls) {
    if (f.x + f.w < camX || f.x > camX + vw || f.y + f.h < camY || f.y > camY + vh) continue;
    Back::rect(g, cola(rgb, 0.22), f.x, f.y, f.w, f.h);
    for (int q = 0; q < f.w / 4.8; q++) {
      const double sp = 260 + (q % 5) * 50, len = 40 + (q % 4) * 26, x = f.x + q * 4.8;
      if (x + 2 < camX || x > camX + vw) continue;
      for (int k = 0; k < f.h / 160 + 1; k++) {
        const double y = std::fmod(t * sp + k * 160 + q * 67, f.h + len) - len, a = std::max(0.0, y), b = std::min(f.h, y + len);
        if (b > a && f.y + b > camY && f.y + a < camY + vh) Back::rect(g, q % 3 ? cola(rgb, 0.5) : rgba(240, 255, 255, 0.55f), x, f.y + a, 1.6, b - a);
      }
    }
    for (int q = 0; q < 5; q++) { const double r = 8 + 5 * std::sin(t * 9 + q * 2); Back::glow(g, 0xdcfaff, f.x + (q + 0.5) * f.w / 5, f.y + f.h - 4, r * 2, 0.35); }
  }
}
void drawFans(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t) {
  for (auto& f : lv.fans) {
    if (f.x1 < camX || f.x0 > camX + vw || f.y1 + 80 < camY || f.y0 > camY + vh) continue;
    for (int q = 0; q < 2; q++) { const double cx = f.x0 + 40 + q * 80; Gfx::spr(g, "fan", cx, f.y1 + 40); g.save(); g.translate(cx, f.y1 + 40); g.fillStyle(rgba(200, 220, 255, 0.10f)); for (int k = 0; k < 3; k++) { g.rotate(t * 24 + k * 2.1); g.fillRect(-26, -5, 52, 10); } g.restore(); }
    const double h = f.y1 - f.y0;
    for (int q = 0; q < 14; q++) { const double y = f.y1 - std::fmod(t * (320 + (q % 4) * 60) + q * 97, h), x = f.x0 + 8 + ((q * 53) % 144); g.fillStyle(rgba(190, 220, 255, (float)(0.10 + 0.22 * clamp((y - f.y0) / 80, 0, 1)))); g.fillRect(x, y, 1.6, 26 + (q % 3) * 12); }
  }
}
void drawFields(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t) {
  for (auto& f : lv.fields) {
    if (f.x + 60 < camX || f.x - 60 > camX + vw || f.y1 < camY || f.y0 > camY + vh) continue;
    const int s = fieldOn(f, t);
    for (int d : {1, -1}) { const double y = d > 0 ? f.y0 : f.y1; g.fillStyle(col(0x14181f)); g.fillRect(f.x - 14.4, d > 0 ? y : y - 9.6, 28.8, 9.6); g.fillStyle(col(0x8a94a4)); g.fillRect(f.x - 12.8, d > 0 ? y + 1.6 : y - 8, 25.6, 3.2); g.fillStyle(col(s == 2 ? 0xffffff : s ? 0xff70d0 : 0x6a3050)); g.fillRect(f.x - 4.8, d > 0 ? y + 4.8 : y - 8, 9.6, 3.2); }
    if (s == 2) { Gfx::bolt(g, f.x, f.y0 + 9, f.x, f.y1 - 9, 0xff46d2, 4, 14, std::fmod(std::floor(t * 30) * 0.137, 1)); Gfx::bolt(g, f.x, f.y0 + 9, f.x, f.y1 - 9, 0xffaaf0, 1.5, 22, std::fmod(std::floor(t * 24) * 0.31, 1)); }
    else if (s == 1 && fl(t * 20) % 2) { g.fillStyle(rgba(255, 90, 210, 0.4f)); g.fillRect(f.x - 0.8, f.y0, 1.6, f.y1 - f.y0); }
  }
}

/* ---------- water and drifting particles ---------- */
// currents: streaks that run with the water
void drawCurrents(Canvas& g, const Level& lv, double camX, double camY, double vw, double vh, double t) {
  for (auto& c : lv.currents) {
    if (c.x1 < camX || c.x0 > camX + vw || c.y1 < camY || c.y0 > camY + vh) continue;
    const double w = c.x1 - c.x0, h = c.y1 - c.y0;
    const bool hor = std::fabs(c.vx) > std::fabs(c.vy);
    const int n = (int)U::round(w * h / 5200);
    for (int i = 0; i < n; i++) {
      const double a = hash(i, 1), b = hash(i, 2), sp = (hor ? c.vx : c.vy) * (1.1 + a * 0.9), len = 14 + b * 34, L = hor ? w : h, q = std::fmod(std::fmod(b * L + t * sp, L) + L, L), f = std::min({1.0, q / 60, (L - q) / 60});
      const BLRgba32 k = rgba(170, 240, 255, (float)((0.14 + a * 0.3) * std::max(0.0, f)));
      if (hor) Back::rect(g, k, c.x0 + q, c.y0 + a * h, len, 1.6); else Back::rect(g, k, c.x0 + a * w, c.y0 + q, 1.6, len);
    }
  }
}
// the water in front of everything: a blue veil and slanting rays of light (screen space)
void drawWater(Canvas& g, double t) {
  const double W = U::W, H = U::H;
  g.fillStyle(linear(0, 0, 0, H).stop(0, rgba(60, 190, 220, 0.13f)).stop(1, rgba(0, 30, 70, 0.26f))); g.fillRect(0, 0, W, H);
  g.save(); g.comp(Comp::Lighter); g.lightFill(0x78e6ff);
  for (int i = 0; i < 5; i++) { const double x = std::fmod(i * 317 + t * (9 + i * 3), W + 500) - 250, w = 50 + i * 22; g.globalAlpha(0.035 + 0.025 * std::sin(t * 0.9 + i * 2)); g.beginPath(); g.moveTo(x, 0); g.lineTo(x + w, 0); g.lineTo(x + w - 190, H); g.lineTo(x - 230, H); g.closePath(); g.fill(); }
  g.restore();
}
void ambient(std::vector<Mote>& list, const Level& lv, double camX, double camY, double vw, double vh, double dt) {
  const char* kind = THEMES[lv.theme].amb;
  if (U::random() < dt * 14) {
    Mote p{};
    p.x = camX + rand(-50.0, vw + 50); p.y = camY + rand(-50.0, vh + 50); p.life = rand(3.0, 7.0); p.s = U::randi(1, 2); p.vx = rand(-15.0, 15.0); p.vy = rand(-15.0, 15.0); p.ph = rand(TAU);
    if (is(kind, "ember")) { p.y = camY + vh + 20; p.vy = -rand(40.0, 110.0); p.vx = rand(-20.0, 30.0); }
    if (is(kind, "data")) { const double d = U::random() < 0.5 ? -1 : 1; p.vx = d * rand(40.0, 120.0); p.vy = 0; }
    if (is(kind, "spore")) p.vy = rand(-25.0, -5.0);
    if (is(kind, "bubble")) { p.vy = -rand(30.0, 80.0); p.s = U::randi(1, 3); }
    list.push_back(p);
  }
  for (int i = (int)list.size() - 1; i >= 0; i--) { Mote& p = list[(size_t)i]; p.t += dt; p.x += p.vx * dt + std::sin(p.t * 2 + p.ph) * 8 * dt; p.y += p.vy * dt; if (p.t > p.life) list.erase(list.begin() + i); }
}
void drawAmbient(Canvas& g, const std::vector<Mote>& list, const Level& lv) {
  static const uint32_t RGB[6] = {0xffe6a0, 0xc8b4ff, 0xc8ff78, 0xff9632, 0x64e6ff, 0x96e6ff};
  const uint32_t rgb = RGB[lv.theme];
  const char* kind = THEMES[lv.theme].amb;
  if (is(kind, "bubble")) {
    for (auto& p : list) {
      const double f = std::sin(std::min(1.0, p.t / p.life) * U::PI), q = p.s * 1.6;
      g.fillStyle(cola(rgb, 0.6 * f));
      if (p.s == 1) g.fillRect(p.x, p.y, q, q); else { g.fillRect(p.x - q, p.y - q - 1.6, q * 2, 1.6); g.fillRect(p.x - q, p.y + q, q * 2, 1.6); g.fillRect(p.x - q - 1.6, p.y - q, 1.6, q * 2); g.fillRect(p.x + q, p.y - q, 1.6, q * 2); }
    }
    return;
  }
  const bool data = is(kind, "data");
  for (auto& p : list) { const double f = std::sin(std::min(1.0, p.t / p.life) * U::PI), s = p.s * 1.6; g.fillStyle(cola(rgb, 0.75 * f)); g.fillRect(p.x, p.y, data ? s * 5 : s, s); if (!data && p.s > 1) glowAt(g, rgb, p.x + s / 2, p.y + s / 2, 9, f * 0.5); }
}
} }  // namespace IR::Theme
