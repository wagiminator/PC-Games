// DINO HAVEN (native): isometric drawing (counterpart of js/render.js).
// The ground is cached in one big picture, built from blurred and re-sharpened tile masks filled with the four ground
// textures, exactly as the browser version does it with canvas filters; after a change only the neighbourhood of the
// changed tiles is built again. Two smaller copies of the cache (half and quarter size) keep the textures calm when
// the view is zoomed out, as Chrome's high-quality image scaling does. Close up, where that picture would be stretched,
// the visible part of the ground is drawn in pieces at the resolution of the screen.
#include "render.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <future>
#include <map>
#include <system_error>
#include "game.h"
#include "prof.h"
#include "states.h"

namespace DH {
namespace R {
using namespace Sim;
Cam cam;
double flash = 0;
int viewMode = 0;
int hitK = -1;
double gateOff[2] = {0, 0.2};
double profMs = 0;
bool fineAll = false;
bool profFull = false;

static const double TW = 64, TH = 32;
static double CS = 1.25;  // scale of the cached ground (half of it on big maps); close up the fine pieces take over
static double LO = 0.25;  // the masks have one pixel per 3.2 game pixels, whatever the scale of the cache
static const int PAD = 12;  // low-res pixels around the rectangle, so blur and scaling see the neighbourhood
static int NR = 48;         // the map size the caches were built for

static double rnd() { return U::random(); }
static double rand2(double a, double b) { return a + rnd() * (b - a); }
static std::string fmtA(const char* fmt, double a) { char b[96]; std::snprintf(b, sizeof b, fmt, a); return b; }

/* ---------- sprites ---------- */
bool spr(Canvas& c, const std::string& key, double x, double y, double s, bool flip, double alpha, double rot) {
  if (!Gfx::rect(key)) return false;
  c.save(); c.translate(x, y); if (rot) c.rotate(rot); c.scale(flip ? -s : s, s);
  if (alpha != 1) c.globalAlpha(c.globalAlpha() * alpha);
  Gfx::spr(c, key);
  c.restore();
  return true;
}
void icon(Canvas& c, const std::string& key, double x, double y, double size) {
  const float* f = Gfx::rect(key);
  if (!f) return;
  double s = std::min(size / f[2], size / f[3]);
  Gfx::drawFrame(c, key, x - (f[2] * s) / 2, y - (f[3] * s) / 2, f[2] * s, f[3] * s);
}

/* ---------- coordinates ---------- */
std::array<double, 2> iso(double i, double j) { return {(i - j) * (TW / 2), (i + j) * (TH / 2)}; }
std::array<double, 2> toScreen(double i, double j) { auto p = iso(i, j); return {(p[0] - cam.x) * cam.z + W / 2, (p[1] - cam.y) * cam.z + H / 2}; }
std::array<double, 2> toTile(double sx, double sy) {
  double wx = (sx - W / 2) / cam.z + cam.x, wy = (sy - H / 2) / cam.z + cam.y;
  return {(wx / (TW / 2) + wy / (TH / 2)) / 2, (wy / (TH / 2) - wx / (TW / 2)) / 2};
}
void centerOn(double i, double j) { auto p = iso(i, j); cam.x = p[0]; cam.y = p[1]; }
void clampCam() {
  double m = Sim::N * 32;
  cam.x = U::clamp((float)cam.x, (float)(-m + W / 2 / cam.z * 0.4), (float)(m - W / 2 / cam.z * 0.4));
  cam.y = U::clamp((float)cam.y, 0.f, (float)(Sim::N * 32));
}

/* ---------- blur helpers (canvas filter: blur(r) is a gaussian with sigma r; from sigma 2 on Chrome uses three box blurs) ---------- */
static void boxLine(const float* src, float* dst, int n, int stride, int lo, int hi, std::vector<float>& P) {
  P.resize(n + 1);
  P[0] = 0;
  for (int i = 0; i < n; i++) P[i + 1] = P[i] + src[(size_t)i * stride];
  float inv = 1.f / (hi - lo + 1);
  for (int i = 0; i < n; i++) {
    int a = std::max(0, i + lo), b = std::min(n, i + hi + 1);
    dst[(size_t)i * stride] = a < b ? (P[b] - P[a]) * inv : 0;
  }
}
static void gaussLine(const float* src, float* dst, int n, int stride, const std::vector<float>& k, int r) {
  for (int i = 0; i < n; i++) {
    float s = 0;
    int a = std::max(0, i - r), b = std::min(n - 1, i + r);
    for (int j = a; j <= b; j++) s += src[(size_t)j * stride] * k[j - i + r];
    dst[(size_t)i * stride] = s;
  }
}
// in place on an alpha array (0..255); outside the array counts as transparent
static void blurAlpha(std::vector<uint8_t>& a, int w, int h, double sigma) {
  if (sigma <= 0 || w <= 0 || h <= 0) return;
  std::vector<float> f(a.begin(), a.end()), t(f.size()), P;
  auto passes = [&](bool horiz) {
    int n = horiz ? w : h, lines = horiz ? h : w, stride = horiz ? 1 : w;
    for (int l = 0; l < lines; l++) {
      float* src = &f[(size_t)l * (horiz ? w : 1)];
      float* dst = &t[(size_t)l * (horiz ? w : 1)];
      if (sigma >= 2) {
        int d = (int)std::floor(sigma * 3 * std::sqrt(2 * M_PI) / 4 + 0.5);
        if (d % 2) { boxLine(src, dst, n, stride, -(d - 1) / 2, (d - 1) / 2, P); boxLine(dst, src, n, stride, -(d - 1) / 2, (d - 1) / 2, P); boxLine(src, dst, n, stride, -(d - 1) / 2, (d - 1) / 2, P); }
        else { boxLine(src, dst, n, stride, -d / 2, d / 2 - 1, P); boxLine(dst, src, n, stride, -d / 2 + 1, d / 2, P); boxLine(src, dst, n, stride, -d / 2, d / 2, P); }
      } else {
        int r = (int)std::ceil(3 * sigma);
        std::vector<float> k(2 * r + 1);
        float sum = 0;
        for (int i = -r; i <= r; i++) { k[i + r] = (float)std::exp(-i * i / (2 * sigma * sigma)); sum += k[i + r]; }
        for (auto& v : k) v /= sum;
        gaussLine(src, dst, n, stride, k, r);
      }
    }
    f.swap(t);
  };
  passes(true);
  passes(false);
  for (size_t i = 0; i < a.size(); i++) a[i] = (uint8_t)std::lround(std::min(255.f, std::max(0.f, f[i])));
}
// alpha = (a - cut) * ramp + 0.5 as in the browser version's re-sharpening
static void sharpen(std::vector<uint8_t>& a, double ramp, double cut = 0.5) {
  uint8_t lut[256];
  for (int v = 0; v < 256; v++) { double x = (v / 255.0 - cut) * ramp + 0.5; lut[v] = x <= 0 ? 0 : x >= 1 ? 255 : (uint8_t)(x * 255); }
  for (auto& v : a) v = lut[v];
}
static std::vector<uint8_t> alphaOf(const BLImage& img) {
  BLImageData d;
  img.get_data(&d);
  std::vector<uint8_t> a((size_t)d.size.w * d.size.h);
  for (int y = 0; y < d.size.h; y++) {
    const uint32_t* row = (const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)y * d.stride);
    for (int x = 0; x < d.size.w; x++) a[(size_t)y * d.size.w + x] = (uint8_t)(row[x] >> 24);
  }
  return a;
}

/* ---------- the ground layer (cached, rebuilt where the map changes) ---------- */
static BLImage gc, gcMip[2];
// where the layers are drawn: the whole cache (CPU), or one piece that goes straight to the graphics card
static BLImage* tgt = &gc;
static int tgtX = 0, tgtY = 0;
static bool gcOnGpu = false;
static void uploadPiece(const BLImage& piece, int x, int y);
static void gpuGroundTextures();
static void fineClear();
static void fineStale(double x0, double y0, double x1, double y1);
bool gpuGround();
static int gcW = 0, gcH = 0;
static bool gcOk = false;
static BLImage texImg[4];
static long groundVer = -1;
// changed rectangles of the caches since the last upload to the graphics card (gc pixels / coast pixels; w < 0: all)
static std::vector<BLRectI> wlDirty;
static bool waterDirty = true;
struct Snap { std::vector<uint8_t> terr, ov; int seed = 0; bool valid = false; };
static Snap snap;
static std::vector<int> waterTiles;
struct Rc { int x, y, w, h, i0, i1, j0, j1; };

static void diamond(BLPath& p, int i, int j, double grow) {
  auto q = iso(i, j);
  double cx = (q[0] + NR * 32) * CS, cy = q[1] * CS, hw = (TW / 2) * CS * (1 + grow), hh = (TH / 2) * CS * (1 + grow), oy = (TH / 2) * CS;
  p.move_to(cx, cy + oy - hh); p.line_to(cx + hw, cy + oy); p.line_to(cx, cy + oy + hh); p.line_to(cx - hw, cy + oy); p.close();
}
// tile mask with rounded outlines inside the rectangle rc: drawn small, blurred, re-sharpened, scaled up (rc.w x rc.h)
using Test = std::function<bool(int k)>;
static std::vector<uint8_t> smoothMask(const Test& test, double blur, double ramp, double grow, const Rc& rc) {
  int lw = (int)std::lround(rc.w * LO) + 2 * PAD, lh = (int)std::lround(rc.h * LO) + 2 * PAD;
  BLImage lo(lw, lh, BL_FORMAT_PRGB32);
  {
    BLContext lc(lo);
    lc.clear_all();
    lc.set_transform(BLMatrix2D(LO, 0, 0, LO, -rc.x * LO + PAD, -rc.y * LO + PAD));
    BLPath p;
    for (int j = rc.j0; j <= rc.j1; j++) for (int i = rc.i0; i <= rc.i1; i++) if (test(idx(i, j))) diamond(p, i, j, grow);
    lc.set_fill_style(BLRgba32(0xFFFFFFFF));
    lc.fill_path(p);
    lc.end();
  }
  std::vector<uint8_t> a = alphaOf(lo);
  blurAlpha(a, lw, lh, blur);
  sharpen(a, ramp);
  // scale up (bilinear) to the cache rectangle
  std::vector<uint8_t> m((size_t)rc.w * rc.h);
  std::vector<int> x0s(rc.w), x1s(rc.w);
  std::vector<float> fxs(rc.w);
  for (int x = 0; x < rc.w; x++) {
    double sx = PAD + (x + 0.5) * LO - 0.5;
    int xi = (int)std::floor(sx);
    fxs[x] = (float)(sx - xi);
    x0s[x] = std::max(0, std::min(lw - 1, xi)); x1s[x] = std::max(0, std::min(lw - 1, xi + 1));
  }
  for (int y = 0; y < rc.h; y++) {
    double sy = PAD + (y + 0.5) * LO - 0.5;
    int yi = (int)std::floor(sy);
    float fy = (float)(sy - yi);
    const uint8_t* r0 = &a[(size_t)std::max(0, std::min(lh - 1, yi)) * lw];
    const uint8_t* r1 = &a[(size_t)std::max(0, std::min(lh - 1, yi + 1)) * lw];
    uint8_t* out = &m[(size_t)y * rc.w];
    for (int x = 0; x < rc.w; x++) {
      float fx = fxs[x];
      float top = r0[x0s[x]] + (r0[x1s[x]] - r0[x0s[x]]) * fx, bot = r1[x0s[x]] + (r1[x1s[x]] - r1[x0s[x]]) * fx;
      out[x] = (uint8_t)(top + (bot - top) * fy + 0.5f);
    }
  }
  return m;
}
// the ground textures: four 512 px squares, mapped onto the iso grid (texture pixels per tile: 128, the path a third of 512)
static BLPattern pattern(int q, const Rc& rc) {
  double k = q == 1 ? 512 / 3.0 : 128;
  BLMatrix2D m(CS * 32 / k, CS * 16 / k, -CS * 32 / k, CS * 16 / k, NR * 32 * CS - rc.x, -rc.y);
  return BLPattern(texImg[q], BL_EXTEND_MODE_REPEAT, m);
}
// fill: a texture (q >= 0) or a colour
static void layer(const Test& test, int q, BLRgba32 col, double blur, double grow, double ramp, const Rc& rc) {
  std::vector<uint8_t> m = smoothMask(test, blur, ramp, grow, rc);
  BLImage tmp(rc.w, rc.h, BL_FORMAT_PRGB32);
  {
    BLContext g(tmp);
    g.set_comp_op(BL_COMP_OP_SRC_COPY);
    if (q >= 0 && !texImg[q].is_empty()) { g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.set_fill_style(pattern(q, rc)); }
    else g.set_fill_style(col);
    g.fill_all();
    g.end();
  }
  BLImageData d;
  tmp.make_mutable(&d);
  for (int y = 0; y < rc.h; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    const uint8_t* mr = &m[(size_t)y * rc.w];
    for (int x = 0; x < rc.w; x++) {
      uint32_t a = mr[x];
      if (a == 255) continue;
      if (a == 0) { row[x] = 0; continue; }
      uint32_t p = row[x];
      uint32_t rb = ((p & 0x00FF00FF) * a + 0x00800080) >> 8 & 0x00FF00FF;
      uint32_t ag = ((p >> 8 & 0x00FF00FF) * a + 0x00800080) & 0xFF00FF00;
      row[x] = rb | ag;
    }
  }
  BLContext g(*tgt);
  g.blit_image(BLPointI(rc.x - tgtX, rc.y - tgtY), tmp);
  g.end();
}
// split a cache rectangle into pieces of at most PIECE pixels a side, each with the tiles that can reach into it
static const int PIECE = 1536;
static std::vector<Rc> pieces(const Rc& rc) {
  if (rc.w <= PIECE && rc.h <= PIECE) return {rc};
  std::vector<Rc> out;
  for (int y = rc.y; y < rc.y + rc.h; y += PIECE) for (int x = rc.x; x < rc.x + rc.w; x += PIECE) {
    int w = std::min(PIECE, rc.x + rc.w - x), h = std::min(PIECE, rc.y + rc.h - y);
    // tile coordinates of the corners: u = i - j, v = i + j
    double u0 = (x / CS - NR * 32) / 32 - 1, u1 = ((x + w) / CS - NR * 32) / 32 + 1, v0 = y / CS / 16 - 2, v1 = (y + h) / CS / 16 + 1;
    int m = 7;
    out.push_back({x, y, w, h,
                   std::max(0, (int)std::floor((u0 + v0) / 2) - m), std::min(NR - 1, (int)std::ceil((u1 + v1) / 2) + m),
                   std::max(0, (int)std::floor((v0 - u1) / 2) - m), std::min(NR - 1, (int)std::ceil((v1 - u0) / 2) + m)});
  }
  return out;
}
// cache rectangle (multiples of 4 px) around tiles i0..i1, j0..j1, and the tiles that can reach into it
static Rc rectOf(int i0, int j0, int i1, int j1) {
  i0 = std::max(0, i0); j0 = std::max(0, j0); i1 = std::min(NR - 1, i1); j1 = std::min(NR - 1, j1);
  auto q = [](double v) { return (int)(std::floor(v / 4) * 4); };
  int x0 = q(((i0 - j1 - 1) * 32 + NR * 32) * CS), x1 = q(((i1 + 2 - j0) * 32 + NR * 32) * CS) + 4;
  int y0 = q((i0 + j0) * 16 * CS), y1 = q((i1 + j1 + 2) * 16 * CS) + 4;
  x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(gcW, x1); y1 = std::min(gcH, y1);
  int m = 6;  // tiles around that may blur into the rectangle
  return {x0, y0, std::max(4, x1 - x0), std::max(4, y1 - y0),
          std::max(0, i0 - m - (j1 - j0)), std::min(NR - 1, i1 + m + (j1 - j0)), std::max(0, j0 - m - (i1 - i0)), std::min(NR - 1, j1 + m + (i1 - i0))};
}
// the ground textures inside rc (the water is drawn live under this layer)
static void terrainLayers(const Park& S, const Rc& rc) {
  layer([&](int k) { return S.terr[k] != 0; }, 2, css("#d8c48c"), 2.2, 0.05, 3.2, rc);
  layer([&](int k) { return S.terr[k] == 1 || S.terr[k] == 3; }, 0, css("#5f9a3c"), 2.4, 0.0, 2.2, rc);
  layer([&](int k) { return S.terr[k] == 3; }, 3, css("#4a3a22"), 2.6, -0.05, 1.6, rc);
}
// the light over the island goes on last; k: scale of the picture, x and y: where it starts
static void light(BLImage& img, double k, double x, double y, const BLRectI& r) {
  BLContext g(img);
  BLGradient sh(BLLinearGradientValues(-x, -y, gcW / CS * k - x, gcH / CS * k - y));
  sh.add_stop(0, css("rgba(255,240,200,0.08)")); sh.add_stop(1, css("rgba(0,20,40,0.10)"));
  g.set_comp_op(BL_COMP_OP_SRC_ATOP);
  g.set_fill_style(sh);
  g.fill_rect(r);
  g.end();
}
// the smaller copies of the cache (half and quarter size) for a changed rectangle
static void halve(const BLImage& src, BLImage& dst, int x0, int y0, int x1, int y1) {
  BLImageData s, d;
  src.get_data(&s);
  dst.make_mutable(&d);
  for (int y = y0; y < y1; y++) {
    const uint32_t* r0 = (const uint32_t*)((const uint8_t*)s.pixel_data + (size_t)(2 * y) * s.stride);
    const uint32_t* r1 = (const uint32_t*)((const uint8_t*)s.pixel_data + (size_t)std::min(2 * y + 1, s.size.h - 1) * s.stride);
    uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    for (int x = x0; x < x1; x++) {
      int xa = 2 * x, xb = std::min(2 * x + 1, s.size.w - 1);
      uint32_t p[4] = {r0[xa], r0[xb], r1[xa], r1[xb]};
      uint32_t out = 0;
      for (int c = 0; c < 32; c += 8) { uint32_t v = ((p[0] >> c & 255) + (p[1] >> c & 255) + (p[2] >> c & 255) + (p[3] >> c & 255) + 2) >> 2; out |= v << c; }
      o[x] = out;
    }
  }
}
static void updateMips(const Rc& rc) {
  int x0 = rc.x / 2, y0 = rc.y / 2, x1 = (rc.x + rc.w + 1) / 2, y1 = (rc.y + rc.h + 1) / 2;
  halve(gc, gcMip[0], x0, y0, std::min(x1, gcMip[0].width()), std::min(y1, gcMip[0].height()));
  halve(gcMip[0], gcMip[1], x0 / 2, y0 / 2, std::min((x1 + 1) / 2, gcMip[1].width()), std::min((y1 + 1) / 2, gcMip[1].height()));
}

/* ---------- live water: depth colours, foam bands and wet sand along the coast ---------- */
// The coast layers are blurred from the land outline at low resolution. A change of the land reaches only a few dozen
// low-res pixels, so after the first build only the neighbourhood of the changed tiles is worked out again.
static BLImage waterImg;
static int waterPad = 8;
struct Coast { int w = 0, h = 0; BLImage foamA, foamB, glow, wet; };
static Coast wl;
struct Ch { int i0, j0, i1, j1; };
static void buildWater(const Park& S, const Ch* ch) {
  // the depth picture reaches WP tiles beyond the map, so the depth fades out smoothly into the open sea
  const int WP = 8, EN = NR + 2 * WP;
  std::vector<uint8_t> de((size_t)EN * EN, 12);
  std::vector<int> q;
  for (int j = 0; j < NR; j++) for (int i = 0; i < NR; i++) if (S.terr[idx(i, j)]) { int e = (j + WP) * EN + i + WP; de[e] = 0; q.push_back(e); }
  static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (size_t h = 0; h < q.size(); h++) {
    int e = q[h], i = e % EN, j = e / EN;
    for (auto& d : D4) { int x = i + d[0], y = j + d[1]; if (x >= 0 && y >= 0 && x < EN && y < EN && de[y * EN + x] > de[e] + 1) { de[y * EN + x] = de[e] + 1; q.push_back(y * EN + x); } }
  }
  if (waterImg.width() != EN) waterImg.create(EN, EN, BL_FORMAT_PRGB32);
  {
    BLImageData d;
    waterImg.make_mutable(&d);
    const double sh[3] = {70, 160, 150}, dp[3] = {24, 76, 104};
    for (int e = 0; e < EN * EN; e++) {
      double t = std::min(1.0, std::max(0.0, (de[e] - 1) / 5.0));
      uint32_t c[3];
      for (int k = 0; k < 3; k++) c[k] = (uint32_t)std::lround(sh[k] + (dp[k] - sh[k]) * std::sqrt(t));
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)(e / EN) * d.stride);
      row[e % EN] = 0xFF000000u | c[0] << 16 | c[1] << 8 | c[2];
    }
  }
  waterPad = WP;
  waterDirty = true;
  // the persistent coast layers at low resolution
  int LW = (int)std::ceil(gcW * LO), LH = (int)std::ceil(gcH * LO);
  if (wl.w != LW || wl.h != LH) {
    wl.w = LW; wl.h = LH;
    wlDirty.assign(1, BLRectI(0, 0, -1, -1));
    for (BLImage* im : {&wl.foamA, &wl.foamB, &wl.glow, &wl.wet}) { im->create(LW, LH, BL_FORMAT_PRGB32); BLContext g(*im); g.clear_all(); g.end(); }
    ch = nullptr;
  }
  // the region that can change (ox..), and the larger one the blurs have to see (x0..)
  int ox0 = 0, oy0 = 0, ox1 = LW, oy1 = LH;
  if (ch) {
    Rc r = rectOf(ch->i0, ch->j0, ch->i1, ch->j1);
    int R0 = 40;
    ox0 = std::max(0, (int)std::floor(r.x * LO) - R0); oy0 = std::max(0, (int)std::floor(r.y * LO) - R0);
    ox1 = std::min(LW, (int)std::ceil((r.x + r.w) * LO) + R0); oy1 = std::min(LH, (int)std::ceil((r.y + r.h) * LO) + R0);
  }
  int M = 48, x0 = std::max(0, ox0 - M), y0 = std::max(0, oy0 - M), x1 = std::min(LW, ox1 + M), y1 = std::min(LH, oy1 + M);
  int lw = x1 - x0, lh = y1 - y0;
  if (lw <= 0 || lh <= 0) return;
  BLImage land(lw, lh, BL_FORMAT_PRGB32);
  {
    BLContext lc(land);
    lc.clear_all();
    lc.set_transform(BLMatrix2D(LO, 0, 0, LO, -x0, -y0));
    BLPath p;
    double hw = 34 * CS * LO, th = 34 * CS * LO;
    for (int j = 0; j < NR; j++) for (int i = 0; i < NR; i++) {
      if (!S.terr[idx(i, j)]) continue;
      double cx = ((i - j) * 32 + NR * 32) * CS * LO, cy = (i + j) * 16 * CS * LO;
      if (cx + hw < x0 || cx - hw > x1 || cy + th < y0 || cy - 2 > y1) continue;
      diamond(p, i, j, 0.05);
    }
    lc.set_fill_style(BLRgba32(0xFFFFFFFF));
    lc.fill_path(p);
    lc.end();
  }
  using A8 = std::vector<uint8_t>;
  A8 base = alphaOf(land);
  auto blurOf = [&](const A8& src, double r) { A8 c = src; blurAlpha(c, lw, lh, r); return c; };
  auto sharpened = [&](A8 c, double ramp, double cut = 0.5) { sharpen(c, ramp, cut); return c; };
  A8 L = sharpened(blurOf(base, 2.2), 3.2);
  auto band = [&](double r0, double r1, double gain) {  // halo outside the land between r0 and r1
    A8 c = blurOf(L, r1);
    if (gain != 1) for (auto& v : c) v = (uint8_t)std::min(255.0, std::floor(v * gain));
    A8 cut = r0 ? sharpened(blurOf(L, r0), 2.5, 0.35) : L;
    for (size_t i = 0; i < c.size(); i++) c[i] = (uint8_t)((c[i] * (255 - cut[i]) + 127) / 255);  // destination-out
    return c;
  };
  A8 fa = band(0, 2.4, 2.6), fb = band(2.6, 6, 2.2), gl = band(0, 9, 1);
  // wet sand: a band just inside the coastline
  A8 inner = sharpened(blurOf(L, 2.5), 3, 0.82), wet(L.size());
  for (size_t i = 0; i < L.size(); i++) wet[i] = (uint8_t)((L[i] * (255 - inner[i]) + 127) / 255);
  // copy the part that can have changed into the persistent layers (source-in: the colour with the mask's alpha)
  auto put = [&](BLImage& dst, const A8& a, BLRgba32 col) {
    BLImageData d;
    dst.make_mutable(&d);
    for (int y = oy0; y < oy1; y++) {
      uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
      const uint8_t* ar = &a[(size_t)(y - y0) * lw];
      for (int x = ox0; x < ox1; x++) {
        uint32_t al = ar[x - x0];
        row[x] = al == 0 ? 0 : (al << 24) | ((col.r() * al + 127) / 255) << 16 | ((col.g() * al + 127) / 255) << 8 | ((col.b() * al + 127) / 255);
      }
    }
  };
  put(wl.foamA, fa, css("#f4fffb"));
  put(wl.foamB, fb, css("#e6fbf6"));
  put(wl.glow, gl, css("rgba(190,240,225,1)"));
  put(wl.wet, wet, css("#5a4020"));
  wlDirty.push_back(BLRectI(ox0, oy0, ox1 - ox0, oy1 - oy0));
}

// shimmering highlights on the water, scrolled every frame
static BLImage shimmerImg;
static void makeShimmer() {
  shimmerImg.create(256, 256, BL_FORMAT_PRGB32);
  Canvas x;
  x.begin(shimmerImg, 1, 0);
  x.c.clear_all();
  U::Rng r(7);
  x.lineCap(BL_STROKE_CAP_ROUND);
  for (int n = 0; n < 70; n++) {
    double px = r() * 256, py = r() * 256, l = 8 + r() * 26, a = 0.25 + r() * 0.5;
    x.strokeStyle(rgba(255, 255, 255, (float)a)); x.lineWidth(1 + r() * 1.6);
    for (int ox : {-256, 0, 256}) for (int oy : {-256, 0, 256}) { x.beginPath(); x.moveTo(px + ox, py + oy); x.quadraticCurveTo(px + ox + l / 2, py + oy - 2.5, px + ox + l, py + oy); x.stroke(); }
  }
  x.end();
}

/* ---------- the ground close up ---------- */
// Where the cached ground would be stretched, pieces of about 512 px in the sharpness of the screen are laid over it.
// They are worked out pixel by pixel from the same masks and the same four textures. Grass, forest floor and paths do
// not fade into each other there: the brightness of the grass decides, blade by blade, who is on top.
static const double LW = 3.2;                  // game pixels per mask pixel
static const int LEVELS[4] = {4, 6, 9, 13};    // screen pixels per mask pixel: 1.25, 1.875, 2.81 and 4.06 per game pixel
static const int GUT = 2;                      // spare pixels around a piece
struct FMask { bool (*test)(const Park& S, int k); double grow, blur; float k, h; int tex; int col[3]; float a; };  // steepness of the edge, influence of the grass
static const FMask MASKS[6] = {
    {[](const Park& S, int k) { return S.terr[k] != 0; }, 0.05, 2.2, 4.5f, 0, 2, {}, 1},
    {[](const Park& S, int k) { return S.terr[k] == 1 || S.terr[k] == 3; }, 0, 2.4, 5, 0.9f, 0, {}, 1},
    {[](const Park& S, int k) { return S.terr[k] == 3; }, -0.05, 2.6, 3.2f, -0.9f, 3, {}, 1},
    {[](const Park& S, int k) { return S.terr[k] && (S.occ[k] || S.fence[k]); }, 0.05, 1, 1, 0, -1, {60, 45, 25}, 0.22f},
    {[](const Park& S, int k) { return S.path[k] && S.terr[k]; }, 0.16, 1, 1.2f, 0, -1, {70, 50, 30}, 0.5f},
    {[](const Park& S, int k) { return S.path[k] && S.terr[k]; }, 0.04, 0.7, 2.8f, -0.75f, 1, {}, 1}};
// a piece: number a, b in its level; the picture is in memory or, with the ground on the graphics card, a texture
struct Piece { int a = 0, b = 0; bool stale = false, empty = false; long used = 0; BLImage img; SDL_Texture* t = nullptr; };
struct Fine { int lv = -1, n = 0; std::map<int, Piece> map; };
static Fine fine, fineOld;  // fineOld: the level shown before, while a new one fills up
static long fineFrame = 0;

// the four textures as they lie on the ground: each repeats in a rectangle of 256 x 128 game pixels (the path 192 x 96)
struct FTex { int w = 0, h = 0; std::vector<uint32_t> d; };
struct FTexSet { FTex t[4]; std::vector<float> blade; };  // blade: how far a blade of grass stands out, -1 .. 1
static FTexSet texSets[4];
static std::future<void> texJobs[4];
static void makeTex(int lv);
static const FTexSet& texOf(int lv) {
  if (texJobs[lv].valid()) texJobs[lv].get();
  if (!texSets[lv].t[0].w) makeTex(lv);
  return texSets[lv];
}
// all levels in the background, started with the first ground, so that the first zoom does not wait for them
static void texStart() {
  static bool done = false;
  if (done) return;
  done = true;
  try { for (int lv = 0; lv < 4; lv++) texJobs[lv] = std::async(std::launch::async, makeTex, lv); } catch (const std::system_error&) {}
}
static void makeTex(int lv) {
  FTexSet& T = texSets[lv];
  const double s = LEVELS[lv] / LW;
  const int AA = lv == 0 ? 3 : 2, AX = lv < 2 ? AA : 1;  // samples per pixel, down and across (the ground is squashed in height)
  for (int q = 0; q < 4; q++) {
    FTex& o = T.t[q];
    int n = q == 1 ? 3 : 4;
    double k = 512.0 / n;
    o.w = (int)std::lround(64 * n * s); o.h = (int)std::lround(32 * n * s);
    o.d.resize((size_t)o.w * o.h);
    BLImageData d;
    texImg[q].get_data(&d);
    auto at = [&](int x, int y) { return ((const uint32_t*)((const uint8_t*)d.pixel_data + (size_t)(y & 511) * d.stride))[x & 511]; };
    for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) {
      float c[3] = {0, 0, 0};
      for (int v = 0; v < AA; v++) for (int u = 0; u < AX; u++) {
        double wx = (x + (u + 0.5) / AX) / s, wy = (y + (v + 0.5) / AA) / s;
        double tx = (wx / 32 + wy / 16) / 2 * k - 0.5 + 1024, ty = (wy / 16 - wx / 32) / 2 * k - 0.5 + 1024;
        int ix = (int)tx, iy = (int)ty;
        float fx = (float)(tx - ix), fy = (float)(ty - iy);
        uint32_t p[4] = {at(ix, iy), at(ix + 1, iy), at(ix, iy + 1), at(ix + 1, iy + 1)};
        float w[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};
        for (int e = 0; e < 4; e++) { c[0] += (p[e] >> 16 & 255) * w[e]; c[1] += (p[e] >> 8 & 255) * w[e]; c[2] += (p[e] & 255) * w[e]; }
      }
      uint32_t r[3];
      for (int e = 0; e < 3; e++) r[e] = (uint32_t)std::min(255.f, c[e] / (AA * AX) + 0.5f);
      o.d[(size_t)y * o.w + x] = r[0] << 16 | r[1] << 8 | r[2];
    }
  }
  const FTex& G = T.t[0];
  T.blade.resize(G.d.size());
  double m = 0, v = 0;
  for (size_t q = 0; q < G.d.size(); q++) { T.blade[q] = (G.d[q] >> 16 & 255) * 0.35f + (G.d[q] >> 8 & 255) * 0.65f; m += T.blade[q]; }
  m /= G.d.size();
  for (float b : T.blade) v += (b - m) * (b - m);
  v = 1.8 * std::sqrt(v / G.d.size());
  if (v <= 0) v = 1;
  for (float& b : T.blade) b = (float)std::max(-1.0, std::min(1.0, (b - m) / v));
}
// a mask for n x n mask pixels from x0, y0 (two more on every side): 0 = nothing here, 1 = everywhere, 2 = see v
struct FMaskOut { int kind = 0; std::vector<float> v; };
static FMaskOut fineMask(const Park& S, const FMask& M, int x0, int y0, int n) {
  FMaskOut o;
  const int P = 11, w = n + 2 * P, X0 = x0 - P, Y0 = y0 - P;
  const double hw = 32 * (1 + M.grow) / LW, hh = 16 * (1 + M.grow) / LW;
  int u0 = (int)std::floor(X0 * LW / 32 - NR) - 1, u1 = (int)std::ceil((X0 + w) * LW / 32 - NR) + 1, v0 = (int)std::floor(Y0 * LW / 16) - 2, v1 = (int)std::ceil((Y0 + w) * LW / 16) + 1;
  BLPath p;
  bool holes = false;
  for (int v = v0; v <= v1; v++) for (int u = u0; u <= u1; u++) {
    if ((u + v) & 1) continue;
    int i = (u + v) / 2, j = (v - u) / 2;
    if (u + v < 0 || v - u < 0 || i >= NR || j >= NR || !M.test(S, j * NR + i)) { holes = true; continue; }
    double cx = (u + NR) * 32 / LW - X0, cy = (v + 1) * 16 / LW - Y0;
    p.move_to(cx, cy - hh); p.line_to(cx + hw, cy); p.line_to(cx, cy + hh); p.line_to(cx - hw, cy); p.close();
  }
  if (p.is_empty()) return o;
  if (!holes) { o.kind = 1; return o; }
  BLImage lo(w, w, BL_FORMAT_PRGB32);
  { BLContext g(lo); g.clear_all(); g.set_fill_style(BLRgba32(0xFFFFFFFF)); g.fill_path(p); g.end(); }
  std::vector<uint8_t> a = alphaOf(lo);
  blurAlpha(a, w, w, M.blur);
  o.v.resize((size_t)(n + 4) * (n + 4));
  int mn = 255, mx = 0;
  for (int y = 0; y < n + 4; y++) for (int x = 0; x < n + 4; x++) {
    int e = a[(size_t)(y + P - 2) * w + x + P - 2];
    o.v[(size_t)y * (n + 4) + x] = e / 255.f;
    mn = std::min(mn, e); mx = std::max(mx, e);
  }
  o.kind = mx < 2 ? 0 : mn > 253 ? 1 : 2;
  return o;
}
static void fineDrop(Piece& p) { if (p.t) SDL_DestroyTexture(p.t); p.t = nullptr; p.img.reset(); }
static void fineClear() {
  for (Fine* f : {&fine, &fineOld}) { for (auto& [k, p] : f->map) fineDrop(p); f->map.clear(); f->lv = -1; }
}
static void fineStale(double x0, double y0, double x1, double y1) {
  for (Fine* f : {&fine, &fineOld}) {
    double g = f->n * LW;
    for (auto& [k, p] : f->map) if ((p.a + 1) * g > x0 && p.a * g < x1 && (p.b + 1) * g > y0 && p.b * g < y1) p.stale = true;
  }
}
static void fineTexture(Piece& p);
static void finePiece(const Park& S, int lv, int n, int a, int b, Piece& p) {
  const int m = LEVELS[lv], w = m * n + 2 * GUT, X0 = a * m * n - GUT, Y0 = b * m * n - GUT, W4 = n + 6;
  const FTexSet& T = texOf(lv);
  FMaskOut mk[6];
  for (int L = 0; L < 6; L++) { mk[L] = fineMask(S, MASKS[L], a * n - 1, b * n - 1, n + 2); if (!L && !mk[0].kind) break; }
  p.a = a; p.b = b; p.stale = false; p.empty = mk[0].kind == 0;
  if (p.empty) { fineDrop(p); return; }
  std::vector<float> o((size_t)w * w * 4, 0.f);
  const int ox = 10 * NR * m;  // the textures start at the top corner of the map
  auto mod = [](int v, int k) { return ((v % k) + k) % k; };
  float wt[16][3];
  for (int q = 0; q < m; q++) { float f = (q + 0.5f) / m - 0.5f; wt[q][0] = 0.5f * (0.5f - f) * (0.5f - f); wt[q][1] = 0.75f - f * f; wt[q][2] = 0.5f * (0.5f + f) * (0.5f + f); }
  float A[16 * 16];
  const FTex& GT = T.t[0];
  for (int by = -1; by <= n; by++) for (int bx = -1; bx <= n; bx++) {
    int qx = bx * m + GUT, qy = by * m + GUT, px0 = std::max(0, qx), px1 = std::min(w, qx + m), py0 = std::max(0, qy), py1 = std::min(w, qy + m), at = (by + 3) * W4 + bx + 3;
    for (int L = 0; L < 6; L++) {
      const FMask& M = MASKS[L];
      if (mk[L].kind == 0) continue;
      bool all = mk[L].kind == 1;
      if (!all) {
        const float* v = mk[L].v.data() + at;
        float lo = 1, hi = 0, h = std::fabs(M.h);
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { float e = v[y * W4 + x]; lo = std::min(lo, e); hi = std::max(hi, e); }
        if ((hi - 0.5f) * M.k + 0.5f + h <= 0) continue;
        all = (lo - 0.5f) * M.k + 0.5f - h >= 1;
        if (!all) for (int y = 0; y < m; y++) {
          float R3[3];
          for (int x = 0; x < 3; x++) R3[x] = v[x - 1 - W4] * wt[y][0] + v[x - 1] * wt[y][1] + v[x - 1 + W4] * wt[y][2];
          for (int x = 0; x < m; x++) A[y * m + x] = (R3[0] * wt[x][0] + R3[1] * wt[x][1] + R3[2] * wt[x][2] - 0.5f) * M.k + 0.5f;
        }
      }
      const FTex* t = M.tex < 0 ? nullptr : &T.t[M.tex];
      for (int y = py0; y < py1; y++) {
        const uint32_t* tr = t ? &t->d[(size_t)mod(Y0 + y, t->h) * t->w] : nullptr;
        const float* gr = &T.blade[(size_t)mod(Y0 + y, GT.h) * GT.w];
        int tx = t ? mod(X0 + px0 - ox, t->w) : 0, gx = mod(X0 + px0 - ox, GT.w);
        float* e = &o[((size_t)y * w + px0) * 4];
        for (int x = px0; x < px1; x++, e += 4) {
          float f = all ? 1.f : std::min(1.f, std::max(0.f, A[(y - qy) * m + x - qx] + M.h * gr[gx]));
          if (t) {
            uint32_t c = tr[tx];
            if (L == 0) { e[0] = c >> 16 & 255; e[1] = c >> 8 & 255; e[2] = c & 255; e[3] = f; }
            else if (f > 0) { e[0] += ((c >> 16 & 255) - e[0]) * f; e[1] += ((c >> 8 & 255) - e[1]) * f; e[2] += ((c & 255) - e[2]) * f; }
            if (++tx == t->w) tx = 0;
          } else { f *= M.a; for (int q = 0; q < 3; q++) e[q] += (M.col[q] - e[q]) * f; }
          if (++gx == GT.w) gx = 0;
        }
      }
    }
  }
  if (p.img.width() != w) p.img.create(w, w, BL_FORMAT_PRGB32);
  BLImageData d;
  p.img.make_mutable(&d);
  for (int y = 0; y < w; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    const float* e = &o[(size_t)y * w * 4];
    for (int x = 0; x < w; x++, e += 4) { float f = e[3]; row[x] = (uint32_t)(f * 255 + 0.5f) << 24 | (uint32_t)(e[0] * f + 0.5f) << 16 | (uint32_t)(e[1] * f + 0.5f) << 8 | (uint32_t)(e[2] * f + 0.5f); }
  }
  light(p.img, m / LW, X0, Y0, BLRectI(0, 0, w, w));
  if (gcOnGpu) { fineTexture(p); p.img.reset(); }
}
// the pieces in the picture of sw x sh pixels, where the map starts at X, Y with need pixels per game pixel; put draws
// the part sx, sy, sw, sh of a piece onto whole pixels of the screen, so there are no seams
using Put = std::function<void(Piece&, double sx, double sy, double s, int x0, int y0, int x1, int y1)>;
static void fineGround(const Park& S, double X, double Y, double need, double sw, double sh, const Put& put) {
  fineFrame++;
  if (need <= CS * 1.06) { fineClear(); return; }
  int lv = 0;
  while (lv < 3 && LEVELS[lv] / LW < need * 0.94) lv++;
  if (fine.lv != lv) {
    std::swap(fine, fineOld);
    if (fine.lv != lv) { for (auto& [k, p] : fine.map) fineDrop(p); fine.map.clear(); fine.lv = lv; fine.n = (int)std::lround(512.0 / LEVELS[lv]); }
  }
  struct View { double g; int a0, a1, b0, b1; };
  auto view = [&](const Fine& F, double pad) {
    double g = F.n * LW * need;
    return View{g, std::max(0, (int)std::floor(-X / g - pad)), std::min((int)std::ceil(NR * 64 / LW / F.n) - 1, (int)std::floor((sw - X) / g + pad)),
                std::max(0, (int)std::floor(-Y / g - pad)), std::min((int)std::ceil((NR * 32 + 8) / LW / F.n) - 1, (int)std::floor((sh - Y) / g + pad))};
  };
  const View v = view(fine, 0);
  struct Todo { double d; int a, b; };
  std::vector<Todo> todo;
  int gaps = 0;
  for (int b = v.b0; b <= v.b1; b++) for (int a = v.a0; a <= v.a1; a++) {
    auto it = fine.map.find(b * 4096 + a);
    bool have = it != fine.map.end();
    if (have && !it->second.stale) continue;
    if (!have) gaps++;
    todo.push_back({(have ? -1e6 : 0) + std::hypot(a + 0.5 + (X - sw / 2) / v.g, b + 0.5 + (Y - sh / 2) / v.g), a, b});
  }
  if (todo.empty()) {  // nothing to do: get a neighbour ready
    const View u = view(fine, 0.6);
    for (int b = u.b0; b <= u.b1 && todo.empty(); b++) for (int a = u.a0; a <= u.a1 && todo.empty(); a++) {
      auto it = fine.map.find(b * 4096 + a);
      if (it == fine.map.end() || it->second.stale) todo.push_back({1, a, b});
    }
  }
  std::sort(todo.begin(), todo.end(), [](const Todo& p, const Todo& q) { return p.d < q.d; });
  auto T0 = std::chrono::steady_clock::now();
  for (const Todo& q : todo) {
    auto it = fine.map.find(q.b * 4096 + q.a);
    if (it == fine.map.end()) gaps--;
    finePiece(S, lv, fine.n, q.a, q.b, fine.map[q.b * 4096 + q.a]);
    if (!fineAll && std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count() > 5) break;
  }
  if (gaps <= 0 && fineOld.lv >= 0) { for (auto& [k, p] : fineOld.map) fineDrop(p); fineOld.map.clear(); fineOld.lv = -1; }
  for (Fine* F : {&fineOld, &fine}) {
    if (F->lv < 0) continue;
    const View u = F == &fine ? v : view(*F, 0);
    const int m = LEVELS[F->lv];
    const double q = m / LW / need;
    for (int b = u.b0; b <= u.b1; b++) for (int a = u.a0; a <= u.a1; a++) {
      auto it = F->map.find(b * 4096 + a);
      if (it == F->map.end()) continue;
      Piece& p = it->second;
      p.used = fineFrame;
      if (p.empty) continue;
      int x0 = (int)std::lround(X + a * u.g), y0 = (int)std::lround(Y + b * u.g), x1 = (int)std::lround(X + (a + 1) * u.g), y1 = (int)std::lround(Y + (b + 1) * u.g);
      put(p, (x0 - X) * q - a * F->n * m + GUT, (y0 - Y) * q - b * F->n * m + GUT, q, x0, y0, x1, y1);
    }
  }
  size_t keep = (size_t)std::max(24, (v.a1 - v.a0 + 1) * (v.b1 - v.b0 + 1) * 2);
  while (fine.map.size() > keep) {
    auto old = std::min_element(fine.map.begin(), fine.map.end(), [](const auto& p, const auto& q) { return p.second.used < q.second.used; });
    if (old->second.used == fineFrame) break;
    fineDrop(old->second); fine.map.erase(old);
  }
}

static void buildGround() {
  Park& S = *Sim::S();
  auto T0 = std::chrono::steady_clock::now();
  if (gcOk && NR != Sim::N) { gcOk = false; snap.valid = false; wl.w = 0; }
  if (!gcOk) {
    NR = Sim::N;
    CS = NR <= 86 ? 1.25 : 0.625;  // at most 7000 px wide and 24 megapixels
    LO = 0.3125 / CS;
    fineClear();
    gcW = (int)std::ceil(NR * TW * CS / 4) * 4; gcH = (int)std::ceil((NR * TH + 8) * CS / 4) * 4;
    // with the ground on the graphics card the pieces go straight into its textures: no copy in memory here
    gcOnGpu = gpuGround();
    if (gcOnGpu) { gc.reset(); gcMip[0].reset(); gcMip[1].reset(); gpuGroundTextures(); }
    else {
      gc.create(gcW, gcH, BL_FORMAT_PRGB32);
      gcMip[0].create(gcW / 2, gcH / 2, BL_FORMAT_PRGB32);
      gcMip[1].create(gcW / 4, gcH / 4, BL_FORMAT_PRGB32);
      for (BLImage* im : {&gc, &gcMip[0], &gcMip[1]}) { BLContext g(*im); g.clear_all(); g.end(); }
    }
    gcOk = true;
  }
  if (texImg[0].is_empty()) for (int q = 0; q < 4; q++) texImg[q] = Gfx::groundTex(q);
  texStart();
  // what changed since the last build?
  bool full = !snap.valid || snap.seed != S.seed;
  int NN = NR * NR;
  int ti0 = NR, tj0 = NR, ti1 = -1, tj1 = -1, oi0 = NR, oj0 = NR, oi1 = -1, oj1 = -1;
  if (!snap.valid) { snap.terr.assign(NN, 0); snap.ov.assign(NN, 0); }
  for (int k = 0; k < NN; k++) {
    int i = k % NR, j = k / NR;
    uint8_t ov = (S.path[k] ? 1 : 0) | (S.occ[k] ? 2 : 0) | (S.fence[k] ? 4 : 0);
    if (full || snap.terr[k] != S.terr[k]) { ti0 = std::min(ti0, i); ti1 = std::max(ti1, i); tj0 = std::min(tj0, j); tj1 = std::max(tj1, j); }
    if (full || snap.ov[k] != ov) { oi0 = std::min(oi0, i); oi1 = std::max(oi1, i); oj0 = std::min(oj0, j); oj1 = std::max(oj1, j); }
    snap.terr[k] = S.terr[k]; snap.ov[k] = ov;
  }
  snap.seed = S.seed; snap.valid = true;
  // water depth: distance to land
  std::vector<uint8_t> dist(NN, 9);
  std::vector<int> q;
  for (int k = 0; k < NN; k++) if (S.terr[k]) { dist[k] = 0; q.push_back(k); }
  static const int D4[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
  for (size_t h = 0; h < q.size(); h++) {
    int k = q[h], i = k % NR, j = k / NR;
    for (auto& d : D4) { int x = i + d[0], y = j + d[1]; if (inMap(x, y) && dist[idx(x, y)] > dist[k] + 1) { dist[idx(x, y)] = dist[k] + 1; q.push_back(idx(x, y)); } }
  }
  if (ti1 >= 0) { Ch c{ti0, tj0, ti1, tj1}; buildWater(S, full ? nullptr : &c); }
  int ui0 = NR, uj0 = NR, ui1 = -1, uj1 = -1;
  if (ti1 >= 0) { ui0 = ti0 - 4; uj0 = tj0 - 4; ui1 = ti1 + 4; uj1 = tj1 + 4; }
  if (oi1 >= 0) { ui0 = std::min(ui0, oi0 - 2); uj0 = std::min(uj0, oj0 - 2); ui1 = std::max(ui1, oi1 + 2); uj1 = std::max(uj1, oj1 + 2); }
  std::optional<Rc> rc;
  if (full) rc = rectOf(0, 0, NR - 1, NR - 1); else if (ui1 >= 0) rc = rectOf(ui0, uj0, ui1, uj1);
  // big rectangles (a full build) are drawn in pieces, so the temporary masks stay small
  if (rc) {
    for (const Rc& pc : pieces(*rc)) {
      BLImage piece;
      if (gcOnGpu) { piece.create(pc.w, pc.h, BL_FORMAT_PRGB32); tgt = &piece; tgtX = pc.x; tgtY = pc.y; }
      else { tgt = &gc; tgtX = tgtY = 0; }
      { BLContext g(*tgt); g.set_comp_op(BL_COMP_OP_CLEAR); g.fill_rect(BLRectI(pc.x - tgtX, pc.y - tgtY, pc.w, pc.h)); g.end(); }
      terrainLayers(S, pc);
      layer([&](int k) { return S.terr[k] && (S.occ[k] || S.fence[k]); }, -1, css("rgba(60,45,25,0.22)"), 1, 0.05, 1, pc);
      layer([&](int k) { return S.path[k] && S.terr[k]; }, -1, css("rgba(70,50,30,0.5)"), 1, 0.16, 1.2, pc);
      layer([&](int k) { return S.path[k] && S.terr[k]; }, 1, css("#b08c5c"), 0.7, 0.04, 2, pc);
      light(*tgt, CS, tgtX, tgtY, BLRectI(pc.x - tgtX, pc.y - tgtY, pc.w, pc.h));
      if (gcOnGpu) uploadPiece(piece, pc.x, pc.y);
    }
    tgt = &gc; tgtX = tgtY = 0;
    if (!gcOnGpu) updateMips(*rc);
    if (full) fineClear(); else fineStale(rc->x / CS, rc->y / CS, (rc->x + rc->w) / CS, (rc->y + rc->h) / CS);
  }
  profMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T0).count();
  profFull = full;
  groundVer = S.mapVer;
  waterTiles.clear();
  for (int k = 0; k < NN; k++) if (!S.terr[k] && dist[k] <= 4 && !S.path[k]) waterTiles.push_back(k);
}
void rebuildGround() { snap.valid = false; buildGround(); }

/* ---------- objects ---------- */
static void fenceDraw(Canvas& c, int k, int i, int j, double t, double z) {
  Park& S = *Sim::S();
  int type = S.fence[k];
  double hp = S.fhp[k] / (type == 2 ? item("fence_s").hp : item("fence_w").hp);
  auto [cx, cy] = toScreen(i + 0.5, j + 0.5);
  double hgt = (type == 2 ? 19 : 14) * z;
  static const int D4[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
  double shake = hitK == k ? std::sin(t * 50) * 1.2 * z : 0;
  bool dmg = hp < 0.999;
  char col[64];
  if (type == 2) { if (dmg) std::snprintf(col, sizeof col, "rgb(%g,%g,%g)", 120 + (1 - hp) * 110, 110 - (1 - hp) * 50, 105 - (1 - hp) * 60); else std::strcpy(col, "#8d9296"); }
  else { if (dmg) std::snprintf(col, sizeof col, "rgb(%g,%g,45)", 125 + (1 - hp) * 90, 82 - (1 - hp) * 30); else std::strcpy(col, "#7d5634"); }
  c.lineCap(BL_STROKE_CAP_ROUND);
  for (auto& d : D4) {
    int a = d[0], b = d[1];
    if (!inMap(i + a, j + b) || !S.fence[idx(i + a, j + b)]) continue;
    auto [ex, ey] = toScreen(i + 0.5 + a * 0.5, j + 0.5 + b * 0.5);
    if (hp < 0.35 && ((i * 7 + j * 3 + a) & 1)) continue;  // broken parts
    if (type == 2) {
      c.strokeStyle("rgba(40,45,50,0.9)"); c.lineWidth(1 * z);
      for (int r = 0; r < 4; r++) { double h = (4 + r * 4.5) * z; c.beginPath(); c.moveTo(cx + shake, cy - h); c.lineTo(ex + shake, ey - h); c.stroke(); }
      c.strokeStyle("#e0b020"); c.lineWidth(1.6 * z); c.beginPath(); c.moveTo(cx + shake, cy - hgt); c.lineTo(ex + shake, ey - hgt); c.stroke();
    } else {
      for (double h : {5.0, 11.0}) {
        c.strokeStyle("rgba(30,20,10,0.55)"); c.lineWidth(3.2 * z); c.beginPath(); c.moveTo(cx + shake, cy - h * z + 1); c.lineTo(ex + shake, ey - h * z + 1); c.stroke();
        c.strokeStyle(col); c.lineWidth(2.4 * z); c.beginPath(); c.moveTo(cx + shake, cy - h * z); c.lineTo(ex + shake, ey - h * z); c.stroke();
      }
    }
  }
  // post
  c.fillStyle("rgba(0,0,0,0.25)"); c.beginPath(); c.ellipse(cx, cy + 1, 3 * z, 1.5 * z, 0, 0, U::TAU); c.fill();
  c.fillStyle(type == 2 ? "#5d6368" : "#5e3e22"); c.fillRect(cx - 1.6 * z + shake, cy - hgt - 2 * z, 3.2 * z, hgt + 2 * z);
  c.fillStyle(type == 2 ? "#aab0b5" : "#9a7048"); c.fillRect(cx - 1.6 * z + shake, cy - hgt - 2 * z, 1.4 * z, hgt + 2 * z);
  if (type == 2) { c.fillStyle("#e0b020"); c.fillRect(cx - 2 * z + shake, cy - hgt - 3 * z, 4 * z, 2 * z); }
}
// wooden pier on stilts
static void pierDraw(Canvas& c, int i, int j, double z) {
  double h = 5 * z;
  auto P = [&](double a, double b) { auto p = toScreen(i + a, j + b); return std::array<double, 2>{p[0], p[1] - h}; };
  auto p0 = P(0, 0), p1 = P(1, 0), p2 = P(1, 1), p3 = P(0, 1);
  c.fillStyle("#3a2a1a");
  for (auto ab : {std::array<double, 2>{0.08, 0.08}, {0.92, 0.08}, {0.92, 0.92}, {0.08, 0.92}}) { auto p = P(ab[0], ab[1]); c.fillRect(p[0] - 1.5 * z, p[1], 3 * z, h + 6 * z); }
  // side faces facing the viewer
  c.fillStyle("#4e3925"); c.beginPath(); c.moveTo(p3[0], p3[1]); c.lineTo(p2[0], p2[1]); c.lineTo(p2[0], p2[1] + 3 * z); c.lineTo(p3[0], p3[1] + 3 * z); c.fill();
  c.fillStyle("#5e4630"); c.beginPath(); c.moveTo(p1[0], p1[1]); c.lineTo(p2[0], p2[1]); c.lineTo(p2[0], p2[1] + 3 * z); c.lineTo(p1[0], p1[1] + 3 * z); c.fill();
  c.fillStyle("#94724e"); c.beginPath(); c.moveTo(p0[0], p0[1]); c.lineTo(p1[0], p1[1]); c.lineTo(p2[0], p2[1]); c.lineTo(p3[0], p3[1]); c.closePath(); c.fill();
  c.strokeStyle("rgba(60,40,22,0.6)"); c.lineWidth(1);
  for (int q = 1; q < 6; q++) { auto a = P(q / 6.0, 0), b = P(q / 6.0, 1); c.beginPath(); c.moveTo(a[0], a[1]); c.lineTo(b[0], b[1]); c.stroke(); }
}
static void boatDraw(Canvas& c, const Boat& b, double t, double z) {
  auto [x, y] = toScreen(b.x, b.y);
  std::string key = b.view == "f" ? "ferry_f" : "ferry_b";
  if (!Gfx::rect(key) || x < -300 || x > W + 300) return;
  // wake and a soft dark patch under the hull
  c.fillStyle("rgba(10,40,50,0.25)"); c.beginPath(); c.ellipse(x, y, 62 * z, 24 * z, 0.46, 0, U::TAU); c.fill();
  if (b.moving > 0.3) {
    double back = b.view == "f" ? -1 : 1;
    for (int n = 0; n < 3; n++) {
      auto [wx, wy] = toScreen(b.x + back * (2.2 + n * 0.8), b.y + (n % 2 ? 0.3 : -0.3));
      c.fillStyle(rgba(235, 250, 255, (float)(0.35 - n * 0.1))); c.beginPath(); c.ellipse(wx, wy, (10 + n * 6) * z, (4 + n * 2) * z, 0.46, 0, U::TAU); c.fill();
    }
  }
  double bob = std::sin(t * 1.7) * 1.2 * z;
  spr(c, key, x, y + bob, z, true, 1, std::sin(t * 1.3) * 0.008);
}
static void softShadow(Canvas& c, double x, double y, double rx, double ry, double rot, double a) {
  if (rx <= 0) return;
  c.save(); c.translate(x, y); c.rotate(rot); c.scale(1, ry / rx);
  Grad g = radial(0, 0, rx * 0.2, 0, 0, rx);
  g.stop(0, rgba(15, 20, 8, (float)a)); g.stop(0.6, rgba(15, 20, 8, (float)(a * 0.7))); g.stop(1, rgba(15, 20, 8, 0));
  c.fillStyle(g); c.beginPath(); c.arc(0, 0, rx, 0, U::TAU); c.fill(); c.restore();
}
void shadow(Canvas& c, double x, double y, double rx, double ry, double rot) { softShadow(c, x, y, rx, ry, rot, 0.6); }
static void marker(Canvas& c, double x, double y, const char* s, const char* col, double t) {
  double p = 1 + std::sin(t * 6) * 0.08;
  c.save(); c.translate(x, y); c.scale(p, p);
  c.fillStyle(col); c.strokeStyle("rgba(0,0,0,0.6)"); c.lineWidth(2);
  c.beginPath(); c.arc(0, 0, 9, 0, U::TAU); c.fill(); c.stroke();
  c.fillStyle("#fff"); c.font(800, 13, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle); c.fillText(s, 0, 1);
  c.restore();
}
// sprite key for a dinosaur: walk cycle / feeding / sleeping, front or back view
std::string dinoKey(const Dino& d) {
  bool front = d.dir == 0 || d.dir == 1;
  const Species& s = sp(d.sp);
  if (d.state == "sleep") return d.sp + "_s";
  if (d.state == "eat" || (d.state == "attack" && std::sin(d.anim * 9) > 0)) return d.sp + (front ? "_e" : "_be");
  int fr = d.moving ? (int)std::floor(d.anim * (3 + s.speed * 3.2) * (d.state == "hunt" || d.chase ? 1.6 : 1)) % 4 : 0;
  return d.sp + (front ? "_w" : "_b") + std::to_string(fr);
}
static void dinoDraw(Canvas& c, const Dino& d, double t, double z, bool sel) {
  const Species& s = sp(d.sp);
  auto [x, y] = toScreen(d.x, d.y);
  double grow = 0.55 + 0.45 * std::min(1.0, d.age / (DAY * 3));
  double sc = z * grow * s.scale;
  bool sleep = d.state == "sleep", flip = d.dir == 1 || d.dir == 3;
  std::string key = dinoKey(d);
  const float* fk = Gfx::rect(key);
  double bob = !d.moving && !sleep && d.state != "eat" ? std::sin(d.anim * 1.5) * 0.4 * z : 0;
  double fw = fk ? fk[2] : 60, rotS = flip ? 0.46 : -0.46;
  if (sel) { c.strokeStyle("rgba(255,230,120,0.9)"); c.lineWidth(2); c.beginPath(); c.ellipse(x, y, fw * 0.46 * sc, fw * 0.2 * sc, rotS, 0, U::TAU); c.stroke(); }
  softShadow(c, x, y, fw * (sleep ? 0.44 : 0.38) * sc, fw * (sleep ? 0.17 : 0.15) * sc, rotS, 0.5);
  spr(c, key, x, y + bob, sc, flip);
  // markers
  double top = y + (fk ? fk[1] : -60) * sc - 8 * z;
  if (viewMode == 2 && !sleep) {
    double cf = d.comfort / 100;
    char col[48]; std::snprintf(col, sizeof col, "rgb(%ld,%ld,60)", std::lround(240 * (1 - cf) + 30), std::lround(210 * cf + 30));
    c.strokeStyle(col); c.lineWidth(3); c.beginPath(); c.ellipse(x, y, fw * 0.4 * sc, fw * 0.17 * sc, rotS, 0, U::TAU); c.stroke();
  }
  if (d.sick && !d.escaped) {
    double p = 1 + std::sin(t * 5) * 0.08;
    c.save(); c.translate(x - 14 * z, top); c.scale(p, p);
    c.fillStyle("#30a050"); c.beginPath(); c.arc(0, 0, 9, 0, U::TAU); c.fill(); c.fillStyle("#fff"); c.fillRect(-2, -6, 4, 12); c.fillRect(-6, -2, 12, 4);
    c.restore();
  }
  if (d.escaped && !sleep) marker(c, x, top, "!", "#e83a2a", t);
  else if (d.state == "attack" || d.stress > 70) marker(c, x, top, "!", "#f09020", t);
  else if (d.hunger < 20) marker(c, x, top, "…", "#e0b030", t);
  if (sleep) {
    c.font(700, 12 * z, Family::Body); c.fillStyle("#fff"); c.textAlign(Align::Center); c.textBaseline(Baseline::Alphabetic);
    c.fillText("z", x + 10 * z, top + 6 + std::sin(t * 2) * 3); c.fillText("Z", x + 18 * z, top - 4 + std::sin(t * 2 + 1) * 3);
  }
  if (d.darts > 0 && !sleep) for (int n = 0; n < s.darts; n++) { c.fillStyle(n < d.darts ? "#7fd0ff" : "rgba(255,255,255,0.35)"); c.fillRect(x - s.darts * 4 + n * 8, top - 14, 6, 4); }
}
static std::string guestKey(const Guest& g) {
  bool front = g.dir == 0 || g.dir == 1;
  int fr = g.moving ? (int)std::floor(g.ap) % 4 : 0;
  return "g" + std::to_string(g.v) + (front ? "_f" : "_b") + std::to_string(fr);
}
static void guestDraw(Canvas& c, const Guest& g, double t, double z, bool sel) {
  auto [x, y0] = toScreen(g.x, g.y);
  double y = y0 - g.z * z;
  softShadow(c, x, y, 6 * z, 2.6 * z, 0, 0.35);
  spr(c, guestKey(g), x, y, z, g.dir == 1 || g.dir == 3);
  if (sel) { c.strokeStyle("rgba(255,230,120,0.9)"); c.lineWidth(2); c.beginPath(); c.ellipse(x, y, 8 * z, 4 * z, 0, 0, U::TAU); c.stroke(); }
  if (g.st == "flee") marker(c, x, y - 34 * z, "!", "#e83a2a", t);
  else if (viewMode == 3) {
    double j = g.joy / 100;
    char col[48]; std::snprintf(col, sizeof col, "rgb(%ld,%ld,60)", std::lround(240 * (1 - j) + 40), std::lround(200 * j + 40));
    c.fillStyle(col); c.beginPath(); c.arc(x, y - 31 * z, 3.5 * z, 0, U::TAU); c.fill(); c.strokeStyle("rgba(0,0,0,0.5)"); c.lineWidth(1); c.stroke();
  }
}
static void staffDraw(Canvas& c, const Staff& p, double t, double z) {
  auto [x, y] = toScreen(p.x, p.y);
  bool front = p.dir == 0 || p.dir == 1;
  int fr = p.moving ? (int)std::floor(p.ap) % 4 : p.work > 0 ? (int)std::floor(t * 6) % 2 : 0;
  softShadow(c, x, y, 6 * z, 2.6 * z, 0, 0.35);
  std::string base = p.role == "vet" ? "vet" : p.role == "cleaner" ? "cleaner" : "ranger";
  spr(c, base + (front ? "_f" : "_b") + std::to_string(fr), x, y, z, p.dir == 1 || p.dir == 3);
  if (p.role == "guard") { c.fillStyle("#e04030"); c.beginPath(); c.arc(x, y - 30 * z, 2.5 * z, 0, U::TAU); c.fill(); }
  if (p.work > 0) { c.strokeStyle("rgba(255,240,180,0.9)"); c.lineWidth(2); c.beginPath(); c.arc(x, y - 34 * z, 5 * z, -U::PI / 2, -U::PI / 2 + U::TAU * std::fmod(t * 0.8, 1.0)); c.stroke(); }
}
void tileDiamond(Canvas& c, double i, double j, double n, double m) {
  std::array<double, 2> p[4] = {toScreen(i, j), toScreen(i + n * m, j), toScreen(i + n * m, j + n), toScreen(i, j + n)};
  c.beginPath(); c.moveTo(p[0][0], p[0][1]); for (int q = 1; q < 4; q++) c.lineTo(p[q][0], p[q][1]); c.closePath();
}
static void buildingDraw(Canvas& c, const Building& b, double z, double alpha, const char* tint) {
  auto [x, y] = toScreen(b.i + b.n, b.j + b.n);
  std::string key = b.type == "entrance" ? b.type : item(b.type).spr;
  if (b.n == 1) {
    auto [ox, oy] = toScreen(b.i + 0.5, b.j + 0.5);
    auto [fx, fy] = toScreen(b.i + 0.88, b.j + 0.88);
    softShadow(c, ox, oy, 18 * z, 8 * z, 0, 0.3);
    spr(c, key, fx, fy, z, b.flip, alpha);
  } else spr(c, key, x, y, z, b.flip, alpha);
  if (tint) { double ga = c.globalAlpha(); c.globalAlpha(0.35); c.fillStyle(tint); tileDiamond(c, b.i, b.j, b.n); c.fill(); c.globalAlpha(ga); }
}

// draw a big cached layer stretched over (dx, dy, dw, dh), but only the part of it that is on the screen
static void blit(Canvas& c, const BLImage& img, double dx, double dy, double dw, double dh) {
  double x0 = std::max(0.0, dx), y0 = std::max(0.0, dy), x1 = std::min((double)W, dx + dw), y1 = std::min((double)H, dy + dh);
  if (x1 <= x0 || y1 <= y0 || img.is_empty()) return;
  double kx = img.width() / dw, ky = img.height() / dh;
  // whole source pixels, so that the picture does not shimmer while the view moves
  int sx0 = std::max(0, (int)std::floor((x0 - dx) * kx)), sy0 = std::max(0, (int)std::floor((y0 - dy) * ky));
  int sx1 = std::min(img.width(), (int)std::ceil((x1 - dx) * kx)), sy1 = std::min(img.height(), (int)std::ceil((y1 - dy) * ky));
  if (sx1 <= sx0 || sy1 <= sy0) return;
  c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  c.c.blit_image(BLRect(dx + sx0 / kx, dy + sy0 / ky, (sx1 - sx0) / kx, (sy1 - sy0) / ky), img, BLRectI(sx0, sy0, sx1 - sx0, sy1 - sy0));
}

/* ---------- frame ---------- */
struct Fx { std::string kind; double i, j; std::string s, col; double h = 0, t = 0, d = 1, vx = 0; };
static std::vector<Fx> fx;
struct Spark { int k; double u, v, t, d; };
static std::vector<Spark> sparks;
void clearFx() { fx.clear(); }

struct GpuFrame { bool active; double t, ox, oy, z, wave, inA, inB, k; };
bool gpuGround();
static GpuFrame gpuFrame{};
bool gpu = false;
struct Ent { double d; int ty; int k = 0, i = 0, j = 0; const Building* b = nullptr; const char* part = nullptr; const void* o = nullptr; };
void draw(Canvas& c, double t, const Opt& opt) {
  Park* Sp = Sim::S();
  if (!Sp) return;
  Park& S = *Sp;
  double z = cam.z;
  if (groundVer != S.mapVer || !gcOk || NR != Sim::N) buildGround();
  if (shimmerImg.is_empty()) makeShimmer();
  auto [ox, oy] = toScreen(0, 0);
  double gx = ox - NR * 32 * z, gw = (gcW / CS) * z, gh = (gcH / CS) * z;
  double wave = t * 0.9, inA = std::max(0.0, std::sin(wave)), inB = std::max(0.0, std::sin(wave + 1.4));
  if (gpu) {
    // the graphics card draws the sea, the coast and the ground under this picture (gpuDraw), which stays transparent there
    gpuFrame = {true, t, ox, oy, z, wave, inA, inB, c.scale()};
  } else {
    PROF("r.water");
    // sea
    c.fillStyle("#184c68"); c.fillRect(0, 0, W, H);
    // water with depth, moving highlights, waves rolling onto the beach
    if (!waterImg.is_empty()) {
      PROF("w.depth");
      c.save(); c.translate(ox, oy); c.transform(32 * z, 16 * z, -32 * z, 16 * z, 0, 0);
      c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
      c.c.blit_image(BLRect(-waterPad, -waterPad, waterImg.width(), waterImg.height()), waterImg);
      c.restore();
    }
    double lcw = gcW * LO, lch = gcH * LO;
    if (wl.w) { PROF("w.glow"); c.globalAlpha(0.32); blit(c, wl.glow, gx, oy, gw * wl.w / lcw, gh * wl.h / lch); }
    for (auto [spd, sc, a, ph] : {std::array<double, 4>{9, 1, 0.13, 0}, {-6, 1.6, 0.09, 2}}) {
      PROF("w.shimmer");
      BLMatrix2D m(z * sc, 0, 0, z * sc * 0.55, std::fmod(t * spd, 512) * z + ox, std::fmod(t * spd * 0.35 + ph * 40, 512) * z + oy);
      BLPattern pat(shimmerImg, BL_EXTEND_MODE_REPEAT, m);
      c.globalAlpha(a * (0.75 + 0.25 * std::sin(t * 0.7 + ph)));
      c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
      c.fillStyle(pat); c.fillRect(0, 0, W, H);
    }
    if (wl.w) {
      PROF("w.foam");
      c.globalAlpha(0.15 + 0.55 * inB); blit(c, wl.foamB, gx, oy, gw * wl.w / lcw, gh * wl.h / lch);
      c.globalAlpha(0.25 + 0.6 * inA); blit(c, wl.foamA, gx, oy, gw * wl.w / lcw, gh * wl.h / lch);
    }
    c.globalAlpha(1);
  }
  // sparkles on the water
  if (!waterTiles.empty()) {
    while (sparks.size() < 70) sparks.push_back({waterTiles[(size_t)(rnd() * waterTiles.size())], rnd(), rnd(), -rnd() * 3, rand2(1.2, 2.4)});
    for (auto& sk : sparks) {
      sk.t += Main::drawTime;
      if (sk.t > sk.d) { sk.k = waterTiles[(size_t)(rnd() * waterTiles.size())]; sk.t = 0; sk.u = rnd(); sk.v = rnd(); }
      if (sk.t < 0) continue;
      double a = std::sin((sk.t / sk.d) * U::PI) * 0.5;
      auto [x, y] = toScreen((sk.k % NR) + sk.u, (sk.k / NR) + sk.v);
      if (x < -20 || x > W + 20 || y < -20 || y > H + 20) continue;
      c.strokeStyle(rgba(230, 250, 255, (float)a)); c.lineWidth(1.2 * z);
      c.beginPath(); c.moveTo(x - 5 * z, y); c.lineTo(x + 5 * z, y); c.stroke();
    }
  }
  if (!gcOnGpu) {
    PROF("r.ground");
    // the level of the ground cache that fits the size on the screen
    double ratio = z * c.scale() / CS;
    const BLImage& g = ratio < 0.3 ? gcMip[1] : ratio < 0.6 ? gcMip[0] : gc;
    blit(c, g, gx, oy, gw, gh);
    {
      PROF("r.fine");
      const double k = c.scale();
      fineGround(S, gx * k, oy * k, z * k, W * k, H * k, [&](Piece& p, double sx, double sy, double s, int x0, int y0, int x1, int y1) {
        x0 = std::max(x0, -16); y0 = std::max(y0, -16);
        (void)sx; (void)sy;
        // picture pixel = (screen pixel - start of the map) * s - start of the piece + spare pixels
        const double e = 1 / (s * k), px = gx + (p.a * (p.img.width() - 2 * GUT) - GUT) * e, py = oy + (p.b * (p.img.width() - 2 * GUT) - GUT) * e;
        BLPattern pat(p.img, BL_EXTEND_MODE_PAD, BLMatrix2D(e, 0, 0, e, px, py));
        c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
        c.fillStyle(pat); c.fillRect(x0 / k, y0 / k, (x1 - x0) / k, (y1 - y0) / k);
      });
    }
    if (wl.w) {
      double lcw = gcW * LO, lch = gcH * LO;
      c.globalAlpha(0.14 + 0.3 * std::max(0.0, std::sin(wave - 0.7))); blit(c, wl.wet, gx, oy, gw * wl.w / lcw, gh * wl.h / lch); c.globalAlpha(1);
    }
  }
  // litter on the paths
  {
    auto tl = toTile(0, 0), tr = toTile(W, 0), br = toTile(W, H), bl = toTile(0, H);
    int li0 = std::max(0, (int)std::floor(std::min(tl[0], bl[0])) - 1), li1 = std::min(NR - 1, (int)std::ceil(std::max(br[0], tr[0])) + 1);
    int lj0 = std::max(0, (int)std::floor(std::min(tr[1], tl[1])) - 1), lj1 = std::min(NR - 1, (int)std::ceil(std::max(bl[1], br[1])) + 1);
    static const char* COL[5] = {"#e8e2d0", "#d04030", "#f0c040", "#5080c0", "#ffffff"};
    for (int j = lj0; j <= lj1; j++) for (int i = li0; i <= li1; i++) {
      int k = idx(i, j), n = S.litter[k];
      if (!n) continue;
      for (int q = 0; q < n * 3; q++) {
        double u = U::hash(k * 7 + q, 11), v = U::hash(k * 13 + q, 5);
        auto [x, y] = toScreen(i + 0.15 + u * 0.7, j + 0.15 + v * 0.7);
        c.fillStyle(COL[(q + k) % 5]); c.fillRect(x - 1.5 * z, y - 1 * z, 3 * z, 2 * z);
      }
    }
  }
  // overlays under the objects
  viewMode = opt.view;
  if (opt.under) opt.under(c, z);
  // visible tile range
  auto a0 = toTile(0, 0), a1 = toTile(W, 0), a2 = toTile(W, H + 200), a3 = toTile(0, H + 200), a4 = toTile(0, H), a5 = toTile(W, H);
  int i0 = std::max(0, (int)std::floor(std::min(a0[0], a4[0])) - 4), i1 = std::min(NR - 1, (int)std::ceil(std::max(a2[0], a1[0])) + 4);
  int j0 = std::max(0, (int)std::floor(std::min(a1[1], a0[1])) - 4), j1 = std::min(NR - 1, (int)std::ceil(std::max(a3[1], a5[1])) + 4);
  std::vector<Ent> list;
  for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
    int k = idx(i, j);
    if (S.deco[k]) list.push_back({i + j + 1.0, 1, k, i, j});
    if (S.fence[k]) list.push_back({i + j + 1.02, 2, k, i, j});
    if (S.pier[k]) list.push_back({i + j + 0.2, 7, k, i, j});
  }
  for (auto& b : S.buildings) {
    if (b->type == "entrance") {  // guests walk between the two halves of the gate
      Ent e1{b->i + b->j + 1.6, 9}; e1.b = b.get(); e1.part = "entrance_back"; list.push_back(e1);
      Ent e2{b->i + b->j + 4.3, 9}; e2.b = b.get(); e2.part = "entrance_front"; list.push_back(e2);
    } else { Ent e{b->i + b->j + b->n + 0.5, 3}; e.b = b.get(); list.push_back(e); }
  }
  for (auto& d : S.dinos) if (d->state != "crate") { Ent e{d->x + d->y + 0.05, 4}; e.o = d.get(); list.push_back(e); }
  for (auto& g : S.guests) {
    if (g->hidden) continue;
    double dep = g->x + g->y;
    if (g->use) { const Building& b = *g->use->b; double lu = g->x - b.i, lv = g->y - b.j; if (lu > 0.3 && lv > 0.3) dep = std::max(dep, b.i + b.j + b.n + 0.52 + (g->x + g->y) * 0.001); }
    Ent e{dep, 5}; e.o = g.get(); list.push_back(e);
  }
  { Ent e{S.boat.x + S.boat.y + 0.6, 8}; list.push_back(e); }
  for (auto& p : S.staff) { Ent e{p.x + p.y, 10}; e.o = &p; list.push_back(e); }
  if (opt.ghost) { Ent e{opt.ghost->d, 6}; list.push_back(e); }
  std::stable_sort(list.begin(), list.end(), [](const Ent& a, const Ent& b) { return a.d < b.d; });
  PROF("r.objects");
  for (const Ent& e : list) {
    switch (e.ty) {
      case 1: {
        auto [x, y] = toScreen(e.i + 0.5, e.j + 0.5);
        std::string key = DECO[S.deco[e.k]];
        if (x < -150 || x > W + 150 || y < -30 || y > H + 260) break;
        double sway = key == "palm" || key == "jungle" || key == "araucaria" ? std::sin(t * 0.9 + e.i * 1.3 + e.j) * 0.012 : 0;
        softShadow(c, x, y, (key == "jungle" ? 30 : key == "rock" || key == "bush" || key == "fern" ? 18 : 15) * z, (key == "jungle" ? 13 : 8) * z, 0, 0.32);
        spr(c, key, x, y, z * (0.92 + U::hash(e.k, 3) * 0.16), U::hash(e.k, 9) < 0.5, 1, sway);
        break;
      }
      case 2: fenceDraw(c, e.k, e.i, e.j, t, z); break;
      case 3: buildingDraw(c, *e.b, z, 1, opt.selB == e.b ? "#ffe070" : nullptr); break;
      case 4: dinoDraw(c, *(const Dino*)e.o, t, z, opt.sel == e.o); break;
      case 5: guestDraw(c, *(const Guest*)e.o, t, z, opt.sel == e.o); break;
      case 6: opt.ghost->draw(c); break;
      case 7: pierDraw(c, e.i, e.j, z); break;
      case 8: boatDraw(c, S.boat, t, z); break;
      case 10: staffDraw(c, *(const Staff*)e.o, t, z); break;
      case 9: {
        auto [x, y] = toScreen(e.b->i + e.b->n + gateOff[0], e.b->j + e.b->n + gateOff[1]);
        spr(c, e.part, x, y, z, e.b->flip);
        if (opt.selB == e.b && std::strcmp(e.part, "entrance_front") == 0) { c.globalAlpha(0.35); c.fillStyle("#ffe070"); tileDiamond(c, e.b->i, e.b->j, e.b->n); c.fill(); c.globalAlpha(1); }
        break;
      }
    }
  }
  // floating texts and puffs
  for (auto& f : fx) {
    f.t += Main::drawTime;
    auto [x, y0] = toScreen(f.i, f.j);
    double a = std::max(0.0, 1 - f.t / f.d);
    if (f.kind == "txt") {
      double y = y0 - f.h * cam.z;
      c.font(800, 16, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Alphabetic); c.lineWidth(3);
      c.lineJoin(BL_STROKE_JOIN_MITER_BEVEL);
      c.strokeStyle(rgba(0, 0, 0, (float)(a * 0.7))); c.strokeText(f.s, x, y - 20 - f.t * 30);
      std::string col = f.col;
      size_t p = col.find('A');
      if (p != std::string::npos) col.replace(p, 1, fmtA("%.4f", a));
      c.fillStyle(col); c.fillText(f.s, x, y - 20 - f.t * 30);
    } else { c.fillStyle(rgba(200, 180, 140, (float)(a * 0.6))); c.beginPath(); c.arc(x + f.vx * f.t * 30, y0 - f.t * 18, (4 + f.t * 14) * z, 0, U::TAU); c.fill(); }
  }
  fx.erase(std::remove_if(fx.begin(), fx.end(), [](const Fx& f) { return f.t >= f.d; }), fx.end());
}
// time of day (short evening and night every game day), storm darkness, rain and lightning
struct Drop { double x, y, v, l; };
static std::vector<Drop> rain;
void weather(Canvas& c, double) {
  Park* Sp = Sim::S();
  if (!Sp) return;
  Park& S = *Sp;
  double ph = S.dayT / DAY;  // 0 morning .. 1 next morning
  double night = 0, dusk = 0;
  if (ph > 0.72 && ph < 0.82) dusk = std::sin(((ph - 0.72) / 0.1) * U::PI);
  if (ph > 0.78) night = std::min(1.0, (ph - 0.78) / 0.06) * std::min(1.0, (1 - ph) / 0.06);
  if (dusk > 0) { c.fillStyle(rgba(255, 140, 60, (float)(0.12 * dusk))); c.fillRect(0, 0, W, H); }
  if (night > 0) { c.fillStyle(rgba(10, 20, 60, (float)(0.32 * night))); c.fillRect(0, 0, W, H); }
  if (S.storm > 0) {
    double a = std::min({1.0, S.storm / 4, (DAY * 1.5 - S.storm) / 3 + 0.2});
    c.fillStyle(rgba(20, 28, 40, (float)(0.38 * a))); c.fillRect(0, 0, W, H);
    if (rain.empty()) for (int n = 0; n < 220; n++) rain.push_back({rnd() * W, rnd() * H, rand2(700, 1000), rand2(10, 20)});
    c.strokeStyle(rgba(200, 215, 235, (float)(0.45 * a))); c.lineWidth(1);
    c.beginPath();
    for (auto& r : rain) { r.y += r.v / 60; r.x -= r.v / 240; if (r.y > H) { r.y = -20; r.x = rnd() * (W + 200); } c.moveTo(r.x, r.y); c.lineTo(r.x - r.l / 4, r.y + r.l); }
    c.stroke();
  }
  if (flash > 0) { c.fillStyle(rgba(235, 240, 255, (float)(flash * 0.55))); c.fillRect(0, 0, W, H); flash = std::max(0.0, flash - 4.8 * Main::drawTime); }
}
void text(double i, double j, const std::string& s, const std::string& col, double h) { Fx f; f.kind = "txt"; f.i = i; f.j = j; f.s = s; f.col = col; f.h = h; f.d = 1.4; fx.push_back(f); }
void puff(double i, double j) { for (int n = 0; n < 4; n++) { Fx f; f.kind = "puff"; f.i = i + rand2(-0.3, 0.3); f.j = j + rand2(-0.3, 0.3); f.vx = rand2(-1, 1); f.d = 0.7; fx.push_back(f); } }
Pick pick(double sx, double sy) {
  // dinosaurs and guests under the pointer (sprites), front first
  Park& S = *Sim::S();
  double z = cam.z;
  Pick r;
  double bd = 1e9;
  for (auto& d : S.dinos) {
    if (d->state == "crate") continue;
    const float* f = Gfx::rect(dinoKey(*d));
    if (!f) continue;
    auto [x, y] = toScreen(d->x, d->y);
    double s = z * (0.55 + 0.45 * std::min(1.0, d->age / (DAY * 3)));
    if (sx > x + f[0] * s && sx < x + (f[0] + f[2]) * s && sy > y + f[1] * s && sy < y) { double dd = -(d->x + d->y); if (dd < bd) { bd = dd; r.dino = d; } }
  }
  if (r.dino) return r;
  for (auto& g : S.guests) {
    if (g->hidden) continue;
    auto [x, y0] = toScreen(g->x, g->y);
    double y = y0 - g->z * z;
    if (std::fabs(sx - x) < 7 * z && sy < y + 2 && sy > y - 28 * z) { r.guest = g; return r; }
  }
  return r;
}
}  // namespace R
}  // namespace DH

/* ---------- the background on the graphics card ---------- */
// Sea, coast layers, shimmer, the ground cache and the wet sand are the same pictures as above, kept as textures and
// drawn by the GPU under the CPU picture (which is left transparent there). The CPU path stays for the test mode.
namespace DH {
namespace R {
struct Tex { SDL_Texture* t = nullptr; int w = 0, h = 0; };
static Tex tWater, tGlow, tFoamA, tFoamB, tWet, tShim, tGc[3];
static bool groundGpu = false;
static int maxTex = 0;
static SDL_Renderer* gpuR = nullptr;
static void drop(Tex& t) { if (t.t) SDL_DestroyTexture(t.t); t = Tex(); }
static bool ensure(Tex& t, int w, int h) {
  if (t.t && t.w == w && t.h == h) return false;
  drop(t);
  t.t = SDL_CreateTexture(gpuR, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
  if (!t.t) return false;
  t.w = w; t.h = h;
  SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
  SDL_SetTextureScaleMode(t.t, SDL_SCALEMODE_LINEAR);
  return true;
}
// the rectangle r of img (all of it when r.w < 0) to the same place in the texture, or shifted to dx, dy
static void upload(Tex& t, const BLImage& img, BLRectI r, int dx = -1, int dy = -1) {
  if (!t.t) return;
  BLImageData d;
  img.get_data(&d);
  if (r.w < 0) r = BLRectI(0, 0, d.size.w, d.size.h);
  r.x = std::max(0, r.x); r.y = std::max(0, r.y); r.w = std::min(r.w, d.size.w - r.x); r.h = std::min(r.h, d.size.h - r.y);
  int tx = dx < 0 ? r.x : dx, ty = dy < 0 ? r.y : dy;
  r.w = std::min(r.w, t.w - tx); r.h = std::min(r.h, t.h - ty);
  if (r.w <= 0 || r.h <= 0) return;
  SDL_Rect sr{tx, ty, r.w, r.h};
  SDL_UpdateTexture(t.t, &sr, (const uint8_t*)d.pixel_data + (size_t)r.y * d.stride + (size_t)r.x * 4, (int)d.stride);
}
bool gpuInit(SDL_Renderer* r) {
  gpuR = r;
  const char* name = SDL_GetRendererName(r);
  if (!name || !std::strcmp(name, "software")) { gpu = false; return false; }
  maxTex = (int)SDL_GetNumberProperty(SDL_GetRendererProperties(r), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 2048);
  gpu = true;
  return true;
}
// does the ground cache fit into a texture? (else the CPU draws it, the GPU only the water)
bool gpuGround() { return gpu && gpuR && gcW > 0 && gcW <= maxTex && gcH <= maxTex; }
void gpuReset() {
  for (Tex* t : {&tWater, &tGlow, &tFoamA, &tFoamB, &tWet, &tShim, &tGc[0], &tGc[1], &tGc[2]}) drop(*t);
  fineClear();
  waterDirty = true; gcOk = false;  // the ground is built anew
}
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst) {
  if (!gpuFrame.active) return;
  gpuFrame.active = false;
  GpuFrame& f = gpuFrame;
  // textures and uploads of what changed
  if (!waterImg.is_empty() && (ensure(tWater, waterImg.width(), waterImg.height()) || waterDirty)) { upload(tWater, waterImg, BLRectI(0, 0, -1, -1)); waterDirty = false; }
  if (wl.w) {
    bool fresh = false;
    for (Tex* t : {&tGlow, &tFoamA, &tFoamB, &tWet}) fresh |= ensure(*t, wl.w, wl.h);
    if (fresh) wlDirty.assign(1, BLRectI(0, 0, -1, -1));
    for (auto& d : wlDirty) { upload(tGlow, wl.glow, d); upload(tFoamA, wl.foamA, d); upload(tFoamB, wl.foamB, d); upload(tWet, wl.wet, d); }
    wlDirty.clear();
  }
  if (!tShim.t) {
    // the shimmer tile squashed to its height on the water (the browser's pattern transform scales y by 0.55)
    BLImage sq(256, 141, BL_FORMAT_PRGB32);
    BLContext g(sq); g.set_comp_op(BL_COMP_OP_SRC_COPY); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.blit_image(BLRect(0, 0, 256, 141), shimmerImg); g.end();
    ensure(tShim, 256, 141); upload(tShim, sq, BLRectI(0, 0, -1, -1));
  }
  groundGpu = gcOnGpu && gcOk && tGc[0].t;
  double k = dst.w / W;
  auto X = [&](double lx) { return (float)(dst.x + lx * k); };
  auto Y = [&](double ly) { return (float)(dst.y + ly * k); };
  auto alpha = [](Tex& t, double a) { float v = (float)std::max(0.0, std::min(1.0, a)); SDL_SetTextureColorModFloat(t.t, v, v, v); SDL_SetTextureAlphaModFloat(t.t, v); };
  SDL_Rect clip{(int)std::lround(dst.x), (int)std::lround(dst.y), (int)std::lround(dst.w), (int)std::lround(dst.h)};
  SDL_SetRenderClipRect(r, &clip);
  // sea
  SDL_SetRenderDrawColor(r, 0x18, 0x4c, 0x68, 255);
  SDL_RenderFillRect(r, &dst);
  double z = f.z, ox = f.ox, oy = f.oy;
  // water with depth: the small depth picture stretched over the iso grid
  if (tWater.t) {
    double a = -waterPad, b = tWater.w - waterPad;
    auto P = [&](double u, double v) { return SDL_FPoint{X(ox + (u - v) * 32 * z), Y(oy + (u + v) * 16 * z)}; };
    SDL_FColor white{1, 1, 1, 1};
    SDL_Vertex vx[4] = {{P(a, a), white, {0, 0}}, {P(b, a), white, {1, 0}}, {P(b, b), white, {1, 1}}, {P(a, b), white, {0, 1}}};
    int idx6[6] = {0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(r, tWater.t, vx, 4, idx6, 6);
  }
  double gx = ox - NR * 32 * z, gw = (gcW / CS) * z, gh = (gcH / CS) * z, lcw = gcW * LO, lch = gcH * LO;
  SDL_FRect lowRect{X(gx), Y(oy), (float)(gw * wl.w / lcw * k), (float)(gh * wl.h / lch * k)};
  if (tGlow.t) { alpha(tGlow, 0.32); SDL_RenderTexture(r, tGlow.t, nullptr, &lowRect); }
  if (tShim.t) {
    for (auto [spd, sc, a, ph] : {std::array<double, 4>{9, 1, 0.13, 0}, {-6, 1.6, 0.09, 2}}) {
      float scale = (float)(z * sc * k), tw = 256 * scale, th = 141 * scale;
      float px = X(std::fmod(f.t * spd, 512) * z + ox), py = Y(std::fmod(f.t * spd * 0.35 + ph * 40, 512) * z + oy);
      float x0 = px - std::ceil((px - dst.x) / tw) * tw, y0 = py - std::ceil((py - dst.y) / th) * th;
      SDL_FRect rr{x0, y0, dst.x + dst.w - x0, dst.y + dst.h - y0};
      alpha(tShim, a * (0.75 + 0.25 * std::sin(f.t * 0.7 + ph)));
      SDL_RenderTextureTiled(r, tShim.t, nullptr, scale, &rr);
    }
  }
  if (tFoamB.t) { alpha(tFoamB, 0.15 + 0.55 * f.inB); SDL_RenderTexture(r, tFoamB.t, nullptr, &lowRect); }
  if (tFoamA.t) { alpha(tFoamA, 0.25 + 0.6 * f.inA); SDL_RenderTexture(r, tFoamA.t, nullptr, &lowRect); }
  if (groundGpu) {
    double ratio = z * k / CS;
    Tex& g = ratio < 0.3 ? tGc[2] : ratio < 0.6 ? tGc[1] : tGc[0];
    SDL_FRect gr{X(gx), Y(oy), (float)(gw * k), (float)(gh * k)};
    alpha(g, 1);
    SDL_RenderTexture(r, g.t, nullptr, &gr);
    fineGround(*Sim::S(), gx * k, oy * k, z * k, dst.w, dst.h, [&](Piece& p, double sx, double sy, double s, int x0, int y0, int x1, int y1) {
      SDL_FRect a{(float)sx, (float)sy, (float)((x1 - x0) * s), (float)((y1 - y0) * s)}, b{dst.x + x0, dst.y + y0, (float)(x1 - x0), (float)(y1 - y0)};
      if (p.t) SDL_RenderTexture(r, p.t, &a, &b);
    });
    if (tWet.t) { alpha(tWet, 0.14 + 0.3 * std::max(0.0, std::sin(f.wave - 0.7))); SDL_RenderTexture(r, tWet.t, nullptr, &lowRect); }
  }
  SDL_SetRenderClipRect(r, nullptr);
}
bool gpuActive() { return gpuFrame.active; }
static void fineTexture(Piece& p) {
  Tex t{p.t, p.t ? p.t->w : 0, p.t ? p.t->h : 0};
  ensure(t, p.img.width(), p.img.height());
  upload(t, p.img, BLRectI(0, 0, -1, -1));
  p.t = t.t;
}
// the three levels of the ground cache as textures (cleared), before a full build streams its pieces into them
static void gpuGroundTextures() {
  int w = gcW, h = gcH;
  for (int i = 0; i < 3; i++, w /= 2, h /= 2) {
    ensure(tGc[i], w, h);
    std::vector<uint32_t> zero((size_t)w * 64, 0);
    for (int y = 0; y < h; y += 64) { SDL_Rect r{0, y, w, std::min(64, h - y)}; SDL_UpdateTexture(tGc[i].t, &r, zero.data(), w * 4); }
  }
}
// one finished piece of the ground cache (gc pixels at x, y; multiples of 4) and its smaller copies
static void uploadPiece(const BLImage& piece, int x, int y) {
  BLImage a = piece, half, quarter;
  upload(tGc[0], a, BLRectI(0, 0, -1, -1), x, y);
  half.create(std::max(1, a.width() / 2), std::max(1, a.height() / 2), BL_FORMAT_PRGB32);
  halve(a, half, 0, 0, half.width(), half.height());
  upload(tGc[1], half, BLRectI(0, 0, -1, -1), x / 2, y / 2);
  quarter.create(std::max(1, half.width() / 2), std::max(1, half.height() / 2), BL_FORMAT_PRGB32);
  halve(half, quarter, 0, 0, quarter.width(), quarter.height());
  upload(tGc[2], quarter, BLRectI(0, 0, -1, -1), x / 4, y / 4);
}
}  // namespace R
}  // namespace DH
