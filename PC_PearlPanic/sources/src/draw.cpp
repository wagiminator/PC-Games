// PEARL PANIC (native): drawing helpers and UI widgets – glassy panels, coral buttons (js/draw.js).
#include "game.h"
#include "input.h"

namespace PP {
namespace C {
const char *ink = "#0b2a3a", *paper = "#f4fbff", *cream = "#f4fbff", *gold = "#ffd65a", *red = "#ff6a5a", *dim = "#a8d4e4", *faint = "#5a8aa0",
           *panel = "rgba(10,60,90,0.86)", *panelD = "#073248", *blue = "#2aa8c8", *green = "#3cc88a", *coral = "#ff7a5c";
}
namespace D {
static void fs(Canvas& c, const Col& fill, const Col& stroke, double lw) {
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw > 0) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void circle(Canvas& c, double x, double y, double r, Col fill, Col stroke, double lw) {
  c.beginPath(); c.arc(x, y, std::max(0.1, r), 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void ellipse(Canvas& c, double x, double y, double rx, double ry, Col fill, Col stroke, double lw, double rot) {
  c.beginPath(); c.ellipse(x, y, std::max(0.1, rx), std::max(0.1, ry), rot, 0, U::TAU);
  fs(c, fill, stroke, lw);
}
void rr(Canvas& c, double x, double y, double w, double h, double r, Col fill, Col stroke, double lw) {
  c.beginPath(); c.roundRect(x, y, w, h, r);
  fs(c, fill, stroke, lw);
}
void line(Canvas& c, double x0, double y0, double x1, double y1, Col col, double lw) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(lw); c.strokeStyle(col.v); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
}
TextOpt head(double lw) { TextOpt o; o.head = true; o.lw = lw; return o; }
TextOpt body(double lw, int weight) { TextOpt o; o.weight = weight; o.lw = lw; return o; }
void text(Canvas& c, const Str& s, double x, double y, double size, Col col, Align align, TextOpt opt) {
  c.font(opt.weight ? opt.weight : opt.head ? 800 : 600, size, opt.head ? Family::Comic : Family::Body);
  c.textAlign(align); c.textBaseline(opt.base);
  if (opt.lw > 0) { c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(opt.lw); c.strokeStyle(opt.oc.on ? opt.oc.v : css(C::ink)); c.strokeText(s, x, y); }
  c.fillStyle(col.v); c.fillText(s, x, y);
}
Strs wrap(Canvas& c, const Str& s, double size, double w, int weight) {
  c.font(weight, size, Family::Body);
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
double para(Canvas& c, const Str& s, double x, double y, double size, double w, Col col, double lh, int weight) {
  Strs lines = wrap(c, s, size, w, weight);
  TextOpt o; o.base = Baseline::Top; o.weight = weight;
  for (size_t i = 0; i < lines.size(); i++) text(c, lines[i], x, y + i * size * lh, size, col, Align::Left, o);
  return lines.size() * size * lh;
}
// a glassy panel with a light rim and a soft shadow
void panel(Canvas& c, double x, double y, double w, double h, PanelOpt o) {
  rr(c, x + 4, y + 6, w, h, 22, "rgba(0,20,40,0.35)", nullptr);
  rr(c, x, y, w, h, 22, o.fill ? o.fill : C::panel, "#bff0ff", 3);
  rr(c, x + 6, y + 6, w - 12, h - 12, 17, nullptr, "rgba(255,255,255,0.15)", 2);
  if (!o.title.empty()) text(c, o.title, x + w / 2, y + 40, o.tsize, o.tcol ? o.tcol : C::gold, Align::Center, head(7));
}
// lighter (k > 0) or darker (k < 0) shade of a colour, rounded as the browser version's mix()
BLRgba32 mix(BLRgba32 c, double k) {
  auto f = [&](double v) { return (uint32_t)std::max(0.0, std::min(255.0, std::round(k > 0 ? v + (255 - v) * k : v * (1 + k)))); };
  return BLRgba32(f(c.r()), f(c.g()), f(c.b()), 255);
}
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o) {
  bool dis = o.disabled, on = o.on;
  const char* base = dis ? "#5a7a88" : o.color ? o.color : C::coral;
  double press = on || (hover && Input::mouse.down) ? 3 : 0;
  rr(c, b.x + 4, b.y + 6, b.w, b.h, 14, C::ink, nullptr);
  rr(c, b.x + press * 0.5, b.y + press, b.w, b.h, 14, on ? mix(base, -0.2) : hover && !dis ? mix(base, 0.2) : css(base), C::ink, 4);
  c.fillStyle("rgba(255,255,255,0.25)"); c.fillRect(b.x + 12 + press * 0.5, b.y + 7 + press, b.w - 24, 4);
  double size = o.size > 0 ? o.size : std::min(30.0, b.h * 0.5);
  if (!b.label.empty()) text(c, b.label, b.x + b.w / 2 + press * 0.5, b.y + b.h / 2 + 4 + press, size, dis ? "#c8d8e0" : C::paper, Align::Center, head(5));
}
void slider(Canvas& c, double x, double y, double w, double v, const Str& label, bool hover) {
  text(c, label, x, y - 20, 28, C::paper, Align::Left, head(6));
  rr(c, x, y + 2, w, 12, 6, C::panelD, C::ink, 3);
  rr(c, x, y + 2, std::max(12.0, w * v), 12, 6, C::gold, C::ink, 3);
  circle(c, x + w * v, y + 8, 14, hover ? "#fff" : C::gold, C::ink, 4);
  text(c, std::to_string((int)std::lround(v * 100)) + "%", x + w + 28, y + 8, 24, C::paper, Align::Left, body(5));
}
// the mouse pointer of the native build: larger than the system's, in the game's style (pearl white with a sea-blue
// stripe, deep-sea ink outline, soft shadow); the tip is at (x, y). The same picture is the hardware cursor and the pointer
// of keyboard and gamepad.
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x, y);
  auto shape = [&] { c.beginPath(); c.moveTo(0, 0); c.lineTo(0, 27); c.lineTo(7, 21); c.lineTo(12.5, 32); c.lineTo(18.5, 29.5); c.lineTo(13, 18.5); c.lineTo(22, 18.5); c.closePath(); };
  c.save(); c.translate(2, 3); shape(); c.fillStyle("rgba(0,20,40,0.35)"); c.fill(); c.restore();
  shape();
  c.fillStyle(C::paper); c.fill();
  line(c, 4.6, 9, 4.6, 19.5, C::blue, 3);
  shape();
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineWidth(3.2); c.strokeStyle(C::ink); c.stroke();
  c.restore();
}
void hand(Canvas& c, double x, double y) { pointer(c, x, y); }
void reticle(Canvas& c, double x, double y, Col col) {
  c.save(); c.translate(x, y);
  circle(c, 0, 0, 13, nullptr, C::ink, 5); circle(c, 0, 0, 13, nullptr, col, 2.5);
  for (int i = 0; i < 4; i++) { c.rotate(U::PI / 2); line(c, 9, 0, 19, 0, C::ink, 5); line(c, 9, 0, 19, 0, col, 2.5); }
  c.restore();
}

/* ---------- convex clipping ---------- */
Poly ellipsePoly(double cx, double cy, double rx, double ry, double rot, int n) {
  Poly p;
  double cr = std::cos(rot), sr = std::sin(rot);
  for (int i = 0; i < n; i++) {
    double a = U::TAU * i / n, x = std::cos(a) * rx, y = std::sin(a) * ry;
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
}  // namespace PP
