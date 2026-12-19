// FEATHER FRENZY (native): drawing helpers, UI widgets and landscape painting tools (js/draw.js).
#include <map>
#include "game.h"

namespace FF {
U::Rng drawRng(0x5eed1234u);
namespace D {
const char* OUT = "#231a12";

static void fs(Canvas& c, const Col& fill, const Col& stroke, float lw) {
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.arc(x, y, std::max(0.1f, r), 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void ellipse(Canvas& c, float x, float y, float rx, float ry, Col fill, Col stroke, float lw, float rot) {
  c.beginPath(); c.ellipse(x, y, std::max(0.1f, rx), std::max(0.1f, ry), rot, 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.roundRect(x, y, w, h, r);
  fs(c, fill, stroke, lw);
}
void poly(Canvas& c, const std::vector<float>& pts, Col fill, Col stroke, float lw) {
  c.beginPath(); c.moveTo(pts[0], pts[1]);
  for (size_t i = 2; i + 1 < pts.size(); i += 2) c.lineTo(pts[i], pts[i + 1]);
  c.closePath();
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.lineJoin(BL_STROKE_JOIN_ROUND); c.stroke(); }
}
void poly(Canvas& c, std::initializer_list<float> pts, Col fill, Col stroke, float lw) { poly(c, std::vector<float>(pts), fill, stroke, lw); }
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col, float lw) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(lw); c.strokeStyle(col.v); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
}

TextOpt body(int weight) { TextOpt o; o.outline = false; o.font = Family::Body; o.weight = weight; return o; }
TextOpt plain() { TextOpt o; o.outline = false; return o; }
TextOpt outlined(float lw, const char* oc) { TextOpt o; o.lw = lw; o.oc = oc; return o; }
void text(Canvas& c, const Str& s, float x, float y, float size, Col col, Align align, TextOpt opt) {
  c.font(opt.font == Family::Body ? opt.weight : 400, size, opt.font);
  c.textAlign(align); c.textBaseline(opt.base);
  if (opt.outline) {
    c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(opt.lw > 0 ? opt.lw : std::max(3.f, size * 0.16f)); c.strokeStyle(opt.oc);
    c.strokeText(s, x, y);
  }
  c.fillStyle(col.v); c.fillText(s, x, y);
}
float para(Canvas& c, const Str& s, float x, float y, float w, float size, Col col, float lh) {
  c.font(700, size, Family::Body); c.textAlign(Align::Left); c.textBaseline(Baseline::Top); c.fillStyle(col.v);
  float yy = y;
  size_t a = 0;
  while (a <= s.size()) {
    size_t nl = s.find('\n', a);
    Str par = s.substr(a, nl == Str::npos ? Str::npos : nl - a);
    Str line;
    size_t b = 0;
    while (b <= par.size()) {
      size_t sp = par.find(' ', b);
      Str word = par.substr(b, sp == Str::npos ? Str::npos : sp - b);
      Str test = line.empty() ? word : line + " " + word;
      if (c.measureText(test) > w && !line.empty()) { c.fillText(line, x, yy); yy += size * lh; line = word; }
      else line = test;
      if (sp == Str::npos) break;
      b = sp + 1;
    }
    c.fillText(line, x, yy); yy += size * lh;
    if (nl == Str::npos) break;
    a = nl + 1;
  }
  return yy;
}

/* ---------- UI widgets ---------- */
// wooden sign button
void button(Canvas& c, const Btn& b, bool hover, Col color, bool disabled, float size) {
  float x = b.x, y = b.y, w = b.w, h = b.h;
  Col col = disabled ? Col("#7d776a") : color.on ? color : Col("#3f6e3a");
  c.save();
  if (hover && !disabled) { c.translate(x + w / 2, y + h / 2); c.scale(1.04, 1.04); c.translate(-(x + w / 2), -(y + h / 2)); }
  rr(c, x + 3, y + 5, w, h, 12, "rgba(0,0,0,0.32)", nullptr, 0);
  rr(c, x, y, w, h, 12, col, "#1f160c", 3);
  rr(c, x + 5, y + 5, w - 10, h - 10, 8, nullptr, hover && !disabled ? "#ffe9a8" : "rgba(255,240,200,0.45)", 2);
  text(c, b.label, x + w / 2, y + h / 2 + 2, size > 0 ? size : std::min(30.f, h * 0.5f), disabled ? "#d8d2c4" : "#fff6dc");
  c.restore();
}
// The tartan border is clipped to a rounded rectangle in the browser. Blend2D clips to rectangles only, so the stripes
// are painted into a picture of the panel's size once, cut to the rounded shape and then drawn at 35 % opacity.
// (at the resolution of the screen, k pixels per logical pixel)
static std::map<std::tuple<int, int, int>, std::unique_ptr<Img>> tartans;
static const Img& tartan(float w, float h, double k) {
  auto key = std::make_tuple((int)std::lround(w), (int)std::lround(h), (int)std::lround(k * 1000));
  auto it = tartans.find(key);
  if (it != tartans.end()) return *it->second;
  if (tartans.size() > 40) tartans.clear();
  auto im = std::make_unique<Img>();
  int lw = std::get<0>(key), lh = std::get<1>(key);
  im->img.create((int)std::lround(lw * k), (int)std::lround(lh * k), BL_FORMAT_PRGB32);
  im->w = (float)lw; im->h = (float)lh;
  Canvas g;
  g.begin(im->img, k, 0);
  g.c.clear_all();
  g.fillStyle("#2c4a2a");
  for (float i = -h; i < w; i += 22) g.fillRect(i, 0, 6, h);
  for (float j = 0; j < h; j += 22) g.fillRect(0, j, w, 6);
  g.comp(Comp::DestinationIn);
  g.fillStyle(BLRgba32(0xFFFFFFFF));
  g.beginPath(); g.roundRect(3, 3, w - 6, h - 6, 15); g.fill();
  g.end();
  return *(tartans[key] = std::move(im));
}
void panel(Canvas& c, float x, float y, float w, float h, const char* col) {
  rr(c, x + 5, y + 8, w, h, 18, "rgba(0,0,0,0.35)", nullptr, 0);
  rr(c, x, y, w, h, 18, "#7b2b25", OUT, 4);
  c.save();
  c.globalAlpha(c.globalAlpha() * 0.35);
  c.drawImage(tartan(w, h, c.scale()), x, y, w, h);
  c.restore();
  rr(c, x + 12, y + 12, w - 24, h - 24, 12, col, "#5d2a17", 2.5f);
}

/* ---------- landscape painting ---------- */
// a ridge line from the sum of a few sine waves; fills down to the bottom
YAt ridge(Canvas& c, float x0, float x1, float base, float amp, uint32_t seed, Col fill, Col edge, float edgeW) {
  U::Rng r(seed);
  float ph[3], fr[3];
  for (float& p : ph) p = r() * 9;
  fr[0] = 0.0021f + r() * 0.001f; fr[1] = 0.0057f + r() * 0.002f; fr[2] = 0.013f + r() * 0.004f;
  YAt yAt = [=](float x) { return base - amp * (0.55f * std::sin(x * fr[0] + ph[0]) + 0.3f * std::sin(x * fr[1] + ph[1]) + 0.15f * std::sin(x * fr[2] + ph[2])); };
  c.beginPath(); c.moveTo(x0, H);
  for (float x = x0; x <= x1 + 8; x += 8) c.lineTo(x, yAt(x));
  c.lineTo(x1, H); c.closePath();
  c.fillStyle(fill.v); c.fill();
  if (edge.on) { c.lineWidth(edgeW); c.strokeStyle(edge.v); c.stroke(); }
  return yAt;
}
void vgrad(Canvas& c, float x, float y, float w, float h, const std::vector<const char*>& stops) {
  Grad g = linear(0, y, 0, y + h);
  for (size_t i = 0; i < stops.size(); i++) g.stop((double)i / (stops.size() - 1), stops[i]);
  c.fillStyle(g); c.fillRect(x, y, w, h);
}
void pine(Canvas& c, float x, float y, float h, const char* col, const char* snow) {
  c.fillStyle("#5a3d24"); c.fillRect(x - h * 0.035f, y - h * 0.18f, h * 0.07f, h * 0.2f);
  for (int i = 0; i < 4; i++) {
    float ty = y - h * 0.15f - i * h * 0.2f, w = h * (0.34f - i * 0.065f);
    c.beginPath(); c.moveTo(x - w, ty); c.lineTo(x, ty - h * 0.38f); c.lineTo(x + w, ty); c.closePath();
    c.fillStyle(col); c.fill();
    c.beginPath(); c.moveTo(x, ty - h * 0.38f); c.lineTo(x + w, ty); c.lineTo(x + w * 0.2f, ty); c.closePath();
    c.fillStyle("rgba(0,0,0,0.15)"); c.fill();
    if (snow) {
      c.beginPath(); c.moveTo(x - w * 0.55f, ty - h * 0.12f); c.lineTo(x, ty - h * 0.38f); c.lineTo(x + w * 0.55f, ty - h * 0.12f);
      c.quadraticCurveTo(x, ty - h * 0.2f, x - w * 0.55f, ty - h * 0.12f); c.fillStyle(snow); c.fill();
    }
  }
}
void tree(Canvas& c, float x, float y, float r, const char* col, const char* trunk, uint32_t seed) {
  c.fillStyle(trunk);
  c.beginPath(); c.moveTo(x - r * 0.12f, y); c.lineTo(x - r * 0.08f, y - r * 1.2f); c.lineTo(x + r * 0.08f, y - r * 1.2f); c.lineTo(x + r * 0.14f, y); c.fill();
  U::Rng rnd(seed);
  float bl[7][3];
  for (auto& b : bl) { b[0] = x + (rnd() - 0.5f) * r * 1.3f; b[1] = y - r * 1.5f + (rnd() - 0.5f) * r * 0.9f; b[2] = r * (0.45f + rnd() * 0.3f); }
  for (auto& b : bl) { c.beginPath(); c.arc(b[0], b[1], b[2], 0, U::TAU); c.fillStyle(col); c.fill(); }
  for (auto& b : bl) { c.beginPath(); c.arc(b[0] - b[2] * 0.25f, b[1] - b[2] * 0.3f, b[2] * 0.5f, 0, U::TAU); c.fillStyle("rgba(255,255,200,0.12)"); c.fill(); }
}
void cloud(Canvas& c, float x, float y, float s, const char* col) {
  c.fillStyle(col);
  static const float P[5][3] = {{0, 0, 40}, {38, -14, 34}, {74, 2, 36}, {30, 14, 34}, {-34, 10, 28}};
  for (auto& p : P) { c.beginPath(); c.arc(x + p[0] * s, y + p[1] * s, p[2] * s, 0, U::TAU); c.fill(); }
}
void tufts(Canvas& c, float x0, float x1, float y0, float y1, const char* col, uint32_t seed, int n, float h) {
  U::Rng r(seed);
  c.strokeStyle(col); c.lineWidth(2); c.lineCap(BL_STROKE_CAP_ROUND);
  for (int i = 0; i < n; i++) {
    float x = x0 + r() * (x1 - x0), y = y0 + r() * (y1 - y0), k = 0.6f + (y - y0) / std::max(1.f, y1 - y0) * 0.8f;
    c.beginPath();
    for (int j = -1; j <= 1; j++) { c.moveTo(x + j * 3 * k, y); c.quadraticCurveTo(x + j * 5 * k, y - h * 0.6f * k, x + j * 7 * k, y - h * k); }
    c.stroke();
  }
}
void dots(Canvas& c, float x0, float x1, float y0, float y1, const std::vector<const char*>& cols, uint32_t seed, int n, float r0, float r1) {
  U::Rng r(seed);
  for (int i = 0; i < n; i++) {
    c.fillStyle(cols[i % cols.size()]);
    float x = x0 + r() * (x1 - x0), y = y0 + r() * (y1 - y0), rad = r0 + r() * (r1 - r0);
    c.beginPath(); c.arc(x, y, rad, 0, U::TAU); c.fill();
  }
}
void rock(Canvas& c, float x, float y, float w, float h, const char* col) {
  c.beginPath(); c.moveTo(x - w / 2, y); c.quadraticCurveTo(x - w / 2, y - h, x - w * 0.1f, y - h); c.quadraticCurveTo(x + w / 2, y - h * 1.05f, x + w / 2, y); c.closePath();
  c.fillStyle(col); c.fill();
  c.beginPath(); c.moveTo(x, y); c.quadraticCurveTo(x + w * 0.45f, y - h * 0.9f, x + w / 2, y); c.fillStyle("rgba(0,0,0,0.15)"); c.fill();
}
void bush(Canvas& c, float x, float y, float r, const char* col) {
  static const float P[5][3] = {{-0.6f, 0, 0.6f}, {0.6f, 0, 0.62f}, {0, -0.35f, 0.75f}, {-0.25f, 0.05f, 0.7f}, {0.3f, -0.05f, 0.7f}};
  for (auto& p : P) { c.beginPath(); c.arc(x + p[0] * r, y - r * 0.5f + p[1] * r, r * p[2], 0, U::TAU); c.fillStyle(col); c.fill(); }
  c.beginPath(); c.arc(x - r * 0.2f, y - r * 0.85f, r * 0.35f, 0, U::TAU); c.fillStyle("rgba(255,255,210,0.12)"); c.fill();
}
void house(Canvas& c, float x, float y, float w, float h, const char* wall, const char* roof, HouseOpt o) {
  c.fillStyle(wall); c.fillRect(x, y - h, w, h);
  c.fillStyle("rgba(0,0,0,0.12)"); c.fillRect(x + w * 0.7f, y - h, w * 0.3f, h);
  c.beginPath(); c.moveTo(x - w * 0.08f, y - h); c.lineTo(x + w / 2, y - h - w * o.pitch); c.lineTo(x + w * 1.08f, y - h); c.closePath(); c.fillStyle(roof); c.fill();
  if (o.windows) {
    c.fillStyle(o.lit ? "#ffd970" : "#3a4a5a");
    int n = std::max(1, (int)std::floor(w / 46));
    for (int i = 0; i < n; i++) c.fillRect(x + (i + 0.5f) * (w / n) - 9, y - h * 0.72f, 18, 20);
  }
  if (o.door) { c.fillStyle("#4a2e1a"); c.fillRect(x + w * 0.42f, y - h * 0.42f, w * 0.16f, h * 0.42f); }
}
void fence(Canvas& c, float x0, float x1, float y, float h, const char* col) {
  c.fillStyle(col);
  for (float x = x0; x < x1; x += 46) c.fillRect(x, y - h, 8, h);
  c.fillRect(x0, y - h * 0.8f, x1 - x0, 6); c.fillRect(x0, y - h * 0.38f, x1 - x0, 6);
}
void crosshair(Canvas& c, float x, float y, float s, float, const char* col) {
  c.save(); c.translate(x, y);
  c.lineWidth(4); c.strokeStyle("rgba(0,0,0,0.6)");
  c.beginPath(); c.arc(0, 0, 22 * s, 0, U::TAU);
  c.moveTo(-34 * s, 0); c.lineTo(-10 * s, 0); c.moveTo(34 * s, 0); c.lineTo(10 * s, 0); c.moveTo(0, -34 * s); c.lineTo(0, -10 * s); c.moveTo(0, 34 * s); c.lineTo(0, 10 * s);
  c.stroke();
  c.lineWidth(2); c.strokeStyle(col); c.stroke();
  c.fillStyle("#ff3a2a"); c.beginPath(); c.arc(0, 0, 2.5f, 0, U::TAU); c.fill();
  c.restore();
}
void hand(Canvas& c, float x, float y) { poly(c, {x, y, x + 6, y + 22, x + 11, y + 16, x + 18, y + 28, x + 23, y + 25, x + 16, y + 13, x + 24, y + 11}, "#fff", "#000", 2); }
void shell(Canvas& c, float x, float y, float s, bool spent) {
  c.save(); c.translate(x, y); c.scale(s, s);
  rr(c, -9, -30, 18, 40, 4, spent ? "#5a2a24" : "#c8322a", OUT, 2);
  rr(c, -10, 8, 20, 12, 3, spent ? "#6a5a30" : "#e3b23c", OUT, 2);
  if (!spent) rr(c, -6, -26, 4, 30, 2, "rgba(255,255,255,0.3)", nullptr, 0);
  c.restore();
}
}  // namespace D
}  // namespace FF
