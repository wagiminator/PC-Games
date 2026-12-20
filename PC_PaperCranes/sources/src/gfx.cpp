// PAPER CRANES: paintings, the papers and their patterns, folded sheets, paper cranes, garlands and small effects
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include "game.h"
#include "prof.h"

namespace PC {
std::string dataDir = "data";

const PaperDef PAPER[PAPERS] = {
  {"Indigo Waves", {38, 62, 112}, {232, 238, 246}, {92, 128, 180}, {246, 242, 232}},
  {"Cherry Blossom", {238, 160, 172}, {255, 240, 244}, {212, 96, 120}, {250, 244, 238}},
  {"Hemp Leaf", {74, 128, 92}, {226, 238, 214}, {48, 92, 64}, {246, 244, 232}},
  {"Red Dots", {196, 48, 44}, {252, 244, 236}, {150, 30, 30}, {248, 240, 230}},
  {"Golden Checks", {214, 170, 74}, {250, 236, 196}, {176, 128, 44}, {250, 246, 236}},
  {"Plum Stripes", {120, 70, 120}, {226, 196, 222}, {84, 44, 88}, {246, 240, 238}},
  {"Tortoise Shell", {40, 130, 132}, {206, 236, 230}, {24, 92, 96}, {244, 244, 236}},
  {"Arrow Feathers", {142, 40, 58}, {246, 226, 220}, {96, 24, 40}, {248, 240, 232}},
  {"Night Sky", {28, 34, 78}, {250, 232, 160}, {70, 84, 150}, {240, 238, 232}},
  {"Maple Leaves", {246, 236, 214}, {222, 96, 40}, {182, 52, 32}, {250, 246, 238}},
};

std::string Gfx::hex(Rgb c) { char b[16]; std::snprintf(b, sizeof b, "#%02x%02x%02x", c.r, c.g, c.b); return b; }

namespace Gfx {
static std::map<std::string, Img> paintings;
static void readImg(Img& im, const std::string& path) {
  if (im.img.read_from_file(path.c_str()) != BL_SUCCESS) { std::fprintf(stderr, "missing picture %s\n", path.c_str()); return; }
  im.img.convert(BL_FORMAT_PRGB32);
  im.w = (float)im.img.width(); im.h = (float)im.img.height();
}
const Img& painting(const std::string& name) {
  Img& im = paintings[name];
  if (!im.ok()) readImg(im, dataDir + "/bg/" + name + ".jpg");
  return im;
}

/* ---------- pictures prepared at the size of the screen, then copied at whole pixels ---------- */
static BLImage scaledOf(const BLImage& src, int w, int h) {
  BLImage out;
  out.create(std::max(1, w), std::max(1, h), BL_FORMAT_PRGB32);
  BLContext g(out);
  g.set_comp_op(BL_COMP_OP_SRC_COPY);
  g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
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
static std::map<std::string, std::pair<double, BLImage>> bgCache;
void scenery(Canvas& ctx, const std::string& name, float t, float dim, bool drift) {
  PROF("scenery");
  const Img& p = painting(name);
  if (!p.ok()) return;
  double s = ctx.scale();
  const double over = drift ? 1.03 : 1.0;
  int dw = (int)std::lround(W * s * over), dh = (int)std::lround(H * s * over);
  auto& c = bgCache[name];
  if (c.first != s) { c.second = scaledOf(p.img, dw, dh); c.first = s; }
  double ox = drift ? (dw - W * s) * (0.5 + 0.5 * std::sin(t * 0.02)) : 0, oy = drift ? (dh - H * s) * (0.5 + 0.5 * std::sin(t * 0.015 + 1)) : 0;
  blitDevice(ctx, c.second, -ox, -oy);
  if (dim > 0) { ctx.fillStyle(rgba(12, 14, 20, dim)); ctx.fillRect(0, 0, W, H); }
}
void glow(Canvas& ctx, float x, float y, float r, Rgb c, float a) {
  if (a <= 0.003f || r <= 0) return;
  ctx.fillStyle(radial(x, y, 0, x, y, r).stop(0, rgba(c.r, c.g, c.b, a)).stop(0.45, rgba(c.r, c.g, c.b, a * 0.35f)).stop(1, rgba(c.r, c.g, c.b, 0)));
  ctx.fillRect(x - r, y - r, r * 2, r * 2);
}

/* ---------- the patterns: one tile each, drawn once ---------- */
struct Tile { BLImage img; double sheetW = 0.25, sheetH = 0.25; };  // tile size on the sheet
static Tile tiles[PAPERS];
static BLRgba32 col(Rgb c, float a = 1) { return rgba(c.r, c.g, c.b, a); }
static void circle(BLContext& g, double x, double y, double r, BLRgba32 c) { g.fill_circle(BLCircle(x, y, r), c); }
static void flower(BLContext& g, double x, double y, double r, BLRgba32 petal, BLRgba32 mid) {
  for (int i = 0; i < 5; i++) {
    double a = i * U::TAU / 5 - U::PI / 2;
    g.fill_ellipse(BLEllipse(x + std::cos(a) * r * 0.55, y + std::sin(a) * r * 0.55, r * 0.5, r * 0.5), petal);
  }
  circle(g, x, y, r * 0.28, mid);
}
static void maple(BLContext& g, double x, double y, double r, double rot, BLRgba32 c) {
  BLPath p;
  for (int i = 0; i < 10; i++) {
    double a = rot + i * U::TAU / 10 - U::PI / 2, rr = (i % 2 == 0) ? r : r * 0.42;
    if (i == 4 || i == 6) rr *= 0.85;  // the lower lobes are smaller
    double px = x + std::cos(a) * rr, py = y + std::sin(a) * rr;
    if (i == 0) p.move_to(px, py); else p.line_to(px, py);
  }
  p.close();
  g.fill_path(p, c);
  g.stroke_line(BLPoint(x, y), BLPoint(x + std::cos(rot + U::PI / 2) * r * 1.1, y + std::sin(rot + U::PI / 2) * r * 1.1), c);
}
static void makeTiles() {
  const int N = 256;
  for (int k = 0; k < PAPERS; k++) {
    const PaperDef& P = PAPER[k];
    Tile& T = tiles[k];
    int w = N, h = N;
    if (k == 2) h = 222;                  // hemp leaf: rows of triangles
    if (k == 6) h = 148;                  // tortoise shell: hexagons
    T.sheetW = 0.25; T.sheetH = 0.25 * h / (double)w;
    T.img.create(w, h, BL_FORMAT_PRGB32);
    BLContext g(T.img);
    g.fill_all(col(P.a));
    U::Rng r(1234 + k * 77);
    // draw anything near an edge again on the other side, so the tile repeats without seams
    auto wrapDraw = [&](double x, double y, double rad, auto fn) {
      for (int dx = -1; dx <= 1; dx++)
        for (int dy = -1; dy <= 1; dy++) {
          double xx = x + dx * w, yy = y + dy * h;
          if (xx + rad < 0 || xx - rad > w || yy + rad < 0 || yy - rad > h) continue;
          fn(xx, yy);
        }
    };
    switch (k) {
      case 0: {  // seigaiha: rows of overlapping wave scales
        for (int row = -2; row <= 9; row++) {
          double y = row * 32.0;
          double off = (row & 1) ? 64 : 0;
          for (int i = -2; i <= 3; i++) {
            double x = i * 128.0 + off;
            for (int ring = 0; ring < 5; ring++) {
              double rr = 64 - ring * 12.0;
              circle(g, x, y + 32, rr, ring % 2 == 0 ? col(P.b) : col(ring == 1 ? P.c : P.a));
            }
          }
        }
        break;
      }
      case 1: {  // sakura
        for (int i = 0; i < 7; i++) {
          double x = r() * w, y = r() * h, rad = 16 + r() * 14;
          wrapDraw(x, y, rad, [&](double xx, double yy) { flower(g, xx, yy, rad, col(P.b, 0.92f), col(P.c)); });
        }
        break;
      }
      case 2: {  // asanoha: a triangle lattice with lines from every corner to the middle
        double s = w / 2.0, rh = h / 2.0;
        g.set_stroke_width(3.2);
        g.set_stroke_style(col(P.b, 0.9f));
        for (int row = -1; row <= 2; row++)
          for (int i = -2; i <= 4; i++) {
            double y0 = row * rh, xo = (row & 1) ? s / 2 : 0;
            // an upward and a downward triangle
            BLPoint a(i * s + xo, y0 + rh), b(i * s + xo + s, y0 + rh), c(i * s + xo + s / 2, y0);
            BLPoint d(i * s + xo + s / 2, y0), e(i * s + xo + s * 1.5, y0), f(i * s + xo + s, y0 + rh);
            for (auto tri : {std::array<BLPoint, 3>{a, b, c}, std::array<BLPoint, 3>{d, e, f}}) {
              BLPoint m((tri[0].x + tri[1].x + tri[2].x) / 3, (tri[0].y + tri[1].y + tri[2].y) / 3);
              for (int q = 0; q < 3; q++) { g.stroke_line(tri[q], tri[(q + 1) % 3]); g.stroke_line(tri[q], m); }
            }
          }
        break;
      }
      case 3: {  // mizutama
        for (int row = 0; row < 4; row++)
          for (int i = 0; i < 4; i++) {
            double x = i * 64.0 + ((row & 1) ? 32 : 0) + 16, y = row * 64.0 + 32;
            wrapDraw(x, y, 15, [&](double xx, double yy) { circle(g, xx, yy, 14, col(P.b)); });
          }
        break;
      }
      case 4: {  // ichimatsu
        for (int y = 0; y < 4; y++)
          for (int x = 0; x < 4; x++)
            if ((x + y) & 1) g.fill_rect(BLRect(x * 64.0, y * 64.0, 64, 64), col(P.b));
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (!((x + y) & 1)) g.fill_rect(BLRect(x * 64.0 + 26, y * 64.0 + 26, 12, 12), col(P.c, 0.5f));
        break;
      }
      case 5: {  // shima: stripes of two widths
        for (int i = 0; i < 8; i++) {
          g.fill_rect(BLRect(i * 32.0 + 4, 0, 10, h), col(P.b, 0.85f));
          g.fill_rect(BLRect(i * 32.0 + 20, 0, 3, h), col(P.c, 0.9f));
        }
        break;
      }
      case 6: {  // kikko: flat-topped hexagons
        double R = w / 3.0, hh = std::sqrt(3.0) / 2 * R;
        g.set_stroke_width(5);
        g.set_stroke_style(col(P.b, 0.9f));
        for (int i = -1; i <= 3; i++)
          for (int j = -1; j <= 2; j++) {
            double cx = i * 1.5 * R, cy = j * 2 * hh + ((i & 1) ? hh : 0);
            BLPath p;
            for (int q = 0; q < 6; q++) { double a = q * U::TAU / 6; double px = cx + std::cos(a) * R * 0.86, py = cy + std::sin(a) * R * 0.86; if (q == 0) p.move_to(px, py); else p.line_to(px, py); }
            p.close();
            g.stroke_path(p);
            g.fill_circle(BLCircle(cx, cy, 6), col(P.c));
          }
        break;
      }
      case 7: {  // yagasuri: arrow feathers in columns, every second column turned round
        for (int c = 0; c < 4; c++) {
          double x0 = c * 64.0;
          bool flip = c & 1;
          for (int j = -1; j < 5; j++) {
            double y0 = j * 64.0 + (flip ? 32 : 0);
            BLPath p;
            double dy = flip ? -1 : 1;
            p.move_to(x0, y0); p.line_to(x0 + 32, y0 + 24 * dy); p.line_to(x0 + 64, y0); p.line_to(x0 + 64, y0 + 28 * dy); p.line_to(x0 + 32, y0 + 52 * dy); p.line_to(x0, y0 + 28 * dy); p.close();
            g.fill_path(p, col(P.b, 0.92f));
          }
          g.fill_rect(BLRect(x0 + 30, 0, 4, h), col(P.c, 0.6f));
        }
        break;
      }
      case 8: {  // night sky with stars
        for (int i = 0; i < 26; i++) {
          double x = r() * w, y = r() * h, s = 1.5 + r() * 2.5;
          wrapDraw(x, y, s * 4, [&](double xx, double yy) {
            circle(g, xx, yy, s, col(P.b));
            if (s > 3) { g.fill_rect(BLRect(xx - s * 3, yy - 0.8, s * 6, 1.6), col(P.b, 0.7f)); g.fill_rect(BLRect(xx - 0.8, yy - s * 3, 1.6, s * 6), col(P.b, 0.7f)); }
          });
        }
        for (int i = 0; i < 3; i++) { double x = r() * w, y = r() * h; wrapDraw(x, y, 40, [&](double xx, double yy) { g.fill_ellipse(BLEllipse(xx, yy, 34, 9), col(P.c, 0.45f)); }); }
        break;
      }
      case 9: {  // momiji
        for (int i = 0; i < 6; i++) {
          double x = r() * w, y = r() * h, rad = 20 + r() * 12, rot = r() * U::TAU;
          BLRgba32 c = col(i % 2 ? P.b : P.c, 0.95f);
          g.set_stroke_width(2.5); g.set_stroke_style(c);
          wrapDraw(x, y, rad * 1.2, [&](double xx, double yy) { maple(g, xx, yy, rad, rot, c); });
        }
        break;
      }
    }
    // a faint fibre texture over every paper
    for (int i = 0; i < 260; i++) {
      double x = r() * w, y = r() * h, l = 6 + r() * 16, a = r() * U::TAU;
      g.set_stroke_width(0.8);
      g.set_stroke_style(rgba(255, 255, 255, 0.07f + (float)r() * 0.06f));
      g.stroke_line(BLPoint(x, y), BLPoint(x + std::cos(a) * l, y + std::sin(a) * l));
    }
    g.end();
  }
}

void init(const std::string& dir) {
  dataDir = dir;
  makeTiles();
}

static BLPattern patternFor(int paper, const Fold::Aff& sheetToScreen) {
  const Tile& T = tiles[(paper % PAPERS + PAPERS) % PAPERS];
  // tile pixels -> sheet units -> screen (the sheet starts at -0.5, so the pattern lines up with the paper's corner)
  Fold::Aff p; p.a = T.sheetW / T.img.width(); p.d = T.sheetH / T.img.height(); p.e = -0.5; p.f = -0.5;
  Fold::Aff m = p.then(sheetToScreen);
  BLPattern pat(T.img, BL_EXTEND_MODE_REPEAT);
  pat.set_transform(BLMatrix2D(m.a, m.b, m.c, m.d, m.e, m.f));
  return pat;
}
void paperFill(Canvas& ctx, int paper, const Fold::Aff& sheetToScreen, double) { ctx.fillStyle(patternFor(paper, sheetToScreen)); }

/* ---------- folded sheets ---------- */
static bool both = false;
void twoSided(bool on) { both = on; }
void facet(Canvas& ctx, const Fold::Facet& f, int paper, float ox, float oy, float unit, float alpha) {
  if (f.cur.size() < 3) return;
  const PaperDef& P = PAPER[(paper % PAPERS + PAPERS) % PAPERS];
  ctx.beginPath();
  for (size_t i = 0; i < f.cur.size(); i++) {
    float x = ox + (float)f.cur[i].x * unit, y = oy + (float)f.cur[i].y * unit;
    if (i == 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.closePath();
  ctx.save();
  ctx.globalAlpha(ctx.globalAlpha() * alpha);
  if (f.back() && !both) ctx.fillStyle(col(P.back));
  else {
    Fold::Aff s; s.a = unit; s.d = unit; s.e = ox; s.f = oy;
    ctx.fillStyle(patternFor(paper, f.map.then(s)));
  }
  ctx.fill();
  // light falls from the upper left: facets that lie on top are a little lighter, deeper ones darker
  float sh = f.shade;
  if (sh > 0.001f) { ctx.fillStyle(rgba(255, 252, 240, std::min(0.22f, sh * 0.8f))); ctx.fill(); }
  else if (sh < -0.001f) { ctx.fillStyle(rgba(20, 16, 10, std::min(0.35f, -sh))); ctx.fill(); }
  ctx.strokeStyle(rgba(70, 50, 36, 0.38f)); ctx.lineWidth(1.1); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
  ctx.restore();
}
void sheet(Canvas& ctx, const Fold::Sheet& s, int paper, float ox, float oy, float unit, float alpha, bool shadow) {
  if (shadow) {
    ctx.save();
    for (int k = 0; k < 3; k++) {
      float d = 3.f + k * 3.f;
      ctx.fillStyle(rgba(40, 28, 16, 0.07f * alpha));
      for (auto& f : s.f) {
        ctx.beginPath();
        for (size_t i = 0; i < f.cur.size(); i++) {
          float x = ox + (float)f.cur[i].x * unit + d, y = oy + (float)f.cur[i].y * unit + d * 1.3f;
          if (i == 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
        }
        ctx.closePath(); ctx.fill();
      }
    }
    ctx.restore();
  }
  for (auto& f : s.f) facet(ctx, f, paper, ox, oy, unit, alpha);
}

/* ---------- a paper crane in flight (side view): body, neck with head, tail and two wings ---------- */
static void poly(Canvas& ctx, std::initializer_list<Fold::V2> pts, const Fold::Aff& m) {
  ctx.beginPath();
  bool first = true;
  for (auto& p : pts) { Fold::V2 q = m(p); if (first) ctx.moveTo(q.x, q.y); else ctx.lineTo(q.x, q.y); first = false; }
  ctx.closePath();
}
void paperCrane(Canvas& ctx, float x, float y, float size, int paper, float flap, float dir, float tilt, float alpha) {
  if (alpha <= 0.01f) return;
  const PaperDef& P = PAPER[(paper % PAPERS + PAPERS) % PAPERS];
  // model space: the crane is about 1 wide; local -> screen
  Fold::Aff m;
  double c = std::cos(tilt), s = std::sin(tilt);
  m.a = c * size * dir; m.b = s * size * dir; m.c = -s * size; m.d = c * size; m.e = x; m.f = y;
  // the pattern runs over the model as on a sheet of its own (two repeats across the wings)
  Fold::Aff pm; pm.a = 0.5; pm.d = 0.5;
  BLPattern pat = patternFor(paper, pm.then(m));
  // wings: the tip swings from high up (flap 0) to below the body (flap 0.5) and back
  float beat = 0.5f - 0.5f * std::cos(flap * U::TAU);  // 0 up .. 1 down
  double angFar = -1.78 + beat * 1.95, angNear = -1.62 + beat * 2.2;
  Fold::V2 r1{-0.15, -0.02}, r2{0.15, -0.02};
  auto tip = [&](double a, double l) { return Fold::V2{0.02 + std::cos(a) * l, -0.02 + std::sin(a) * l}; };
  Fold::V2 tf = tip(angFar, 0.52), tn = tip(angNear, 0.58);
  ctx.save();
  ctx.globalAlpha(ctx.globalAlpha() * alpha);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND);
  ctx.lineWidth(std::max(0.6, size * 0.01));
  BLRgba32 edge = rgba(40, 30, 24, 0.5f);
  auto fillPoly = [&](std::initializer_list<Fold::V2> pts, float dark) {
    poly(ctx, pts, m); ctx.fillStyle(pat); ctx.fill();
    if (dark > 0) { ctx.fillStyle(rgba(10, 12, 24, dark)); ctx.fill(); } else if (dark < 0) { ctx.fillStyle(rgba(255, 250, 240, -dark)); ctx.fill(); }
    ctx.strokeStyle(edge); ctx.stroke();
  };
  // far wing, in shadow; its crease
  fillPoly({r1, tf, r2}, 0.3f);
  // tail and neck rise from the body; the head bends forward
  fillPoly({{-0.21, 0.02}, {-0.54, -0.34}, {-0.07, 0.08}}, 0.14f);
  fillPoly({{0.07, 0.08}, {0.44, -0.36}, {0.21, 0.02}}, 0.04f);
  fillPoly({{0.405, -0.315}, {0.44, -0.36}, {0.585, -0.25}}, 0.16f);
  // body: a diamond, darker below the crease
  fillPoly({{-0.23, 0.02}, {0.0, -0.06}, {0.23, 0.02}, {0.0, 0.13}}, 0);
  poly(ctx, {{-0.23, 0.02}, {0.23, 0.02}, {0.0, 0.13}}, m); ctx.fillStyle(rgba(10, 12, 24, 0.16f)); ctx.fill();
  // near wing, lit, with its middle crease
  fillPoly({r1, tn, r2}, -0.08f);
  Fold::V2 mid{0.0, -0.02};
  poly(ctx, {mid, tn, r2}, m); ctx.fillStyle(rgba(10, 12, 24, 0.12f)); ctx.fill();
  ctx.restore();
  (void)P;
}

/* ---------- the garlands ---------- */
void hangingCrane(Canvas& ctx, float x, float y, float sz, int paper, float sway) {
  const PaperDef& P = PAPER[(paper % PAPERS + PAPERS) % PAPERS];
  Fold::Aff m;
  double c = std::cos(sway), s = std::sin(sway);
  m.a = c * sz; m.b = s * sz; m.c = -s * sz; m.d = c * sz; m.e = x; m.f = y;
  Rgb main = paper == 9 ? P.b : P.a, light = paper == 9 ? P.c : P.c;
  // seen from below: a diamond body with the wings spread to both sides
  poly(ctx, {{-0.5, -0.05}, {0, -0.3}, {0.5, -0.05}, {0, 0.12}}, m); ctx.fillStyle(col(main)); ctx.fill();
  poly(ctx, {{-0.5, -0.05}, {0, 0.12}, {0.5, -0.05}}, m); ctx.fillStyle(col(light, 0.55f)); ctx.fill();
  poly(ctx, {{-0.12, 0}, {0, 0.5}, {0.12, 0}}, m); ctx.fillStyle(col(main)); ctx.fill();
}
static std::map<std::string, std::pair<double, BLImage>> garlandCache;
void garland(Canvas& ctx, float t, float x0, float x1, int strings, int first, int total) {
  PROF("garland");
  // drawn once into a picture at the size of the screen; redrawn when the number of cranes changes
  double s = ctx.scale();
  char key[64]; std::snprintf(key, sizeof key, "%d|%d|%d|%.0f|%.0f", strings, first, total, x0, x1);
  auto& c = garlandCache[std::to_string(strings) + "/" + std::to_string((int)x0)];
  static std::map<std::string, std::string> keys;
  std::string& k = keys[std::to_string(strings) + "/" + std::to_string((int)x0)];
  const float top = 36, pitch = 15.5f;
  float y1 = top + 25 * pitch + 30;
  if (c.first != s || k != key) {
    int w = (int)std::ceil((x1 - x0 + 24) * s), h = (int)std::ceil((y1 + 10) * s);
    c.second.create(std::max(1, w), std::max(1, h), BL_FORMAT_PRGB32);
    BLContext g(c.second);
    g.set_comp_op(BL_COMP_OP_SRC_COPY); g.fill_all(BLRgba32(0)); g.set_comp_op(BL_COMP_OP_SRC_OVER);
    g.end();
    Canvas cv;
    cv.begin(c.second, s, 0);
    cv.translate(12 - x0, 0);
    for (int i = 0; i < strings; i++) {
      float x = strings > 1 ? x0 + (x1 - x0) * i / (strings - 1) : (x0 + x1) / 2;
      int n0 = first + i * 25;
      int have = std::max(0, std::min(25, total - n0));
      float yEnd = have > 0 ? top + have * pitch : top + 8;
      cv.strokeStyle(rgba(255, 246, 226, have > 0 ? 0.55f : 0.18f)); cv.lineWidth(0.9);
      cv.beginPath(); cv.moveTo(x, 18); cv.lineTo(x, yEnd); cv.stroke();
      for (int j = 0; j < have; j++) {
        float sway = (float)(U::hash(n0 + j, 5) - 0.5) * 0.5f;
        hangingCrane(cv, x + (float)(U::hash(n0 + j, 9) - 0.5) * 1.5f, top + (j + 0.5f) * pitch, 13.5f, Senbazuru::patternOf(n0 + j), sway);
      }
      if (have == 25) {  // a tassel at the end of a full string
        cv.fillStyle(rgba(212, 60, 52, 0.95f)); cv.beginPath(); cv.moveTo(x - 3, yEnd + 2); cv.lineTo(x + 3, yEnd + 2); cv.lineTo(x + 2, yEnd + 16); cv.lineTo(x - 2, yEnd + 16); cv.closePath(); cv.fill();
        cv.fillStyle(rgba(240, 196, 80, 1)); cv.beginPath(); cv.arc(x, yEnd + 2, 2.6, 0, U::TAU); cv.fill();
      }
    }
    cv.end();
    c.first = s; k = key;
  }
  // the whole curtain sways very gently
  double dx = std::sin(t * 0.6) * 1.2;
  const BLMatrix2D& m = ctx.c.final_transform();
  blitDevice(ctx, c.second, m.m00 * (x0 - 12 + dx) + m.m20, m.m21);
}

/* ---------- effects ---------- */
struct Fx { float x, y, vx, vy, life, max, r, rot, vr; Rgb c; int kind; std::string s; float size; };
static std::vector<Fx> fx;
void burst(float x, float y, Rgb c, int n, float speed) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(0.3f, 1) * speed;
    Fx f{}; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 20; f.max = U::rand(0.5f, 0.9f); f.r = U::rand(1.5f, 3.5f); f.c = c; f.kind = 0;
    fx.push_back(f);
  }
}
void petals(float x, float y, Rgb c, int n) {
  for (int i = 0; i < n; i++) {
    float a = U::rand(U::TAU), v = U::rand(30, 110);
    Fx f{}; f.x = x + U::rand(-10, 10); f.y = y + U::rand(-8, 8); f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 40; f.max = U::rand(1.4f, 2.4f);
    f.r = U::rand(3, 6); f.rot = U::rand(U::TAU); f.vr = U::rand(-6, 6); f.c = c; f.kind = 1;
    fx.push_back(f);
  }
}
void floatText(float x, float y, const std::string& s, Rgb c, float size) {
  Fx f{}; f.x = x; f.y = y; f.vy = -30; f.max = 1.7f; f.c = c; f.kind = 2; f.s = s; f.size = size;
  fx.push_back(f);
}
void fxClear() { fx.clear(); }
void fxUpdate(float dt, float windX) {
  for (size_t i = 0; i < fx.size();) {
    Fx& f = fx[i];
    f.life += dt;
    if (f.life >= f.max) { fx[i] = fx.back(); fx.pop_back(); continue; }
    if (f.kind == 0) { f.x += f.vx * dt; f.y += f.vy * dt; f.vx *= 0.95f; f.vy = f.vy * 0.95f + 40 * dt; }
    else if (f.kind == 1) { f.vx += (windX - f.vx) * 0.8f * dt; f.x += f.vx * dt; f.y += f.vy * dt; f.vy = f.vy * 0.97f + 50 * dt; f.rot += f.vr * dt; }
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
      ctx.save(); ctx.translate(f.x, f.y); ctx.rotate(f.rot); ctx.scale(1, 0.4 + 0.6 * std::fabs(std::sin(f.rot * 1.3)));
      ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, a * 2.5f)));
      ctx.beginPath(); ctx.moveTo(-f.r, 0); ctx.lineTo(0, -f.r * 0.8); ctx.lineTo(f.r, 0); ctx.lineTo(0, f.r * 0.8); ctx.closePath(); ctx.fill();
      ctx.restore();
    } else {
      ctx.save();
      ctx.font(800, f.size, Family::Sans); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
      ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(4); ctx.strokeStyle(rgba(30, 22, 16, std::min(0.8f, a * 2)));
      ctx.strokeText(f.s, f.x, f.y); ctx.fillStyle(rgba(f.c.r, f.c.g, f.c.b, std::min(1.f, a * 2.5f))); ctx.fillText(f.s, f.x, f.y);
      ctx.restore();
    }
  }
  ctx.restore();
}
}  // namespace Gfx
}  // namespace PC
