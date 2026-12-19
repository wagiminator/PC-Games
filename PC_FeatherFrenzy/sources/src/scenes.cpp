// FEATHER FRENZY (native): the eight hunting grounds (js/scenes.js). Every level is a panorama of three parallax layers
// (far, middle, near) with props: hiding places, bonus objects, animals you must not shoot and movers.
#include <cmath>
#include "game.h"

namespace FF {
using D::OUT;
const float PAR[3] = {0.3f, 0.6f, 1.f};
const float SCALE[3] = {0.34f, 0.58f, 0.92f};
int layerWidth(int i) { return (int)std::lround(W + RANGE * PAR[i]); }
std::vector<Level> LEVELS;

/* ---------- prop factories ---------- */
static Prop peek(int layer, float x, float y, const char* cover, float s = 1, float rise = 46, const char* col = nullptr) {
  Prop p; p.kind = PK::Peek; p.layer = layer; p.x = x; p.y = y; p.cover = cover; p.s = s; p.rise = rise; p.col = col;
  return p;
}
static Prop window(int layer, float x, float y, float cx, float cy, float cw, float ch, float s, float rise, const char* frame) {
  Prop p = peek(layer, x, y, "window", s, rise);
  p.hasClip = true; p.clip[0] = cx; p.clip[1] = cy; p.clip[2] = cw; p.clip[3] = ch; p.frame = frame;
  return p;
}
static Prop bonus(int layer, float x, float y, const char* type, int points, float h0, float h1, float h2, float h3) {
  Prop p; p.kind = PK::Bonus; p.layer = layer; p.x = x; p.y = y; p.type = type; p.points = points;
  p.hasHB = true; p.hb[0] = h0; p.hb[1] = h1; p.hb[2] = h2; p.hb[3] = h3;
  return p;
}
static Prop flush(int layer, float x, float y, const char* type, float h0, float h1, float h2, float h3, float s = 1, const char* col = nullptr, const char* snow = nullptr) {
  Prop p; p.kind = PK::Flush; p.layer = layer; p.x = x; p.y = y; p.type = type; p.s = s; p.col = col; p.snow = snow;
  p.hasHB = true; p.hb[0] = h0; p.hb[1] = h1; p.hb[2] = h2; p.hb[3] = h3;
  return p;
}
static Prop critter(int layer, const char* animal, float x0, float x1, float y, float speed = 22, bool perch = false) {
  Prop p; p.kind = PK::Critter; p.layer = layer; p.animal = animal; p.x0 = x0; p.x1 = x1; p.x = (x0 + x1) / 2; p.y = y; p.speed = speed; p.perch = perch;
  return p;
}
template <class F> static Prop with(Prop p, F f) { f(p); return p; }

/* ---------- sky ---------- */
struct SkyOpt {
  std::vector<const char*> stops;
  bool sun = false; float sx = 0, sy = 0, sr = 0; const char* sunCol = nullptr;
  bool moon = false; float mx = 0, my = 0;
  bool stars = false;
  int clouds = 0;
  const char* cloudCol = "rgba(255,255,255,0.85)";
};
static std::function<void(Canvas&, float, float)> sky(const char* top, const char* bottom, SkyOpt o) {
  if (o.stops.empty()) o.stops = {top, bottom};
  return [o](Canvas& c, float t, float cam) {
    D::vgrad(c, 0, 0, W, H, o.stops);
    if (o.sun) {
      c.fillStyle(radial(o.sx, o.sy, o.sr * 0.3, o.sx, o.sy, o.sr * 3).stop(0, o.sunCol).stop(1, "rgba(255,255,255,0)"));
      c.fillRect(0, 0, W, H);
      D::circle(c, o.sx, o.sy, o.sr, "#fff6d0", nullptr, 0);
    }
    if (o.moon) {
      float mx = o.mx, my = o.my;
      c.fillStyle(radial(mx, my, 20, mx, my, 160).stop(0, "rgba(255,250,220,0.35)").stop(1, "rgba(255,250,220,0)"));
      c.fillRect(0, 0, W, H);
      D::circle(c, mx, my, 44, "#fffbe4", nullptr, 0);
      D::circle(c, mx - 12, my - 8, 8, "rgba(200,200,180,0.5)", nullptr, 0);
      D::circle(c, mx + 14, my + 10, 6, "rgba(200,200,180,0.5)", nullptr, 0);
    }
    if (o.stars) {
      U::Rng r(5);
      for (int i = 0; i < 120; i++) {
        float x = std::fmod(r() * (W + 600) - cam * 0.05f, W + 600);
        float a = 0.3f + 0.5f * std::fabs(std::sin(t * (0.5f + r()) + i));
        c.fillStyle(rgba(255, 255, 255, a));
        c.fillRect(x < 0 ? x + W + 600 : x, r() * 360, 2, 2);
      }
    }
    if (o.clouds) {
      U::Rng r(11);
      for (int i = 0; i < o.clouds; i++) {
        float span = W + 700;
        float a = r() * span, b = t * (6 + r() * 8);
        float x = std::fmod(std::fmod(a + b - cam * 0.12f, span) + span, span) - 350;
        float y = 50 + r() * 180, s = 0.6f + r() * 0.7f;
        D::cloud(c, x, y, s, o.cloudCol);
      }
    }
  };
}

/* ---------- prop drawing ---------- */
void drawCover(Canvas& c, const Prop& p) {
  const Str& k = p.cover;
  float s = p.s, x = p.x, y = p.y;
  if (k == "bush") D::bush(c, x, y, 44 * s, p.col ? p.col : "#4a7d34");
  else if (k == "heather") { D::bush(c, x, y, 42 * s, "#6a7a3a"); D::dots(c, x - 40 * s, x + 40 * s, y - 60 * s, y - 10, {"#a05aa8", "#c07ac8"}, (uint32_t)(int)x, 26, 2, 4); }
  else if (k == "rock") D::rock(c, x, y, 110 * s, 64 * s, p.col ? p.col : "#8a8a84");
  else if (k == "wall") {
    float w = 150 * s, h = 48 * s;
    c.fillStyle("#8a8378"); c.fillRect(x - w / 2, y - h, w, h);
    c.save(); c.clipRect(x - w / 2, y - h, w, h);
    c.strokeStyle("rgba(0,0,0,0.25)"); c.lineWidth(2);
    int kk = 0;
    for (float yy = y - h; yy < y; yy += 16 * s, kk++)
      for (float xx = x - w / 2 - (kk % 2) * 13 * s; xx < x + w / 2; xx += 26 * s) c.strokeRect(xx, yy, 26 * s, 16 * s);
    c.restore();
  } else if (k == "hay") {
    c.beginPath(); c.moveTo(x - 70 * s, y); c.quadraticCurveTo(x - 60 * s, y - 90 * s, x, y - 96 * s); c.quadraticCurveTo(x + 60 * s, y - 90 * s, x + 70 * s, y); c.closePath();
    c.fillStyle("#e0b94e"); c.fill();
    c.strokeStyle("rgba(140,100,20,0.6)"); c.lineWidth(2);
    for (int i = -3; i <= 3; i++) { c.beginPath(); c.moveTo(x + i * 16 * s, y); c.lineTo(x + i * 10 * s, y - 70 * s); c.stroke(); }
  } else if (k == "bale") {
    D::rr(c, x - 60 * s, y - 56 * s, 120 * s, 56 * s, 22 * s, "#d8b04a", "#8a6a1a", 2);
    for (int i = 0; i < 4; i++) D::line(c, x - 50 * s, y - 46 * s + i * 12 * s, x + 50 * s, y - 46 * s + i * 12 * s, "rgba(140,100,20,0.4)", 2);
  } else if (k == "stump") {
    D::rr(c, x - 36 * s, y - 50 * s, 72 * s, 50 * s, 6, "#7a5232", OUT, 2); D::ellipse(c, x, y - 50 * s, 36 * s, 10 * s, "#c89a62", OUT, 2);
  } else if (k == "reeds") {
    c.lineCap(BL_STROKE_CAP_ROUND);
    for (int i = 0; i < 16; i++) {
      float xx = x - 50 * s + i * 6.5f * s, h = (60 + ((i * 37) % 30)) * s;
      c.strokeStyle(i % 2 ? "#5a7a2a" : "#6e8e34"); c.lineWidth(4 * s);
      c.beginPath(); c.moveTo(xx, y); c.quadraticCurveTo(xx + 4, y - h * 0.6f, xx + (i % 3 - 1) * 6, y - h); c.stroke();
      if (i % 4 == 1) D::ellipse(c, xx + (i % 3 - 1) * 6, y - h, 3.5f * s, 10 * s, "#6a4224", nullptr, 0);
    }
  } else if (k == "crate") {
    D::rr(c, x - 44 * s, y - 70 * s, 88 * s, 70 * s, 3, "#a87a44", OUT, 2);
    D::line(c, x - 44 * s, y - 70 * s, x + 44 * s, y, "#7a5228", 4 * s); D::line(c, x + 44 * s, y - 70 * s, x - 44 * s, y, "#7a5228", 4 * s);
  } else if (k == "barrel") {
    D::rr(c, x - 32 * s, y - 72 * s, 64 * s, 72 * s, 14 * s, "#8a5a2c", OUT, 2);
    for (float f : {0.2f, 0.8f}) D::line(c, x - 32 * s, y - 72 * s * (1 - f), x + 32 * s, y - 72 * s * (1 - f), "#555", 4 * s);
  } else if (k == "igloo") {
    c.beginPath(); c.arc(x, y, 80 * s, U::PI, 0); c.closePath(); c.fillStyle("#f2f6fb"); c.fill(); c.strokeStyle("#b8c6d8"); c.lineWidth(2); c.stroke();
    for (int i = 1; i < 4; i++) {
      c.beginPath(); c.arc(x, y, 80 * s, U::PI, 0); c.stroke();
      c.beginPath(); c.moveTo(x - 80 * s, y - i * 18 * s); c.lineTo(x + 80 * s, y - i * 18 * s); c.stroke();
    }
  } else if (k == "drift") {
    c.beginPath(); c.moveTo(x - 90 * s, y); c.quadraticCurveTo(x - 40 * s, y - 70 * s, x + 10 * s, y - 56 * s); c.quadraticCurveTo(x + 70 * s, y - 50 * s, x + 90 * s, y); c.closePath();
    c.fillStyle("#f4f8fc"); c.fill(); c.strokeStyle("#c4d2e2"); c.lineWidth(2); c.stroke();
  } else if (k == "chimney") {
    D::rr(c, x - 22 * s, y - 40 * s, 44 * s, 60 * s, 2, "#8a3e2a", OUT, 2); D::rr(c, x - 27 * s, y - 46 * s, 54 * s, 10 * s, 2, "#6a2e1e", OUT, 2);
  } else if (k == "window") {
    float cx = p.clip[0], cy = p.clip[1], cw = p.clip[2], ch = p.clip[3];
    c.lineWidth(6 * s); c.strokeStyle(p.frame ? p.frame : "#f2ead8"); c.strokeRect(x + cx, y + cy, cw, ch);
    c.lineWidth(3 * s); c.beginPath(); c.moveTo(x + cx + cw / 2, y + cy); c.lineTo(x + cx + cw / 2, y + cy + ch * 0.35f); c.stroke();
  } else if (k == "battlement") {
    c.fillStyle("#8a7a6a"); c.fillRect(x - 60 * s, y - 20 * s, 120 * s, 20 * s);
    for (int i = 0; i < 3; i++) c.fillRect(x - 60 * s + i * 46 * s, y - 34 * s, 28 * s, 16 * s);
    c.fillStyle("rgba(0,0,0,0.15)"); c.fillRect(x - 60 * s, y - 4 * s, 120 * s, 4 * s);
  } else if (k == "well") {
    D::rr(c, x - 46 * s, y - 56 * s, 92 * s, 56 * s, 4, "#9a948a", OUT, 2);
    for (int i = 0; i < 3; i++) D::line(c, x - 46 * s, y - 40 * s + i * 16 * s, x + 46 * s, y - 40 * s + i * 16 * s, "rgba(0,0,0,0.25)", 2);
  } else if (k == "pumpkins") {
    static const float P[3][2] = {{-30, 26}, {24, 30}, {0, 20}};
    for (auto& q : P) {
      float dx = q[0], r = q[1];
      D::ellipse(c, x + dx * s, y - r * s, r * 1.2f * s, r * s, "#e8832a", OUT, 2);
      D::line(c, x + dx * s, y - 2 * r * s, x + dx * s + 4, y - 2 * r * s - 10, "#4a6a2a", 4);
    }
  }
}

void drawBonus(Canvas& c, const Prop& p, float t) {
  const Str& k = p.type;
  float x = p.x, y = p.y;
  if (k == "windmill") {
    c.fillStyle("#e8dfcc"); c.beginPath(); c.moveTo(x - 40, y); c.lineTo(x - 26, y - 190); c.lineTo(x + 26, y - 190); c.lineTo(x + 40, y); c.fill();
    c.fillStyle("#7a3a24"); c.beginPath(); c.moveTo(x - 34, y - 186); c.lineTo(x, y - 226); c.lineTo(x + 34, y - 186); c.fill();
    c.fillStyle("#4a3020"); c.fillRect(x - 10, y - 40, 20, 40); c.fillRect(x - 8, y - 130, 16, 20);
    c.save(); c.translate(x, y - 196); c.rotate(p.ang);
    for (int i = 0; i < 4; i++) {
      c.rotate(U::PI / 2);
      c.fillStyle("#6a4a2a"); c.fillRect(-3, 0, 6, 110);
      c.fillStyle("rgba(240,232,214,0.95)"); c.fillRect(4, 22, 22, 86);
      c.strokeStyle("#6a4a2a"); c.lineWidth(1.5);
      for (float yy = 30; yy < 108; yy += 14) { c.beginPath(); c.moveTo(4, yy); c.lineTo(26, yy); c.stroke(); }
    }
    c.restore(); D::circle(c, x, y - 196, 7, "#4a3020", nullptr, 0);
  } else if (k == "signpost") {
    c.fillStyle("#6a4a2a"); c.fillRect(x - 6, y - 150, 12, 150);
    static const char* labels[3] = {"FARM", "LAKE", "MOOR"};
    for (int i = 0; i < 3; i++) {
      c.save(); c.translate(x, y - 136 + i * 34); c.rotate((p.rot + i * 0.6f) * (i % 2 ? -1 : 1) * 0.2f + p.spin * (i + 1));
      float d = i % 2 ? -1.f : 1.f;
      D::poly(c, {0, -12, d * 90, -12, d * 104, 0, d * 90, 12, 0, 12}, "#c89a5a", OUT, 2);
      D::text(c, labels[i], d * 48, 1, 15, "#4a2a10", Align::Center, D::plain());
      c.restore();
    }
  } else if (k == "scarecrow") {
    float sw = std::sin(t * 1.3f) * 0.04f + p.wob * std::sin(t * 20);
    c.save(); c.translate(x, y); c.rotate(sw);
    c.fillStyle("#6a4a2a"); c.fillRect(-5, -170, 10, 170); c.fillRect(-60, -130, 120, 9);
    D::poly(c, {-50, -128, 50, -128, 30, -62, -30, -62}, "#4a6a9a", OUT, 2);
    D::rr(c, -30, -70, 60, 12, 2, "#8a6a3a", nullptr, 0);
    for (int s : {-1, 1}) D::poly(c, {s * 56.f, -130, s * 72.f, -112, s * 62.f, -110, s * 70.f, -100, s * 52.f, -118}, "#e0c060", nullptr, 0);
    D::circle(c, 0, -150, 24, "#e8d6a0", OUT, 2);
    D::line(c, -10, -154, -4, -148, "#222", 2.5f); D::line(c, -4, -154, -10, -148, "#222", 2.5f); D::line(c, 4, -154, 10, -148, "#222", 2.5f); D::line(c, 10, -154, 4, -148, "#222", 2.5f);
    c.beginPath(); c.arc(0, -144, 9, 0.2f, U::PI - 0.2f); c.strokeStyle("#222"); c.lineWidth(2); c.stroke();
    if (!p.done) { D::ellipse(c, 0, -170, 40, 8, "#7a5a2a", OUT, 2); D::rr(c, -22, -196, 44, 28, 6, "#7a5a2a", OUT, 2); D::rr(c, -22, -178, 44, 6, 1, "#b03a2a", nullptr, 0); }
    c.restore();
  } else if (k == "weathervane") {
    D::line(c, x, y, x, y - 70, "#333", 4);
    c.save(); c.translate(x, y - 70); c.scale(std::cos(p.ang != 0 ? p.ang : t * 0.4f), 1);
    D::poly(c, {-30, 0, -10, -10, 0, -30, 10, -26, 6, -14, 26, -10, 30, 0}, "#2a2a2a", nullptr, 0);
    c.restore();
    D::line(c, x - 24, y - 40, x + 24, y - 40, "#333", 2); D::line(c, x, y - 52, x, y - 28, "#333", 2);
  } else if (k == "tractor") {
    float j = p.hitT > 0 ? std::sin(p.hitT * 40) * 4 : 0;
    c.save(); c.translate(x, y + j);
    D::rr(c, -90, -90, 120, 56, 8, "#3a8a3a", OUT, 2.5f); D::rr(c, -40, -150, 76, 66, 8, "#3a8a3a", OUT, 2.5f);
    D::rr(c, -30, -140, 56, 40, 4, "rgba(190,230,255,0.85)", OUT, 2);
    D::rr(c, 30, -76, 60, 40, 6, "#3a8a3a", OUT, 2.5f); D::rr(c, 70, -110, 10, 40, 3, "#333", nullptr, 0);
    D::circle(c, -30, -36, 40, "#2a2a2a", OUT, 3); D::circle(c, -30, -36, 18, "#e8c040", OUT, 2);
    D::circle(c, 64, -26, 26, "#2a2a2a", OUT, 3); D::circle(c, 64, -26, 11, "#e8c040", OUT, 2);
    c.restore();
  } else if (k == "mushroom") {
    float sq = p.done ? 0.35f : 1;
    c.save(); c.translate(x, y); c.scale(1 + (1 - sq) * 0.5f, sq);
    D::rr(c, -10, -36, 20, 36, 8, "#f2ead8", OUT, 2);
    c.beginPath(); c.arc(0, -34, 34, U::PI, 0); c.closePath(); c.fillStyle("#d8322a"); c.fill(); c.lineWidth(2); c.strokeStyle(OUT); c.stroke();
    static const float P[4][3] = {{-16, -50, 6}, {6, -58, 5}, {18, -44, 5}, {-4, -42, 4}};
    for (auto& q : P) D::circle(c, q[0], q[1], q[2], "#fff", nullptr, 0);
    c.restore();
  } else if (k == "beehive") {
    if (!p.done) {
      D::line(c, x, y - 80, x, y - 56, "#5a3a1a", 3);
      for (int i = 0; i < 4; i++) D::ellipse(c, x, y - 44 + i * 12, 26 - std::fabs(i - 1.5f) * 5, 8, "#e8b030", OUT, 2);
    } else D::ellipse(c, x + 6, y + 210, 26, 14, "#e8b030", OUT, 2);
  } else if (k == "lighthouse") {
    c.fillStyle("#f2f2ee"); c.beginPath(); c.moveTo(x - 34, y); c.lineTo(x - 22, y - 220); c.lineTo(x + 22, y - 220); c.lineTo(x + 34, y); c.fill();
    c.fillStyle("#d83a2c");
    for (float yy : {40.f, 110.f, 180.f}) {
      c.beginPath(); c.moveTo(x - 34 + yy * 0.055f, y - yy); c.lineTo(x - 34 + (yy + 34) * 0.055f, y - yy - 34); c.lineTo(x + 34 - (yy + 34) * 0.055f, y - yy - 34); c.lineTo(x + 34 - yy * 0.055f, y - yy); c.fill();
    }
    D::rr(c, x - 26, y - 236, 52, 16, 3, "#333", nullptr, 0);
    bool on = p.done;
    D::rr(c, x - 18, y - 266, 36, 30, 4, on ? "#fff6a0" : "#c8d8e0", OUT, 2);
    c.fillStyle("#d83a2c"); c.beginPath(); c.moveTo(x - 24, y - 266); c.lineTo(x, y - 290); c.lineTo(x + 24, y - 266); c.fill();
    if (on) {
      c.save(); c.translate(x, y - 251); c.rotate(t * 1.5f);
      c.fillStyle(linear(0, 0, 400, 0).stop(0, "rgba(255,250,180,0.6)").stop(1, "rgba(255,250,180,0)"));
      c.beginPath(); c.moveTo(0, 0); c.lineTo(400, -50); c.lineTo(400, 50); c.fill();
      c.restore();
    }
  } else if (k == "buoy") {
    float b = std::sin(t * 2 + x) * 4;
    c.save(); c.translate(x, y + b); c.rotate(std::sin(t * 1.7f) * 0.1f);
    D::poly(c, {-22, 0, 22, 0, 12, -40, -12, -40}, "#e84a2a", OUT, 2); D::rr(c, -14, -26, 28, 8, 1, "#fff", nullptr, 0);
    D::line(c, 0, -40, 0, -66, "#333", 3); D::circle(c, 0, -70, 6, p.hitT > 0 ? "#fff6a0" : "#d8c040", OUT, 1.5f);
    c.restore();
  } else if (k == "flag") {
    const char* col = p.col ? p.col : "#2a5aa8";
    D::line(c, x, y, x, y - 90, "#4a3a2a", 4);
    if (p.done) {
      float kk = std::min(1.f, p.doneT);
      c.save(); c.translate(x, y - 80 + kk * 70); c.rotate(kk * 1.2f); D::poly(c, {0, 0, 50, 6, 0, 26}, col, OUT, 2); c.restore();
      return;
    }
    c.beginPath(); c.moveTo(x, y - 88);
    for (float xx = 0; xx <= 60; xx += 6) c.lineTo(x + xx, y - 88 + std::sin(t * 5 + xx * 0.12f) * 4);
    for (float xx = 60; xx >= 0; xx -= 6) c.lineTo(x + xx, y - 58 + std::sin(t * 5 + xx * 0.12f) * 4);
    c.closePath(); c.fillStyle(col); c.fill(); c.lineWidth(2); c.strokeStyle(OUT); c.stroke();
    D::circle(c, x + 26, y - 73 + std::sin(t * 5 + 3) * 4, 7, "#ffd23a", nullptr, 0);
  } else if (k == "armor") {
    c.save(); c.translate(x, y + (p.hitT > 0 ? std::sin(p.hitT * 40) * 3 : 0));
    D::rr(c, -14, -60, 12, 60, 4, "#a8b0bc", OUT, 2); D::rr(c, 4, -60, 12, 60, 4, "#a8b0bc", OUT, 2);
    D::rr(c, -26, -130, 52, 74, 14, "#b8c0cc", OUT, 2.5f); D::line(c, 0, -126, 0, -62, "rgba(0,0,0,0.25)", 2);
    D::rr(c, -38, -126, 14, 56, 6, "#a8b0bc", OUT, 2); D::rr(c, 24, -126, 14, 56, 6, "#a8b0bc", OUT, 2);
    D::line(c, 38, -76, 42, -170, "#888", 4); D::poly(c, {36, -170, 42, -196, 48, -170}, "#ccc", OUT, 1.5f);
    if (!p.done) { D::rr(c, -20, -170, 40, 42, 16, "#c8d0dc", OUT, 2.5f); D::rr(c, -14, -154, 28, 5, 2, "#333", nullptr, 0); D::poly(c, {-4, -170, 0, -196, 4, -170}, "#d83a2c", nullptr, 0); }
    c.restore();
  } else if (k == "snowman") {
    D::circle(c, x, y - 40, 44, "#f8fbff", "#b8c6d8", 2); D::circle(c, x, y - 108, 32, "#f8fbff", "#b8c6d8", 2);
    for (int i = 0; i < 3; i++) D::circle(c, x, y - 96 + i * 18 - 20, 3.5f, "#333", nullptr, 0);
    D::line(c, x - 30, y - 110, x - 66, y - 140, "#6a4a2a", 4); D::line(c, x + 30, y - 110, x + 66, y - 136, "#6a4a2a", 4);
    if (!p.done) {
      D::circle(c, x, y - 162, 24, "#f8fbff", "#b8c6d8", 2);
      D::circle(c, x - 8, y - 168, 3, "#222", nullptr, 0); D::circle(c, x + 8, y - 168, 3, "#222", nullptr, 0);
      D::poly(c, {x, y - 162, x + 26, y - 158, x, y - 154}, "#f07a1a", nullptr, 0);
      D::rr(c, x - 20, y - 202, 40, 26, 3, "#2a2a2a", nullptr, 0); D::rr(c, x - 28, y - 182, 56, 6, 2, "#2a2a2a", nullptr, 0);
    }
    D::rr(c, x - 32, y - 140, 64, 10, 4, "#c83030", nullptr, 0);
  } else if (k == "clock") {
    D::circle(c, x, y, 34, "#f6efdc", OUT, 3);
    for (int i = 0; i < 12; i++) { float a = (i / 12.f) * U::TAU; D::line(c, x + std::cos(a) * 26, y + std::sin(a) * 26, x + std::cos(a) * 30, y + std::sin(a) * 30, "#333", 2); }
    float sp = p.done ? t * 6 : t * 0.02f;
    float a1 = -U::PI / 2 + sp, a2 = -U::PI / 2 + sp * 12 + 2;
    D::line(c, x, y, x + std::cos(a1) * 16, y + std::sin(a1) * 16, "#222", 4);
    D::line(c, x, y, x + std::cos(a2) * 25, y + std::sin(a2) * 25, "#222", 2.5f);
  } else if (k == "laundry") {
    D::line(c, x - 120, y - 100, x + 120, y - 96, "#555", 2);
    static const char* cols[4] = {"#e8e0d0", "#5a8ac8", "#d84a3a", "#f2d24a"};
    static const float dxs[4] = {-80, -20, 40, 92};
    for (int i = 0; i < 4; i++) {
      if (p.done && i == 1) {
        float kk = std::min(1.f, p.doneT);
        c.save(); c.translate(x + dxs[i], y - 98 + kk * 98); c.rotate(kk * 0.8f); D::rr(c, -18, 0, 36, 44, 4, cols[i], OUT, 2); c.restore();
        continue;
      }
      c.save(); c.translate(x + dxs[i], y - 98); c.rotate(std::sin(t * 2 + i) * 0.08f);
      D::rr(c, -18, 0, 36, i % 2 ? 44.f : 34.f, 4, cols[i], OUT, 2); D::circle(c, -10, 0, 3, "#999", nullptr, 0); D::circle(c, 10, 0, 3, "#999", nullptr, 0);
      c.restore();
    }
  } else if (k == "pumpkin") {
    if (p.done) { for (int i = 0; i < 5; i++) D::ellipse(c, x - 30 + i * 15, y - 6, 10, 6, "#e8832a", OUT, 1.5f); return; }
    D::ellipse(c, x, y - 30, 38, 30, "#e8832a", OUT, 2.5f);
    for (float dx : {-14.f, 14.f}) { c.beginPath(); c.ellipse(x + dx, y - 30, 12, 29, 0, 0, U::TAU); c.strokeStyle("rgba(120,50,0,0.4)"); c.lineWidth(2); c.stroke(); }
    D::poly(c, {x - 16, y - 38, x - 6, y - 38, x - 11, y - 46}, "#3a1a00", nullptr, 0); D::poly(c, {x + 6, y - 38, x + 16, y - 38, x + 11, y - 46}, "#3a1a00", nullptr, 0);
    c.beginPath(); c.moveTo(x - 18, y - 24); c.lineTo(x - 8, y - 18); c.lineTo(x, y - 24); c.lineTo(x + 8, y - 18); c.lineTo(x + 18, y - 24); c.lineTo(x, y - 14); c.closePath();
    c.fillStyle("#3a1a00"); c.fill();
    D::rr(c, x - 4, y - 66, 8, 10, 2, "#4a6a2a", nullptr, 0);
  } else if (k == "bell") {
    float sw = p.hitT > 0 ? std::sin(p.hitT * 12) * 0.5f * p.hitT : 0;
    c.save(); c.translate(x, y - 40); c.rotate(sw);
    c.beginPath(); c.moveTo(-26, 34); c.quadraticCurveTo(-24, 0, 0, -2); c.quadraticCurveTo(24, 0, 26, 34); c.closePath();
    c.fillStyle("#c89a30"); c.fill(); c.lineWidth(2); c.strokeStyle(OUT); c.stroke();
    D::circle(c, 0, 36, 6, "#8a6a20", OUT, 1.5f);
    c.restore();
  } else if (k == "lantern") {
    D::line(c, x, y, x, y - 140, "#2a2a2a", 6);
    D::line(c, x, y - 140, x + 34, y - 140, "#2a2a2a", 4);
    bool on = p.lit > 0;
    D::rr(c, x + 20, y - 140, 28, 38, 6, on ? "#ffe680" : "#4a4a3a", OUT, 2);
    if (on) D::circle(c, x + 34, y - 120, 40, "rgba(255,230,120,0.25)", nullptr, 0);
  }
}

void drawFlush(Canvas& c, const Prop& p, float t) {
  const Str& k = p.type;
  float x = p.x, y = p.y;
  if (k == "oak") D::tree(c, x, y, 110 * p.s, p.col ? p.col : "#4f8a3a", "#5b3b22", (uint32_t)(int)x);
  else if (k == "apple") { D::tree(c, x, y, 100, "#4f8a3a", "#5b3b22", 7); D::dots(c, x - 90, x + 90, y - 230, y - 110, {"#d8322a"}, 9, std::max(0, 16 - p.used * 4), 6, 8); }
  else if (k == "pine") D::pine(c, x, y, 300 * p.s, p.col ? p.col : "#2f5a34", p.snow);
  else if (k == "willow") {
    D::tree(c, x, y, 90, "#6a8a3a", "#4a3020", 3);
    for (int i = 0; i < 18; i++) D::line(c, x - 90 + i * 10, y - 190, x - 92 + i * 10 + std::sin(t + i) * 4, y - 70 - (i % 3) * 10, "#5a7a2a", 3);
  } else if (k == "spooky") {
    c.strokeStyle("#1a1418"); c.lineCap(BL_STROKE_CAP_ROUND);
    c.lineWidth(26); c.beginPath(); c.moveTo(x, y); c.lineTo(x + 10, y - 180); c.stroke();
    c.lineWidth(10);
    static const float B[5][2] = {{-2.4f, 120}, {-0.7f, 130}, {-1.9f, 90}, {-1.1f, 100}, {-2.8f, 70}};
    for (auto& b : B) {
      float a = b[0], l = b[1];
      c.beginPath(); c.moveTo(x + 8, y - 150);
      c.quadraticCurveTo(x + 8 + std::cos(a) * l * 0.6f, y - 150 + std::sin(a) * l * 0.4f, x + 8 + std::cos(a) * l, y - 150 + std::sin(a) * l);
      c.stroke();
    }
    D::ellipse(c, x + 4, y - 110, 9, 14, "#0a0608", nullptr, 0);
  }
}

/* ================= the levels ================= */
void initLevels() {
  LEVELS.clear();
  using V = std::vector<const char*>;

  // 1 – Highland Moor
  {
    Level L;
    L.id = "moor"; L.name = "Highland Moor"; L.sub = "Heather, a windmill and a cheeky scarecrow"; L.song = "moor"; L.target = 400;
    L.skin = "brown"; L.speed = 1; L.active = 7; L.mix[0] = 0.3f; L.mix[1] = 0.4f; L.mix[2] = 0.3f; L.golden = 0.02f; L.walkers = 2;
    L.ground[1] = 500; L.ground[2] = 650;
    SkyOpt o; o.sun = true; o.sx = 1040; o.sy = 110; o.sr = 46; o.sunCol = "rgba(255,240,180,0.6)"; o.clouds = 7;
    L.sky = sky("#5aa8e2", "#e0f2fb", o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 330, 90, 3, "#9aa8cc"); D::ridge(c, 0, w, 352, 50, 4, "#8a9cb6");
      D::ridge(c, 0, w, 410, 30, 5, "#7d9a6a");
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 470, 36, 8, "#7f9c46");
      D::dots(c, 0, w, 470, 560, {"#8e5a96", "#a46aa8", "#6e7e3a"}, 3, 900, 2, 5);
      D::HouseOpt ho; ho.door = true;
      D::house(c, 2240, 500, 150, 70, "#b8a88e", "#5a4a3a", ho);
      D::fence(c, 300, 1100, 520, 30, "#7a6a54");
      for (float x : {180.f, 900.f, 2600.f}) D::rock(c, x, 520, 70, 34, "#8c8c86");
    };
    L.paint[2] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 640, 22, 12, "#5f7d30");
      D::vgrad(c, 0, 660, w, 60, {"rgba(60,80,20,0)", "rgba(40,60,10,0.6)"});
      D::dots(c, 0, w, 630, 720, {"#7a4a86", "#9a5aa0", "#4f6a26"}, 13, 1400, 2, 6);
      D::tufts(c, 0, w, 630, 720, "#3f5a1a", 14, 260, 22);
    };
    L.props = {
      with(bonus(1, 1500, 485, "windmill", 25, -110, -310, 110, 0), [](Prop& p) { p.spinny = true; }),
      flush(1, 640, 500, "oak", -120, -260, 120, -120),
      critter(1, "sheep", 1750, 2150, 505),
      critter(1, "sheep", 400, 700, 512, 16),
      peek(1, 1050, 512, "rock", 0.7f, 34),
      peek(1, 2600, 506, "heather", 0.8f, 36),
      peek(0, 900, 402, "bush", 0.5f, 22, "#6f8c56"),
      bonus(2, 900, 652, "signpost", 15, -110, -160, 110, 0),
      bonus(2, 2300, 648, "scarecrow", 20, -60, -200, 60, 0),
      peek(2, 420, 660, "heather", 1.2f, 60),
      peek(2, 1650, 655, "rock", 1.1f, 60),
      peek(2, 3000, 660, "wall", 1.2f, 58),
      peek(2, 3550, 662, "heather", 1.1f, 58),
    };
    L.plane = "FEATHER FRENZY"; L.balloon = true;
    LEVELS.push_back(std::move(L));
  }
  // 2 – Farmyard
  {
    Level L;
    L.id = "farm"; L.name = "Sunny Farmyard"; L.sub = "Barn windows, haystacks and a grumpy cow"; L.song = "farm"; L.target = 500;
    L.skin = "brown"; L.speed = 1.08f; L.active = 8; L.mix[0] = 0.3f; L.mix[1] = 0.42f; L.mix[2] = 0.28f; L.golden = 0.03f; L.walkers = 3;
    L.ground[1] = 505; L.ground[2] = 655;
    SkyOpt o; o.sun = true; o.sx = 220; o.sy = 120; o.sr = 50; o.sunCol = "rgba(255,230,160,0.55)"; o.clouds = 6;
    L.sky = sky("#78b8ea", "#fdf1d2", o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 360, 50, 21, "#9cbf6a");
      auto yAt = D::ridge(c, 0, w, 400, 34, 22, "#8db35a");
      for (int x = 0; x < w; x += 140) { c.fillStyle((x / 140) % 2 ? "rgba(230,200,90,0.45)" : "rgba(120,160,60,0.35)"); c.fillRect(x, yAt(x) + 6, 140, 26); }
      D::HouseOpt ho; ho.windows = false;
      for (float x : {250.f, 900.f, 1600.f}) D::house(c, x, yAt(x) + 8, 50, 26, "#f2ead8", "#b04a32", ho);
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 500, 14, 23, "#86ad4e");
      D::vgrad(c, 0, 505, w, 60, {"rgba(170,120,60,0)", "rgba(150,110,50,0.4)"});
      // the big red barn
      c.fillStyle("#b8362a"); c.fillRect(1100, 300, 360, 205);
      c.beginPath(); c.moveTo(1080, 300); c.lineTo(1150, 220); c.lineTo(1410, 220); c.lineTo(1480, 300); c.closePath(); c.fillStyle("#5a2a22"); c.fill();
      c.strokeStyle("#f2ead8"); c.lineWidth(8); c.strokeRect(1210, 390, 140, 115);
      c.beginPath(); c.moveTo(1210, 390); c.lineTo(1350, 505); c.moveTo(1350, 390); c.lineTo(1210, 505); c.stroke();
      c.fillStyle("#3a1a14"); c.fillRect(1250, 236, 60, 52); c.fillRect(1130, 330, 50, 44); c.fillRect(1380, 330, 50, 44);
      // silo
      c.fillStyle("#c8c8cc"); c.fillRect(1500, 250, 80, 255); c.beginPath(); c.arc(1540, 250, 40, U::PI, 0); c.fillStyle("#9a9aa4"); c.fill();
      for (float y = 270; y < 500; y += 26) D::line(c, 1500, y, 1580, y, "rgba(0,0,0,0.12)", 2);
      D::fence(c, 100, 1000, 520, 34, "#f2ead8"); D::fence(c, 1700, 2700, 520, 34, "#f2ead8");
      D::HouseOpt ho; ho.door = true;
      D::house(c, 2300, 505, 200, 110, "#f2e2c0", "#8a3a2a", ho);
    };
    L.paint[2] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 648, 12, 31, "#6f9a3c");
      c.fillStyle("#b8925a"); c.beginPath(); c.moveTo(0, 690); c.quadraticCurveTo(w / 2, 670, w, 700); c.lineTo(w, 720); c.lineTo(0, 720); c.fill();
      D::tufts(c, 0, w, 640, 690, "#4a7a24", 32, 200, 18);
      D::fence(c, 0, w, 690, 60, "#9a7044");
    };
    L.props = {
      window(1, 1280, 288, -30, -52, 60, 52, 0.75f, 40, "#f2ead8"),
      window(1, 1155, 374, -25, -44, 50, 44, 0.6f, 32, "#f2ead8"),
      window(1, 1405, 374, -25, -44, 50, 44, 0.6f, 32, "#f2ead8"),
      peek(1, 800, 512, "hay", 0.8f, 40),
      peek(1, 1900, 512, "hay", 0.75f, 40),
      bonus(1, 1280, 220, "weathervane", 20, -36, -110, 36, -20),
      flush(1, 560, 505, "apple", -110, -250, 110, -110),
      critter(1, "cow", 1720, 2150, 512),
      critter(1, "horse", 2600, 2780, 512, 14),
      peek(0, 1300, 410, "hay", 0.4f, 18),
      bonus(2, 2000, 662, "tractor", 15, -130, -160, 100, 0),
      peek(2, 500, 668, "bale", 1.2f, 62),
      peek(2, 1300, 668, "hay", 1.1f, 66),
      peek(2, 2900, 668, "bale", 1.2f, 62),
      peek(2, 3500, 668, "crate", 1.1f, 60),
    };
    L.balloon = true; L.plane = "FRESH EGGS";
    LEVELS.push_back(std::move(L));
  }
  // 3 – Pine Forest
  {
    Level L;
    L.id = "forest"; L.name = "Deep Pine Forest"; L.sub = "Hunting stand, mushrooms and a shy deer"; L.song = "forest"; L.target = 550;
    L.skin = "brown"; L.speed = 1.12f; L.active = 8; L.mix[0] = 0.28f; L.mix[1] = 0.42f; L.mix[2] = 0.3f; L.golden = 0.03f; L.walkers = 2;
    L.ground[1] = 510; L.ground[2] = 660;
    SkyOpt o; o.clouds = 4;
    L.sky = sky("#8cc6dc", "#e8f4e4", o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 340, 60, 41, "#8aa8a0");
      U::Rng r(42);
      for (float x = 0; x < w; x += 22) { float a = r(), b = r(), d = r(); D::pine(c, x + a * 12, 400 + b * 20, 110 + d * 50, "#5e8478"); }
      D::ridge(c, 0, w, 430, 10, 43, "#557868");
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 510, 10, 44, "#4f7a3a");
      U::Rng r(45);
      for (float x = 40; x < w; x += 170) { float a = r(), b = r(); D::pine(c, x + a * 60, 510, 240 + b * 80, "#2f5a3a"); }
      D::dots(c, 0, w, 500, 560, {"#3a6a2a", "#5a8a3a"}, 46, 400, 3, 7);
      // the hunting stand
      c.strokeStyle("#6a4a2a"); c.lineWidth(8);
      c.beginPath(); c.moveTo(1500, 510); c.lineTo(1520, 330); c.moveTo(1640, 510); c.lineTo(1620, 330); c.moveTo(1505, 470); c.lineTo(1635, 400); c.moveTo(1635, 470); c.lineTo(1505, 400); c.stroke();
      c.fillStyle("#8a5a32"); c.fillRect(1500, 250, 140, 90);
      c.fillStyle("#5a3a1a"); c.beginPath(); c.moveTo(1490, 252); c.lineTo(1570, 210); c.lineTo(1650, 252); c.fill();
      c.fillStyle("#2a1a10"); c.fillRect(1530, 270, 80, 34);
    };
    L.paint[2] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 660, 10, 51, "#3e6a2a");
      D::tufts(c, 0, w, 650, 720, "#2e5a1e", 52, 260, 26);
      D::dots(c, 0, w, 660, 720, {"#7a5a3a", "#5a7a2a"}, 53, 500, 2, 5);
      for (float x : {60.f, 1250.f, 2500.f, 3780.f}) {
        c.fillStyle("#4a3220"); c.fillRect(x - 40, 0, 80, 720);
        c.fillStyle("rgba(0,0,0,0.2)"); c.fillRect(x + 10, 0, 30, 720);
        for (float y = 30; y < 700; y += 60) D::line(c, x - 30, y, x - 20, y + 30, "rgba(0,0,0,0.25)", 3);
      }
    };
    L.props = {
      window(1, 1570, 304, -40, -34, 80, 34, 0.6f, 32, "#6a4a2a"),
      flush(1, 700, 512, "pine", -80, -330, 80, -60, 1.1f),
      flush(1, 2300, 512, "pine", -80, -330, 80, -60, 1.15f),
      critter(1, "deer", 1850, 2150, 515, 18),
      peek(1, 1100, 516, "stump", 0.7f, 34),
      peek(1, 2650, 516, "bush", 0.7f, 34, "#3a6a2a"),
      peek(0, 700, 425, "bush", 0.45f, 20, "#4e7464"),
      bonus(2, 600, 668, "mushroom", 10, -36, -70, 36, 0),
      bonus(2, 1900, 668, "mushroom", 10, -36, -70, 36, 0),
      bonus(2, 3150, 668, "mushroom", 10, -36, -70, 36, 0),
      bonus(2, 1290, 360, "beehive", 25, -30, -86, 30, -6),
      peek(2, 300, 672, "stump", 1.3f, 64),
      peek(2, 1600, 672, "bush", 1.3f, 66, "#3e6a28"),
      peek(2, 2900, 672, "bush", 1.2f, 64, "#3e6a28"),
      peek(2, 3500, 672, "stump", 1.2f, 62),
    };
    L.balloon = true;
    LEVELS.push_back(std::move(L));
  }
  // 4 – Lakeside
  {
    Level L;
    L.id = "lake"; L.name = "Silver Lake"; L.sub = "A lighthouse, a rowing boat and a proud swan"; L.song = "lake"; L.target = 650;
    L.skin = "brown"; L.speed = 1.16f; L.active = 8; L.mix[0] = 0.3f; L.mix[1] = 0.4f; L.mix[2] = 0.3f; L.golden = 0.035f; L.walkers = 2;
    L.ground[2] = 660; L.water = 440;
    SkyOpt o; o.sun = true; o.sx = 900; o.sy = 90; o.sr = 40; o.sunCol = "rgba(255,250,220,0.5)"; o.clouds = 6;
    L.sky = sky("#5aa2d8", "#f2f6ee", o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 330, 80, 61, "#7f8fb8");
      D::ridge(c, 0, w, 372, 40, 62, "#6a8a6a");
      D::vgrad(c, 0, 392, w, 328, {"#7ab2d6", "#3e7aa8"});
      int iw = (int)w;
      c.fillStyle("rgba(255,255,255,0.25)"); for (int i = 0; i < 70; i++) c.fillRect((i * 173) % iw, 400 + (i * 37) % 120, 40, 2);
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::vgrad(c, 0, 440, w, 280, {"#5a9ac8", "#2e6a98"});
      int iw = (int)w;
      c.fillStyle("rgba(255,255,255,0.3)"); for (int i = 0; i < 90; i++) c.fillRect((i * 211) % iw, 450 + (i * 53) % 180, 50, 2);
      // headland with the lighthouse
      c.fillStyle("#6a8a4a"); c.beginPath(); c.moveTo(1900, 445); c.quadraticCurveTo(2050, 380, 2250, 400); c.quadraticCurveTo(2400, 420, 2500, 445); c.fill();
      c.fillStyle("#8a8478"); c.beginPath(); c.moveTo(1900, 445); c.lineTo(2500, 445); c.lineTo(2480, 455); c.lineTo(1920, 455); c.fill();
      // jetty
      c.fillStyle("#8a5a32"); c.fillRect(500, 470, 420, 14);
      for (float x = 510; x < 920; x += 60) c.fillRect(x, 470, 10, 60);
    };
    L.paint[2] = [](Canvas& c, float w) {
      c.fillStyle("#7a9a4a"); c.beginPath(); c.moveTo(0, 640);
      for (float x = 0; x <= w; x += 40) c.lineTo(x, 640 + std::sin(x * 0.004f) * 16);
      c.lineTo(w, 720); c.lineTo(0, 720); c.fill();
      c.fillStyle("#c8b48a"); c.beginPath(); c.moveTo(0, 650);
      for (float x = 0; x <= w; x += 40) c.lineTo(x, 650 + std::sin(x * 0.004f) * 16);
      c.lineTo(w, 665); c.lineTo(0, 665); c.fill();
      D::dots(c, 0, w, 660, 720, {"#9a9a92", "#7a7a72", "#b8b0a0"}, 63, 500, 3, 7);
      D::tufts(c, 0, w, 668, 720, "#4a6a2a", 64, 160, 20);
    };
    L.props = {
      bonus(1, 2200, 405, "lighthouse", 25, -36, -300, 36, -200),
      with(bonus(1, 1300, 505, "buoy", 10, -26, -80, 26, 0), [](Prop& p) { p.repeat = 8; }),
      critter(1, "swan", 1500, 1850, 498, 12),
      peek(1, 300, 470, "reeds", 0.7f, 34),
      peek(1, 2700, 470, "reeds", 0.7f, 34),
      flush(1, 150, 448, "willow", -100, -220, 100, -60),
      peek(2, 400, 675, "reeds", 1.3f, 64),
      peek(2, 1400, 680, "rock", 1.1f, 60),
      peek(2, 2500, 675, "reeds", 1.3f, 64),
      peek(2, 3400, 680, "barrel", 1.1f, 62),
      bonus(2, 3000, 670, "signpost", 15, -110, -160, 110, 0),
    };
    L.plane = "LAKE TOURS"; L.boat = true; L.boatLayer = 1; L.boatY = 520; L.boatX0 = 300; L.boatX1 = 2600;
    LEVELS.push_back(std::move(L));
  }
  // 5 – Castle ruins at sunset
  {
    Level L;
    L.id = "castle"; L.name = "Castle Ruins"; L.sub = "Towers, banners and an empty suit of armour"; L.song = "castle"; L.target = 700;
    L.skin = "dusk"; L.speed = 1.2f; L.active = 9; L.mix[0] = 0.32f; L.mix[1] = 0.4f; L.mix[2] = 0.28f; L.golden = 0.04f; L.walkers = 2;
    L.ground[1] = 500; L.ground[2] = 655;
    SkyOpt o; o.stops = V{"#3a2a6a", "#c8546a", "#f6a24a", "#ffd890"}; o.sun = true; o.sx = 640; o.sy = 400; o.sr = 60; o.sunCol = "rgba(255,180,90,0.7)";
    o.clouds = 5; o.cloudCol = "rgba(255,190,170,0.6)";
    L.sky = sky(nullptr, nullptr, o);
    L.paint[0] = [](Canvas& c, float w) { D::ridge(c, 0, w, 360, 70, 71, "#6a4a7a"); D::ridge(c, 0, w, 410, 40, 72, "#5a3e60"); };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 500, 18, 73, "#5e5a3a");
      const char* stone = "#8a7a6a";
      // curtain wall with towers
      c.fillStyle(stone); c.fillRect(700, 330, 1300, 175);
      for (float x = 700; x < 2000; x += 40) c.fillRect(x, 310, 24, 22);
      static const float T[3][2] = {{640, 300}, {1250, 340}, {1960, 280}};
      for (auto& tw : T) {
        float x = tw[0], h = tw[1];
        c.fillStyle("#7e6e60"); c.fillRect(x, 505 - h, 120, h);
        for (int k = 0; k < 4; k++) c.fillRect(x + k * 32, 505 - h - 20, 22, 22);
        c.fillStyle("#2a1e1a"); c.fillRect(x + 42, 505 - h + 50, 36, 50);
      }
      c.fillStyle("#2a1e1a"); c.beginPath(); c.moveTo(1050, 505); c.lineTo(1050, 420); c.arc(1110, 420, 60, U::PI, 0); c.lineTo(1170, 505); c.fill();
      c.strokeStyle("rgba(0,0,0,0.15)"); c.lineWidth(2);
      for (float y = 340; y < 505; y += 22) { c.beginPath(); c.moveTo(700, y); c.lineTo(2000, y); c.stroke(); }
      // broken wall on the right
      c.fillStyle(stone); c.beginPath(); c.moveTo(2200, 505); c.lineTo(2200, 400); c.lineTo(2260, 380); c.lineTo(2300, 430); c.lineTo(2380, 410); c.lineTo(2420, 505); c.fill();
    };
    L.paint[2] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 650, 14, 81, "#4e5a2a");
      D::tufts(c, 0, w, 640, 720, "#3a4a1a", 82, 220, 22);
      D::dots(c, 0, w, 650, 720, {"#7a6a5a", "#9a8a7a"}, 83, 300, 4, 9);
    };
    L.props = {
      with(bonus(1, 700, 205, "flag", 15, -10, -96, 66, -50), [](Prop& p) { p.col = "#2a5aa8"; }),
      with(bonus(1, 1310, 165, "flag", 15, -10, -96, 66, -50), [](Prop& p) { p.col = "#c8302a"; }),
      with(bonus(1, 2020, 225, "flag", 15, -10, -96, 66, -50), [](Prop& p) { p.col = "#2a8a4a"; }),
      window(1, 700, 305, -18, -50, 36, 50, 0.6f, 36, "#5a4a40"),
      window(1, 1310, 265, -18, -50, 36, 50, 0.6f, 36, "#5a4a40"),
      peek(1, 1500, 330, "battlement", 0.7f, 34),
      peek(1, 900, 330, "battlement", 0.7f, 34),
      critter(1, "horse", 2450, 2750, 508, 18),
      peek(0, 1000, 400, "rock", 0.45f, 18, "#5a4a50"),
      bonus(2, 1700, 662, "armor", 20, -40, -200, 40, 0),
      peek(2, 600, 668, "rock", 1.2f, 60, "#8a7a6a"),
      peek(2, 1200, 668, "well", 1.2f, 62),
      peek(2, 2600, 668, "wall", 1.2f, 58),
      peek(2, 3400, 668, "barrel", 1.1f, 62),
    };
    L.balloon = true; L.plane = "SUNSET RIDES";
    LEVELS.push_back(std::move(L));
  }
  // 6 – Winter valley
  {
    Level L;
    L.id = "winter"; L.name = "Snowy Valley"; L.sub = "White grouse on white snow, gondolas and snowmen"; L.song = "winter"; L.target = 750;
    L.skin = "white"; L.speed = 1.2f; L.active = 9; L.mix[0] = 0.3f; L.mix[1] = 0.42f; L.mix[2] = 0.28f; L.golden = 0.04f; L.walkers = 2;
    L.ground[1] = 505; L.ground[2] = 660; L.weather = "snow";
    SkyOpt o; o.clouds = 5; o.cloudCol = "rgba(250,252,255,0.85)";
    L.sky = sky("#8fb2d6", "#eef3f8", o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 310, 120, 91, "#9aaccc");
      c.save(); c.comp(Comp::SourceAtop); D::vgrad(c, 0, 150, w, 160, {"rgba(255,255,255,0.95)", "rgba(255,255,255,0)"}); c.restore();
      D::ridge(c, 0, w, 400, 40, 92, "#c4d2e2");
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 505, 20, 93, "#e6eef6");
      U::Rng r(94);
      for (float x = 60; x < w; x += 210) { float a = r(), b = r(); D::pine(c, x + a * 80, 505, 200 + b * 60, "#2e5a4a", "#f4f8fc"); }
      // ski lift towers and cable
      for (float x : {300.f, 1200.f, 2100.f, 2800.f}) { c.fillStyle("#5a5a64"); c.fillRect(x - 6, 220, 12, 285); c.fillRect(x - 30, 216, 60, 10); }
      c.strokeStyle("#333"); c.lineWidth(2); c.beginPath(); c.moveTo(0, 222); c.lineTo(w, 222); c.stroke();
    };
    L.paint[2] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 655, 14, 101, "#f4f8fc", "#c8d6e6");
      D::dots(c, 0, w, 660, 720, {"#dbe6f2", "#ffffff"}, 102, 500, 3, 9);
      D::fence(c, 0, w, 700, 50, "#7a5a3a");
    };
    L.props = {
      flush(1, 900, 505, "pine", -70, -300, 70, -60, 0.9f, "#2e5a4a", "#f4f8fc"),
      flush(1, 2400, 505, "pine", -70, -300, 70, -60, 0.95f, "#2e5a4a", "#f4f8fc"),
      with(bonus(1, 1600, 508, "snowman", 15, -50, -210, 50, 0), [](Prop& p) { p.ps = 0.62f; }),
      critter(1, "hare", 1900, 2250, 512, 30),
      peek(1, 600, 510, "igloo", 0.7f, 40),
      peek(1, 2650, 512, "drift", 0.8f, 34),
      bonus(2, 2300, 668, "snowman", 15, -50, -210, 50, 0),
      peek(2, 400, 672, "drift", 1.3f, 60),
      peek(2, 1400, 672, "igloo", 1.1f, 66),
      peek(2, 3000, 672, "drift", 1.3f, 60),
      peek(2, 3600, 672, "crate", 1.1f, 60),
    };
    L.gondolas = true; L.gondLayer = 1; L.gondY = 222; L.gondN = 5; L.plane = "SKI SCHOOL";
    LEVELS.push_back(std::move(L));
  }
  // 7 – Autumn village at dusk
  {
    Level L;
    L.id = "village"; L.name = "Autumn Village"; L.sub = "Chimneys, a church bell and falling leaves"; L.song = "village"; L.target = 800;
    L.skin = "dusk"; L.speed = 1.25f; L.active = 10; L.mix[0] = 0.32f; L.mix[1] = 0.4f; L.mix[2] = 0.28f; L.golden = 0.045f; L.walkers = 2;
    L.ground[1] = 500; L.ground[2] = 660; L.weather = "leaves";
    SkyOpt o; o.stops = V{"#5a6aa8", "#e8907a", "#f8c88a"}; o.sun = true; o.sx = 300; o.sy = 330; o.sr = 46; o.sunCol = "rgba(255,200,120,0.6)";
    o.clouds = 5; o.cloudCol = "rgba(255,210,190,0.7)";
    L.sky = sky(nullptr, nullptr, o);
    L.paint[0] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 370, 50, 111, "#8a6a7a");
      auto yAt = D::ridge(c, 0, w, 410, 30, 112, "#a8744a");
      U::Rng r(113);
      D::HouseOpt ho; ho.windows = false;
      for (float x = 40; x < w; x += 70) { float h = 30 + r() * 40; D::house(c, x, yAt(x) + 14, 46, h, "#c4a88a", "#7a3a2a", ho); }
      c.fillStyle("#6a4a5a"); c.fillRect(1300, 250, 30, 160); c.beginPath(); c.moveTo(1290, 252); c.lineTo(1315, 170); c.lineTo(1340, 252); c.fill();
    };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 500, 8, 114, "#8a7a4a");
      struct Hs { float x, w, h; const char *wall, *roof; };
      static const Hs houses[5] = {{150, 230, 160, "#e8d2b0", "#8a3a2a"}, {420, 200, 190, "#d8c0a0", "#6a3a3a"}, {1700, 220, 170, "#e8d8c0", "#7a4a2a"},
                                   {1960, 210, 200, "#d4b494", "#5a3a3a"}, {2350, 240, 150, "#e0c8a8", "#8a3a2a"}};
      D::HouseOpt ho; ho.lit = true; ho.door = true;
      for (auto& h : houses) D::house(c, h.x, 500, h.w, h.h, h.wall, h.roof, ho);
      // church
      c.fillStyle("#c8bca8"); c.fillRect(900, 280, 300, 220); c.fillRect(1000, 120, 100, 170);
      c.fillStyle("#5a4a5a"); c.beginPath(); c.moveTo(885, 282); c.lineTo(1050, 210); c.lineTo(1215, 282); c.fill();
      c.beginPath(); c.moveTo(990, 122); c.lineTo(1050, 10); c.lineTo(1110, 122); c.fill();
      c.fillStyle("#2a2028"); c.fillRect(1020, 140, 60, 50);
      c.fillStyle("#ffd970");
      for (float x : {930.f, 1130.f}) { c.beginPath(); c.moveTo(x, 470); c.lineTo(x, 350); c.arc(x + 20, 350, 20, U::PI, 0); c.lineTo(x + 40, 470); c.fill(); }
      c.fillStyle("#4a2e1a"); c.fillRect(1025, 400, 50, 100);
      // garden wall
      c.fillStyle("#9a8a7a"); c.fillRect(2500, 455, 300, 45);
    };
    L.paint[2] = [](Canvas& c, float w) {
      c.fillStyle("#6a6058"); c.fillRect(0, 650, w, 70);
      c.strokeStyle("rgba(0,0,0,0.25)"); c.lineWidth(2);
      for (float y = 655; y < 720; y += 16)
        for (float x = std::fmod(y / 16, 2.f) * 20; x < w; x += 40) c.strokeRect(x, y, 40, 16);
      c.fillStyle("#8a6a3a"); c.fillRect(0, 640, w, 12);
      D::dots(c, 0, w, 650, 720, {"#c8602a", "#e8a030", "#a8402a"}, 115, 300, 3, 6);
    };
    L.props = {
      peek(1, 230, 340, "chimney", 0.7f, 34),
      peek(1, 1790, 330, "chimney", 0.7f, 34),
      peek(1, 2420, 355, "chimney", 0.7f, 34),
      window(1, 515, 460, -12, -32, 24, 30, 0.42f, 24, "#f2ead8"),
      window(1, 2075, 470, -12, -32, 24, 30, 0.42f, 24, "#f2ead8"),
      with(bonus(1, 1050, 190, "bell", 10, -30, -46, 30, 0), [](Prop& p) { p.repeat = 6; }),
      bonus(1, 1050, 250, "clock", 20, -36, -36, 36, 36),
      bonus(1, 1600, 500, "laundry", 10, -130, -110, 130, -40),
      critter(1, "cat", 2540, 2760, 455, 10),
      bonus(2, 700, 660, "pumpkin", 10, -40, -70, 40, 0),
      bonus(2, 1900, 660, "pumpkin", 10, -40, -70, 40, 0),
      bonus(2, 3300, 660, "pumpkin", 10, -40, -70, 40, 0),
      peek(2, 300, 664, "barrel", 1.2f, 64),
      peek(2, 1300, 664, "crate", 1.2f, 64),
      peek(2, 2600, 664, "pumpkins", 1.2f, 66),
      peek(2, 3600, 664, "crate", 1.1f, 60),
    };
    L.balloon = true;
    LEVELS.push_back(std::move(L));
  }
  // 8 – Moonlit night
  {
    Level L;
    L.id = "night"; L.name = "Moonlit Moor"; L.sub = "Only your lamp and glowing eyes in the dark"; L.song = "night"; L.target = 800;
    L.skin = "night"; L.speed = 1.15f; L.active = 9; L.mix[0] = 0.3f; L.mix[1] = 0.42f; L.mix[2] = 0.28f; L.golden = 0.05f; L.walkers = 2;
    L.ground[1] = 505; L.ground[2] = 655; L.night = true;
    SkyOpt o; o.moon = true; o.mx = 980; o.my = 120; o.stars = true;
    L.sky = sky("#070b22", "#24305a", o);
    L.paint[0] = [](Canvas& c, float w) { D::ridge(c, 0, w, 360, 70, 121, "#1a2240"); D::ridge(c, 0, w, 410, 40, 122, "#151c34"); };
    L.paint[1] = [](Canvas& c, float w) {
      D::ridge(c, 0, w, 505, 14, 123, "#1e2a24");
      c.fillStyle("#121618"); c.fillRect(1500, 330, 300, 175); c.beginPath(); c.moveTo(1480, 332); c.lineTo(1650, 250); c.lineTo(1820, 332); c.fill();
      c.fillStyle("#ffd970"); c.fillRect(1560, 380, 40, 40);
      D::fence(c, 200, 1300, 520, 34, "#2a2420");
    };
    L.paint[2] = [](Canvas& c, float w) { D::ridge(c, 0, w, 650, 14, 131, "#16201a"); D::tufts(c, 0, w, 640, 720, "#0e160e", 132, 220, 24); };
    auto lantern = [](int l, float x, float y) { return with(bonus(l, x, y, "lantern", 0, 10, -150, 60, -96), [](Prop& p) { p.lamp = true; }); };
    L.props = {
      flush(1, 800, 508, "spooky", -90, -300, 110, -100),
      critter(1, "owl", 2300, 2300, 505, 0, true),
      window(1, 1680, 380, -30, -40, 60, 40, 0.6f, 30, "#3a3028"),
      peek(1, 2600, 512, "hay", 0.75f, 40),
      peek(1, 400, 512, "bush", 0.7f, 34, "#1a2a1a"),
      lantern(1, 1250, 505),
      lantern(2, 600, 660),
      lantern(2, 2400, 660),
      peek(2, 1200, 668, "bale", 1.2f, 62),
      peek(2, 2900, 668, "hay", 1.1f, 66),
      peek(2, 3500, 668, "bush", 1.2f, 64, "#14201a"),
    };
    L.stars = true;
    LEVELS.push_back(std::move(L));
  }
}
}  // namespace FF
