// MOSSLING MARCH (native): the destructible terrain (js/terrain.js) – a grid of cells, painted from simple shapes,
// textured by code and changed by digging, bashing, mining, building and blasts. It is drawn at three pixels per cell
// with smooth, anti-aliased edges and blended colours.
#include <cstring>
#include "game.h"

namespace ML {
namespace T {
static const std::map<Str, Theme> THEMES = {
  {"meadow", {"Meadow", {{122, 78, 46}, {146, 96, 56}, {104, 66, 40}}, {{96, 178, 64}, {120, 200, 76}}, {86, 56, 36}, {{136, 128, 120}, {112, 106, 100}},
              {"#7ec8f0", "#d8f0ff"}, {"#9fd3a0", "#78b97c"}, {214, 170, 100}}},
  {"forest", {"Forest", {{92, 70, 52}, {110, 84, 60}, {76, 58, 44}}, {{64, 132, 60}, {86, 156, 70}}, {62, 48, 38}, {{120, 110, 96}, {96, 90, 80}},
              {"#2e4a3c", "#88b48a"}, {"#2f5a40", "#244a34"}, {196, 150, 96}}},
  {"caves", {"Crystal Caves", {{88, 76, 110}, {104, 90, 128}, {72, 62, 94}}, {{120, 210, 230}, {170, 240, 250}}, {58, 50, 76}, {{110, 104, 130}, {90, 86, 110}},
             {"#120f24", "#3a2c5a"}, {"#2a2244", "#1e1834"}, {200, 170, 120}}},
  {"frost", {"Frost Peaks", {{120, 136, 158}, {138, 154, 176}, {104, 118, 140}}, {{236, 246, 255}, {210, 230, 248}}, {90, 104, 126}, {{150, 156, 168}, {126, 132, 146}},
             {"#a8c4e8", "#eef6ff"}, {"#c8d8ee", "#aec4e0"}, {206, 172, 120}}},
};
const Theme& theme(const Str& name) { auto it = THEMES.find(name); return it == THEMES.end() ? THEMES.at("meadow") : it->second; }

// value noise for textures. The browser's hash multiplies a 32-bit integer by a large constant in double precision,
// which rounds; the same double product is taken here, so that the textures come out the same.
static double hash(long long x, long long y, long long s) {
  int32_t h = (int32_t)(uint32_t)(uint64_t)(x * 374761393LL + y * 668265263LL + s * 2147483647LL);
  int32_t h1 = h ^ (int32_t)((uint32_t)h >> 13);
  double p = (double)h1 * 1274126177.0;
  uint32_t u = (uint32_t)(uint64_t)(int64_t)p;
  return (double)(u ^ (u >> 16)) / 4294967296.0;
}
float vnoise(float x, float y, float sc, int s) {
  double fx = (double)x / sc, fy = (double)y / sc, ix = std::floor(fx), iy = std::floor(fy), tx = fx - ix, ty = fy - iy;
  long long X = (long long)ix, Y = (long long)iy;
  double a = hash(X, Y, s), b = hash(X + 1, Y, s), c = hash(X, Y + 1, s), d = hash(X + 1, Y + 1, s);
  double sx = tx * tx * (3 - 2 * tx), sy = ty * ty * (3 - 2 * ty);
  return (float)((a + (b - a) * sx) * (1 - sy) + (c + (d - c) * sx) * sy);
}
static inline int cl(double v) { int i = (int)v; return i < 0 ? 0 : i > 255 ? 255 : i; }  // Math.max(0, Math.min(255, v | 0))
static inline uint32_t rgb(double r, double g, double b) { return 0xFF000000u | ((uint32_t)cl(b) << 16) | ((uint32_t)cl(g) << 8) | (uint32_t)cl(r); }

static uint32_t colourAt(const Terrain& t, int x, int y) {
  int m = t.type[y * t.w + x];
  const Theme& th = *t.th;
  int s = t.seed;
  if (m == EMPTY) return 0;
  double n = hash(x, y, s), n2 = vnoise((float)x, (float)y, 6, s + 3);
  if (m == STEEL) {
    // riveted plates, 12×12
    int px = ((x % 12) + 12) % 12, py = ((y % 12) + 12) % 12;
    double v = 150 + n2 * 25 - (py == 0 || px == 0 ? 40 : 0) + (py == 1 || px == 1 ? 25 : 0);
    if ((px == 3 || px == 9) && (py == 3 || py == 9)) v = 210;
    return rgb(v * 0.92, v * 0.96, v * 1.05);
  }
  if (m == BRICK) {
    double v = (x + y) % 6 == 0 ? 0.8 : 1;
    return rgb(th.brick[0] * v, th.brick[1] * v, th.brick[2] * v);
  }
  if (m == ONE_L || m == ONE_R) {
    // stone with arrows pointing the way it can be bashed
    const int* r = th.rock[0];
    int ax = ((x % 10) + 10) % 10, ay = ((y % 10) + 10) % 10;
    int dir = m == ONE_R ? 1 : -1;
    int ax2 = dir > 0 ? ax : 9 - ax;
    bool arrow = (ay >= 3 && ay <= 6 && ax2 >= 1 && ax2 <= 5) || (ax2 >= 5 && ax2 <= 7 && std::fabs(ay - 4.5) <= 7 - ax2);
    double k = arrow ? 1.35 : 0.85 + n2 * 0.25;
    return rgb(r[0] * k * 0.9, r[1] * k, r[2] * k * 1.2);
  }
  // earth: a surface layer on top, strata and pebbles below
  int depth = 0;
  while (depth < 4 && y - depth - 1 >= 0 && t.type[(y - depth - 1) * t.w + x] != EMPTY) depth++;
  if (depth < 3) {
    const int* c = th.top[n < 0.5 ? 0 : 1];
    double k = depth == 0 ? 1.08 : depth == 1 ? 1 : 0.85;
    return rgb(c[0] * k, c[1] * k, c[2] * k);
  }
  double band = vnoise(x * 0.25f, (float)y, 5, s + 9);
  const int* c = th.earth[band < 0.33 ? 0 : band < 0.7 ? 1 : 2];
  if (n > 0.965) { const int* r = th.rock[1]; return rgb(r[0], r[1], r[2]); }
  double k = 0.84 + n2 * 0.3 - (n < 0.08 ? 0.12 : 0);
  return rgb(c[0] * k, c[1] * k, c[2] * k);
}

/* ---------- smooth painting: the cells are sampled bilinearly, so edges run diagonally and get soft, and the earth
   texture blends instead of showing blocks ---------- */
static inline bool sharpM(int m) { return m == STEEL || m == BRICK || m == ONE_L || m == ONE_R; }
// a softened copy of the ground (3×3 tent filter): it smooths gentle slopes that would otherwise show steps; half of it
// is mixed with the cells themselves, so thin parts stay
static void soften(Terrain& t, int x0, int y0, int x1, int y1) {
  int w = t.w, h = t.h;
  auto at = [&](int x, int y) { return t.type[std::max(0, std::min(h - 1, y)) * w + std::max(0, std::min(w - 1, x))] != EMPTY ? 1 : 0; };
  for (int y = std::max(0, y0); y <= std::min(h - 1, y1); y++)
    for (int x = std::max(0, x0); x <= std::min(w - 1, x1); x++)
      t.occ[y * w + x] = (at(x - 1, y - 1) + 2 * at(x, y - 1) + at(x + 1, y - 1) + 2 * at(x - 1, y) + 4 * at(x, y) + 2 * at(x + 1, y) + at(x - 1, y + 1) + 2 * at(x, y + 1) + at(x + 1, y + 1)) / 16.f;
}
// writes premultiplied ARGB pixels straight into the picture (the browser writes ImageData and lets the canvas
// premultiply it)
static void paint(Terrain& t, int x0, int y0, int x1, int y1) {
  int w = t.w, h = t.h, W2 = w * R;
  BLImageData d;
  t.img.img.make_mutable(&d);
  uint8_t* base = (uint8_t*)d.pixel_data;
  int X0 = std::max(0, x0 * R), X1 = std::min(W2 - 1, (x1 + 1) * R - 1), Y0 = std::max(0, y0 * R), Y1 = std::min(h * R - 1, (y1 + 1) * R - 1);
  float ws[4];
  int ms[4];
  uint32_t cs[4];
  for (int Y = Y0; Y <= Y1; Y++) {
    uint32_t* row = (uint32_t*)(base + (size_t)Y * d.stride);
    double fy = (Y + 0.5) / R - 0.5;
    int j = (int)std::floor(fy);
    float ty = (float)(fy - j);
    int ja = std::max(0, std::min(h - 1, j)), jb = std::max(0, std::min(h - 1, j + 1));
    for (int X = X0; X <= X1; X++) {
      double fx = (X + 0.5) / R - 0.5;
      int i = (int)std::floor(fx);
      float tx = (float)(fx - i);
      int ia = std::max(0, std::min(w - 1, i)), ib = std::max(0, std::min(w - 1, i + 1));
      int idx[4] = {ja * w + ia, ja * w + ib, jb * w + ia, jb * w + ib};
      ws[0] = (1 - tx) * (1 - ty); ws[1] = tx * (1 - ty); ws[2] = (1 - tx) * ty; ws[3] = tx * ty;
      float o = 0, ob = 0, bw = -1;
      bool sharp = false;
      int best = -1;
      for (int k = 0; k < 4; k++) {
        ms[k] = t.type[idx[k]]; cs[k] = t.px[idx[k]]; ob += ws[k] * t.occ[idx[k]];
        if (ms[k] != EMPTY) { o += ws[k]; if (sharpM(ms[k])) sharp = true; if (ws[k] > bw) { bw = ws[k]; best = k; } }
      }
      float oc = o;
      if (!sharp) o = (o + ob) / 2;
      if (oc == 0 || o < 0.36f) { row[X] = 0; continue; }
      int a = o >= 0.64f ? 255 : (int)std::lround((o - 0.36f) / 0.28f * 255);
      double r = 0, g = 0, b = 0;
      if (sharp) {
        // steel, bricks and arrows keep crisp lines: the colour of the nearest solid cell
        int q = (tx < 0.5f ? 0 : 1) + (ty < 0.5f ? 0 : 2);
        int nearK = ms[q] != EMPTY ? q : best;
        uint32_t c = cs[nearK];
        r = c & 255; g = (c >> 8) & 255; b = (c >> 16) & 255;
      } else {
        for (int k = 0; k < 4; k++)
          if (ms[k] != EMPTY) { uint32_t c = cs[k]; float f = ws[k] / oc; r += (c & 255) * f; g += ((c >> 8) & 255) * f; b += ((c >> 16) & 255) * f; }
        // a fine grain at screen resolution
        double n = 0.94 + hash(X, Y, t.seed + 17) * 0.12;
        r *= n; g *= n; b *= n;
      }
      int R8 = std::min(255, (int)r), G8 = std::min(255, (int)g), B8 = std::min(255, (int)b);
      if (a < 255) { R8 = (R8 * a + 127) / 255; G8 = (G8 * a + 127) / 255; B8 = (B8 * a + 127) / 255; }
      row[X] = ((uint32_t)a << 24) | ((uint32_t)R8 << 16) | ((uint32_t)G8 << 8) | (uint32_t)B8;
    }
  }
}

/* ---------- build a terrain from a level ---------- */
static int mat(const Str& name) { return name == "steel" ? STEEL : name == "left" ? ONE_L : name == "right" ? ONE_R : name == "cut" ? EMPTY : EARTH; }
std::unique_ptr<Terrain> create(const Level& lv) {
  auto tp = std::make_unique<Terrain>();
  Terrain& t = *tp;
  int w = lv.w, h = H;
  t.w = w; t.h = h; t.type.assign((size_t)w * h, EMPTY); t.th = &theme(lv.theme); t.seed = lv.seed ? lv.seed : 1;
  auto set = [&](int x, int y, int m) { if (x >= 0 && x < w && y >= 0 && y < h) t.type[y * w + x] = (uint8_t)m; };
  auto fill = [&](auto test, int m, double bx0, double by0, double bx1, double by1) {
    int X0 = std::max(0, (int)std::floor(bx0)), Y0 = std::max(0, (int)std::floor(by0)), X1 = std::min(w - 1, (int)std::ceil(bx1)), Y1 = std::min(h - 1, (int)std::ceil(by1));
    for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) if (test(x, y)) set(x, y, m);
  };
  for (const Op& op : lv.ops) {
    const auto& a = op.a;
    int m = mat(op.m);
    if (op.k == "rect") fill([](int, int) { return true; }, m, a[0], a[1], a[0] + a[2] - 1, a[1] + a[3] - 1);
    else if (op.k == "ell") {
      double cx = a[0], cy = a[1], rx = a[2], ry = a[3];
      fill([&](int x, int y) { double u = (x - cx) / rx, v = (y - cy) / ry; return u * u + v * v <= 1; }, m, cx - rx, cy - ry, cx + rx, cy + ry);
    } else if (op.k == "poly") {
      const auto& p = op.pts;
      double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
      for (size_t i = 0; i + 1 < p.size(); i += 2) { x0 = std::min(x0, (double)p[i]); x1 = std::max(x1, (double)p[i]); y0 = std::min(y0, (double)p[i + 1]); y1 = std::max(y1, (double)p[i + 1]); }
      auto inside = [&](double px, double py) {
        bool c = false;
        for (size_t i = 0, j = p.size() - 2; i < p.size(); j = i, i += 2) {
          double xi = p[i], yi = p[i + 1], xj = p[j], yj = p[j + 1];
          if ((yi > py) != (yj > py) && px < (xj - xi) * (py - yi) / (yj - yi) + xi) c = !c;
        }
        return c;
      };
      fill([&](int x, int y) { return inside(x + 0.5, y + 0.5); }, m, x0, y0, x1, y1);
    } else if (op.k == "hill") {
      // a rolling ground from x0 to x1: surface around y, with a noisy profile, down to the bottom (or to y + depth)
      int x0 = (int)a[0], x1 = (int)a[1];
      double y = a[2], amp = a[3], depth = a[4];
      for (int x = std::max(0, x0); x <= std::min(w - 1, x1); x++) {
        int top = (int)std::lround(y + (vnoise((float)x, 0, 40, t.seed) - 0.5) * 2 * amp + (vnoise((float)x, 7, 11, t.seed) - 0.5) * amp * 0.4);
        int bot = depth ? top + (int)depth : h - 1;
        for (int yy = top; yy <= bot; yy++) set(x, yy, m);
      }
    } else if (op.k == "pillar") {
      // a rough column of rock
      int x = (int)a[0], y0 = (int)a[1], ww = (int)a[2], y1 = (int)a[3];
      for (int yy = y0; yy <= y1; yy++) {
        int e = (int)std::lround((vnoise((float)x, (float)yy, 9, t.seed) - 0.5) * 4);
        for (int xx = x - e; xx < x + ww + e; xx++) set(xx, yy, m);
      }
    }
  }
  // a colour per cell, and a picture with R×R pixels per cell
  t.px.assign((size_t)w * h, 0);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) t.px[y * w + x] = colourAt(t, x, y);
  t.img.img.create(w * R, h * R, BL_FORMAT_PRGB32);
  t.img.w = (float)(w * R); t.img.h = (float)(h * R);
  t.occ.assign((size_t)w * h, 0);
  soften(t, 0, 0, w - 1, h - 1);
  paint(t, 0, 0, w - 1, h - 1);
  t.dirty = false;
  return tp;
}

/* ---------- queries and changes ---------- */
int get(const Terrain& t, int x, int y) { return x < 0 || x >= t.w ? STEEL : y < 0 || y >= t.h ? EMPTY : t.type[y * t.w + x]; }
static void mark(Terrain& t, int x, int y) {
  if (!t.dirty) { t.dirty = true; t.dx0 = t.dx1 = x; t.dy0 = t.dy1 = y; }
  else { t.dx0 = std::min(t.dx0, x); t.dx1 = std::max(t.dx1, x); t.dy0 = std::min(t.dy0, y); t.dy1 = std::max(t.dy1, y); }
}
// remove one cell; dir is the direction of the digger (one-way stone only gives way in its direction)
int erase(Terrain& t, int x, int y, int dir) {
  if (x < 0 || x >= t.w || y < 0 || y >= t.h) return 0;
  int i = y * t.w + x, m = t.type[i];
  if (m == EMPTY) return 0;
  if (m == STEEL) return -1;
  if ((m == ONE_L && dir > 0) || (m == ONE_R && dir < 0)) return -1;
  t.type[i] = EMPTY; t.px[i] = 0; mark(t, x, y);
  return 1;
}
void addBrick(Terrain& t, int x, int y) {
  if (x < 0 || x >= t.w || y < 0 || y >= t.h) return;
  int i = y * t.w + x;
  if (t.type[i] != EMPTY) return;
  t.type[i] = BRICK; t.px[i] = colourAt(t, x, y); mark(t, x, y);
}
// anything that blocks a tool in this area? (steel, or one-way stone the wrong way round)
bool blocked(const Terrain& t, int x0, int y0, int x1, int y1, int dir) {
  for (int y = std::max(0, y0); y <= std::min(t.h - 1, y1); y++)
    for (int x = x0; x <= x1; x++) {
      int m = get(t, x, y);
      if (m == STEEL || (m == ONE_L && dir > 0) || (m == ONE_R && dir < 0)) return true;
    }
  return false;
}
void flush(Terrain& t) {
  if (!t.dirty) return;
  // a changed cell also changes the softened ground and the blend around it
  soften(t, t.dx0 - 1, t.dy0 - 1, t.dx1 + 1, t.dy1 + 1);
  int x0 = std::max(0, t.dx0 - 2), y0 = std::max(0, t.dy0 - 2), x1 = std::min(t.w - 1, t.dx1 + 2), y1 = std::min(t.h - 1, t.dy1 + 2);
  paint(t, x0, y0, x1, y1);
  t.img.dropScaled();
  t.dirty = false;
}
}  // namespace T
}  // namespace ML
