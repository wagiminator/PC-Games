// MOSSLING MARCH (native): drawing helpers and UI widgets – wooden boards, leafy buttons, sliders (js/draw.js).
#include <map>
#include "game.h"

namespace ML {
namespace C {
const char *cream = "#fff3d6", *ink = "#2b1a0e", *wood = "#7a4e2c", *woodD = "#5a361c", *woodL = "#9a6a3e", *leaf = "#5fae3a", *leafD = "#3d7d24",
           *leafL = "#8fd463", *gold = "#ffd34a", *red = "#e8553a", *dim = "#d8c4a0", *faint = "#8a7558", *sky = "#7ec8f0";
}
namespace D {
static void fs(Canvas& c, const Col& fill, const Col& stroke, float lw) {
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.arc(x, y, std::max(0.1f, r), 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke, float lw) {
  c.beginPath(); c.roundRect(x, y, w, h, r);
  fs(c, fill, stroke, lw);
}
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col, float lw) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(lw); c.strokeStyle(col.v); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
}
TextOpt w(int weight, float lw, const char* oc) { TextOpt o; o.weight = weight; o.lw = lw; o.oc = oc; return o; }
void text(Canvas& c, const Str& s, float x, float y, float size, Col col, Align align, TextOpt opt) {
  c.font(opt.weight, size, Family::Comic);
  c.textAlign(align); c.textBaseline(opt.base);
  if (opt.lw > 0) { c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(opt.lw); c.strokeStyle(opt.oc ? opt.oc : C::ink); c.strokeText(s, x, y); }
  c.fillStyle(col.v); c.fillText(s, x, y);
}
float measure(Canvas& c, const Str& s, float size, int weight) { c.font(weight, size, Family::Comic); return (float)c.measureText(s); }
Strs wrap(Canvas& c, const Str& s, float size, float w, int weight) {
  c.font(weight, size, Family::Comic);
  Strs out;
  size_t a = 0;
  while (a <= s.size()) {
    size_t nl = s.find('\n', a);
    Str par = s.substr(a, nl == Str::npos ? Str::npos : nl - a);
    Str line;
    size_t b = 0;
    while (b <= par.size()) {
      size_t sp = par.find(' ', b);
      Str word = par.substr(b, sp == Str::npos ? Str::npos : sp - b);
      Str t = line.empty() ? word : line + " " + word;
      if (c.measureText(t) > w && !line.empty()) { out.push_back(line); line = word; } else line = t;
      if (sp == Str::npos) break;
      b = sp + 1;
    }
    out.push_back(line);
    if (nl == Str::npos) break;
    a = nl + 1;
  }
  return out;
}
float para(Canvas& c, const Str& s, float x, float y, float size, float w, Col col, float lh, int weight) {
  Strs lines = wrap(c, s, size, w, weight);
  TextOpt o; o.base = Baseline::Top; o.weight = weight;
  for (size_t i = 0; i < lines.size(); i++) text(c, lines[i], x, y + i * size * lh, size, col, Align::Left, o);
  return lines.size() * size * lh;
}

// The planks of a board are clipped to its rounded shape in the browser; here they are painted into a picture of the
// board's size, cut to the rounded shape once, and drawn on top.
// (at the resolution of the screen, k pixels per logical pixel)
static std::map<std::tuple<int, int, int>, std::unique_ptr<Img>> planks;
static const Img& plankLayer(float w, float h, double k) {
  auto key = std::make_tuple((int)std::lround(w), (int)std::lround(h), (int)std::lround(k * 1000));
  auto it = planks.find(key);
  if (it != planks.end()) return *it->second;
  if (planks.size() > 40) planks.clear();
  auto im = std::make_unique<Img>();
  int lw = std::get<0>(key), lh = std::get<1>(key);
  im->img.create((int)std::lround(lw * k), (int)std::lround(lh * k), BL_FORMAT_PRGB32);
  im->w = (float)lw; im->h = (float)lh;
  Canvas g;
  g.begin(im->img, k, 0);
  g.c.clear_all();
  for (float py = 34; py < h; py += 34) line(g, 0, py, w, py, "rgba(40,20,8,0.35)", 2);
  for (float py = 4; py < h; py += 34) { g.fillStyle("rgba(255,220,170,0.08)"); g.fillRect(0, py, w, 10); }
  g.comp(Comp::DestinationIn);
  g.fillStyle(BLRgba32(0xFFFFFFFF));
  g.beginPath(); g.roundRect(2, 2, w - 4, h - 4, 14); g.fill();
  g.end();
  return *(planks[key] = std::move(im));
}
// a wooden board with planks and nails
void board(Canvas& c, float x, float y, float w, float h, const Str& title, float tsize) {
  rr(c, x + 4, y + 6, w, h, 16, "rgba(0,0,0,0.3)", nullptr);
  rr(c, x, y, w, h, 16, C::wood, C::ink, 4);
  c.drawImage(plankLayer(w, h, c.scale()), x, y, w, h);
  const float N[4][2] = {{x + 14, y + 14}, {x + w - 14, y + 14}, {x + 14, y + h - 14}, {x + w - 14, y + h - 14}};
  for (auto& n : N) circle(c, n[0], n[1], 3.5f, "#c9b28a", C::ink, 1.5f);
  if (!title.empty()) text(c, title, x + w / 2, y + 34, tsize, C::cream, Align::Center, D::w(700, 6));
}
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o) {
  bool dis = o.disabled, on = o.on;
  const char* base = dis ? "#8a8070" : o.color ? o.color : C::leaf;
  const char* dark = dis ? "#6a6050" : o.dark ? o.dark : C::leafD;
  float press = on ? 3 : 0, r = std::min(16.f, b.h / 2.6f);
  rr(c, b.x, b.y + 5, b.w, b.h, r, dark, C::ink, 3);
  rr(c, b.x, b.y + press, b.w, b.h - 2, r, on ? dark : hover && !dis ? "#79c94f" : base, C::ink, 3);
  if (!on) { c.fillStyle("rgba(255,255,255,0.18)"); c.fillRect(b.x + 10, b.y + 5, b.w - 20, 5); }
  float size = o.size > 0 ? o.size : std::min(28.f, b.h * 0.48f);
  if (!b.label.empty()) text(c, b.label, b.x + b.w / 2, b.y + b.h / 2 + press, size, dis ? "#c8c0b0" : C::cream, Align::Center, D::w(700, 5));
}
void slider(Canvas& c, float x, float y, float w, float v, const Str& label, bool hover) {
  text(c, label, x, y - 18, 24, C::cream, Align::Left, D::w(700, 5));
  rr(c, x, y + 2, w, 12, 6, C::woodD, C::ink, 3);
  rr(c, x, y + 2, std::max(12.f, w * v), 12, 6, C::leaf, C::ink, 3);
  circle(c, x + w * v, y + 8, 14, hover ? "#ffe680" : C::gold, C::ink, 3);
  text(c, std::to_string((int)std::lround(v * 100)) + "%", x + w + 28, y + 8, 22, C::cream, Align::Left, D::w(700, 5));
}
// pointer for keyboard and gamepad
// the pointer of the native version: cream with a moss-green stripe, an ink outline and a soft shadow; also drawn for
// keyboard and gamepad in place of the browser's small arrow
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2.5, 3); shape(); c.fillStyle("rgba(0,0,0,0.35)"); c.fill(); c.restore();
  shape(); c.fillStyle(C::cream); c.fill();
  c.beginPath(); c.moveTo(4.6, 9); c.lineTo(4.6, 19.5); c.lineCap(BL_STROKE_CAP_ROUND); c.lineWidth(3); c.strokeStyle(C::leaf); c.stroke();
  shape(); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle(C::ink); c.stroke();
  c.restore();
}
void hand(Canvas& c, float x, float y) { pointer(c, x, y); }
// the selection frame of the play field
void crosshair(Canvas& c, float x, float y, bool hot) {
  float k = hot ? 15 : 12, q = 6;
  c.strokeStyle(hot ? "#ffffff" : "rgba(255,255,255,0.85)"); c.lineWidth(hot ? 3 : 2);
  const int S[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
  for (auto& s : S) {
    c.beginPath(); c.moveTo(x + s[0] * k, y + s[1] * (k - q)); c.lineTo(x + s[0] * k, y + s[1] * k); c.lineTo(x + s[0] * (k - q), y + s[1] * k); c.stroke();
  }
  if (!hot) { c.fillStyle("#fff"); c.fillRect(x - 1, y - 1, 2, 2); }
}

/* ---------- convex clipping ---------- */
Poly ellipsePoly(double cx, double cy, double rx, double ry, double rot, double a0, double a1, int n) {
  Poly p;
  double cr = std::cos(rot), sr = std::sin(rot);
  for (int i = 0; i <= n; i++) {
    double a = a0 + (a1 - a0) * i / n, x = std::cos(a) * rx, y = std::sin(a) * ry;
    p.push_back(BLPoint(cx + x * cr - y * sr, cy + x * sr + y * cr));
  }
  return p;
}
// Sutherland–Hodgman: the subject clipped against each edge of the convex clip polygon (either winding)
Poly clipConvex(const Poly& subject, const Poly& clip) {
  if (clip.size() < 3) return {};
  double area = 0;
  for (size_t i = 0; i < clip.size(); i++) { const BLPoint &a = clip[i], &b = clip[(i + 1) % clip.size()]; area += a.x * b.y - b.x * a.y; }
  double sgn = area >= 0 ? 1 : -1;
  Poly out = subject;
  for (size_t i = 0; i < clip.size() && !out.empty(); i++) {
    BLPoint a = clip[i], b = clip[(i + 1) % clip.size()];
    auto inside = [&](const BLPoint& p) { return sgn * ((b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x)) >= 0; };
    auto cross = [&](const BLPoint& p, const BLPoint& q) {
      double dx = q.x - p.x, dy = q.y - p.y, ex = b.x - a.x, ey = b.y - a.y;
      double den = dx * ey - dy * ex;
      double t = den == 0 ? 0 : ((a.x - p.x) * ey - (a.y - p.y) * ex) / den;
      return BLPoint(p.x + dx * t, p.y + dy * t);
    };
    Poly in = out;
    out.clear();
    for (size_t j = 0; j < in.size(); j++) {
      const BLPoint& p = in[j];
      const BLPoint& q = in[(j + 1) % in.size()];
      bool pi = inside(p), qi = inside(q);
      if (pi) out.push_back(p);
      if (pi != qi) out.push_back(cross(p, q));
    }
  }
  return out;
}
void fillPoly(Canvas& c, const Poly& p) {
  if (p.size() < 3) return;
  c.beginPath(); c.moveTo(p[0].x, p[0].y);
  for (size_t i = 1; i < p.size(); i++) c.lineTo(p[i].x, p[i].y);
  c.closePath(); c.fill();
}
}  // namespace D
}  // namespace ML
