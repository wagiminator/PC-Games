// ALIEN ARMADA (native): a retro alien-invasion shooter – five worlds with animated backdrops, three waves and a
// mothership each, pixel-art aliens generated from seeds, destructible bunkers, UFOs and power-ups.
// (counterpart of js/game.js; the shared screens are in screens.cpp)
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace AA {
bool cheat = false;
std::unique_ptr<Run> run;

static const float PIX = 4, GROUND = 676, PY = 640;
static const float TAU = U::TAU, PI = U::PI;

/* ---------- worlds ---------- */
struct World { const char* name; const char* song; int seeds[3]; const char* cols[3]; const char* shot; int boss; const char* bossCol; };
static const World WORLDS[5] = {
  {"EARTH ORBIT", "orbit", {11, 27, 43}, {"#60ffd0", "#40c0ff", "#ff60c0"}, "zig", 101, "#40c0ff"},
  {"MOON BASE", "moon", {52, 66, 81}, {"#ffe060", "#ffa040", "#ff6040"}, "plunger", 202, "#ffb040"},
  {"NEON CITY", "neon", {93, 108, 124}, {"#ff40ff", "#40ffff", "#ffff40"}, "zig", 303, "#ff40c0"},
  {"ASTEROID BELT", "asteroids", {137, 151, 166}, {"#c0c0ff", "#80ff80", "#ff8080"}, "roll", 404, "#a0ff60"},
  {"ALIEN HIVE", "hive", {178, 193, 207}, {"#ff4060", "#c060ff", "#60ff60"}, "plunger", 505, "#ff4080"},
};
static const int WAVES_PER_WORLD = 3;

static std::string sfmt(const char* f, double a) { char b[64]; std::snprintf(b, sizeof b, f, a); return b; }
static std::string rgbaS(int r, int g, int b, double a) { char s[64]; std::snprintf(s, sizeof s, "rgba(%d,%d,%d,%g)", r, g, b, a); return s; }
static std::string lower(std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; }
static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }
static std::string pad6(long long n) { std::string s = std::to_string(n); while (s.size() < 6) s = "0" + s; return s; }
static A::SayOpt so(float pitch, bool force = false, float gap = 0.9f) { A::SayOpt o; o.pitch = pitch; o.force = force; o.gap = gap; return o; }
// Math.random() in drawing code (screen shake, flames): its own generator, so that test runs repeat
static std::mt19937 drawEngine(777);
static double drawRandom() { return std::uniform_real_distribution<double>(0, 1)(drawEngine); }

/* ---------- pixel sprites ---------- */
using Rows = std::vector<std::string>;
struct Pal { std::map<char, std::string> c; const std::string& of(char ch) const { auto it = c.find(ch); return it != c.end() ? it->second : c.at('a'); } bool has(char ch) const { return c.count(ch) > 0; } };
static Img bake(const Rows& rows, const Pal& pal, float scale = PIX, const char* outline = "#000000") {
  int h = (int)rows.size(), w = (int)rows[0].size();
  Img im;
  int s = (int)scale;
  im.img.create((w + 2) * s, (h + 2) * s, BL_FORMAT_PRGB32);
  im.w = (float)((w + 2) * s); im.h = (float)((h + 2) * s); im.pix = true;
  BLContext g(im.img);
  g.clear_all();
  auto filled = [&](int x, int y) { return y >= 0 && y < h && x >= 0 && x < w && rows[y][x] != '.'; };
  // a 1-pixel dark outline
  if (outline) {
    g.set_fill_style(css(outline));
    for (int y = -1; y <= h; y++)
      for (int x = -1; x <= w; x++)
        if (!filled(x, y) && (filled(x - 1, y) || filled(x + 1, y) || filled(x, y - 1) || filled(x, y + 1))) g.fill_rect(BLRectI((x + 1) * s, (y + 1) * s, s, s));
  }
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      char ch = rows[y][x];
      if (ch == '.') continue;
      const std::string* col = &pal.of(ch);
      if (ch == 'a') { if (!filled(x, y - 1)) { if (pal.has('b')) col = &pal.of('b'); } else if (!filled(x, y + 1)) { if (pal.has('d')) col = &pal.of('d'); } }
      g.set_fill_style(css(*col));
      g.fill_rect(BLRectI((x + 1) * s, (y + 1) * s, s, s));
    }
  g.end();
  return im;
}
static std::string shadeHex(const char* hex, double k) {
  long n = std::strtol(hex + 1, nullptr, 16);
  auto f = [&](long v) { return (int)std::max(0.0, std::min(255.0, std::round(v * k))); };
  char b[40]; std::snprintf(b, sizeof b, "rgb(%d,%d,%d)", f((n >> 16) & 255), f((n >> 8) & 255), f(n & 255));
  return b;
}
// symmetric aliens grown from a seed; frame 2 moves the legs
static std::pair<Rows, Rows> genAlien(int seed, int w = 11, int h = 8) {
  U::Rng r((uint32_t)(seed * 7919 + 13));
  int half = (w + 1) / 2;
  std::vector<std::vector<bool>> grid;
  static const double prob[8] = {0.3, 0.5, 0.75, 0.85, 0.8, 0.6, 0.45, 0.4};
  for (int y = 0; y < h; y++) { grid.emplace_back(); for (int x = 0; x < half; x++) grid[y].push_back(r() < prob[y % 8] * (x == 0 ? 0.55 : 1)); }
  for (int y = 1; y < h - 2; y++) grid[y][half - 1] = true;
  for (int y = 2; y < 5; y++) grid[y][half - 2] = true;
  // remove lonely pixels
  static const int N4[4][2] = {{0, 1}, {0, -1}, {1, 0}, {-1, 0}};
  for (int k = 0; k < 2; k++)
    for (int y = 0; y < h; y++)
      for (int x = 0; x < half; x++) {
        if (!grid[y][x]) continue;
        int n = 0;
        for (auto& d : N4) { int xx = x + d[0], yy = y + d[1]; if (yy >= 0 && yy < h && xx >= 0 && (xx < half ? grid[yy][xx] : grid[yy][2 * half - 2 - xx])) n++; }
        if (!n) grid[y][x] = false;
      }
  int eyeY = 2 + (int)std::floor(r() * 2), eyeX = half - 3;
  auto toRows = [&](const std::vector<std::vector<bool>>& gr) {
    Rows out;
    for (int y = 0; y < h; y++) {
      std::vector<bool> full = gr[y];
      int m = w % 2 ? half - 1 : half;
      for (int x = m - 1; x >= 0; x--) full.push_back(gr[y][x]);
      std::string s;
      for (int x = 0; x < (int)full.size(); x++) s += (y == eyeY && (x == eyeX || x == w - 1 - eyeX)) ? 'c' : full[x] ? 'a' : '.';
      out.push_back(s);
    }
    return out;
  };
  Rows f1 = toRows(grid);
  auto g2 = grid;
  for (int y = h - 2; y < h; y++) {
    std::vector<bool> row = g2[y], nr(half);
    for (int x = 0; x < half; x++) nr[x] = row[(x + 1) % half] || (x == 0 && row[half - 1]);
    g2[y] = nr;
  }
  for (int x = 0; x < half; x++) g2[h - 1][x] = !grid[h - 1][x] && (x == 1 || x == half - 3);
  return {f1, toRows(g2)};
}
static std::map<std::string, std::vector<Img>> spriteCache;
static const std::vector<Img>& alienSprites(int seed, const char* col) {
  std::string key = std::to_string(seed) + col;
  auto it = spriteCache.find(key);
  if (it != spriteCache.end()) return it->second;
  Pal pal{{{'a', col}, {'b', shadeHex(col, 1.35)}, {'d', shadeHex(col, 0.6)}, {'c', "#ffffff"}}};
  auto [f1, f2] = genAlien(seed);
  return spriteCache[key] = {bake(f1, pal), bake(f2, pal)};
}
// the boss sprite, and a copy three times as bright for the hit flash (ctx.filter = "brightness(3)")
static const std::vector<Img>& genBoss(int seed, const char* col) {
  std::string key = "boss" + std::to_string(seed);
  auto it = spriteCache.find(key);
  if (it != spriteCache.end()) return it->second;
  U::Rng r((uint32_t)seed);
  const int w = 33, h = 15, half = 17;
  (void)w;
  std::vector<std::vector<bool>> grid;
  for (int y = 0; y < h; y++) {
    grid.emplace_back();
    for (int x = 0; x < half; x++) {
      double cy = std::abs(y - 7) / 7.0, cx = (half - 1 - x) / (double)half;
      double p = (1 - cy * cy) * 0.95 - cx * cx * 0.6 + (r() - 0.5) * 0.5;
      grid[y].push_back(p > 0.25);
    }
  }
  Rows rows;
  for (int y = 0; y < h; y++) {
    std::vector<bool> full = grid[y];
    for (int x = half - 2; x >= 0; x--) full.push_back(grid[y][x]);
    std::string s;
    for (int x = 0; x < (int)full.size(); x++) {
      char c = !full[x] ? '.' : (y == 6 && (x == 10 || x == 22)) ? 'c' : (y >= 5 && y <= 8 && std::abs(x - 16) <= 2) ? 'e' : (y == 11 && x % 4 == 0) ? 'l' : 'a';
      s += c;
    }
    rows.push_back(s);
  }
  Pal pal{{{'a', col}, {'b', shadeHex(col, 1.4)}, {'d', shadeHex(col, 0.55)}, {'c', "#ffffff"}, {'e', "#ff3040"}, {'l', "#ffff80"}}};
  Img base = bake(rows, pal, 6), bright = base;
  bright.img = BLImage();
  bright.img.create(base.pw(), base.ph(), BL_FORMAT_PRGB32);
  BLImageData s, d;
  base.img.get_data(&s);
  bright.img.make_mutable(&d);
  for (int y = 0; y < base.ph(); y++) {
    const uint32_t* a = (const uint32_t*)((const uint8_t*)s.pixel_data + y * s.stride);
    uint32_t* b = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride);
    for (int x = 0; x < base.pw(); x++) {
      uint32_t p = a[x], al = p >> 24;
      auto c3 = [&](int sh) { return std::min<uint32_t>(al, ((p >> sh) & 255) * 3) << sh; };
      b[x] = (al << 24) | c3(16) | c3(8) | c3(0);
    }
  }
  return spriteCache[key] = {base, bright};
}
static const Rows PLAYER_ROWS = {
  "......c......",
  ".....aaa.....",
  ".....aaa.....",
  "..aaaaaaaaa..",
  ".aaaaaaaaaaa.",
  "aaaaaebeaaaaa",
  "aaaaaaaaaaaaa",
  "ddddddddddddd",
};
static const Rows UFO_ROWS = {
  ".....bbbbbb.....",
  "...aaaaaaaaaa...",
  "..aaaaaaaaaaaa..",
  ".aacaacaacaacaa.",
  "aaaaaaaaaaaaaaaa",
  "..aaa..aa..aaa..",
  "...a........a...",
};
static Img playerSpr, ufoSpr, splatSpr;
static void initSprites() {
  playerSpr = bake(PLAYER_ROWS, Pal{{{'a', "#40ff80"}, {'b', "#a0ffc0"}, {'d', "#20a050"}, {'c', "#ffffff"}, {'e', "#ffff60"}}});
  ufoSpr = bake(UFO_ROWS, Pal{{{'a', "#ff3060"}, {'b', "#ffd0e0"}, {'d', "#a01030"}, {'c', "#ffff80"}}});
  splatSpr = bake({"..a...a..a..", "a..a.a..a...", "...aaaaa..a.", ".aaaaaaaaa..", "a..aaaaa..a.", ".a.a.a.a.a..", "a...a...a..a"}, Pal{{{'a', "#ffffff"}, {'b', "#ffffff"}, {'d', "#ffd060"}}}, PIX, nullptr);
}

/* ---------- clipping to a circle: the canvas clips to any path, Blend2D only to rectangles, so shapes are cut as
   polygons against a polygon of the circle ---------- */
using Poly = std::vector<BLPoint>;
static Poly circlePoly(double x, double y, double r) {
  int n = std::max(48, (int)std::ceil(r * 0.9));
  Poly p;
  for (int i = 0; i < n; i++) { double a = i * 2 * M_PI / n; p.push_back({x + std::cos(a) * r, y + std::sin(a) * r}); }
  return p;
}
static Poly ellipsePoly(double x, double y, double rx, double ry) {
  int n = std::max(24, (int)std::ceil(std::max(rx, ry) * 0.7));
  Poly p;
  for (int i = 0; i < n; i++) { double a = i * 2 * M_PI / n; p.push_back({x + std::cos(a) * rx, y + std::sin(a) * ry}); }
  return p;
}
static Poly rectPoly(double x, double y, double w, double h) { return {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}; }
static Poly clipConvex(const Poly& subject, const Poly& clip) {
  Poly out = subject;
  for (size_t i = 0; i < clip.size() && !out.empty(); i++) {
    BLPoint a = clip[i], b = clip[(i + 1) % clip.size()];
    auto inside = [&](const BLPoint& p) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x) >= 0; };
    auto cross = [&](const BLPoint& p, const BLPoint& q) {
      double dx = q.x - p.x, dy = q.y - p.y, ex = b.x - a.x, ey = b.y - a.y, den = dx * ey - dy * ex;
      double t = den == 0 ? 0 : ((a.x - p.x) * ey - (a.y - p.y) * ex) / den;
      return BLPoint(p.x + dx * t, p.y + dy * t);
    };
    Poly in = out;
    out.clear();
    for (size_t j = 0; j < in.size(); j++) {
      const BLPoint &p = in[j], &q = in[(j + 1) % in.size()];
      bool pi = inside(p), qi = inside(q);
      if (pi) out.push_back(p);
      if (pi != qi) out.push_back(cross(p, q));
    }
  }
  return out;
}
static void fillPoly(Canvas& c, const Poly& p) {
  if (p.size() < 3) return;
  c.beginPath(); c.moveTo(p[0].x, p[0].y);
  for (size_t i = 1; i < p.size(); i++) c.lineTo(p[i].x, p[i].y);
  c.closePath(); c.fill();
}

/* ---------- animated backgrounds ---------- */
struct Star { double x, y, z, c; };
static std::vector<Star> stars;
static void initStars() { for (int i = 0; i < 220; i++) stars.push_back({U::hash(i) * W, U::hash(i, 2) * H, 0.2 + U::hash(i, 3) * 0.8, U::hash(i, 4)}); }
static void starfield(Canvas& ctx, double t, double speed = 20) {
  for (auto& s : stars) {
    double y = std::fmod(s.y + t * speed * s.z, (double)H);
    ctx.fillStyle(s.c < 0.15 ? "#ffd0a0" : s.c < 0.3 ? "#a0c0ff" : "#ffffff");
    ctx.globalAlpha(0.4 + s.z * 0.6 * (0.7 + 0.3 * std::sin(t * 3 + s.x)));
    double sz = s.z > 0.8 ? 3 : 2;
    ctx.fillRect(std::floor(s.x), std::floor(y), sz, sz);
  }
  ctx.globalAlpha(1);
}
// an ellipse cut to the planet: skipped when it lies off the screen, not cut when it lies inside the planet
static void blob(Canvas& ctx, double bx, double by, double rx, double ry, const Poly& clip, double x, double y, double r) {
  if (bx + rx < 0 || bx - rx > W || by + ry < 0 || by - ry > H) return;
  Poly e = ellipsePoly(bx, by, rx, ry);
  bool inside = true;
  for (double cx : {bx - rx, bx + rx}) for (double cy : {by - ry, by + ry}) inside &= std::hypot(cx - x, cy - y) < r - 1;
  fillPoly(ctx, inside ? e : clipConvex(e, clip));
}
static void planet(Canvas& ctx, double x, double y, double r, double t, const char* c0, const char* c1, const char* c2) {
  Poly clip = circlePoly(x, y, r);
  ctx.fillStyle(c0); fillPoly(ctx, clip);
  ctx.fillStyle(c1);
  for (int i = 0; i < 14; i++) {
    double bx = x - r + (std::fmod(U::hash(i) * 3 * r + t * 14, 3 * r) - r * 0.5), by = y - r + U::hash(i, 2) * 2 * r, s = r * (0.15 + U::hash(i, 3) * 0.3);
    blob(ctx, bx, by, s * 1.6, s, clip, x, y, r);
  }
  ctx.fillStyle("rgba(255,255,255,0.55)");
  for (int i = 0; i < 10; i++) {
    double bx = x - r + (std::fmod(U::hash(i, 7) * 3 * r + t * 22, 3 * r) - r * 0.5), by = y - r + U::hash(i, 8) * 2 * r;
    blob(ctx, bx, by, r * 0.3, r * 0.05, clip, x, y, r);
  }
  ctx.fillStyle(radial(x - r * 0.4, y - r * 0.4, r * 0.2, x, y, r * 1.1).stop(0, "rgba(0,0,0,0)").stop(1, "rgba(0,0,20,0.85)"));
  fillPoly(ctx, clip);
  ctx.fillStyle(radial(x, y, r * 0.95, x, y, r * 1.15).stop(0, c2).stop(1, "rgba(0,0,0,0)"));
  ctx.beginPath(); ctx.arc(x, y, r * 1.15, 0, TAU); ctx.fill();
}
static double posMod(double a, double m) { return std::fmod(std::fmod(a, m) + m, m); }
static void drawBackground(Canvas& ctx, int wi, double t) {
  switch (wi) {
    case 0: {
      ctx.fillStyle("#02040e"); ctx.fillRect(0, 0, W, H);
      starfield(ctx, t, 18);
      planet(ctx, W - 220, H + 160, 420, t, "#1a4ac0", "#2a9a4a", "rgba(100,180,255,0.6)");
      // a satellite drifting past
      double sx = std::fmod(t * 30, W + 300.0) - 150, sy = 140 + std::sin(t * 0.3) * 30;
      ctx.fillStyle("#a0a0b0"); ctx.fillRect(sx - 8, sy - 6, 16, 12); ctx.fillStyle("#3060c0"); ctx.fillRect(sx - 40, sy - 4, 28, 8); ctx.fillRect(sx + 12, sy - 4, 28, 8);
      ctx.fillStyle(std::sin(t * 6) > 0 ? "#ff3030" : "#400000"); ctx.fillRect(sx - 2, sy - 10, 4, 4);
      break;
    }
    case 1: {
      ctx.fillStyle("#030308"); ctx.fillRect(0, 0, W, H);
      starfield(ctx, t, 6);
      planet(ctx, 220, 150, 70, t, "#1a4ac0", "#2a9a4a", "rgba(100,180,255,0.6)");
      // lunar surface with craters scrolling
      ctx.fillStyle("#5a5a64"); ctx.beginPath(); ctx.moveTo(0, H);
      for (int x = 0; x <= W; x += 20) ctx.lineTo(x, 600 + std::sin((x + t * 20) * 0.01) * 14 + std::sin((x + t * 20) * 0.037) * 6);
      ctx.lineTo(W, H); ctx.fill();
      ctx.fillStyle("#3a3a44");
      for (int i = 0; i < 9; i++) { double x = posMod(i * 190 - t * 20, W + 200.0) - 100; ctx.beginPath(); ctx.ellipse(x, 650 + (i % 3) * 18, 40 + (i % 4) * 14, 9 + (i % 3) * 3, 0, 0, TAU); ctx.fill(); }
      for (int i = 0; i < 3; i++) {
        double x = posMod(i * 460 + 200 - t * 20, W + 400.0) - 200;
        ctx.fillStyle("#c0c8d8"); ctx.beginPath(); ctx.arc(x, 605, 34, PI, 0); ctx.fill();
        ctx.fillStyle("#808898"); ctx.fillRect(x - 50, 603, 100, 6);
        for (int k = 0; k < 4; k++) { ctx.fillStyle(std::sin(t * 3 + k + i) > 0 ? "#ffe060" : "#605020"); ctx.fillRect(x - 24 + k * 14, 588, 6, 6); }
      }
      break;
    }
    case 2: {
      ctx.fillStyle(linear(0, 0, 0, 430).stop(0, "#14002a").stop(0.6, "#5a0a6a").stop(1, "#ff3a8a"));
      ctx.fillRect(0, 0, W, 430);
      starfield(ctx, t, 4);
      // striped synth sun
      Poly sun = circlePoly(W / 2, 380, 170);
      ctx.fillStyle(linear(0, 210, 0, 550).stop(0, "#ffe040").stop(1, "#ff2a8a")); fillPoly(ctx, sun);
      ctx.fillStyle("#5a0a6a");
      for (int i = 0; i < 8; i++) { double y = 300 + i * 18 + std::fmod(t * 20, 18.0); fillPoly(ctx, clipConvex(rectPoly(W / 2 - 170, y, 340, 3 + i * 1.2), sun)); }
      // skyline
      ctx.fillStyle("#1a0428");
      for (int i = 0; i < 22; i++) {
        double bw = 40 + (i * 37) % 50, bh = 60 + (i * 53) % 140, x = i * 62 - 20;
        ctx.fillRect(x, 430 - bh, bw, bh);
        ctx.fillStyle("rgba(255,80,220,0.8)");
        for (int k = 0; k < 6; k++) if (U::hash(i * 7 + k, (int)std::floor(t * 0.5)) > 0.6) ctx.fillRect(x + 6 + (k % 3) * 12, 430 - bh + 10 + (k / 3) * 16, 6, 6);
        ctx.fillStyle("#1a0428");
      }
      // perspective grid
      ctx.fillStyle("#0a0016"); ctx.fillRect(0, 430, W, H - 430);
      ctx.strokeStyle("#ff40c0"); ctx.lineWidth(2); ctx.globalAlpha(0.8);
      for (int i = -12; i <= 12; i++) { ctx.beginPath(); ctx.moveTo(W / 2 + i * 30, 430); ctx.lineTo(W / 2 + i * 260, H); ctx.stroke(); }
      for (int k = 0; k < 12; k++) { double z = (k + std::fmod(t * 1.5, 1.0)) / 12, y = 430 + (H - 430) * z * z; ctx.beginPath(); ctx.moveTo(0, y); ctx.lineTo(W, y); ctx.stroke(); }
      ctx.globalAlpha(1);
      break;
    }
    case 3: {
      ctx.fillStyle("#040208"); ctx.fillRect(0, 0, W, H);
      ctx.fillStyle(radial(W * 0.3, H * 0.4, 20, W * 0.3, H * 0.4, 600).stop(0, "rgba(120,40,160,0.45)").stop(0.5, "rgba(40,80,160,0.2)").stop(1, "rgba(0,0,0,0)"));
      ctx.fillRect(0, 0, W, H);
      starfield(ctx, t, 30);
      for (int i = 0; i < 14; i++) {
        double z = 0.3 + U::hash(i, 5) * 0.7, x = posMod(U::hash(i) * (W + 300) - t * 25 * z, W + 300.0) - 150, y = U::hash(i, 2) * H, r = 14 + z * 40;
        ctx.save(); ctx.translate(x, y); ctx.rotate(t * (U::hash(i, 3) - 0.5));
        ctx.fillStyle(rgbaS((int)std::floor(70 + z * 60), (int)std::floor(60 + z * 50), (int)std::floor(55 + z * 40), 1));
        ctx.beginPath();
        for (int k = 0; k < 9; k++) { double a = (k / 9.0) * TAU, rr = r * (0.75 + U::hash(i * 9 + k, 6) * 0.35); ctx.lineTo(std::cos(a) * rr, std::sin(a) * rr); }
        ctx.closePath(); ctx.fill();
        ctx.fillStyle("rgba(0,0,0,0.3)"); ctx.beginPath(); ctx.arc(r * 0.2, r * 0.1, r * 0.25, 0, TAU); ctx.fill();
        ctx.restore();
      }
      break;
    }
    case 4: {
      ctx.fillStyle(radial(W / 2, H / 2, 40, W / 2, H / 2, 800).stop(0, "#5a0a3a").stop(1, "#0a0008")); ctx.fillRect(0, 0, W, H);
      // wormhole spiral
      ctx.save(); ctx.translate(W / 2, H / 2 - 40);
      for (int k = 0; k < 6; k++) {
        ctx.strokeStyle(rgbaS(255, 60 + k * 20, 180 - k * 20, 0.25 - k * 0.03)); ctx.lineWidth(6); ctx.beginPath();
        for (double a = 0; a < TAU * 3.0; a += 0.1) { double r = 10 + a * 22 + k * 8, ang = a + t * (0.6 + k * 0.1); ctx.lineTo(std::cos(ang) * r, std::sin(ang) * r * 0.6); }
        ctx.stroke();
      }
      ctx.restore();
      // pulsing veins
      for (int k = 0; k < 7; k++) {
        ctx.strokeStyle(rgbaS(255, 40, 120, 0.25 + 0.2 * std::sin(t * 3 + k))); ctx.lineWidth(4 + std::sin(t * 2 + k) * 2); ctx.beginPath();
        for (int x = 0; x <= W; x += 20) ctx.lineTo(x, (k / 7.0) * H + std::sin(x * 0.01 + t + k) * 40);
        ctx.stroke();
      }
      // spores
      for (int i = 0; i < 40; i++) {
        double x = std::fmod(U::hash(i) * W + std::sin(t + i) * 30, (double)W), y = H - std::fmod(U::hash(i, 2) * H + t * (20 + U::hash(i, 3) * 30), (double)H);
        ctx.fillStyle(rgbaS(160, 255, 120, 0.4 + 0.4 * std::sin(t * 4 + i))); ctx.fillRect(x, y, 4, 4);
      }
      break;
    }
  }
  // retro scanlines
  ctx.fillStyle("rgba(0,0,0,0.18)");
  for (int y = 0; y < H; y += 4) ctx.fillRect(0, y, W, 2);
}

/* ---------- logo and the attract mode behind the title ---------- */
void logo(Canvas& ctx, float t, float y) {
  ctx.save(); ctx.font(400, 64, Family::Comic); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  const std::pair<int, const char*> ghosts[2] = {{6, "#ff00c0"}, {-6, "#00e0ff"}};
  for (auto& [dx, col] : ghosts) { ctx.globalAlpha(0.6); ctx.fillStyle(col); ctx.fillText("ALIEN ARMADA", W / 2 + dx * std::sin(t * 3), y); }
  ctx.globalAlpha(1); ctx.fillStyle("#40ff80"); ctx.fillText("ALIEN ARMADA", W / 2, y);
  ctx.fillStyle("rgba(0,0,0,0.35)");
  for (int k = 0; k < 64; k += 4) ctx.fillRect(W / 2 - 440, y - 32 + k, 880, 2);
  ctx.restore();
  UI::txt(ctx, "DEFEND THE GALAXY!", W / 2, y + 66, 20, "#ffffff");
}
static void attract(Canvas& ctx, double t) {
  const World& wd = WORLDS[(int)std::floor(t / 12) % 5];
  ctx.smoothing(false);
  for (int i = 0; i < 11; i++) {
    int type = i % 3;
    const Img& sp = alienSprites(wd.seeds[type], wd.cols[type])[(int)std::floor(t * 2) % 2];
    ctx.drawImage(sp, std::round(170 + i * 86 + std::sin(t * 0.7) * 60 - sp.w / 2), 310);
  }
  ctx.drawImage(ufoSpr, std::round(std::fmod(t * 160, W + 300.0) - 150), 90);
}
void back(Canvas& ctx, float t, const std::string& kind) {
  drawBackground(ctx, kind == "menu" ? 2 : (int)std::floor(t / 12) % 5, t);
  if (kind == "menu") { ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.fillRect(0, 0, W, H); }
  else attract(ctx, t);
}

/* ---------- game state ---------- */
struct Player { float x = W / 2, cool = 0, dead = 0, inv = 0; int shield = 0; bool laserOn = false; float laserTop = 0; std::vector<std::pair<std::string, float>> pow; };
static float* powGet(Player& p, const std::string& k) { for (auto& [n, v] : p.pow) if (n == k) return &v; return nullptr; }
struct Alien { int r, c, type; bool alive; double pts; };
struct Form { float x = 0, y = 0, dir = 1; };
struct Shot { float x, y, vy, vx = 0; bool side = false, gone = false; std::string kind; float t = 0; };
struct Part { float x, y, vx, vy, t, life; std::string col; float s; bool splat = false; };
struct Pop { float x, y; std::string text; float t; std::string col; bool big = false; float size = 0; };
struct Ufo { float x, y, vx, snd; };
struct Cap { float x, y; std::string kind; float t = 0; bool gone = false; };
struct Bunker { float x, y; std::vector<std::vector<int>> cells; float cw; bool dirty = true; Img canvas; };
struct Boss { float x, y, vx, hp, maxHp; const std::vector<Img>* spr; float t, fireT, hitT, dead; int pattern; };

static Player P;
static std::vector<Alien> aliens;
static std::unique_ptr<Form> form;
static std::vector<Shot> pShots, aShots;
static std::vector<Bunker> bunkers;
static std::vector<Part> parts;
static std::vector<Pop> pops;
static std::unique_ptr<Ufo> ufo;
static std::unique_ptr<Boss> boss;
static std::vector<Cap> caps;
static float waveT = 0, stepT = 0;
static int stepN = 0;
struct PlayState;
static PlayState* play = nullptr;
static void startWave();
static void buildBunkers();

void newGame() {
  run = std::make_unique<Run>();
  run->cheated = cheat;
  P = Player();
  startWave();
}
static void startWave() {
  const World& wd = WORLDS[run->world];
  aliens.clear(); pShots.clear(); aShots.clear(); parts.clear(); pops.clear(); caps.clear(); ufo.reset(); boss.reset();
  waveT = 0; stepT = 0; stepN = 0;
  if (run->wave >= WAVES_PER_WORLD) {
    auto& spr = genBoss(wd.boss, wd.bossCol);
    float hp = 45 + run->world * 15;
    boss.reset(new Boss{W / 2, 170, 140, hp, hp, &spr, 0, 1.5f, 0, 0, 0});
  } else {
    float startY = 140 + std::min(4, run->wave + run->world) * 18;
    form.reset(new Form{0, startY, 1});
    for (int r = 0; r < 5; r++)
      for (int c = 0; c < 11; c++) {
        int type = r == 0 ? 0 : r < 3 ? 1 : 2;
        static const int PTS[3] = {30, 20, 10};
        aliens.push_back({r, c, type, true, PTS[type] * (1 + run->world * 0.5)});
      }
  }
  buildBunkers();
  P.x = W / 2; P.dead = 0; P.inv = 1.5f;
  Main::setState("waveintro");
}
static void buildBunkers() {
  bunkers.clear();
  static const char* shape[14] = {
    "......aaaaaaaaaa......", "....aaaaaaaaaaaaaa....", "..aaaaaaaaaaaaaaaaaa..", ".aaaaaaaaaaaaaaaaaaaa.",
    "aaaaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaaaaaaaa",
    "aaaaaaaaaaaaaaaaaaaaaa", "aaaaaaaaaaaaaaaaaaaaaa", "aaaaaa..........aaaaaa", "aaaaa............aaaaa",
    "aaaa..............aaaa", "aaaa..............aaaa"};
  for (int i = 0; i < 4; i++) {
    Bunker b; b.x = 190 + i * 260.f; b.y = 540; b.cw = PIX;
    for (auto r : shape) { std::vector<int> row; for (const char* p = r; *p; p++) row.push_back(*p == 'a' ? 1 : 0); b.cells.push_back(row); }
    bunkers.push_back(std::move(b));
  }
}
// the formation is a std::unique_ptr: form stays from the last formation wave during a boss wave, as in the browser
static std::pair<float, float> alienPos(const Alien& a) { return {form->x + 170 + a.c * 86, form->y + a.r * 62}; }
static void addScore(double n, float x = NAN, float y = 0) {
  if (cheat) { run->cheated = true; return; }
  run->score += (long long)std::round(n);
  if (!std::isnan(x)) pops.push_back({x, y, std::to_string((long long)std::round(n)), 0, "#ffffff"});
  if (run->score >= run->nextLife) {
    run->nextLife += 20000; run->lives++; A::sfx("extra"); A::say("Extra life.", so(0.6f));
    pops.push_back({P.x, PY - 50, "1UP", 0, "#40ff80"});
  }
}
static void burst(float x, float y, const char* col, int n, float sp = 260, float size = 4) {
  for (int i = 0; i < n; i++) {
    float a = U::random() * TAU, v = U::rand(40, sp);
    parts.push_back({x, y, std::cos(a) * v, std::sin(a) * v, 0, U::rand(0.4f, 1.0f), col, size});
  }
}

/* ---------- update ---------- */
static void killAlien(Alien& a, float x, float y);
static void laserHit();
static void hitUfo();
static void power(const std::string& kind);
static void hitPlayer();
static void invasion();
static void waveClear();
static void nextWave();
static void gameOver();
static bool hitBunkers(float x, float y, float rad);
static void eraseBunker(Bunker& b, float x, float y, float rad);
static void updateBoss(float dt);
static void damageBoss(float n, float x, float y);

struct PlayState : State {
  double t = 0;
  bool paused = false, over = false, invaded = false, frozen = false;
  float clearT = 0;
  UI::Menu pauseMenu;
  PlayState() {
    auto fixed = [](const char* s) { return std::function<std::string()>([s] { return std::string(s); }); };
    pauseMenu.items = {
      {fixed("RESUME"), [this] { paused = false; Main::setCursor(false); }, nullptr, nullptr},
      {fixed("HOW TO PLAY"), [] { Arg a; a.back = "play"; Main::setState("controls", a); }, nullptr, nullptr},
      {fixed("OPTIONS"), [] { Arg a; a.back = "play"; Main::setState("options", a); }, nullptr, nullptr},
      {fixed("QUIT TO TITLE"), [this] { paused = false; Main::setState("title"); }, nullptr, nullptr}};
    pauseMenu.y = 300;
  }
  void enter(const Arg& a) override { if (a.resume) { paused = true; return; } paused = false; over = false; Main::setCursor(false); }
  void pause() { if (!paused && !over) { paused = true; pauseMenu.sel = 0; A::sfx("menuBack"); Main::setCursor(true); } }
  void input(double) override {
    if (paused) { if (I::hit("pause") && t > 0) { paused = false; Main::setCursor(false); return; } UI::menuInput(pauseMenu); return; }
    if (I::hit("pause")) pause();
  }
  void update(double dt) override;
  void draw(Canvas& ctx) override;
};

static void update(float dt) {
  const World& wd = WORLDS[run->world];
  waveT += dt;
  // player
  float mx = 0;
  if (I::held("left")) mx -= 1;
  if (I::held("right")) mx += 1;
  if (I::pad.connected && std::fabs(I::pad.axes[0]) > 0.2f) mx = I::pad.axes[0];
  auto& m = I::mouse;
  if (P.dead > 0) {
    P.dead -= dt;
    if (P.dead <= 0) { if (run->lives <= 0) { gameOver(); return; } P.inv = 2; P.x = W / 2; aShots.clear(); }
  } else {
    if (I::lastDevice == "mouse" && m.inside) P.x += U::clamp(m.x - P.x, -560 * dt, 560 * dt);
    else P.x += mx * 470 * dt;
    P.x = U::clamp(P.x, 40, W - 40);
    P.inv = std::max(0.f, P.inv - dt);
    P.cool -= dt;
    for (auto& pw : P.pow) pw.second -= dt;
    P.pow.erase(std::remove_if(P.pow.begin(), P.pow.end(), [](auto& pw) { return pw.second <= 0; }), P.pow.end());
    bool fire = I::held("fire") || (m.buttons & 1) || (m.buttons & 4) || (I::pad.connected && I::pad.values[7] > 0.5f);
    int maxShots = powGet(P, "rapid") ? 5 : 2;
    if (powGet(P, "laser") && fire) {
      // continuous laser: hits the lowest alien in a column
      P.laserOn = true;
      if (U::random() < 0.5f) A::sfx("laser");
      laserHit();
    } else P.laserOn = false;
    int own = 0;
    for (auto& s : pShots) if (!s.side) own++;
    if (fire && !powGet(P, "laser") && P.cool <= 0 && own < maxShots) {
      P.cool = powGet(P, "rapid") ? 0.11f : 0.28f;
      if (powGet(P, "double")) { pShots.push_back({P.x - 14, PY - 26, -900}); Shot s{P.x + 14, PY - 26, -900}; s.side = true; pShots.push_back(s); }
      else pShots.push_back({P.x, PY - 26, -900});
      A::sfx("shot");
      burst(P.x, PY - 30, "#a0ffc0", 4, 80, 3);
    }
  }
  // formation
  if (form && !aliens.empty()) {
    std::vector<Alien*> alive;
    for (auto& a : aliens) if (a.alive) alive.push_back(&a);
    if (!alive.empty()) {
      float speed = 1 + run->world * 0.12f + run->wave * 0.08f;
      float interval = std::max(0.02, (0.06 + 0.7 * std::pow(alive.size() / 55.0, 1.3)) / speed);
      stepT -= dt;
      if (stepT <= 0) {
        stepT = interval; stepN++;
        A::sfx("step" + std::to_string(stepN % 4));
        float minX = 1e9f, maxX = -1e9f;
        for (auto* a : alive) { float x = alienPos(*a).first; minX = std::min(minX, x); maxX = std::max(maxX, x); }
        const float step = 14;
        if ((form->dir > 0 && maxX + step > W - 50) || (form->dir < 0 && minX - step < 50)) { form->dir = -form->dir; form->y += 24; }
        else form->x += form->dir * step;
        // aliens chew through bunkers
        for (auto* a : alive) { auto [x, y] = alienPos(*a); for (auto& b : bunkers) eraseBunker(b, x, y + 16, 26); }
      }
      // shooting from the bottom alien of a random column
      float shotRate = (0.6f + run->world * 0.25f + run->wave * 0.15f) * (1 + (55 - (float)alive.size()) / 55);
      if (U::random() < dt * shotRate && (int)aShots.size() < 3 + run->world + run->wave) {
        std::map<int, Alien*> cols;
        for (auto* a : alive) if (!cols.count(a->c) || cols[a->c]->r < a->r) cols[a->c] = a;
        std::vector<Alien*> list;
        for (auto& [c, a] : cols) list.push_back(a);
        // prefer the column above the player
        Alien* shooter = U::pick(list);
        if (U::random() < 0.45f) {
          shooter = list[0];
          for (auto* a : list) if (std::fabs(alienPos(*a).first - P.x) < std::fabs(alienPos(*shooter).first - P.x)) shooter = a;
        }
        auto [x, y] = alienPos(*shooter);
        Shot q{x, y + 24, 300.f + run->world * 30}; q.kind = wd.shot;
        aShots.push_back(q);
        A::sfx("alienShot");
      }
      // invasion
      float lowest = -1e9f;
      for (auto* a : alive) lowest = std::max(lowest, alienPos(*a).second);
      if (lowest > PY - 50) invasion();
    } else if (!play->clearT) waveClear();
  }
  if (boss) updateBoss(dt);
  // UFO
  if (!ufo && !boss && U::random() < dt / 22 && waveT > 6) { float d = U::random() < 0.5f ? 1 : -1; ufo.reset(new Ufo{d > 0 ? -60.f : W + 60, 96, d * 170, 0}); }
  if (ufo) { ufo->x += ufo->vx * dt; ufo->snd -= dt; if (ufo->snd <= 0) { ufo->snd = 0.5f; A::sfx("ufo"); } if (ufo->x < -100 || ufo->x > W + 100) ufo.reset(); }
  // player shots
  for (auto& s : pShots) {
    s.y += s.vy * dt;
    if (s.y < 40) { s.gone = true; burst(s.x, 44, "#ffffff", 4, 60, 2); continue; }
    if (hitBunkers(s.x, s.y, 10)) { s.gone = true; continue; }
    if (form)
      for (auto& a : aliens) {
        if (!a.alive) continue;
        auto [x, y] = alienPos(a);
        if (std::fabs(s.x - x) < 26 && std::fabs(s.y - y) < 20) { killAlien(a, x, y); s.gone = true; break; }
      }
    if (!s.gone && ufo && std::fabs(s.x - ufo->x) < 36 && std::fabs(s.y - ufo->y) < 18) { s.gone = true; hitUfo(); }
    if (!s.gone && boss && !boss->dead && std::fabs(s.x - boss->x) < (*boss->spr)[0].w / 2 - 10 && std::fabs(s.y - boss->y) < (*boss->spr)[0].h / 2 - 6) { s.gone = true; damageBoss(1, s.x, s.y); }
    // shots can cancel alien shots
    if (!s.gone)
      for (auto& q : aShots)
        if (!q.gone && std::fabs(q.x - s.x) < 10 && std::fabs(q.y - s.y) < 16) { q.gone = true; s.gone = true; burst(s.x, s.y, "#ffffff", 8, 120, 3); }
  }
  pShots.erase(std::remove_if(pShots.begin(), pShots.end(), [](const Shot& s) { return s.gone; }), pShots.end());
  // alien shots
  for (size_t i = 0; i < aShots.size(); i++) {
    Shot& q = aShots[i];
    q.t += dt; q.y += q.vy * dt;
    if (q.vx) q.x += q.vx * dt;
    if (q.y > GROUND) { q.gone = true; burst(q.x, GROUND, "#ffd060", 6, 100, 3); continue; }
    if (hitBunkers(q.x, q.y + 8, 12)) { q.gone = true; continue; }
    if (P.dead <= 0 && std::fabs(q.x - P.x) < 26 && std::fabs(q.y - PY) < 18) { q.gone = true; hitPlayer(); }
  }
  aShots.erase(std::remove_if(aShots.begin(), aShots.end(), [](const Shot& s) { return s.gone; }), aShots.end());
  // power-up capsules
  for (size_t i = 0; i < caps.size(); i++) {
    Cap& c = caps[i];
    c.y += 120 * dt; c.t += dt;
    if (c.y > GROUND) c.gone = true;
    if (P.dead <= 0 && std::fabs(c.x - P.x) < 34 && std::fabs(c.y - PY) < 24) { c.gone = true; std::string k = c.kind; power(k); }
  }
  caps.erase(std::remove_if(caps.begin(), caps.end(), [](const Cap& c) { return c.gone; }), caps.end());
  for (auto& p : parts) { p.t += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 200 * dt; }
  parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.t >= p.life; }), parts.end());
  for (auto& p : pops) p.t += dt;
  pops.erase(std::remove_if(pops.begin(), pops.end(), [](const Pop& p) { return p.t >= (p.big ? 2 : 0.9f); }), pops.end());
  if (play->clearT) { play->clearT -= dt; if (play->clearT <= 0) nextWave(); }
  Main::shake = std::max(0.f, Main::shake - dt * 30);
}
static void killAlien(Alien& a, float x, float y) {
  a.alive = false; run->kills++;
  A::sfx("hit");
  const char* col = WORLDS[run->world].cols[a.type];
  burst(x, y, col, 18, 280, 5); burst(x, y, "#ffffff", 6, 180, 3);
  Part sp{x, y, 0, 0, 0, 0.25f, "", 0}; sp.splat = true;
  parts.push_back(sp);
  addScore(a.pts, x, y - 24);
  if (U::random() < 0.03f) caps.push_back({x, y, U::pick(std::vector<std::string>{"double", "rapid", "shield", "laser"})});
}
static void laserHit() {
  // beam from the cannon straight up; damages the first thing it touches
  float top = 40, x = P.x;
  for (auto& b : bunkers) {
    int cx = (int)std::floor((x - b.x) / b.cw);
    if (cx >= 0 && cx < (int)b.cells[0].size())
      for (int r = (int)b.cells.size() - 1; r >= 0; r--) if (b.cells[r][cx]) eraseBunker(b, x, b.y + r * b.cw, 6);
  }
  Alien* target = nullptr;
  float ty = 0;
  if (form)
    for (auto& a : aliens) { if (!a.alive) continue; auto [ax, ay] = alienPos(a); if (std::fabs(ax - x) < 24 && ay > ty) { ty = ay; target = &a; } }
  if (target) { auto [ax, ay] = alienPos(*target); killAlien(*target, ax, ay); top = ay; }
  if (boss && !boss->dead && std::fabs(boss->x - x) < (*boss->spr)[0].w / 2 - 10) { if (U::random() < 0.3f) damageBoss(1, x, boss->y + 30); top = boss->y + 30; }
  if (ufo && std::fabs(ufo->x - x) < 36) hitUfo();
  P.laserTop = top;
}
static void hitUfo() {
  double pts = U::pick(std::vector<int>{50, 100, 150, 300}) * (1 + run->world * 0.5);
  A::sfx("ufoHit"); burst(ufo->x, ufo->y, "#ff3060", 30, 320, 5); burst(ufo->x, ufo->y, "#ffff80", 10, 200, 3);
  addScore(pts, ufo->x, ufo->y - 20);
  caps.push_back({ufo->x, ufo->y + 20, U::pick(std::vector<std::string>{"double", "rapid", "shield", "laser", "bomb", "double", "rapid"})});
  ufo.reset();
}
static void power(const std::string& kind) {
  A::sfx("power");
  static const std::map<std::string, const char*> names = {{"double", "DOUBLE SHOT"}, {"rapid", "RAPID FIRE"}, {"shield", "SHIELD"}, {"laser", "LASER"}, {"bomb", "BOMB"}};
  pops.push_back({P.x, PY - 60, names.at(kind), 0, "#ffe060"});
  A::say(lower(names.at(kind)), so(0.6f, false, 0.4f));
  if (kind == "shield") P.shield = 1;
  else if (kind == "bomb") {
    A::sfx("bomb"); Main::shake = 18;
    if (form) {
      // Math.max() of nothing is -Infinity: a bomb without aliens left kills nothing
      int lowR = -1000;
      for (auto& a : aliens) if (a.alive) lowR = std::max(lowR, a.r);
      for (auto& a : aliens) if (a.alive && a.r >= lowR - 1) { auto [x, y] = alienPos(a); killAlien(a, x, y); }
    }
    if (boss && !boss->dead) damageBoss(12, boss->x, boss->y);
    aShots.clear();
  } else if (float* v = powGet(P, kind)) *v = kind == "laser" ? 5 : 10;
  else P.pow.push_back({kind, kind == "laser" ? 5.f : 10.f});
}
static void hitPlayer() {
  if (P.inv > 0) return;
  if (P.shield) { P.shield = 0; P.inv = 1; A::sfx("shield"); burst(P.x, PY, "#60c0ff", 24, 220, 4); return; }
  if (cheat) { burst(P.x, PY - 10, "#ffe060", 8, 120, 3); return; }
  run->lives--; P.dead = 2.2f; P.pow.clear();
  A::sfx("die"); Main::shake = 16;
  burst(P.x, PY, "#40ff80", 50, 360, 5); burst(P.x, PY, "#ffffff", 20, 260, 4); burst(P.x, PY, "#ffe060", 30, 300, 4);
  if (run->lives > 0) A::say(U::pick(std::vector<std::string>{"Ship destroyed.", "Cannon down. Deploying reserve."}), so(0.6f));
}
static void invasion() {
  if (play->invaded) return;
  play->invaded = true;
  A::say("Invasion! The aliens have landed!", so(0.6f, true));
  Pop p{W / 2, H / 2, "INVASION!", 0, "#ff3060", true, 40};
  pops.push_back(p);
  if (!cheat) { run->lives--; burst(P.x, PY, "#40ff80", 40, 300, 5); A::sfx("die"); }
  Main::shake = 20;
  // push the formation back up and continue
  form->y = 140; form->x = 0;
  Main::later(0.5f, [] { play->invaded = false; });
  if (run->lives <= 0) P.dead = 2.2f;
}
static void waveClear() {
  play->clearT = 2.6f;
  A::sfx("wave");
  double bonus = std::max(0.0, std::round((60.0 - waveT) * 50));
  if (bonus > 0) addScore(bonus, W / 2, H / 2 + 50);
  pops.push_back({W / 2, H / 2, "WAVE CLEARED", 0, "#40ff80", true, 36});
}
static void nextWave() {
  run->wave++;
  if (run->wave > WAVES_PER_WORLD) {
    run->wave = 0; run->world++;
    if (run->world >= 5) { run->won = true; Main::setState("ending"); return; }
  }
  startWave();
}
static void gameOver() { play->over = true; A::jingle("gameover"); A::say("Game over. The armada has won.", so(0.55f, true)); Main::setState("gameover"); }

/* ---------- bunkers ---------- */
static bool hitBunkers(float x, float y, float rad) {
  for (auto& b : bunkers) {
    int cx = (int)std::floor((x - b.x) / b.cw), cy = (int)std::floor((y - b.y) / b.cw);
    if (cy < 0 || cy >= (int)b.cells.size() || cx < 0 || cx >= (int)b.cells[0].size()) continue;
    if (b.cells[cy][cx]) { eraseBunker(b, x, y, rad); A::sfx("bunker"); burst(x, y, "#40ff80", 5, 90, 3); return true; }
  }
  return false;
}
static void eraseBunker(Bunker& b, float x, float y, float rad) {
  int rows = (int)b.cells.size(), cols = (int)b.cells[0].size();
  for (int r = 0; r < rows; r++)
    for (int c = 0; c < cols; c++) {
      if (!b.cells[r][c]) continue;
      float px = b.x + (c + 0.5f) * b.cw, py = b.y + (r + 0.5f) * b.cw, d = std::hypot(px - x, py - y);
      if (d < rad * (0.6f + U::random() * 0.6f)) { b.cells[r][c] = 0; b.dirty = true; }
    }
}
static void drawBunker(Canvas& ctx, Bunker& b) {
  if (b.dirty || !b.canvas.ok()) {
    Rows rows;
    for (auto& r : b.cells) { std::string s; for (int v : r) s += v ? 'a' : '.'; rows.push_back(s); }
    b.canvas = bake(rows, Pal{{{'a', "#40e070"}, {'b', "#a0ffb0"}, {'d', "#208040"}}}, b.cw, "#003010");
    b.dirty = false;
  }
  ctx.drawImage(b.canvas, b.x - b.cw, b.y - b.cw);
}

/* ---------- boss ---------- */
static void updateBoss(float dt) {
  Boss& b = *boss;
  if (b.dead) {
    b.dead += dt;
    if (U::random() < dt * 14) burst(b.x + U::rand(-90, 90), b.y + U::rand(-40, 40), U::pick(std::vector<const char*>{"#ffffff", "#ffe060", "#ff6040", WORLDS[run->world].bossCol}), 20, 300, 6);
    if (b.dead > 2.5f && !play->clearT) { play->clearT = 2.5f; pops.push_back({W / 2, H / 2, "MOTHERSHIP DESTROYED", 0, "#ffe060", true, 30}); }
    return;
  }
  b.t += dt; b.hitT = std::max(0.f, b.hitT - dt);
  float rage = 1 + (1 - b.hp / b.maxHp) * 1.2f;
  b.x += b.vx * rage * dt;
  if (b.x < 160 || b.x > W - 160) { b.vx = -b.vx; b.x = U::clamp(b.x, 160, W - 160); }
  b.y = 170 + std::sin(b.t * 0.8f) * 40 + (1 - b.hp / b.maxHp) * 80;
  b.fireT -= dt * rage;
  if (b.fireT <= 0) {
    b.pattern = (b.pattern + 1) % 3;
    b.fireT = 1.4f;
    if (b.pattern == 0) for (int i = -3; i <= 3; i++) { Shot q{b.x, b.y + 40, 260, i * 70.f}; q.kind = "orb"; aShots.push_back(q); }
    else if (b.pattern == 1)
      for (int i = 0; i < 4; i++)
        Main::later(i * 0.14f, [] {
          if (boss && !boss->dead && Main::state == "play") { Shot q{boss->x, boss->y + 40, 420, (P.x - boss->x) * 0.45f}; q.kind = "orb"; aShots.push_back(q); }
        });
    else for (int dx : {-80, -40, 0, 40, 80}) { Shot q{b.x + dx, b.y + 30, 330.f + std::abs(dx)}; q.kind = WORLDS[run->world].shot; aShots.push_back(q); }
    A::sfx("alienShot");
  }
}
static void damageBoss(float n, float x, float y) {
  Boss& b = *boss;
  b.hp -= n; b.hitT = 0.08f; A::sfx("bossHit"); burst(x, y, "#ffffff", 6, 160, 3);
  addScore(10 * n);
  if (b.hp <= 0) {
    b.dead = 0.01f; A::sfx("bossDie"); Main::shake = 24; A::say("Mothership destroyed!", so(0.6f, true));
    addScore(5000.0 * (1 + run->world), b.x, b.y);
    aShots.clear();
  }
}

/* ---------- drawing ---------- */
static void drawHUD(Canvas& ctx, double t);
static void drawGame(Canvas& ctx, double t) {
  const World& wd = WORLDS[run->world];
  ctx.save();
  if (Main::shake > 0) ctx.translate(std::round((drawRandom() - 0.5) * Main::shake), std::round((drawRandom() - 0.5) * Main::shake));
  drawBackground(ctx, run->world, t);
  ctx.smoothing(false);
  // ground line
  ctx.fillStyle("#40ff80"); ctx.fillRect(0, GROUND, W, 3);
  for (auto& b : bunkers) drawBunker(ctx, b);
  // aliens
  if (form)
    for (auto& a : aliens) {
      if (!a.alive) continue;
      auto [x, y] = alienPos(a);
      const Img& spr = alienSprites(wd.seeds[a.type], wd.cols[a.type])[stepN % 2];
      ctx.drawImage(spr, std::round(x - spr.w / 2), std::round(y - spr.h / 2));
    }
  if (ufo) ctx.drawImage(ufoSpr, std::round(ufo->x - ufoSpr.w / 2), std::round(ufo->y - ufoSpr.h / 2));
  if (boss) {
    Boss& b = *boss;
    const Img& s = (*b.spr)[0];
    if (!(b.dead && (int)std::floor(t * 20) % 2)) {
      ctx.drawImage(b.hitT > 0 ? (*b.spr)[1] : s, std::round(b.x - s.w / 2), std::round(b.y - s.h / 2));
      // engine flames
      for (int dx : {-60, 0, 60}) { ctx.fillStyle((int)std::floor(t * 20) % 2 ? "#ffe060" : "#ff6030"); ctx.fillRect(b.x + dx - 6, b.y - s.h / 2 - 12 - drawRandom() * 8, 12, 12); }
    }
    if (!b.dead) { float w = 500; ctx.fillStyle("#000"); ctx.fillRect(W / 2 - w / 2 - 3, 58, w + 6, 16); ctx.fillStyle(wd.bossCol); ctx.fillRect(W / 2 - w / 2, 61, (w * b.hp) / b.maxHp, 10); }
  }
  // shots
  for (auto& s : pShots) { ctx.fillStyle("#ffffff"); ctx.fillRect(s.x - 2, s.y - 12, 4, 16); ctx.fillStyle("rgba(160,255,200,0.5)"); ctx.fillRect(s.x - 4, s.y - 6, 8, 12); }
  if (P.laserOn && P.dead <= 0) {
    float top = P.laserTop ? P.laserTop : 40;
    ctx.fillStyle("rgba(120,255,255,0.35)"); ctx.fillRect(P.x - 10, top, 20, PY - 26 - top);
    ctx.fillStyle("#e0ffff"); ctx.fillRect(P.x - 3, top, 6, PY - 26 - top);
  }
  for (auto& q : aShots) {
    ctx.fillStyle(q.kind == "orb" ? "#ff40a0" : "#ffe060");
    if (q.kind == "zig") { int ph = (int)std::floor(q.t * 12) % 2; for (int k = 0; k < 4; k++) ctx.fillRect(q.x - 2 + ((k + ph) % 2 ? 4 : -4), q.y - 12 + k * 6, 4, 6); }
    else if (q.kind == "plunger") { ctx.fillRect(q.x - 2, q.y - 12, 4, 20); ctx.fillRect(q.x - 6, q.y + ((int)std::floor(q.t * 10) % 2 ? -12 : 4), 12, 4); }
    else if (q.kind == "roll") { int ph = (int)std::floor(q.t * 10) % 3; ctx.fillRect(q.x - 2, q.y - 12, 4, 20); ctx.fillRect(q.x - 6, q.y - 10 + ph * 6, 12, 3); }
    else { ctx.beginPath(); ctx.arc(q.x, q.y, 7, 0, TAU); ctx.fill(); ctx.fillStyle("#ffffff"); ctx.fillRect(q.x - 2, q.y - 2, 4, 4); }
  }
  static const std::map<std::string, const char*> capCols = {{"double", "#40c0ff"}, {"rapid", "#ffe060"}, {"shield", "#60ff90"}, {"laser", "#ff60ff"}, {"bomb", "#ff6040"}};
  for (auto& c : caps) {
    const char* col = capCols.at(c.kind);
    ctx.fillStyle("#000"); ctx.fillRect(c.x - 16, c.y - 12, 32, 24); ctx.fillStyle(col); ctx.fillRect(c.x - 14, c.y - 10, 28, 20);
    ctx.fillStyle("#000"); ctx.font(400, 14, Family::Comic); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
    ctx.fillText(std::string(1, (char)std::toupper(c.kind[0])), c.x + 1, c.y + 1);
    ctx.strokeStyle((int)std::floor(c.t * 8) % 2 ? "#ffffff" : col); ctx.lineWidth(2); ctx.strokeRect(c.x - 18, c.y - 14, 36, 28);
  }
  // player
  if (P.dead <= 0 && !(P.inv > 0 && (int)std::floor(t * 14) % 2)) {
    ctx.drawImage(playerSpr, std::round(P.x - playerSpr.w / 2), PY - playerSpr.h + 8);
    if (P.shield) { ctx.strokeStyle(rgbaS(96, 192, 255, 0.6 + 0.3 * std::sin(t * 8))); ctx.lineWidth(3); ctx.beginPath(); ctx.ellipse(P.x, PY - 10, 44, 30, 0, PI, 0); ctx.stroke(); }
    if (cheat) { ctx.fillStyle("#ffe060"); ctx.fillRect(P.x - 2, PY + 10, 4, 4); }
    ctx.fillStyle((int)std::floor(t * 20) % 2 ? "#ffe060" : "#ff6030"); ctx.fillRect(P.x - 20, PY + 6, 6, 4); ctx.fillRect(P.x + 14, PY + 6, 6, 4);
  }
  // particles
  for (auto& p : parts) {
    float k = p.t / p.life;
    if (p.splat) { ctx.globalAlpha(1 - k); ctx.drawImage(splatSpr, p.x - splatSpr.w / 2, p.y - splatSpr.h / 2); ctx.globalAlpha(1); continue; }
    ctx.globalAlpha(1 - k); ctx.fillStyle(p.col); ctx.fillRect(std::round(p.x), std::round(p.y), p.s, p.s);
  }
  ctx.globalAlpha(1);
  for (auto& p : pops) {
    float k = p.t / (p.big ? 2 : 0.9f);
    ctx.globalAlpha(k > 0.7f ? (1 - k) / 0.3f : 1);
    UI::txt(ctx, p.text, p.x, p.y - k * 30, p.size ? p.size : 14, p.col.c_str());
    ctx.globalAlpha(1);
  }
  ctx.restore();
  drawHUD(ctx, t);
}
static void drawHUD(Canvas& ctx, double) {
  UI::txt(ctx, "SCORE " + pad6(run->score), 24, 26, 18, "#ffffff", Align::Left);
  UI::txt(ctx, "HI " + pad6(std::max(run->score, UI::bestScore())), W / 2, 26, 18, "#40ff80");
  UI::txt(ctx, std::string(WORLDS[run->world].name) + " " + (run->wave >= WAVES_PER_WORLD ? "BOSS" : std::to_string(run->wave + 1) + "/" + std::to_string(WAVES_PER_WORLD)), W - 24, 26, 14, "#a0ffc0", Align::Right);
  ctx.smoothing(false);
  for (int i = 0; i < std::min(6, run->lives); i++) ctx.drawImage(playerSpr, 20 + i * 52, GROUND + 10, playerSpr.w * 0.75f, playerSpr.h * 0.75f);
  float x = W - 30;
  for (auto& [k, v] : P.pow) { UI::txt(ctx, upper(k) + " " + std::to_string((int)std::ceil(v)), x, GROUND + 26, 12, "#ffe060", Align::Right); x -= 200; }
  if (cheat) { ctx.fillStyle("#ffd040"); ctx.fillRect(W / 2 - 2, GROUND + 30, 4, 4); }
}

void PlayState::update(double dt) { if (paused || frozen) return; t += dt; if (!over) AA::update((float)dt); }
void PlayState::draw(Canvas& ctx) {
  drawGame(ctx, t);
  if (paused) {
    ctx.fillStyle("rgba(0,0,0,0.7)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "PAUSED", W / 2, 200, 48, "#40ff80");
    UI::menuDraw(ctx, pauseMenu, (float)Main::clock());
  }
}

/* ---------- states ---------- */
static bool tapped() { return I::hit("confirm") || I::hit("fire") || I::mouse.clicked; }
struct WaveIntro : State {
  double t = 0;
  void enter(const Arg&) override {
    t = 0; Main::setCursor(false);
    const World& wd = WORLDS[run->world];
    if (run->wave >= WAVES_PER_WORLD) { A::playSong("boss"); A::sfx("warning"); A::say("Warning! Mothership approaching!", so(0.55f, true)); }
    else {
      A::playSong(wd.song);
      A::say(run->wave == 0 ? "Sector " + std::to_string(run->world + 1) + ". " + lower(wd.name) + "." : "Wave " + std::to_string(run->wave + 1) + ".", so(0.6f, true));
    }
    play->clearT = 0; play->invaded = false;
  }
  void input(double) override { if (t > 0.5 && tapped()) t = 99; }
  void update(double dt) override { t += dt; if (t > 2.4) Main::setState("play"); }
  void draw(Canvas& ctx) override {
    drawGame(ctx, t);
    bool b = run->wave >= WAVES_PER_WORLD;
    ctx.fillStyle("rgba(0,0,0,0.5)"); ctx.fillRect(0, H / 2 - 100, W, 200);
    UI::txt(ctx, b ? "WARNING" : "SECTOR " + std::to_string(run->world + 1) + " · WAVE " + std::to_string(run->wave + 1), W / 2, H / 2 - 40, b ? 48 : 30,
            b ? ((int)std::floor(t * 6) % 2 ? "#ff3060" : "#ffffff") : "#40ff80");
    UI::txt(ctx, b ? "MOTHERSHIP APPROACHING" : WORLDS[run->world].name, W / 2, H / 2 + 30, 24, "#ffffff");
  }
};
struct GameOver : State {
  double t = 0;
  void enter(const Arg&) override { t = 0; Main::setCursor(true); }
  void input(double) override { if (t > 1.5 && tapped()) UI::finishRun(); }
  void update(double dt) override { t += dt; if (t > 8) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawBackground(ctx, run->world, t);
    ctx.fillStyle("rgba(0,0,0,0.55)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "GAME OVER", W / 2, 250, 64, (int)std::floor(t * 3) % 2 ? "#ff3060" : "#ffffff");
    UI::txt(ctx, "SCORE " + U::fmt((double)run->score), W / 2, 350, 28, "#ffffff");
    UI::txt(ctx, std::to_string(run->kills) + " ALIENS DESTROYED", W / 2, 400, 16, "#a0ffc0");
  }
};
struct Ending : State {
  double t = 0;
  void enter(const Arg&) override { t = 0; A::playSong("ending"); A::say("Congratulations, commander. The galaxy is safe.", so(0.6f, true)); Main::setCursor(true); addScore(30000); }
  void input(double) override { if (t > 2 && tapped()) UI::finishRun(); }
  void update(double dt) override { t += dt; if (t > 25) UI::finishRun(); }
  void draw(Canvas& ctx) override {
    drawBackground(ctx, 2, t);
    ctx.fillStyle("rgba(0,0,0,0.35)"); ctx.fillRect(0, 0, W, H);
    UI::txt(ctx, "THE GALAXY IS SAFE!", W / 2, 160, 40, "#40ff80");
    ctx.smoothing(false);
    ctx.drawImage(playerSpr, W / 2 - playerSpr.w, 300 + std::sin(t * 2) * 10, playerSpr.w * 2, playerSpr.h * 2);
    UI::txt(ctx, "FINAL SCORE " + U::fmt((double)run->score), W / 2, 470, 26, "#ffffff");
    UI::txt(ctx, "ALL FIVE MOTHERSHIPS DESTROYED +30,000", W / 2, 520, 14, "#a0ffc0");
    if (t > 2) UI::txt(ctx, "PRESS A BUTTON", W / 2, 640, 14, "#a0ffc0");
  }
};

std::string stageLabel() {
  if (run->won) return "ALL";
  return std::to_string(run->world + 1) + "-" + (run->wave >= WAVES_PER_WORLD ? std::string("B") : std::to_string(run->wave + 1));
}
void onCheat(bool on) { if (on && run) run->cheated = true; }
void pausePlay() { if (play && Main::state == "play") play->pause(); }
bool paused() {
  if (Main::state == "play") return play->paused;
  return (Main::state == "options" || Main::state == "controls") && UI::fromPlay();
}

void initGame() {
  initSprites();
  initStars();
  play = new PlayState();
  registerState("waveintro", new WaveIntro());
  registerState("play", play);
  registerState("gameover", new GameOver());
  registerState("ending", new Ending());
}

/* ---------- test hooks ---------- */
namespace Test {
bool god = false;
// start a game at a world (0-4) and wave (0-3, 3 = mothership)
void waveAt(int world, int wave) { newGame(); run->world = world; run->wave = wave; startWave(); }
// the still scenes that /tmp/aa/ref.py builds in the browser: world and wave of scene n (1-5), the cannon at x 400, three
// aliens shot down, two alien shots, the mothership at 60 % of its health; frozen at t = 5 s
void scene(int n) {
  static const int WW[5][2] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 0}};
  int k = std::max(1, std::min(5, n)) - 1;
  waveAt(WW[k][0], WW[k][1]);
  Main::setState("play");
  play->frozen = true; play->t = 5;
  P.x = 400; P.inv = 0;
  if (!aliens.empty()) for (int i : {0, 16, 54}) aliens[i].alive = false;
  Shot a{700, 400, 300}; a.kind = WORLDS[run->world].shot; a.t = 0.1f; aShots.push_back(a);
  Shot b{500, 300, 260, 70}; b.kind = "orb"; aShots.push_back(b);
  if (boss) { boss->x = 640; boss->y = 200; boss->hp = boss->maxHp * 0.6f; }
}
std::string info() {
  if (!run) return "";
  int alive = 0;
  for (auto& a : aliens) alive += a.alive;
  char b[300];
  std::snprintf(b, sizeof b, "world %d wave %d, score %lld, lives %d, aliens %d, boss %s, shots %d/%d, form %.0f,%.0f", run->world + 1, run->wave + 1, run->score, run->lives, alive,
                boss ? sfmt("%.0f", boss->hp).c_str() : "-", (int)pShots.size(), (int)aShots.size(), form ? form->x : 0.f, form ? form->y : 0.f);
  return b;
}
// a simple autopilot (keyboard): stand under the lowest alien of the nearest column or under the boss and fire;
// step aside from alien shots that come close
static void key(const char* k, bool down) { if (down) I::keys.insert(k); else I::keys.erase(k); }
void autopilot(float) {
  if (!run || Main::state != "play" || play->paused) { key("ArrowLeft", false); key("ArrowRight", false); key("Space", false); return; }
  I::lastDevice = "keyboard";
  float tx = P.x;
  if (boss && !boss->dead) tx = boss->x;
  else if (form) {
    float best = 1e9f;
    for (auto& a : aliens) if (a.alive) { float x = alienPos(a).first, d = std::fabs(x - P.x); if (d < best) { best = d; tx = x; } }
  }
  if (ufo && std::fabs(ufo->x - P.x) < 200) tx = ufo->x + ufo->vx * 0.6f;
  for (auto& c : caps) if (c.y > 420) tx = c.x;
  // dodge
  for (auto& q : aShots)
    if (q.y > PY - 220 && q.y < PY + 10 && std::fabs(q.x + q.vx * ((PY - q.y) / q.vy) - P.x) < 34) { tx = P.x + (q.x < P.x ? 120 : -120); if (tx < 60 || tx > W - 60) tx = P.x + (q.x < P.x ? -120 : 120); break; }
  float dx = tx - P.x;
  key("ArrowLeft", dx < -6); key("ArrowRight", dx > 6);
  key("Space", true);
}
}  // namespace Test
}  // namespace AA
