// MOLE MAYHEM (native): the island (js/terrain.js) – generated from noise, textured by code, carved by every blast.
#include <cstring>
#include <thread>
#include "game.h"
#include "prof.h"

namespace MM {
namespace T {
static const std::map<Str, Theme> THEMES = {
  {"meadow", {"Meadow", {{106, 190, 70}, {86, 166, 56}}, {{150, 100, 60}, {126, 84, 50}, {170, 116, 70}}, {70, 46, 28}, {140, 134, 126},
              {"#6fb8ec", "#cfeaff"}, "#a7cfe8", "#86b98a", {"#2d7cc4", "#1d5a96"}, {180, 70, 50}, false}},
  {"desert", {"Desert", {{236, 196, 112}, {222, 178, 96}}, {{204, 146, 84}, {186, 128, 72}, {216, 160, 96}}, {118, 74, 40}, {170, 120, 80},
              {"#f2a65a", "#ffe6b0"}, "#f4c890", "#d8a066", {"#2a9aa8", "#1a6e7a"}, {90, 90, 110}, false}},
  {"arctic", {"Arctic", {{244, 250, 255}, {222, 236, 250}}, {{150, 180, 214}, {130, 160, 198}, {170, 198, 228}}, {70, 96, 130}, {110, 130, 160},
              {"#8ab4e8", "#eef6ff"}, "#cfe0f4", "#a9c4e2", {"#3a7ab8", "#22507e"}, {200, 60, 60}, false}},
  {"volcano", {"Volcano", {{90, 80, 84}, {70, 62, 66}}, {{60, 52, 56}, {48, 42, 46}, {74, 64, 66}}, {22, 18, 20}, {120, 60, 40},
               {"#3a1820", "#c2502a"}, "#6a2a28", "#4a2224", {"#e0581e", "#a8300c"}, {160, 160, 170}, true}},
};
const Strs THEME_IDS = {"meadow", "desert", "arctic", "volcano"};
const Theme& theme(const Str& id) { auto it = THEMES.find(id); return it == THEMES.end() ? THEMES.at("meadow") : it->second; }

// ToInt32 of a double, as JavaScript's | 0
static inline int32_t toInt32(double d) {
  if (std::fabs(d) < 9.0e18) return (int32_t)(uint32_t)(uint64_t)(int64_t)d;  // the usual case: exact and fast
  if (!std::isfinite(d)) return 0;
  d = std::trunc(d);
  double m = std::fmod(d, 4294967296.0);
  if (m < 0) m += 4294967296.0;
  return (int32_t)(uint32_t)m;
}
// value noise for the textures. The browser computes the hash in double precision: the seed times a large constant and
// the product with 1274126177 are rounded, so the same double arithmetic is done here and the island looks the same.
static double hash(double x, double y, double s) {
  // each step a separate double rounding, as in JavaScript (the build switches fused multiply-add off)
  double sum = x * 374761393.0 + y * 668265263.0 + s * 2147483647.0;
  int32_t h = toInt32(sum);
  int32_t h1 = h ^ (int32_t)((uint32_t)h >> 13);
  double p = (double)h1 * 1274126177.0;
  uint32_t u = (uint32_t)toInt32(p);
  return (double)(u ^ (u >> 16)) / 4294967296.0;
}
double vnoise(double x, double y, double sc, double s) {
  double fx = x / sc, fy = y / sc, ix = std::floor(fx), iy = std::floor(fy), tx = fx - ix, ty = fy - iy;
  double a = hash(ix, iy, s), b = hash(ix + 1, iy, s), c = hash(ix, iy + 1, s), d = hash(ix + 1, iy + 1, s);
  double sx = tx * tx * (3 - 2 * tx), sy = ty * ty * (3 - 2 * ty);
  return (a + (b - a) * sx) * (1 - sy) + (c + (d - c) * sx) * sy;
}
// rows y0..y1-1 split over the processor's cores (the island is built once per match, in a single frame)
static void parallelRows(int y0, int y1, const std::function<void(int, int)>& fn) {
  int n = (int)std::max(1u, std::min(8u, std::thread::hardware_concurrency()));
  if (n == 1) { fn(y0, y1); return; }
  std::vector<std::thread> th;
  int step = (y1 - y0 + n - 1) / n;
  for (int k = 0; k < n; k++) { int a = y0 + k * step, b = std::min(y1, a + step); if (a < b) th.emplace_back(fn, a, b); }
  for (auto& t : th) t.join();
}
static inline int cl(double v) { int i = toInt32(v); return i < 0 ? 0 : i > 255 ? 255 : i; }  // Math.max(0, Math.min(255, v | 0))
static inline uint32_t rgb(double r, double g, double b) { return 0xFF000000u | ((uint32_t)cl(b) << 16) | ((uint32_t)cl(g) << 8) | (uint32_t)cl(r); }

// drop tiny loose bits that would look odd
static void removeSpecks(Terrain& t, int min) {
  int w = t.w, h = t.h;
  auto& S = t.solid;
  std::vector<uint8_t> seen((size_t)w * h, 0);
  std::vector<int> stack((size_t)w * h);
  std::vector<int> list;
  for (int i = 0; i < w * h; i++) {
    if (!S[i] || seen[i]) continue;
    int sp = 0, n = 0;
    list.clear();
    stack[sp++] = i; seen[i] = 1;
    while (sp) {
      int j = stack[--sp]; n++; if (n <= min) list.push_back(j);
      int x = j % w, y = j / w;
      if (x > 0 && S[j - 1] && !seen[j - 1]) { seen[j - 1] = 1; stack[sp++] = j - 1; }
      if (x < w - 1 && S[j + 1] && !seen[j + 1]) { seen[j + 1] = 1; stack[sp++] = j + 1; }
      if (y > 0 && S[j - w] && !seen[j - w]) { seen[j - w] = 1; stack[sp++] = j - w; }
      if (y < h - 1 && S[j + w] && !seen[j + w]) { seen[j + w] = 1; stack[sp++] = j + w; }
    }
    if (n < min) for (int j : list) S[j] = 0;
  }
}

static uint32_t colourAt(const Terrain& t, int x, int y) {
  int w = t.w;
  const auto& S = t.solid;
  int m = S[(size_t)y * w + x];
  if (!m) return 0;
  const Theme& th = *t.theme;
  double s = t.seed;
  if (m == 2) {
    // girder: a riveted beam
    const int* g = th.girder;
    double k = (y % 8 == 0 || y % 8 == 7) ? 0.7 : (x % 10 == 5 && y % 8 == 3) ? 1.3 : 1;
    return rgb(g[0] * k, g[1] * k, g[2] * k);
  }
  // outline where the ground meets air
  auto air = [&](int xx, int yy) { return xx < 0 || xx >= w || yy < 0 || yy >= t.h || !S[(size_t)yy * w + xx]; };
  if (air(x - 1, y) || air(x + 1, y) || air(x, y - 1) || air(x, y + 1)) { const int* e = th.edge; return rgb(e[0], e[1], e[2]); }
  int depth = 0;
  while (depth < 9 && !air(x, y - depth - 1)) depth++;
  double n = hash(x, y, s), n2 = vnoise(x, y, 7, s + 3);
  if (depth < 8) {
    const int* c = th.top[n2 > 0.5 ? 1 : 0];
    double k = depth < 2 ? 1.08 : depth > 6 ? 0.82 : 1;
    return rgb(c[0] * k, c[1] * k, c[2] * k);
  }
  if (n > 0.985 || vnoise(x, y, 14, s + 21) > 0.82) { const int* st = th.stone; double k = 0.85 + n2 * 0.3; return rgb(st[0] * k, st[1] * k, st[2] * k); }
  double band = vnoise(x * 0.3, y, 9, s + 9);
  const int* c = th.body[band < 0.33 ? 0 : band < 0.66 ? 1 : 2];
  double k = 0.86 + n2 * 0.24;
  return rgb(c[0] * k, c[1] * k, c[2] * k);
}
static void markDirty(Terrain& t, int x0, int y0, int x1, int y1) {
  if (!t.dirty) { t.dirty = true; t.dx0 = x0; t.dy0 = y0; t.dx1 = x1; t.dy1 = y1; }
  else { t.dx0 = std::min(t.dx0, x0); t.dy0 = std::min(t.dy0, y0); t.dx1 = std::max(t.dx1, x1); t.dy1 = std::max(t.dy1, y1); }
}
static void repaint(Terrain& t, int x0, int y0, int x1, int y1) {
  x0 = std::max(0, x0); y0 = std::max(0, y0); x1 = std::min(t.w - 1, x1); y1 = std::min(t.h - 1, y1);
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) t.px[(size_t)y * t.w + x] = colourAt(t, x, y);
  markDirty(t, x0, y0, x1, y1);
}

/* ---------- generation ---------- */
std::unique_ptr<Terrain> generate(GenOpt opt) {
  Prof::Scope prof("generate");
  const int w = W, h = H;
  double seed = opt.seed ? opt.seed : 1;
  auto t = std::make_unique<Terrain>();
  t->w = w; t->h = h;
  t->solid.assign((size_t)w * h, 0);
  t->theme = &theme(opt.theme);
  t->themeId = THEMES.count(opt.theme) ? opt.theme : "meadow";
  t->seed = seed;
  auto& S = t->solid;
  const Str& style = opt.style;
  // a height profile: two or three islands, sometimes joined
  std::vector<double> top(w);
  int land = 0;
  for (int x = 0; x < w; x++) {
    double n = vnoise(x, 0, 480, seed) * 0.6 + vnoise(x, 3, 160, seed + 1) * 0.3 + vnoise(x, 5, 50, seed + 2) * 0.1;
    // fade out at both sides so the island ends in the sea
    double edge = std::min({1.0, x / 260.0, (w - x) / 260.0});
    edge = edge * edge * (3 - 2 * edge);
    double height = (0.18 + n * 0.82) * 470 * edge;
    if (style == "islands") { double g = vnoise(x, 9, 620, seed + 3); if (g < 0.3) height -= (0.3 - g) * 2400; }
    // rough edges everywhere
    height += (vnoise(x, 7, 26, seed + 4) - 0.5) * 46 + (vnoise(x, 8, 9, seed + 5) - 0.5) * 12;
    top[x] = SEA - 30 - height;
    if (top[x] < SEA - 40) land++;
  }
  // too much sea: try the next seed
  if (land < w * 0.62 && opt.tries < 12) { GenOpt o = opt; o.seed = seed + 101; o.tries++; return generate(o); }
  for (int x = 0; x < w; x++) {
    int y0 = (int)std::max(60.0, std::round(top[x]));
    for (int y = y0; y < h; y++) S[(size_t)y * w + x] = 1;
  }
  // caves and holes
  parallelRows(80, h, [&](int ya, int yb) {
    for (int y = ya; y < yb; y++) for (int x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x;
      if (!S[i]) continue;
      double depth = y - top[x];
      if (depth < 26) continue;
      double n = vnoise(x, y, 70, seed + 7) * 0.7 + vnoise(x, y, 23, seed + 8) * 0.3;
      if (n > 0.66 - std::min(0.06, depth / 4000)) S[i] = 0;
    }
  });
  // a few floating rocks
  U::Rng rnd((uint32_t)toInt32(seed * 13 + 5));
  int floats = style == "floating" ? 10 : 3;
  for (int k = 0; k < floats; k++) {
    double cx = 200 + rnd() * (w - 400), cy = 160 + rnd() * 360, rx = 40 + rnd() * 90, ry = 14 + rnd() * 26;
    for (int y = (int)std::floor(cy - ry); y <= cy + ry; y++) for (int x = (int)std::floor(cx - rx); x <= cx + rx; x++) {
      double d = std::pow((x - cx) / rx, 2) + std::pow((y - cy) / ry, 2) + (vnoise(x, y, 18, seed + 11) - 0.5) * 0.6;
      if (d < 1 && x >= 0 && x < w && y >= 0 && y < h) S[(size_t)y * w + x] = 1;
    }
  }
  removeSpecks(*t, 400);
  t->px.assign((size_t)w * h, 0);
  Terrain& tr = *t;
  parallelRows(0, h, [&](int ya, int yb) { for (int y = ya; y < yb; y++) for (int x = 0; x < w; x++) tr.px[(size_t)y * w + x] = colourAt(tr, x, y); });
  t->img.img.create(w, h, BL_FORMAT_PRGB32);
  t->img.w = (float)w; t->img.h = (float)h;
  markDirty(*t, 0, 0, w - 1, h - 1);
  flush(*t);
  return t;
}

/* ---------- queries and changes ---------- */
static inline int ti(double v) {  // x | 0
  if (!(v > -2e9 && v < 2e9)) return v != v ? 0 : v > 0 ? 2000000000 : -2000000000;
  return (int)v;
}
bool solid(const Terrain& t, double xd, double yd) {
  int x = ti(xd), y = ti(yd);
  if (x < 0 || x >= t.w || y < 0) return false;
  if (y >= t.h) return true;
  return t.solid[(size_t)y * t.w + x] != 0;
}
int carve(Terrain& t, double cx, double cy, double r) {
  int x0 = (int)std::floor(cx - r), x1 = (int)std::ceil(cx + r), y0 = (int)std::floor(cy - r), y1 = (int)std::ceil(cy + r);
  int n = 0;
  for (int y = std::max(0, y0); y <= std::min(t.h - 1, y1); y++) for (int x = std::max(0, x0); x <= std::min(t.w - 1, x1); x++) {
    size_t i = (size_t)y * t.w + x;
    if ((x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r && t.solid[i]) { t.solid[i] = 0; n++; }
  }
  if (n) {
    repaint(t, x0 - 2, y0 - 2, x1 + 2, y1 + 2);
    // scorched rim
    double rr = r + 4;
    for (int y = std::max(0, (int)std::floor(cy - rr)); y <= std::min((double)t.h - 1, cy + rr); y++)
      for (int x = std::max(0, (int)std::floor(cx - rr)); x <= std::min((double)t.w - 1, cx + rr); x++) {
        double d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy);
        size_t i = (size_t)y * t.w + x;
        if (d2 > r * r && d2 <= rr * rr && t.solid[i]) {
          uint32_t p = t.px[i];
          t.px[i] = rgb((p & 255) * 0.55, ((p >> 8) & 255) * 0.5, ((p >> 16) & 255) * 0.45);
        }
      }
    markDirty(t, std::max(0, (int)std::floor(cx - rr)), std::max(0, (int)std::floor(cy - rr)), std::min(t.w - 1, (int)std::ceil(cx + rr)), std::min(t.h - 1, (int)std::ceil(cy + rr)));
  }
  return n;
}
// a beam from (x0,y0) to (x1,y1)
void girder(Terrain& t, double x0, double y0, double x1, double y1, double thick) {
  double len = std::hypot(x1 - x0, y1 - y0), ux = (x1 - x0) / len, uy = (y1 - y0) / len, nx = -uy, ny = ux;
  int bx0 = (int)std::floor(std::min(x0, x1) - thick), bx1 = (int)std::ceil(std::max(x0, x1) + thick), by0 = (int)std::floor(std::min(y0, y1) - thick), by1 = (int)std::ceil(std::max(y0, y1) + thick);
  for (int y = std::max(0, by0); y <= std::min(t.h - 1, by1); y++) for (int x = std::max(0, bx0); x <= std::min(t.w - 1, bx1); x++) {
    double px = x - x0, py = y - y0, a = px * ux + py * uy, b = px * nx + py * ny;
    if (a >= 0 && a <= len && std::fabs(b) <= thick / 2) t.solid[(size_t)y * t.w + x] = 2;
  }
  repaint(t, bx0 - 1, by0 - 1, bx1 + 1, by1 + 1);
}
bool free(const Terrain& t, double x, double y, double r) {
  for (int a = 0; a < 12; a++) { double ang = (a / 12.0) * U::TAU; if (solid(t, x + std::cos(ang) * r, y + std::sin(ang) * r)) return false; }
  return !solid(t, x, y);
}
// surface normal (pointing out of the ground) near a point
Vec normal(const Terrain& t, double x, double y) {
  double nx = 0, ny = 0;
  for (int dy = -4; dy <= 4; dy++) for (int dx = -4; dx <= 4; dx++) if (solid(t, x + dx, y + dy)) { nx -= dx; ny -= dy; }
  double l = std::hypot(nx, ny);
  return l ? Vec{nx / l, ny / l} : Vec{0, -1};
}
// the changed part of the colours into the picture
void flush(Terrain& t) {
  if (!t.dirty) return;
  BLImageData d;
  t.img.img.make_mutable(&d);
  for (int y = t.dy0; y <= t.dy1; y++) {
    uint32_t* row = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)y * d.stride);
    const uint32_t* src = &t.px[(size_t)y * t.w];
    for (int x = t.dx0; x <= t.dx1; x++) {
      uint32_t p = src[x];
      // 0xAABBGGRR -> 0xAARRGGBB (alpha is 0 or 255, so premultiplying changes nothing)
      row[x] = (p & 0xFF00FF00u) | ((p & 0xFF) << 16) | ((p >> 16) & 0xFF);
    }
  }
  t.dirty = false;
}
}  // namespace T
}  // namespace MM
