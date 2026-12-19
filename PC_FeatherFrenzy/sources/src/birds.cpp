// FEATHER FRENZY (native): the grouse in all its poses, the animals you must not shoot and the other moving sprites
// (js/birds.js). All sprites are drawn around their centre and face right; the caller flips them.
#include <map>
#include "game.h"

namespace FF {
namespace S {
using D::OUT;

static const std::map<Str, Skin> SKINS = {
  {"brown", {"#8c4a26", "#5e2e16", "#d29a62", "#7a3e1e", "#e2332a"}},
  {"white", {"#f1f3f6", "#c3cad4", "#ffffff", "#e4e8ee", "#e2332a"}},
  {"gold", {"#f2b630", "#b07a10", "#ffe58a", "#e8a820", "#ff5a2a"}},
  {"night", {"#4a3a4e", "#2a2030", "#7a6a7e", "#3e3044", "#b02a4a"}},
  {"dusk", {"#7a3e2a", "#4e2214", "#c2865a", "#6a3420", "#e2332a"}},
};
const Skin& skin(const Str& name) { auto it = SKINS.find(name); return it == SKINS.end() ? SKINS.at("brown") : it->second; }

static void wing(Canvas& c, const Skin& k, float flap, int side) {
  c.save();
  c.translate(-4, -8);
  float ang = side > 0 ? -0.2f - flap * 0.9f : -0.5f - flap * 0.7f;
  c.rotate(ang);
  c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(-18, -34, -44, -30); c.quadraticCurveTo(-30, -12, -34, 0); c.quadraticCurveTo(-16, 8, 0, 0);
  c.fillStyle(side > 0 ? k.body : k.dark); c.fill(); c.lineWidth(2); c.strokeStyle(OUT); c.stroke();
  c.strokeStyle("rgba(0,0,0,0.2)"); c.lineWidth(1.5);
  for (int i = 1; i < 4; i++) { c.beginPath(); c.moveTo(-8.f * i, -4); c.lineTo(-10.f * i - 6, -16.f - i * 3); c.stroke(); }
  c.restore();
}

// the grouse. pose: fly, glide, walk, peek, dead, sit, chute
void grouse(Canvas& c, const GrouseOpt& o) {
  const Skin& k = skin(o.skin);
  float t = o.t;
  const Str& pose = o.pose;
  bool dead = pose == "dead";
  float flap = pose == "fly" ? std::sin(t * 16) : pose == "glide" ? 0.3f : dead ? 0.9f : -0.6f;
  c.save();
  if (pose == "walk" || pose == "sit") c.translate(0, std::fabs(std::sin(t * 6)) * -3);
  // legs
  if (pose == "walk" || pose == "sit" || dead) {
    float sw = pose == "walk" ? std::sin(t * 9) * 7 : 0;
    c.strokeStyle("#e88a1a"); c.lineWidth(4); c.lineCap(BL_STROKE_CAP_ROUND);
    for (int s : {-1, 1}) { c.beginPath(); c.moveTo(s * 8.f, 20); c.lineTo(s * 8 + sw * s, 40); c.lineTo(s * 8 + sw * s + 8, 42); c.stroke(); }
  }
  // tail fan
  for (int i = 0; i < 4; i++) {
    c.save(); c.translate(-34, -4); c.rotate(-0.7f + i * 0.28f + (dead ? 0.6f : 0));
    D::ellipse(c, -16, 0, 18, 6, i % 2 ? k.dark : k.body, OUT, 2);
    c.restore();
  }
  // back wing
  wing(c, k, flap, -1);
  // body
  D::ellipse(c, 0, 0, 38, 28, k.body, OUT, 2.5f);
  D::ellipse(c, 10, 10, 24, 15, k.belly, nullptr, 0);
  c.strokeStyle("rgba(0,0,0,0.18)"); c.lineWidth(1.5);
  for (int i = 0; i < 6; i++) { c.beginPath(); c.arc(-20.f + i * 8, -6.f + (i % 2) * 6, 5, 0.3f, U::PI - 0.3f); c.stroke(); }
  // head
  float hx = 28, hy = pose == "walk" && std::sin(t * 3) > 0.7f ? 2.f : -20.f;
  D::circle(c, hx, hy, 19, k.head, OUT, 2.5f);
  D::dots(c, hx - 12, hx + 8, hy - 8, hy + 10, {"rgba(0,0,0,0.15)"}, 7, 6, 1.5f, 2.5f);
  // beak
  D::poly(c, {hx + 15, hy - 2, hx + 31, hy + 4, hx + 15, hy + 9}, "#f2a51e", OUT, 2);
  D::line(c, hx + 16, hy + 4, hx + 27, hy + 4, OUT, 1.2f);
  // comb (red brow) and eyes
  D::ellipse(c, hx + 4, hy - 13, 10, 5, k.comb, OUT, 1.5f, -0.2f);
  if (dead) {
    for (float ex : {hx + 2, hx + 12}) { D::line(c, ex - 4, hy - 7, ex + 4, hy + 1, "#111", 2.5f); D::line(c, ex + 4, hy - 7, ex - 4, hy + 1, "#111", 2.5f); }
  } else {
    float big = o.look == "scared" ? 1.25f : 1;
    D::ellipse(c, hx + 1, hy - 3, 7 * big, 8 * big, "#fff", OUT, 1.8f);
    D::ellipse(c, hx + 12, hy - 3, 6 * big, 7.5f * big, "#fff", OUT, 1.8f);
    const char* glow = o.skin == "night" ? "#ffe24a" : "#111";
    D::circle(c, hx + 3, hy - 2, 3, glow, nullptr, 0); D::circle(c, hx + 14, hy - 2, 2.7f, glow, nullptr, 0);
    if (o.skin == "night") { D::circle(c, hx + 3, hy - 2, 6, "rgba(255,230,80,0.25)", nullptr, 0); D::circle(c, hx + 14, hy - 2, 6, "rgba(255,230,80,0.25)", nullptr, 0); }
  }
  // front wing
  wing(c, k, flap, 1);
  if (o.skin == "gold") {
    float a0 = c.globalAlpha();
    c.globalAlpha(a0 * (0.5f + 0.5f * std::sin(t * 10)));
    for (int i = 0; i < 3; i++) { float a = t * 3 + i * 2.1f; D::circle(c, std::cos(a) * 46, std::sin(a) * 34, 3, "#fff8c0", nullptr, 0); }
    c.globalAlpha(a0);
  }
  c.restore();
}

void parachute(Canvas& c, float t) {
  c.save(); c.translate(0, -90);
  c.rotate(std::sin(t * 2) * 0.08f);
  c.beginPath(); c.arc(0, 0, 60, U::PI, 0); c.quadraticCurveTo(30, -6, 0, 4); c.quadraticCurveTo(-30, -6, -60, 0); c.closePath();
  c.fillStyle("#e8e0d0"); c.fill(); c.lineWidth(2.5); c.strokeStyle(OUT); c.stroke();
  for (float x : {-30.f, 0.f, 30.f}) { c.beginPath(); c.moveTo(x, 0); c.lineTo(x * 0.8f, -58 + std::fabs(x) * 0.3f); c.strokeStyle("rgba(200,40,40,0.6)"); c.lineWidth(6); c.stroke(); }
  c.strokeStyle("#555"); c.lineWidth(1.2);
  for (float x : {-56.f, -20.f, 20.f, 56.f}) { c.beginPath(); c.moveTo(x, 2); c.lineTo(0, 70); c.stroke(); }
  c.restore();
}

/* ---------- animals you must not shoot ---------- */
void critter(Canvas& c, const Str& kind, float t, float hitV) {
  bool hit = hitV > 0;
  float bob = hit ? -std::sin(std::min(1.f, hitV) * U::PI) * 30 : 0;
  c.save(); c.translate(0, bob);
  if (kind == "sheep") {
    for (float x : {-22.f, -8.f, 14.f, 26.f}) D::rr(c, x - 3, -14, 7, 16, 3, "#2a2420", nullptr, 0);
    static const float P[6][3] = {{-26, -30, 16}, {-8, -38, 18}, {12, -36, 18}, {26, -28, 15}, {0, -24, 20}, {-16, -22, 15}};
    for (auto& p : P) D::circle(c, p[0], p[1], p[2], "#f4f1ea", "#bdb6a8", 2);
    c.save(); c.translate(36, -34 + std::sin(t * 2) * 2);
    D::ellipse(c, 0, 0, 12, 15, "#2a2420", OUT, 2); D::circle(c, 4, -4, 3, "#fff", nullptr, 0); D::circle(c, 5, -4, 1.5f, "#000", nullptr, 0);
    D::ellipse(c, -8, -8, 7, 3, "#2a2420", nullptr, 0, -0.5f);
    c.restore();
  } else if (kind == "cow") {
    for (float x : {-34.f, -18.f, 20.f, 34.f}) D::rr(c, x - 4, -24, 9, 26, 3, "#efe9df", OUT, 1.5f);
    D::rr(c, -48, -68, 96, 48, 20, "#f4efe6", OUT, 2.5f);
    static const float P[3][4] = {{-20, -54, 16, 11}, {14, -40, 13, 9}, {-36, -34, 9, 7}};
    for (auto& p : P) D::ellipse(c, p[0], p[1], p[2], p[3], "#2a2420", nullptr, 0);
    c.save(); c.translate(56, -66 + std::sin(t * 1.5f) * 3);
    D::ellipse(c, 0, 0, 18, 15, "#f4efe6", OUT, 2.5f); D::ellipse(c, 10, 8, 12, 8, "#f2b4b0", OUT, 2);
    D::circle(c, -2, -4, 3, "#111", nullptr, 0);
    D::poly(c, {-8, -14, -14, -26, -2, -14}, "#e8dcc0", OUT, 1.5f); D::poly(c, {6, -14, 12, -26, 2, -14}, "#e8dcc0", OUT, 1.5f);
    c.restore();
    D::line(c, -48, -60, -58, -40 + std::sin(t * 3) * 6, "#2a2420", 3);
  } else if (kind == "deer") {
    for (float x : {-22.f, -12.f, 16.f, 26.f}) D::rr(c, x - 3, -40, 6, 42, 3, "#9a6432", nullptr, 0);
    D::ellipse(c, 0, -50, 36, 18, "#a86a36", OUT, 2);
    D::ellipse(c, 6, -44, 22, 9, "#e8c69a", nullptr, 0);
    c.save(); c.translate(34, -70); c.rotate(std::sin(t) * 0.1f);
    D::rr(c, -5, -6, 12, 30, 5, "#a86a36", nullptr, 0);
    D::ellipse(c, 8, -10, 14, 10, "#a86a36", OUT, 2); D::circle(c, 10, -12, 2.5f, "#111", nullptr, 0);
    for (int s : {-1, 1}) {
      c.strokeStyle("#6a4422"); c.lineWidth(3); c.beginPath();
      c.moveTo(2, -18); c.lineTo(2 + s * 10.f, -38); c.lineTo(2 + s * 16.f, -42); c.moveTo(2 + s * 6.f, -30); c.lineTo(2 + s * 14.f, -30); c.stroke();
    }
    c.restore();
  } else if (kind == "swan") {
    D::ellipse(c, 0, -14, 34, 16, "#fbfbf8", OUT, 2);
    c.beginPath(); c.moveTo(22, -20); c.quadraticCurveTo(44, -40, 30, -56); c.quadraticCurveTo(26, -64, 34, -66);
    c.lineWidth(9); c.strokeStyle(OUT); c.stroke(); c.lineWidth(6); c.strokeStyle("#fbfbf8"); c.stroke();
    D::poly(c, {34, -70, 46, -64, 34, -62}, "#f07a1a", OUT, 1.5f);
    D::circle(c, 33, -67, 1.8f, "#111", nullptr, 0);
  } else if (kind == "horse") {
    for (float x : {-30.f, -16.f, 22.f, 34.f}) D::rr(c, x - 4, -46, 8, 48, 3, "#6a4228", nullptr, 0);
    D::ellipse(c, 0, -58, 44, 20, "#7a4a2a", OUT, 2.5f);
    c.save(); c.translate(40, -78); c.rotate(-0.6f + std::sin(t * 1.2f) * 0.1f);
    D::rr(c, -6, -10, 16, 40, 6, "#7a4a2a", OUT, 2); D::ellipse(c, 6, -14, 18, 10, "#7a4a2a", OUT, 2); D::circle(c, 8, -18, 2.5f, "#111", nullptr, 0);
    c.restore();
    D::line(c, -44, -60, -54, -30 + std::sin(t * 2) * 5, "#3a2214", 6);
  } else if (kind == "hare") {
    D::ellipse(c, 0, -14, 20, 14, "#f6f6f2", OUT, 2);
    D::circle(c, 16, -26, 10, "#f6f6f2", OUT, 2);
    float ear = std::sin(t * 3) * 0.2f;
    for (int s : {0, 1}) { c.save(); c.translate(14 + s * 6.f, -34); c.rotate(-0.3f + s * 0.3f + ear); D::ellipse(c, 0, -14, 4, 14, "#f6f6f2", OUT, 1.5f); c.restore(); }
    D::circle(c, 20, -28, 2, "#111", nullptr, 0);
  } else if (kind == "cat") {
    D::ellipse(c, 0, -16, 22, 14, "#3a3434", OUT, 2);
    D::circle(c, 20, -30, 12, "#3a3434", OUT, 2);
    D::poly(c, {12, -38, 14, -50, 20, -40}, "#3a3434", OUT, 1.5f); D::poly(c, {22, -40, 28, -50, 30, -36}, "#3a3434", OUT, 1.5f);
    D::circle(c, 18, -31, 2.5f, "#c8f04a", nullptr, 0); D::circle(c, 26, -31, 2.5f, "#c8f04a", nullptr, 0);
    c.beginPath(); c.moveTo(-20, -16); c.quadraticCurveTo(-40, -30 + std::sin(t * 2) * 8, -32, -50); c.lineWidth(6); c.strokeStyle("#3a3434"); c.stroke();
  } else if (kind == "owl") {
    D::ellipse(c, 0, -30, 22, 30, "#8a6a4a", OUT, 2);
    D::ellipse(c, 0, -22, 14, 18, "#c8a882", nullptr, 0);
    bool blink = std::sin(t * 0.8f) > 0.97f;
    for (int s : {-1, 1}) {
      D::circle(c, s * 9.f, -42, 9, "#ffe070", OUT, 2);
      if (!blink) D::circle(c, s * 9.f, -42, 4, "#111", nullptr, 0); else D::line(c, s * 9.f - 7, -42, s * 9.f + 7, -42, OUT, 2);
    }
    D::poly(c, {-3, -36, 3, -36, 0, -28}, "#e8a020", OUT, 1);
    D::poly(c, {-18, -56, -12, -66, -8, -56}, "#8a6a4a", OUT, 1.5f); D::poly(c, {18, -56, 12, -66, 8, -56}, "#8a6a4a", OUT, 1.5f);
  }
  c.restore();
}

/* ---------- other moving things ---------- */
void plane(Canvas& c, float t, bool smoke) {
  c.save();
  if (smoke) c.rotate(0.12);
  D::ellipse(c, 0, 0, 62, 16, "#d8382c", OUT, 2.5f);
  D::poly(c, {-56, -4, -78, -30, -66, -30, -40, -6}, "#d8382c", OUT, 2);
  D::rr(c, -14, -6, 36, 8, 3, "#f2f2f2", OUT, 1.5f);
  D::rr(c, -10, -34, 24, 70, 6, "#b82c22", OUT, 2);
  D::ellipse(c, 20, -10, 12, 8, "rgba(170,220,255,0.8)", OUT, 1.5f);
  // pilot grouse
  c.save(); c.translate(20, -18); c.scale(0.3, 0.3); grouse(c, {t, "sit"}); c.restore();
  D::ellipse(c, 64, 0, 4, 24 * std::fabs(std::sin(t * 40)) + 4, "rgba(80,80,80,0.6)", nullptr, 0);
  c.restore();
}
// The browser clips the yellow stripes to the balloon's ellipse; here each stripe is the part of the ellipse between
// its two vertical edges.
static void ellipseBand(Canvas& c, float cx, float cy, float rx, float ry, float a, float b) {
  a = std::max(a, cx - rx); b = std::min(b, cx + rx);
  if (b <= a) return;
  const int N = 24;
  c.beginPath();
  for (int i = 0; i <= N; i++) {
    float x = a + (b - a) * i / N, u = (x - cx) / rx;
    float y = cy - ry * std::sqrt(std::max(0.f, 1 - u * u));
    if (i == 0) c.moveTo(x, y); else c.lineTo(x, y);
  }
  for (int i = N; i >= 0; i--) {
    float x = a + (b - a) * i / N, u = (x - cx) / rx;
    c.lineTo(x, cy + ry * std::sqrt(std::max(0.f, 1 - u * u)));
  }
  c.closePath();
  c.fill();
}
void balloon(Canvas& c, float, bool popped) {
  if (!popped) {
    D::ellipse(c, 0, -110, 62, 74, "#e84a3a", OUT, 2.5f);
    for (int i = -2; i <= 2; i++) {
      if (!(i % 2)) continue;  // the red stripes are the colour underneath
      c.fillStyle("#ffd23a");
      ellipseBand(c, 0, -110, 62, 74, i * 26.f - 8, i * 26.f + 8);
    }
    D::ellipse(c, 0, -110, 62, 74, nullptr, OUT, 2.5f);
    for (float x : {-30.f, 30.f}) D::line(c, x, -52, x * 0.5f, -12, "#5a3a1a", 1.5f);
  }
  D::rr(c, -20, -14, 40, 28, 4, "#a8743a", OUT, 2);
  for (int i = 0; i < 4; i++) D::line(c, -18.f + i * 12, -12, -18.f + i * 12, 12, "rgba(0,0,0,0.25)", 1.5f);
}
void boat(Canvas& c, float t) {
  c.save(); c.rotate(std::sin(t * 1.6f) * 0.04f);
  c.beginPath(); c.moveTo(-70, -20); c.lineTo(70, -20); c.quadraticCurveTo(60, 8, 40, 10); c.lineTo(-50, 10); c.quadraticCurveTo(-66, 0, -70, -20);
  c.fillStyle("#9a5a2a"); c.fill(); c.lineWidth(2.5); c.strokeStyle(OUT); c.stroke();
  D::line(c, -64, -14, 64, -14, "#c8884a", 3);
  float row = std::sin(t * 3);
  D::line(c, -10, -30, -60 + row * 12, 14, "#6a4020", 4);
  c.restore();
}
void gondola(Canvas& c, float) {
  D::line(c, 0, -60, 0, -34, "#333", 3);
  D::rr(c, -30, -36, 60, 50, 10, "#d83a2c", OUT, 2.5f);
  D::rr(c, -22, -28, 44, 20, 5, "rgba(190,230,255,0.9)", OUT, 1.5f);
}
void star(Canvas& c, float) {
  c.save(); c.rotate(-0.4);
  c.fillStyle(linear(-160, 0, 0, 0).stop(0, "rgba(255,255,255,0)").stop(1, "rgba(255,250,210,0.9)"));
  c.beginPath(); c.moveTo(-160, -2); c.lineTo(0, -5); c.lineTo(0, 5); c.lineTo(-160, 2); c.fill();
  c.restore();
  std::vector<float> pts;
  for (int i = 0; i < 10; i++) { float a = -U::PI / 2 + i * U::PI / 5, r = i % 2 ? 6.f : 15.f; pts.push_back(std::cos(a) * r); pts.push_back(std::sin(a) * r); }
  D::poly(c, pts, "#fff4b0", "#e8b020", 2);
}
void feather(Canvas& c, float x, float y, float a, float s, BLRgba32 col) {
  c.save(); c.translate(x, y); c.rotate(a); c.scale(s, s);
  c.beginPath(); c.moveTo(-10, 0); c.quadraticCurveTo(0, -6, 10, 0); c.quadraticCurveTo(0, 6, -10, 0);
  c.fillStyle(col); c.fill();
  c.strokeStyle("rgba(0,0,0,0.3)"); c.lineWidth(1); c.beginPath(); c.moveTo(-10, 0); c.lineTo(10, 0); c.stroke();
  c.restore();
}
}  // namespace S
}  // namespace FF
