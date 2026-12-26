// PEARL PANIC (native): everything that is drawn (js/sprites.js) – the underwater worlds, the grooves, the pearls,
// Puff the pufferfish, the giant clam, coins and power icons.
#include <array>
#include "game.h"

namespace PP {
namespace S {
static const double TAU = 2 * M_PI;
static BLRgba32 col(int i) { return css(G::COLORS[i]); }
static Img makeImg(double w, double h, double k) {
  Img im;
  im.img.create((int)std::lround(w * k), (int)std::lround(h * k), BL_FORMAT_PRGB32);
  im.w = (float)w; im.h = (float)h;
  return im;
}

/* ================= pearls ================= */
// The browser renders the pearl's body and gloss once at 2 pixels per logical pixel; here at 2, or 4 when the frame
// itself is drawn at more than 1280x720, so that pearls stay sharp on large screens.
static int psFor(const Canvas& c) { return c.scale() > 1.01 ? 4 : 2; }
static std::map<std::pair<int, int>, Img> baseCache, glossCache;
static const Img& base(int ci, int ps) {
  auto key = std::make_pair(ci, ps);
  auto it = baseCache.find(key);
  if (it != baseCache.end()) return it->second;
  Img& im = baseCache[key] = makeImg(40, 40, ps);
  Canvas g;
  g.begin(im.img, ps, 0);
  g.c.clear_all();
  BLRgba32 c0 = col(ci);
  g.fillStyle(radial(13, 12, 1, 20, 20, 19).stop(0, "#ffffff").stop(0.18, D::mix(c0, 0.45)).stop(0.6, c0).stop(1, D::mix(c0, -0.5)));
  g.beginPath(); g.arc(20, 20, 17, 0, TAU); g.fill();
  g.lineWidth(1.6); g.strokeStyle("rgba(4,24,40,0.55)"); g.stroke();
  // a soft rim light from below
  g.beginPath(); g.arc(20, 20, 14.5, 0.3, M_PI - 0.3); g.lineWidth(2); g.strokeStyle("rgba(255,255,255,0.18)"); g.stroke();
  g.end();
  return im;
}
static const Img& gloss(int ps) {
  auto key = std::make_pair(0, ps);
  auto it = glossCache.find(key);
  if (it != glossCache.end()) return it->second;
  Img& im = glossCache[key] = makeImg(40, 40, ps);
  Canvas g;
  g.begin(im.img, ps, 0);
  g.c.clear_all();
  g.beginPath(); g.ellipse(14, 12, 5.5, 3.2, -0.6, 0, TAU); g.fillStyle("rgba(255,255,255,0.85)"); g.fill();
  g.beginPath(); g.arc(25, 27, 1.6, 0, TAU); g.fillStyle("rgba(255,255,255,0.35)"); g.fill();
  g.end();
  return im;
}
// a different engraved symbol for every colour, so the colours can be told apart without colour vision
void symbol(Canvas& c, int ci, double s) {
  c.beginPath();
  switch (ci) {
    case 0:  // heart
      c.moveTo(0, 5 * s); c.bezierCurveTo(-8 * s, -1 * s, -4 * s, -7 * s, 0, -3 * s); c.bezierCurveTo(4 * s, -7 * s, 8 * s, -1 * s, 0, 5 * s); break;
    case 1:  // triangle
      c.moveTo(0, -6 * s); c.lineTo(5.5 * s, 4 * s); c.lineTo(-5.5 * s, 4 * s); c.closePath(); break;
    case 2:  // star
      for (int i = 0; i < 10; i++) { double a = -M_PI / 2 + (i * M_PI) / 5, r = (i % 2 ? 2.6 : 6.4) * s; c.lineTo(std::cos(a) * r, std::sin(a) * r); }
      c.closePath(); break;
    case 3:  // leaf
      c.moveTo(0, -6 * s); c.quadraticCurveTo(6 * s, 0, 0, 6 * s); c.quadraticCurveTo(-6 * s, 0, 0, -6 * s); break;
    case 4:  // square
      c.rect(-4.5 * s, -4.5 * s, 9 * s, 9 * s); break;
    default:  // ring
      c.arc(0, 0, 5 * s, 0, TAU); c.moveTo(2.5 * s, 0); c.arc(0, 0, 2.5 * s, 0, TAU, true);
  }
  c.fillEvenOdd();
}
void pearl(Canvas& c, double x, double y, int ci, double roll, const PearlOpt& o) {
  double sc = o.scale;
  if (o.glow) {
    double a = 0.35 + 0.25 * std::sin(o.glow * 6);
    D::circle(c, x, y, 22 * sc, rgba(255, 255, 220, (float)a), nullptr);
  }
  int ps = psFor(c);
  c.drawImage(base(ci, ps), x - 20 * sc, y - 20 * sc, 40 * sc, 40 * sc);
  c.save(); c.translate(x, y); c.rotate(roll); c.scale(sc, sc);
  if (!o.power.empty()) {
    c.rotate(-roll);
    powerIcon(c, o.power, 0, 0, 0.85);
  } else {
    c.fillStyle(D::mix(col(ci), -0.55));
    double ga = c.globalAlpha();
    c.globalAlpha(ga * 0.75);
    symbol(c, ci);
    // two seam dots make the rolling visible
    c.globalAlpha(ga * 0.4);
    c.beginPath(); c.arc(11, 0, 1.8, 0, TAU); c.arc(-11, 0, 1.8, 0, TAU); c.fill();
    c.globalAlpha(ga);
  }
  c.restore();
  c.drawImage(gloss(ps), x - 20 * sc, y - 20 * sc, 40 * sc, 40 * sc);
}

/* ================= power icons ================= */
const std::map<Str, Str> POWER_NAME = {{"slow", "Slow down"}, {"back", "Reverse"}, {"aim", "Sharp eye"}, {"bomb", "Blast"}};
void powerIcon(Canvas& c, const Str& kind, double x, double y, double s) {
  c.save(); c.translate(x, y); c.scale(s, s);
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_ROUND);
  c.fillStyle("#fff"); c.strokeStyle("#0b2a3a"); c.lineWidth(3);
  c.beginPath();
  if (kind == "slow") {  // hourglass
    c.moveTo(-6, -8); c.lineTo(6, -8); c.lineTo(1, 0); c.lineTo(6, 8); c.lineTo(-6, 8); c.lineTo(-1, 0); c.closePath();
  } else if (kind == "back") {  // two arrows pointing back
    c.moveTo(-1, -7); c.lineTo(-9, 0); c.lineTo(-1, 7); c.closePath();
    c.moveTo(8, -7); c.lineTo(0, 0); c.lineTo(8, 7); c.closePath();
  } else if (kind == "aim") {  // cross-hair
    c.arc(0, 0, 6.5, 0, TAU); c.stroke(); c.lineWidth(2); c.strokeStyle("#fff"); c.stroke();
    c.beginPath();
    const double L[4][4] = {{0, -10, 0, -3}, {0, 3, 0, 10}, {-10, 0, -3, 0}, {3, 0, 10, 0}};
    for (auto& l : L) { c.moveTo(l[0], l[1]); c.lineTo(l[2], l[3]); }
    c.lineWidth(4.5); c.strokeStyle("#0b2a3a"); c.stroke(); c.lineWidth(2); c.strokeStyle("#fff"); c.stroke();
    c.restore();
    return;
  } else {  // burst
    for (int i = 0; i < 16; i++) { double a = (i * M_PI) / 8, r = i % 2 ? 4 : 9.5; c.lineTo(std::cos(a) * r, std::sin(a) * r); }
    c.closePath();
  }
  c.stroke(); c.fill();
  c.restore();
}

/* ================= Puff, the pufferfish ================= */
void puffer(Canvas& c, double x, double y, double ang, const PufferOpt& o) {
  double t = o.t, kick = o.kick, swell = 1 + std::sin(t * 2.2) * 0.025 + kick * 0.06;
  c.save(); c.translate(x, y); c.rotate(ang);
  if (std::cos(ang) < 0) c.scale(1, -1);  // stay upright
  c.translate(-kick * 8, 0);
  // shadow
  c.save(); c.globalAlpha(c.globalAlpha() * 0.25); D::ellipse(c, -4, 10, 54, 46, "#00121e", nullptr); c.restore();
  // tail fin
  double tw = std::sin(t * 7) * 0.25;
  c.save(); c.translate(-46, 0); c.rotate(tw);
  c.beginPath(); c.moveTo(4, 0); c.quadraticCurveTo(-18, -26, -30, -20); c.quadraticCurveTo(-20, 0, -30, 20); c.quadraticCurveTo(-18, 26, 4, 0);
  c.fillStyle("#ff9a3a"); c.fill(); c.lineWidth(3); c.strokeStyle("#0b2a3a"); c.stroke();
  c.strokeStyle("rgba(11,42,58,0.35)"); c.lineWidth(1.5);
  c.beginPath(); c.moveTo(-4, -2); c.lineTo(-22, -14); c.moveTo(-4, 2); c.lineTo(-22, 14); c.moveTo(-6, 0); c.lineTo(-24, 0); c.stroke();
  c.restore();
  c.save(); c.scale(swell, swell);
  // spines
  c.fillStyle("#f4d9a0"); c.strokeStyle("#0b2a3a"); c.lineWidth(2);
  for (int i = 0; i < 18; i++) {
    double a = (i / 18.0) * TAU + 0.17;
    if (std::cos(a) > 0.82) continue;  // not around the mouth
    double ca = std::cos(a), sa = std::sin(a);
    c.beginPath(); c.moveTo(ca * 40 - sa * 6, sa * 40 + ca * 6); c.lineTo(ca * 54, sa * 54); c.lineTo(ca * 40 + sa * 6, sa * 40 - ca * 6); c.closePath(); c.fill(); c.stroke();
  }
  // body
  c.beginPath(); c.arc(0, 0, 44, 0, TAU);
  c.fillStyle(radial(-12, -16, 6, 0, 0, 46).stop(0, "#fff2a8").stop(0.55, "#ffd04a").stop(1, "#e89a2a")); c.fill();
  c.lineWidth(4); c.strokeStyle("#0b2a3a"); c.stroke();
  // pale belly, clipped to the body (as a polygon: Blend2D clips to rectangles only)
  c.fillStyle("#fff6d8");
  D::fillPoly(c, D::clipConvex(D::ellipsePoly(2, 30, 40, 22, 0, 96), D::ellipsePoly(0, 0, 42, 42, 0, 128)));
  // spots
  c.fillStyle("rgba(170,90,20,0.45)");
  const double SP[5][3] = {{-24, -14, 5}, {-10, -30, 4}, {-30, 6, 4}, {8, -36, 3}, {-16, -2, 3}};
  for (auto& p : SP) { c.beginPath(); c.arc(p[0], p[1], p[2], 0, TAU); c.fill(); }
  // side fin
  double fw = std::sin(t * 5) * 0.3;
  c.save(); c.translate(-8, 14); c.rotate(0.5 + fw);
  c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(-18, 6, -22, 18); c.quadraticCurveTo(-6, 16, 0, 0);
  c.fillStyle("#ff9a3a"); c.fill(); c.lineWidth(2.5); c.strokeStyle("#0b2a3a"); c.stroke();
  c.restore();
  // mouth: the lips hold the current pearl
  D::ellipse(c, 38, 0, 15, 17, "#ff7a8a", "#0b2a3a", 3.5);
  D::ellipse(c, 40, 0, 10, 12, "#5a1a2a", nullptr);
  // the eye looks along the aim
  double blink = o.blink ? 0.15 : 1;
  D::ellipse(c, 12, -18, 13, 14 * blink, "#fff", "#0b2a3a", 3);
  if (blink > 0.5) { D::circle(c, 16, -17, 7, "#0b2a3a", nullptr); D::circle(c, 18, -20, 2.5, "#fff", nullptr); }
  D::line(c, 0, -34, 20, -31, "#0b2a3a", 3);  // brow
  // blush
  D::ellipse(c, 16, 4, 6, 3.5, "rgba(255,110,110,0.45)", nullptr);
  c.restore();
  // the pearl in the mouth
  if (o.cur >= 0) { PearlOpt po; po.scale = 0.9; pearl(c, 44 * swell + 4, 0, o.cur, 0, po); }
  // the next pearl rides in a shell on the head
  if (o.next >= 0) {
    c.save(); c.translate(-14, -50);
    c.beginPath(); c.moveTo(-14, 2); c.quadraticCurveTo(0, 18, 14, 2); c.closePath(); c.fillStyle("#ffd8e0"); c.fill(); c.lineWidth(2.5); c.strokeStyle("#0b2a3a"); c.stroke();
    PearlOpt po; po.scale = 0.55;
    pearl(c, 0, -2, o.next, 0, po);
    c.restore();
  }
  c.restore();
}

/* ================= the giant clam at the end of a track ================= */
void clam(Canvas& c, double x, double y, double, double open, double t) {
  c.save(); c.translate(x, y);
  double o = std::max(0.0, std::min(1.0, open));
  // bottom shell
  c.beginPath(); c.moveTo(-40, 0); c.quadraticCurveTo(-40, 40, 0, 42); c.quadraticCurveTo(40, 40, 40, 0); c.closePath();
  c.fillStyle("#c88ad8"); c.fill(); c.lineWidth(4); c.strokeStyle("#0b2a3a"); c.stroke();
  c.strokeStyle("rgba(11,42,58,0.3)"); c.lineWidth(2);
  for (int i = -3; i <= 3; i++) { c.beginPath(); c.moveTo(i * 4, 40); c.lineTo(i * 12, 4); c.stroke(); }
  // the inside
  D::ellipse(c, 0, 0, 36, 10 + o * 12, "#5a1a3a", "#0b2a3a", 3);
  D::ellipse(c, 0, 2, 26, 6 + o * 7, "#ff8aa8", nullptr);
  // a big pearl inside, glowing more in danger
  D::circle(c, 0, 0, 8 + o * 2, rgba(255, 240, 250, (float)(0.6 + o * 0.4)), "#0b2a3a", 2);
  // the lid opens
  c.save(); c.translate(0, -2); c.scale(1, -(0.55 + o * 0.45));
  c.beginPath(); c.moveTo(-40, 0); c.quadraticCurveTo(-40, 40, 0, 44); c.quadraticCurveTo(40, 40, 40, 0); c.closePath();
  c.fillStyle("#d8a0e8"); c.fill(); c.lineWidth(4); c.strokeStyle("#0b2a3a"); c.stroke();
  c.strokeStyle("rgba(11,42,58,0.3)"); c.lineWidth(2);
  for (int i = -3; i <= 3; i++) { c.beginPath(); c.moveTo(i * 4, 42); c.lineTo(i * 12, 4); c.stroke(); }
  c.restore();
  // eyes on the lid when it is hungry
  if (o > 0.5) {
    double e = -26 - o * 10;
    for (double ex : {-12.0, 12.0}) { D::circle(c, ex, e, 6, "#fff", "#0b2a3a", 2.5); D::circle(c, ex + std::sin(t * 3) * 1.5, e + 1, 3, "#0b2a3a", nullptr); }
  }
  c.restore();
}
// the hole the pearls come out of
void spout(Canvas& c, double x, double y, double ang) {
  c.save(); c.translate(x, y); c.rotate(ang);
  D::ellipse(c, -6, 0, 18, 30, "#5a4a3a", "#0b2a3a", 4);
  D::ellipse(c, -4, 0, 11, 22, "#1a120a", nullptr);
  c.restore();
}
void coin(Canvas& c, double x, double y, double t, double fade) {
  c.save(); c.translate(x, y); c.globalAlpha(c.globalAlpha() * fade);
  D::circle(c, 0, 0, 30 + std::sin(t * 6) * 3, "rgba(255,230,120,0.25)", nullptr);
  c.scale(std::max(0.15, std::fabs(std::cos(t * 3))), 1);
  D::circle(c, 0, 0, 18, "#ffd65a", "#0b2a3a", 3);
  D::circle(c, 0, 0, 12, nullptr, "#c8901a", 2);
  c.fillStyle("#c8901a"); c.beginPath();
  for (int i = 0; i < 10; i++) { double a = -M_PI / 2 + (i * M_PI) / 5, r = i % 2 ? 3 : 7.5; c.lineTo(std::cos(a) * r, std::sin(a) * r); }
  c.fill();
  c.restore();
}

/* ================= underwater worlds ================= */
static void hills(Canvas& g, U::Rng& rng, double y0, double amp, BLRgba32 colr, double step = 40) {
  g.fillStyle(colr); g.beginPath(); g.moveTo(0, H);
  double y = y0;
  for (double x = 0; x <= W + step; x += step) { y = std::max(y0 - amp, std::min(y0 + amp, y + (rng() - 0.5) * amp)); g.lineTo(x, y); }
  g.lineTo(W, H); g.closePath(); g.fill();
}
static void coral(Canvas& g, U::Rng& rng, double x, double y, double len, double ang, double w, BLRgba32 colr, int depth) {
  double x2 = x + std::cos(ang) * len, y2 = y + std::sin(ang) * len;
  g.strokeStyle(colr); g.lineWidth(w); g.lineCap(BL_STROKE_CAP_ROUND);
  g.beginPath(); g.moveTo(x, y); g.lineTo(x2, y2); g.stroke();
  if (depth <= 0) { g.fillStyle(D::mix(colr, 0.3)); g.beginPath(); g.arc(x2, y2, w * 0.7, 0, TAU); g.fill(); return; }
  for (int i = 0; i < 2; i++) coral(g, rng, x2, y2, len * (0.6 + rng() * 0.25), ang + (i ? 1 : -1) * (0.3 + rng() * 0.4), w * 0.75, colr, depth - 1);
}
static void fan(Canvas& g, double x, double y, double r, const char* colr) {
  g.save(); g.translate(x, y);
  g.fillStyle(colr); g.globalAlpha(0.8);
  g.beginPath(); g.moveTo(0, 0); g.arc(0, 0, r, M_PI * 1.1, M_PI * 1.9); g.closePath(); g.fill();
  g.globalAlpha(1); g.strokeStyle(D::mix(colr, -0.3)); g.lineWidth(2);
  for (int i = 0; i <= 8; i++) { double a = M_PI * 1.1 + (i / 8.0) * M_PI * 0.8; g.beginPath(); g.moveTo(0, 0); g.lineTo(std::cos(a) * r, std::sin(a) * r); g.stroke(); }
  for (int k = 1; k <= 3; k++) { g.beginPath(); g.arc(0, 0, (r * k) / 3.4, M_PI * 1.1, M_PI * 1.9); g.stroke(); }
  g.restore();
}
static void starfish(Canvas& g, double x, double y, double r, double a, const char* colr) {
  g.save(); g.translate(x, y); g.rotate(a);
  g.beginPath();
  for (int i = 0; i < 10; i++) { double b = -M_PI / 2 + (i * M_PI) / 5, rr = i % 2 ? r * 0.42 : r; g.lineTo(std::cos(b) * rr, std::sin(b) * rr); }
  g.closePath(); g.fillStyle(colr); g.fill(); g.lineWidth(2); g.strokeStyle(D::mix(colr, -0.4)); g.stroke();
  g.restore();
}
static void column(Canvas& g, double x, double y, double w, double h, const char* colr, bool broken) {
  g.fillStyle(colr); g.strokeStyle(D::mix(colr, -0.35)); g.lineWidth(2);
  g.beginPath(); g.moveTo(x, y); g.lineTo(x, y - h);
  if (broken) { g.lineTo(x + w * 0.3, y - h - 14); g.lineTo(x + w * 0.55, y - h + 6); g.lineTo(x + w, y - h - 8); }
  else g.lineTo(x + w, y - h);
  g.lineTo(x + w, y); g.closePath(); g.fill(); g.stroke();
  for (int i = 1; i < 4; i++) { g.beginPath(); g.moveTo(x + (w * i) / 4, y - 4); g.lineTo(x + (w * i) / 4, y - h + 8); g.stroke(); }
  g.fillRect(x - 8, y - 12, w + 16, 12); g.strokeRect(x - 8, y - 12, w + 16, 12);
  if (!broken) { g.fillRect(x - 8, y - h - 12, w + 16, 12); g.strokeRect(x - 8, y - h - 12, w + 16, 12); }
}
// The browser picks the colours of corals and starfish with Math.random, so they change with every page load;
// here they come from a generator of their own, so that a picture made again at another resolution looks the same.
static U::Rng decoPick(12345);
static uint32_t decoSeed = 1;
void initDeco() { decoSeed = (uint32_t)(U::random() * 4294967295.0) | 1; }
static void bgStatic(Canvas& g, const World& w) {
  U::Rng rng((uint32_t)(w.id.size() * 99 + 3));
  U::Rng pick(decoSeed + (uint32_t)w.id.size() * 7919u);
  auto upick = [&](std::initializer_list<const char*> l) { std::vector<const char*> v(l); return v[(size_t)std::floor(pick() * v.size())]; };
  g.fillStyle(linear(0, 0, 0, H).stop(0, w.sky[0]).stop(1, w.sky[1])); g.fillRect(0, 0, W, H);
  // the light falls in from above
  g.fillStyle(radial(W / 2, -200, 50, W / 2, -200, 900).stop(0, "rgba(255,255,255,0.25)").stop(1, "rgba(255,255,255,0)"));
  g.fillRect(0, 0, W, H);
  hills(g, rng, 560, 30, D::mix(w.sky[1], -0.25), 60);
  if (w.deco == "ruins") {
    g.globalAlpha(0.45);
    const double CL[5][3] = {{90, 260, 0}, {210, 180, 1}, {1010, 300, 0}, {1150, 210, 1}, {640, 140, 1}};
    for (auto& cl : CL) column(g, cl[0], 640, 48, cl[1], "#8a9ab0", cl[2] != 0);
    // an arch in the distance
    g.fillStyle("#7a8aa0"); g.beginPath(); g.moveTo(420, 640); g.lineTo(420, 470); g.arc(560, 470, 140, M_PI, 0); g.lineTo(700, 640); g.lineTo(650, 640); g.lineTo(650, 470);
    g.arc(560, 470, 90, 0, M_PI, true); g.lineTo(470, 640); g.closePath(); g.fill();
    g.globalAlpha(1);
  }
  hills(g, rng, 640, 18, D::mix(w.sand, -0.3), 50);
  // sand with ripples
  g.fillStyle(w.sand); g.beginPath(); g.moveTo(0, H);
  for (double x = 0; x <= W; x += 20) g.lineTo(x, 672 + std::sin(x * 0.01) * 10 + std::sin(x * 0.037) * 5);
  g.lineTo(W, H); g.closePath(); g.fill();
  g.strokeStyle(D::mix(w.sand, -0.18)); g.lineWidth(2);
  for (int i = 0; i < 18; i++) { double x = rng() * W, y = 690 + rng() * 26; g.beginPath(); g.moveTo(x, y); g.quadraticCurveTo(x + 20, y - 5, x + 40, y); g.stroke(); }
  if (w.deco == "coral") {
    const double CO[6][2] = {{60, 1}, {190, 0.7}, {1120, 1.1}, {1230, 0.8}, {900, 0.6}, {380, 0.6}};
    for (auto& co : CO) { double a = -M_PI / 2 + (rng() - 0.5) * 0.4; coral(g, rng, co[0], 690, 60 * co[1], a, 14 * co[1], css(upick({"#ff7a8a", "#ff9a5a", "#c87ae8", "#ff5a9a"})), 3); }
    fan(g, 300, 700, 90, "#ff8a6a"); fan(g, 1000, 705, 110, "#c87ae8"); fan(g, 640, 712, 70, "#ffb05a");
    for (int i = 0; i < 6; i++) {
      double x = 80 + rng() * 1120, y = 690 + rng() * 20, r = 12 + rng() * 6, a = rng() * TAU;
      starfish(g, x, y, r, a, upick({"#ff7a4a", "#ffb03a", "#ff5a7a"}));
    }
  } else if (w.deco == "kelp") {
    g.fillStyle("#4a5a3a");
    const double KE[4][2] = {{140, 70}, {520, 45}, {930, 60}, {1210, 80}};
    for (auto& k : KE) { g.beginPath(); g.ellipse(k[0], 700, k[1], k[1] * 0.55, 0, M_PI, 0); g.fill(); }
  } else if (w.deco == "ruins") {
    column(g, 30, 712, 56, 190, "#b8b0a0", true); column(g, 1190, 712, 56, 250, "#b8b0a0", false);
    // fallen blocks and a mosaic floor
    for (int i = 0; i < 12; i++) {
      double x = 160 + i * 84, y = 698 + (i % 2) * 6;
      g.fillStyle(i % 3 ? "#c8b898" : "#4a8ab0"); g.fillRect(x, y, 70, 12); g.strokeStyle("#5e5246"); g.strokeRect(x, y, 70, 12);
    }
    g.fillStyle("#a89a88"); g.save(); g.translate(260, 676); g.rotate(-0.25); g.fillRect(-40, -18, 80, 36); g.restore();
  } else if (w.deco == "abyss") {
    g.fillStyle("#0a0e1a");
    const double AB[4][2] = {{100, 120}, {380, 70}, {900, 90}, {1200, 130}};
    for (auto& a : AB) { g.beginPath(); g.ellipse(a[0], 720, a[1], a[1] * 0.9, 0, M_PI, 0); g.fill(); }
    // glowing crystals
    const double CR[5][3] = {{90, 640, 40}, {120, 650, 28}, {1180, 630, 50}, {1215, 645, 30}, {900, 660, 26}};
    for (auto& cr : CR) {
      double x = cr[0], y = cr[1], h = cr[2];
      g.beginPath(); g.moveTo(x, y + h * 0.4); g.lineTo(x + 7, y - h); g.lineTo(x + 14, y + h * 0.4); g.closePath();
      g.fillShadow("crystal", css("#6ad8ff"), 18);
      g.fillStyle("#7ae0ff"); g.fill();
    }
  }
}
// moving parts: light rays, swaying kelp, fish, jellyfish, bubbles
struct Bubble { double x, y, r, v, p; };
struct Fish { double y, v, x, s; const char* c; };
static std::vector<Bubble> bubbles;
static std::vector<Fish> fish;
static std::map<std::pair<Str, int>, Img> bgCache;
static void initMoving() {
  if (!bubbles.empty()) return;
  for (int i = 0; i < 40; i++) bubbles.push_back({U::random() * W, U::random() * H, U::rand(1.5f, 5), U::rand(25, 60), U::random() * TAU});
  for (int i = 0; i < 7; i++) {
    double y = U::rand(60, 560), v = U::rand(18, 45) * (i % 2 ? 1 : -1), x = U::random() * W, s = U::rand(0.5f, 1);
    const char* c = U::pick(std::vector<const char*>{"#1a5a7a", "#2a6a8a", "#164a66"});
    fish.push_back({y, v, x, s, c});
  }
}
void world(Canvas& c, const World& w, double t, const WorldOpt& opt) {
  initMoving();
  // the still picture at the resolution of the frame
  double k = c.scale();
  auto key = std::make_pair(w.id, (int)std::lround(k * 1000));
  auto it = bgCache.find(key);
  if (it == bgCache.end()) {
    if (bgCache.size() > 8) bgCache.clear();
    Img im = makeImg(W, H, k);
    Canvas g;
    g.begin(im.img, k, 0);
    g.lineJoin(BL_STROKE_JOIN_MITER_BEVEL);
    g.lineCap(BL_STROKE_CAP_BUTT);
    bgStatic(g, w);
    g.end();
    it = bgCache.emplace(key, std::move(im)).first;
  }
  c.drawImage(it->second, 0, 0);
  bool dark = w.deco == "abyss";
  // light rays
  c.save(); c.comp(Comp::Lighter);
  for (int i = 0; i < 6; i++) {
    double x = 120 + i * 220 + std::sin(t * 0.3 + i * 1.7) * 50, a = (dark ? 0.02 : 0.06) + 0.03 * std::sin(t * 0.7 + i);
    c.fillStyle(linear(0, 0, 0, H).stop(0, rgba(255, 255, 240, (float)a)).stop(1, "rgba(255,255,240,0)"));
    c.beginPath(); c.moveTo(x - 30, 0); c.lineTo(x + 40, 0); c.lineTo(x + 180, H); c.lineTo(x + 40, H); c.closePath(); c.fill();
  }
  c.restore();
  // fish far away
  if (!dark) {
    c.save(); c.globalAlpha(0.35);
    for (auto& f : fish) {
      double x = std::fmod(std::fmod(f.x + t * f.v, W + 200) + W + 200, W + 200) - 100;
      c.save(); c.translate(x, f.y + std::sin(t + f.y) * 8); c.scale(f.s * (f.v > 0 ? 1 : -1), f.s);
      c.fillStyle(f.c); c.beginPath(); c.ellipse(0, 0, 22, 9, 0, 0, TAU); c.fill();
      c.beginPath(); c.moveTo(-18, 0); c.lineTo(-32, -9 + std::sin(t * 8) * 2); c.lineTo(-32, 9 + std::sin(t * 8) * 2); c.closePath(); c.fill();
      c.restore();
    }
    c.restore();
  }
  if (w.deco == "kelp") {
    const double X0[9] = {40, 110, 300, 470, 620, 800, 980, 1160, 1240};
    for (int kk = 0; kk < 9; kk++) {
      double x0 = X0[kk], h = 360 + (kk * 53) % 200;
      const char* sc = kk % 2 ? "#3e7a3a" : "#5a9a3a";
      c.strokeStyle(sc); c.lineWidth(9); c.lineCap(BL_STROKE_CAP_ROUND);
      c.beginPath(); c.moveTo(x0, 720);
      double px = x0, py = 720;
      std::vector<std::array<double, 3>> leaves;
      for (int i = 1; i <= 8; i++) {
        double y = 720 - (h * i) / 8, x = x0 + std::sin(t * 0.9 + kk + i * 0.45) * i * 4;
        c.quadraticCurveTo(px, (py + y) / 2, x, y); px = x; py = y;
        if (i % 2 == 0) leaves.push_back({x + (i % 4 ? 12 : -12), y, (i % 4 ? 0.5 : -0.5)});
      }
      // the leaves are filled while the stem's path is being built; they do not change that path
      BLPath stem = c.path;
      c.fillStyle(sc);
      for (auto& l : leaves) { c.beginPath(); c.ellipse(l[0], l[1], 14, 5, l[2], 0, TAU); c.fill(); }
      c.path = stem;
      c.stroke();
    }
  }
  if (dark) {
    for (int i = 0; i < 5; i++) {
      double x = std::fmod(i * 290 + std::sin(t * 0.2 + i) * 60 + 80, W), y = 120 + std::fmod(std::fmod(i * 170 - t * 12, 560) + 560, 560);
      c.save(); c.translate(x, y); c.globalAlpha(0.5);
      c.beginPath(); c.arc(0, 0, 16, M_PI, 0); c.closePath();
      c.fillShadow("jelly", css("#b080ff"), 20, 0.7);
      c.fillStyle("rgba(190,140,255,0.7)"); c.fill();
      c.strokeStyle("rgba(190,140,255,0.6)"); c.lineWidth(2);
      for (int kk = -2; kk <= 2; kk++) { c.beginPath(); c.moveTo(kk * 6, 0); c.quadraticCurveTo(kk * 6 + std::sin(t * 3 + kk) * 6, 16, kk * 6, 30); c.stroke(); }
      c.restore();
    }
    c.fillStyle("rgba(140,220,255,0.7)");
    for (int i = 0; i < 30; i++) {
      double x = std::fmod(i * 97 + std::sin(t * 0.5 + i) * 20, W), y = std::fmod(i * 61 + t * 6, H);
      c.globalAlpha(0.3 + 0.3 * std::sin(t * 2 + i));
      c.fillRect(x, y, 2, 2);
    }
    c.globalAlpha(1);
  }
  if (!opt.noBubbles) {
    c.strokeStyle("rgba(255,255,255,0.45)"); c.lineWidth(1.5);
    for (auto& b : bubbles) {
      double y = std::fmod(std::fmod(b.y - t * b.v, H + 20) + H + 20, H + 20) - 10, x = b.x + std::sin(t * 2 + b.p) * 6;
      c.beginPath(); c.arc(x, y, b.r, 0, TAU); c.stroke();
    }
  }
}

/* ================= the grooves of a level ================= */
static struct { int idx = -1; int k = 0; Img img; } trackCache;
void tracks(Canvas& c, const G::Sim& s) {
  double k = c.scale();
  int kk = (int)std::lround(k * 1000);
  if (trackCache.idx != s.idx || trackCache.k != kk || !trackCache.img.ok()) {
    trackCache.img = makeImg(W, H, k);
    Canvas g;
    g.begin(trackCache.img.img, k, 0);
    g.c.clear_all();
    const World& w = *s.world;
    g.lineJoin(BL_STROKE_JOIN_ROUND); g.lineCap(BL_STROKE_CAP_ROUND);
    auto pass = [&](double lw, BLRgba32 st) {
      for (auto& tr : s.tracks) {
        const auto& p = tr.path;
        g.beginPath(); g.moveTo(p.xs[0], p.ys[0]);
        for (size_t i = 3; i < p.xs.size(); i += 3) g.lineTo(p.xs[i], p.ys[i]);
        g.lineTo(p.xs.back(), p.ys.back());
        g.lineWidth(lw); g.strokeStyle(st); g.stroke();
      }
    };
    g.save(); g.translate(3, 6); pass(54, css("rgba(0,20,40,0.35)")); g.restore();
    pass(54, css("#0b2a3a"));
    pass(48, css(w.groove[1]));
    pass(40, css(w.groove[0]));
    pass(32, D::mix(w.groove[1], -0.3));
    g.save(); g.translate(0, 2); pass(26, D::mix(w.groove[1], -0.15)); g.restore();
    // tiny dots along the groove as a trail
    g.fillStyle("rgba(255,255,255,0.12)");
    for (auto& tr : s.tracks) { const auto& p = tr.path; for (size_t i = 0; i < p.xs.size(); i += 20) { g.beginPath(); g.arc(p.xs[i], p.ys[i], 2, 0, TAU); g.fill(); } }
    for (auto& tr : s.tracks) {
      const auto& p = tr.path;
      double x0 = p.xs[0], y0 = p.ys[0];
      if (x0 > 0 && x0 < W && y0 > 0 && y0 < H) spout(g, x0, y0, std::atan2(p.ys[4] - y0, p.xs[4] - x0));
    }
    g.end();
    trackCache.idx = s.idx; trackCache.k = kk;
  }
  c.drawImage(trackCache.img, 0, 0);
}
void resetTracks() { trackCache.idx = -1; }
}  // namespace S
}  // namespace PP
