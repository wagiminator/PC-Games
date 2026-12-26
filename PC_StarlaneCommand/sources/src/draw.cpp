// STARLANE COMMAND (native): drawing helpers, the look of the tactical display and the UI widgets (js/draw.js)
#include <cstdio>
#include "game.h"

namespace SL {
// the palette of the tactical display
namespace C {
const char *bg0 = "#03070d", *bg1 = "#0a1424", *grid = "rgba(90,140,200,0.07)", *grid2 = "rgba(90,140,200,0.13)";
const char *lane = "rgba(130,170,215,0.28)", *text = "#d6e6f5", *dim = "#7f93aa", *faint = "#4a5c70";
const char *panel = "rgba(8,16,28,0.92)", *panelEdge = "#2a4a6a", *accent = "#59d2ff", *warn = "#ff5a5a", *ok = "#7dff9a", *gold = "#ffd36a";
const char* neutral = "#8a96a6";
}  // namespace C

namespace D {
// player colours: you, then the opponents
const char* OWNER[4] = {"#4fd4ff", "#ff5468", "#ffad33", "#b87dff"};
const char* OWNER_DARK[4] = {"#0f3d52", "#4d1520", "#4d3210", "#35204f"};
const char* OWNER_NAME[4] = {"Blue Command", "Red Hegemony", "Amber Syndicate", "Violet Covenant"};
Str col(int o) { return o >= 0 ? OWNER[G::s ? G::colIdx(o) : o] : C::neutral; }
Str ownerName(int o) { return o >= 0 ? OWNER_NAME[G::s ? G::colIdx(o) : o] : "Independent"; }
Str rgba(const Str& hex, double a) {
  unsigned n = (unsigned)std::stoul(hex.substr(1), nullptr, 16);
  char b[64];
  std::snprintf(b, sizeof b, "rgba(%u,%u,%u,%.17g)", (n >> 16) & 255, (n >> 8) & 255, n & 255, a);
  return b;
}

/* ---------- primitives ---------- */
void circle(Canvas& c, double x, double y, double r, Col fill, Col stroke, double lw) {
  c.beginPath(); c.arc(x, y, std::max(0.1, r), 0, U::TAU);
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on && lw) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void arc(Canvas& c, double x, double y, double r, double a0, double a1, Col col, double lw) {
  c.beginPath(); c.arc(x, y, r, a0, a1); c.lineWidth(lw); c.strokeStyle(col.v); c.stroke();
}
void line(Canvas& c, double x0, double y0, double x1, double y1, Col col, double lw) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(lw); c.strokeStyle(col.v); c.stroke();
}
void rect(Canvas& c, double x, double y, double w, double h, Col fill, Col stroke, double lw) {
  if (fill.on) { c.fillStyle(fill.v); c.fillRect(x, y, w, h); }
  if (stroke.on) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.strokeRect(x + 0.5, y + 0.5, w - 1, h - 1); }
}
// a box with cut corners, the frame of all panels and buttons
void chamfer(Canvas& c, double x, double y, double w, double h, double k, Col fill, Col stroke, double lw) {
  c.beginPath();
  c.moveTo(x + k, y); c.lineTo(x + w, y); c.lineTo(x + w, y + h - k); c.lineTo(x + w - k, y + h);
  c.lineTo(x, y + h); c.lineTo(x, y + k); c.closePath();
  if (fill.on) { c.fillStyle(fill.v); c.fill(); }
  if (stroke.on) { c.lineWidth(lw); c.strokeStyle(stroke.v); c.stroke(); }
}
void text(Canvas& c, const Str& s, double x, double y, double size, Col col, Align align, TextOpt opt) {
  c.font(opt.weight, size, opt.logo ? Family::Logo : Family::Body);
  c.textAlign(align); c.textBaseline(opt.base);
  if (opt.spacing) c.letterSpacing(opt.spacing);
  if (opt.glow.on) c.shadow(opt.glow.v, opt.blur);
  c.fillStyle(col.v); c.fillText(s, x, y);
  c.shadow(BLRgba32(0), 0);
  if (opt.spacing) c.letterSpacing(0);
}
double measure(Canvas& c, const Str& s, double size, int weight, bool logo) { c.font(weight, size, logo ? Family::Logo : Family::Body); return c.measureText(s); }
// wrap text into lines that fit a width
Strs wrap(Canvas& c, const Str& s, double size, double w, int weight) {
  c.font(weight, size, Family::Body);
  Strs out;
  size_t p = 0;
  while (true) {
    size_t q = s.find('\n', p);
    Str para = s.substr(p, q == Str::npos ? Str::npos : q - p);
    Str ln;
    size_t a = 0;
    while (true) {
      size_t b = para.find(' ', a);
      Str word = para.substr(a, b == Str::npos ? Str::npos : b - a);
      Str t = ln.empty() ? word : ln + " " + word;
      if (c.measureText(t) > w && !ln.empty()) { out.push_back(ln); ln = word; } else ln = t;
      if (b == Str::npos) break;
      a = b + 1;
    }
    out.push_back(ln);
    if (q == Str::npos) break;
    p = q + 1;
  }
  return out;
}
double para(Canvas& c, const Str& s, double x, double y, double size, double w, Col col, double lh, int weight) {
  Strs lines = wrap(c, s, size, w, weight);
  TextOpt o; o.base = Baseline::Top; o.weight = weight;
  for (size_t i = 0; i < lines.size(); i++) text(c, lines[i], x, y + i * size * lh, size, col, Align::Left, o);
  return lines.size() * size * lh;
}

/* ---------- the tactical background: grid, faint stars, vignette ---------- */
// (the browser draws it once at 1280x720; here it is kept at the resolution of the picture)
static BLImage bgCache;
static double bgScale = 0;
void background(Canvas& c, double t) {
  double k = c.scale();
  if (bgCache.is_empty() || bgScale != k) {
    bgScale = k;
    bgCache.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
    Canvas g;
    g.begin(bgCache, k, 0);
    Grad gr = radial(W * 0.45, H * 0.45, 50, W * 0.45, H * 0.5, W * 0.8);
    gr.stop(0, C::bg1).stop(1, C::bg0);
    g.fillStyle(gr); g.fillRect(0, 0, W, H);
    U::Rng rnd(7);
    for (int i = 0; i < 260; i++) {
      double a = rnd() * 0.5 + 0.1, r = rnd() < 0.08 ? 1.4 : 0.8;
      g.fillStyle(::rgba(200, 220, 255, (float)a));
      double x = rnd() * W, y = rnd() * H;
      g.beginPath(); g.arc(x, y, r, 0, U::TAU); g.fill();
    }
    g.lineWidth(1);
    for (int x = 0; x <= W; x += 40) { g.strokeStyle(x % 200 == 0 ? C::grid2 : C::grid); g.beginPath(); g.moveTo(x + 0.5, 0); g.lineTo(x + 0.5, H); g.stroke(); }
    for (int y = 0; y <= H; y += 40) { g.strokeStyle(y % 200 == 0 ? C::grid2 : C::grid); g.beginPath(); g.moveTo(0, y + 0.5); g.lineTo(W, y + 0.5); g.stroke(); }
    Grad vg = radial(W / 2, H / 2, H * 0.35, W / 2, H / 2, W * 0.72);
    vg.stop(0, "rgba(0,0,0,0)").stop(1, "rgba(0,0,0,0.6)");
    g.fillStyle(vg); g.fillRect(0, 0, W, H);
    g.end();
  }
  BLMatrix2D m = c.c.final_transform();
  if (m.m01 == 0 && m.m10 == 0 && std::fabs(m.m00 - k) < 1e-9 && std::fabs(m.m11 - k) < 1e-9) {
    c.c.save(); c.c.reset_transform();
    c.c.blit_image(BLPointI((int)std::lround(m.m20), (int)std::lround(m.m21)), bgCache);
    c.c.restore();
  } else c.c.blit_image(BLRect(0, 0, W, H), bgCache);
  // a slow sweep line, as on a plotting table
  double sx = std::fmod(t * 40, W + 400) - 200;
  Grad sg = linear(sx - 160, 0, sx, 0);
  sg.stop(0, "rgba(80,180,255,0)").stop(1, "rgba(80,180,255,0.05)");
  c.fillStyle(sg); c.fillRect(sx - 160, 0, 160, H);
}

/* ---------- system icons ---------- */
// ind: shipyard, res: mining, rep: repair dock, out: outpost, ruin: destroyed
void sysIcon(Canvas& c, const Str& type, double x, double y, double r, Col col) {
  c.save(); c.translate(x, y);
  c.strokeStyle(col.v); c.fillStyle(col.v); c.lineWidth(2); c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_ROUND);
  double s = r * 0.5;
  if (type == "ind") {
    // shipyard: a hull in a dock frame
    c.beginPath(); c.moveTo(-s, s * 0.9); c.lineTo(-s, -s * 0.5); c.lineTo(-s * 0.4, -s * 0.9); c.lineTo(s * 0.4, -s * 0.9); c.lineTo(s, -s * 0.5); c.lineTo(s, s * 0.9); c.stroke();
    c.beginPath(); c.moveTo(0, -s * 0.55); c.lineTo(s * 0.42, s * 0.55); c.lineTo(-s * 0.42, s * 0.55); c.closePath(); c.fill();
  } else if (type == "res") {
    // mining: a crystal
    c.beginPath(); c.moveTo(0, -s); c.lineTo(s * 0.75, -s * 0.2); c.lineTo(0, s); c.lineTo(-s * 0.75, -s * 0.2); c.closePath(); c.stroke();
    c.beginPath(); c.moveTo(-s * 0.75, -s * 0.2); c.lineTo(s * 0.75, -s * 0.2); c.moveTo(0, -s); c.lineTo(0, s); c.lineWidth(1.2); c.stroke();
  } else if (type == "rep") {
    // repair dock: a cross in a ring
    c.lineWidth(3);
    c.beginPath(); c.moveTo(-s * 0.7, 0); c.lineTo(s * 0.7, 0); c.moveTo(0, -s * 0.7); c.lineTo(0, s * 0.7); c.stroke();
  } else if (type == "ruin") {
    c.lineWidth(2);
    c.beginPath(); c.moveTo(-s * 0.6, -s * 0.6); c.lineTo(s * 0.6, s * 0.6); c.moveTo(s * 0.6, -s * 0.6); c.lineTo(-s * 0.6, s * 0.6); c.stroke();
  } else {
    c.beginPath(); c.arc(0, 0, s * 0.35, 0, U::TAU); c.fill();
  }
  c.restore();
}

/* ---------- fleets: a triangle with a stripe that names the role ----------
   battle: stripe near the tip, siege: across the middle, invasion: at the base */
void fleet(Canvas& c, double x, double y, double s, double ang, char type, Col col, FleetOpt o) {
  c.save(); c.translate(x, y); c.rotate(ang);
  double tip = s, back = -s * 0.75, half = s * 0.72;
  c.beginPath(); c.moveTo(tip, 0); c.lineTo(back, half); c.lineTo(back, -half); c.closePath();
  c.fillStyle("rgba(5,12,22,0.9)"); c.fill();
  c.lineWidth(o.lw); c.strokeStyle(col.v); c.stroke();
  // stripe position along the hull (fraction from the tip)
  double f = type == 'B' ? 0.28 : type == 'S' ? 0.55 : 0.84;
  double sx = tip + (back - tip) * f, sh = half * (1 - (1 - f) * 0) * f;
  c.beginPath(); c.moveTo(sx, -sh); c.lineTo(sx, sh); c.lineWidth(std::max(2.0, s * 0.28)); c.stroke();
  if (o.sel) {
    c.beginPath(); c.arc(0, 0, s * 1.45, 0, U::TAU); c.lineWidth(1.5); c.lineDash({3, 3}); c.stroke(); c.lineDash({});
  }
  c.restore();
}

/* ---------- widgets ---------- */
void panel(Canvas& c, double x, double y, double w, double h, PanelOpt o) {
  chamfer(c, x, y, w, h, 12, C::panel, C::panelEdge, 1.5);
  if (!o.title.empty()) {
    TextOpt t; t.weight = 700; t.spacing = 2;
    text(c, o.title, x + 14, y + 18, o.tsize, C::accent, Align::Left, t);
    line(c, x + 12, y + 32, x + w - 12, y + 32, "rgba(89,210,255,0.25)", 1);
  }
}
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o) {
  bool dis = o.disabled, on = o.on;
  Str col = dis ? C::faint : o.color ? o.color : C::accent;
  Str fill = on ? rgba(col, 0.28) : hover && !dis ? rgba(col, 0.16) : "rgba(10,22,38,0.85)";
  chamfer(c, b.x, b.y, b.w, b.h, std::min(10.0, b.h * 0.25), fill, col, hover && !dis ? 2.2 : 1.5);
  double size = o.size ? o.size : std::min(26.0, b.h * 0.46);
  double tx = b.x + b.w / 2;
  TextOpt t; t.weight = 700; t.spacing = 1;
  if (b.icon) {
    double iw = size * 1.1;
    double lw = !b.label.empty() ? measure(c, b.label, size, 700) : 0;
    for (char ch : b.label) if ((ch & 0xC0) != 0x80) lw += t.spacing;  // the letter spacing counts too, or the icon touches the text
    double ix = !b.label.empty() ? tx - (lw + iw + 6) / 2 + iw / 2 : tx;
    b.icon(c, ix, b.y + b.h / 2, size * 0.5, dis ? C::faint : hover || on ? Str("#fff") : col);
    tx = ix + iw / 2 + 6 + lw / 2;
  }
  if (!b.label.empty()) text(c, b.label, tx, b.y + b.h / 2 + 1, size, dis ? C::faint : hover || on ? "#fff" : C::text, Align::Center, t);
  if (!b.sub.empty()) text(c, b.sub, b.x + b.w / 2, b.y + b.h - 11, 13, dis ? C::faint : C::dim, Align::Center);
}
void bar(Canvas& c, double x, double y, double w, double h, double f, Col col, Col back) {
  c.fillStyle(back.v); c.fillRect(x, y, w, h);
  c.fillStyle(col.v); c.fillRect(x, y, w * U::clamp(f, 0, 1), h);
}
void slider(Canvas& c, double x, double y, double w, double v, const Str& label, bool hover) {
  text(c, label, x, y - 18, 20, C::text);
  line(c, x, y + 8, x + w, y + 8, C::faint, 4);
  line(c, x, y + 8, x + w * v, y + 8, C::accent, 4);
  chamfer(c, x + w * v - 9, y - 4, 18, 24, 5, hover ? "#fff" : C::accent, nullptr);
  text(c, std::to_string((int)std::lround(v * 100)) + "%", x + w + 18, y + 8, 18, C::dim);
}
// The game's mouse pointer, larger than the system's and in the style of the tactical display: an arrow like the fleet
// triangles (dark hull, cyan edge, a stripe), with a soft glow. The browser version shows the system pointer for the
// mouse and a reticle for the gamepad; here this arrow serves both.
void pointer(Canvas& c, double x, double y) {
  c.save(); c.translate(x + 2, y + 2);
  auto shape = [&] {
    c.beginPath();
    c.moveTo(0, 0); c.lineTo(20.5, 19.5); c.lineTo(11.5, 20.5); c.lineTo(16.5, 30); c.lineTo(12, 32);
    c.lineTo(7, 22.5); c.lineTo(0, 28.5); c.closePath();
  };
  c.lineJoin(BL_STROKE_JOIN_ROUND);
  shape();
  c.strokeStyle("rgba(79,212,255,0.25)"); c.lineWidth(5); c.stroke();
  c.fillStyle("rgba(5,12,22,0.92)"); c.fill();
  c.strokeStyle("#4fd4ff"); c.lineWidth(2); c.stroke();
  // the stripe, as on a battle fleet
  c.beginPath(); c.moveTo(2.5, 10); c.lineTo(9, 10); c.lineWidth(2.4); c.strokeStyle("#4fd4ff"); c.stroke();
  c.restore();
}
// small UI icons
namespace icons {
Icon pause = [](Canvas& c, double x, double y, double r, Col col) { c.fillStyle(col.v); c.fillRect(x - r * 0.7, y - r, r * 0.5, r * 2); c.fillRect(x + r * 0.2, y - r, r * 0.5, r * 2); };
Icon play = [](Canvas& c, double x, double y, double r, Col col) { c.fillStyle(col.v); c.beginPath(); c.moveTo(x - r * 0.6, y - r); c.lineTo(x + r, y); c.lineTo(x - r * 0.6, y + r); c.closePath(); c.fill(); };
Icon shield = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2); c.beginPath(); c.moveTo(x, y - r); c.lineTo(x + r * 0.85, y - r * 0.55);
  c.quadraticCurveTo(x + r * 0.8, y + r * 0.6, x, y + r); c.quadraticCurveTo(x - r * 0.8, y + r * 0.6, x - r * 0.85, y - r * 0.55); c.closePath(); c.stroke();
};
Icon station = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2); c.beginPath(); c.arc(x, y, r * 0.45, 0, U::TAU); c.stroke();
  for (int i = 0; i < 4; i++) { double a = i * U::PI / 2 + U::PI / 4; line(c, x + std::cos(a) * r * 0.45, y + std::sin(a) * r * 0.45, x + std::cos(a) * r, y + std::sin(a) * r, col, 2); }
};
Icon raze = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2); c.beginPath();
  for (int i = 0; i < 8; i++) { double a = i * U::PI / 4, rr = i % 2 ? r * 0.45 : r; c.lineTo(x + std::cos(a) * rr, y + std::sin(a) * rr); }
  c.closePath(); c.stroke();
};
Icon send = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2.5); c.beginPath(); c.moveTo(x - r, y); c.lineTo(x + r * 0.8, y); c.moveTo(x + r * 0.2, y - r * 0.6); c.lineTo(x + r * 0.85, y); c.lineTo(x + r * 0.2, y + r * 0.6); c.stroke();
};
Icon half = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2); c.beginPath(); c.arc(x, y, r * 0.85, 0, U::TAU); c.stroke();
  c.fillStyle(col.v); c.beginPath(); c.arc(x, y, r * 0.85, -U::PI / 2, U::PI / 2); c.fill();
};
Icon off = [](Canvas& c, double x, double y, double r, Col col) {
  c.strokeStyle(col.v); c.lineWidth(2); c.beginPath(); c.arc(x, y, r * 0.8, 0, U::TAU); c.moveTo(x - r * 0.55, y + r * 0.55); c.lineTo(x + r * 0.55, y - r * 0.55); c.stroke();
};
static FleetOpt thin() { FleetOpt o; o.lw = 1.6; return o; }
Icon fleetB = [](Canvas& c, double x, double y, double r, Col col) { fleet(c, x, y, r * 0.95, -U::PI / 2, 'B', col, thin()); };
Icon fleetS = [](Canvas& c, double x, double y, double r, Col col) { fleet(c, x, y, r * 0.95, -U::PI / 2, 'S', col, thin()); };
Icon fleetI = [](Canvas& c, double x, double y, double r, Col col) { fleet(c, x, y, r * 0.95, -U::PI / 2, 'I', col, thin()); };
Icon fleetOf(char t) { return t == 'B' ? fleetB : t == 'S' ? fleetS : fleetI; }
}  // namespace icons
}  // namespace D
}  // namespace SL
