// MOSSLING MARCH (native): sprites drawn by code (js/sprites.js) – the mosslings (little round moss sprites with a sprout
// on their head) in every pose, the burrow hatch they come from and the home door.
#include <map>
#include "game.h"

namespace ML {
namespace S {
static const int RES = 6;  // pixels per cell: smooth even when scaled up
namespace COL {
static const char *line = "#3a2210", *body = "#f39237", *shade = "#cf6a22", *belly = "#ffcb86", *hi = "#ffd9a8", *eye = "#ffffff", *pupil = "#1a1208", *stem = "#3c8a2a",
                  *leaf = "#78cf48", *leafD = "#4c9c32", *foot = "#6a3a1a", *brick = "#d8b070", *brickD = "#a57a40", *steel = "#9aa0aa", *wood = "#8a5a2e";
}
static const float LW = 0.55f;  // outline width in cells
static const double PI = 3.14159265358979323846;

/* ---------- drawing parts, in cell units (feet at 0,0, facing right) ---------- */
struct BodyOpt { float rx = 0, ry = 0, look = 0, lookY = 0; bool noEye = false, shut = false; };
static void eye(Canvas& c, float x, float y, const BodyOpt& o) {
  if (o.shut) {
    c.beginPath(); c.arc(x, y + 0.2f, 0.85f, PI * 1.1, PI * 1.9); c.lineWidth(0.45); c.strokeStyle(COL::pupil); c.stroke();
    return;
  }
  c.beginPath(); c.ellipse(x, y, 1.05, 1.3, 0, 0, PI * 2); c.fillStyle(COL::eye); c.fill();
  c.lineWidth(0.3); c.strokeStyle(COL::line); c.stroke();
  float px = x + 0.3f + o.look * 0.25f, py = y + 0.15f + o.lookY * 0.3f;
  c.beginPath(); c.arc(px, py, 0.55, 0, PI * 2); c.fillStyle(COL::pupil); c.fill();
  c.beginPath(); c.arc(px + 0.18f, py - 0.22f, 0.18, 0, PI * 2); c.fillStyle("#fff"); c.fill();
}
// The browser clips the shade, the belly and the glint to the body; here they are clipped as polygons.
static void body(Canvas& c, float ox, float oy, BodyOpt o = {}) {
  float cx = ox, cy = -5.4f + oy, rx = o.rx ? o.rx : 3.7f, ry = o.ry ? o.ry : 3.75f;
  c.beginPath(); c.ellipse(cx, cy, rx, ry, 0, 0, PI * 2);
  c.fillStyle(COL::body); c.fill();
  D::Poly clip = D::ellipsePoly(cx, cy, rx, ry, 0, 0, 2 * PI, 64);
  c.fillStyle(COL::shade); D::fillPoly(c, D::clipConvex(D::ellipsePoly(cx - rx * 0.9, cy + ry * 0.35, rx * 0.7, ry * 0.95), clip));
  c.fillStyle(COL::belly); D::fillPoly(c, D::clipConvex(D::ellipsePoly(cx + rx * 0.35, cy + ry * 0.62, rx * 0.62, ry * 0.42), clip));
  c.fillStyle(COL::hi); D::fillPoly(c, D::clipConvex(D::ellipsePoly(cx - rx * 0.2, cy - ry * 0.62, rx * 0.36, ry * 0.18, -0.3), clip));
  c.beginPath(); c.ellipse(cx, cy, rx, ry, 0, 0, PI * 2);
  c.lineWidth(LW); c.strokeStyle(COL::line); c.stroke();
  if (!o.noEye) eye(c, cx + 1.55f + o.look * 0.5f, cy - 0.7f, o);
}
static void leaf(Canvas& c, float x, float y, float len, float ang, float w = 0.55f) {
  c.save(); c.translate(x, y); c.rotate(ang);
  c.beginPath(); c.moveTo(0, 0); c.quadraticCurveTo(len * 0.5f, -len * w, len, 0); c.quadraticCurveTo(len * 0.5f, len * w, 0, 0);
  c.fillStyle(COL::leaf); c.fill(); c.lineWidth(0.35); c.strokeStyle(COL::leafD); c.stroke();
  c.restore();
}
// the sprout: a curved stem and two leaves; "big" opens into a leaf umbrella
static void sprout(Canvas& c, float ox, float oy, const Str& mode, float sway = 0) {
  float bx = ox, by = -9 + oy;
  if (mode == "big") {
    c.beginPath(); c.moveTo(bx, by); c.quadraticCurveTo(bx + 0.6f, by - 2.5f, bx + sway, by - 4.4f); c.lineWidth(0.6); c.strokeStyle(COL::stem); c.stroke();
    float ty = by - 4.4f;
    c.beginPath(); c.moveTo(bx + sway - 6.5f, ty + 1.6f);
    c.quadraticCurveTo(bx + sway - 5.5f, ty - 3.6f, bx + sway, ty - 3.8f);
    c.quadraticCurveTo(bx + sway + 5.5f, ty - 3.6f, bx + sway + 6.5f, ty + 1.6f);
    for (int k = 0; k < 5; k++) { float x0 = bx + sway + 6.5f - k * 2.6f; c.quadraticCurveTo(x0 - 1.3f, ty + 0.4f, x0 - 2.6f, ty + 1.6f); }
    c.closePath(); c.fillStyle(COL::leaf); c.fill(); c.lineWidth(0.45); c.strokeStyle(COL::leafD); c.stroke();
    c.beginPath();
    for (int k = -2; k <= 2; k++) { c.moveTo(bx + sway, ty - 3.6f); c.lineTo(bx + sway + k * 2.6f, ty + 1.2f); }
    c.lineWidth(0.25); c.stroke();
    return;
  }
  float tx = bx + (mode == "back" ? -0.8f : 0.3f) + sway, ty = by - 2.1f;
  c.beginPath(); c.moveTo(bx, by + 0.3f); c.quadraticCurveTo(bx - 0.4f, by - 1, tx, ty); c.lineWidth(0.6); c.strokeStyle(COL::stem); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
  if (mode == "up") { leaf(c, tx, ty, 2.4f, -2.1f); leaf(c, tx, ty, 2.4f, -1.05f); }
  else if (mode == "back") { leaf(c, tx, ty, 2.5f, -2.75f); leaf(c, tx, ty, 2.1f, -1.6f); }
  else { leaf(c, tx, ty, 2.5f, -2.55f); leaf(c, tx, ty, 2.5f, -0.55f); }
}
static void feet(Canvas& c, float a, float b, float ya = 0, float yb = 1e9f) {
  if (yb == 1e9f) yb = ya;
  c.fillStyle(COL::foot); c.strokeStyle(COL::line); c.lineWidth(0.3);
  const float P[2][2] = {{a, ya}, {b, yb}};
  for (auto& p : P) { c.beginPath(); c.ellipse(p[0] + 0.6f, p[1] - 0.5f, 1.15, 0.65, 0, 0, PI * 2); c.fill(); c.stroke(); }
}
static void arm(Canvas& c, float x0, float y0, float x1, float y1) {
  c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.lineWidth(0.75); c.strokeStyle(COL::line); c.lineCap(BL_STROKE_CAP_ROUND); c.stroke();
  c.beginPath(); c.arc(x1, y1, 0.55, 0, PI * 2); c.fillStyle(COL::shade); c.fill(); c.lineWidth(0.3); c.stroke();
}
static void brick(Canvas& c, float x, float y) {
  c.fillStyle(COL::brick); c.fillRect(x, y, 3, 1.6); c.fillStyle(COL::brickD); c.fillRect(x, y + 1, 3, 0.6);
  c.lineWidth(0.25); c.strokeStyle(COL::line); c.strokeRect(x, y, 3, 1.6);
}
static void pickaxe(Canvas& c, float hx, float hy, float ang) {
  c.save(); c.translate(hx, hy); c.rotate(ang);
  c.beginPath(); c.moveTo(0, 0); c.lineTo(4, 0); c.lineWidth(0.55); c.strokeStyle(COL::wood); c.stroke();
  c.beginPath(); c.moveTo(4, -2); c.quadraticCurveTo(5.1, 0, 4, 2); c.lineWidth(0.75); c.strokeStyle(COL::steel); c.stroke();
  c.restore();
}

// every pose: number of frames and the drawing of frame i
static int frames(const Str& p) {
  static const std::map<Str, int> N = {{"walk", 4}, {"fall", 2}, {"float", 2}, {"climb", 4}, {"block", 2}, {"shrug", 2}, {"build", 3}, {"bash", 4}, {"mine", 4},
                                       {"dig", 4}, {"exit", 4}, {"splat", 4}, {"drown", 4}};
  auto it = N.find(p);
  return it == N.end() ? 0 : it->second;
}
static void drawPose(Canvas& c, const Str& p, int i) {
  if (p == "walk") {
    float bob = i % 2 ? -0.5f : 0;
    static const float ST[4][2] = {{-2.6f, 0.9f}, {-1.6f, 0}, {-0.6f, -0.9f}, {-1.6f, 0}};
    feet(c, ST[i][0], ST[i][1] + 0.2f, i == 1 || i == 3 ? -0.4f : 0, i == 1 || i == 3 ? 0 : -0.3f);
    sprout(c, 0, bob, i < 2 ? "" : "back", i < 2 ? 0 : -0.3f);
    body(c, 0, bob);
  } else if (p == "fall") {
    feet(c, -2.2f, 0.4f, -0.3f, -0.3f);
    arm(c, -3, -7, -4.8f, -9.4f - i * 0.6f); arm(c, 3, -7, 4.8f, -9.4f - i * 0.6f);
    sprout(c, 0, 0, "up");
    BodyOpt o; o.lookY = -1; body(c, 0, 0, o);
  } else if (p == "float") {
    feet(c, -2.2f, 0.4f, -0.2f, -0.2f);
    sprout(c, 0, 0, "big", i ? 0.5f : -0.5f);
    arm(c, -3, -7, -1.2f, -10); arm(c, 3, -7, 1.2f, -10);
    body(c, 0, 0);
  } else if (p == "climb") {
    float up = i % 2 ? -0.7f : 0;
    feet(c, 1.4f, 1.4f, i < 2 ? 0 : -1.2f, i < 2 ? -1.6f : -0.2f);
    sprout(c, -0.8f, up, "back");
    BodyOpt o; o.look = 1; o.lookY = -1; body(c, -0.8f, up, o);
    arm(c, 2.2f, -8 + up, 3.4f, -10.6f + (i < 2 ? 0 : 1.2f)); arm(c, 2.2f, -4 + up, 3.4f, -3.6f + (i < 2 ? 1 : -0.6f));
  } else if (p == "block") {
    feet(c, -3.2f, 2, 0, 0);
    sprout(c, 0, 0, "up");
    BodyOpt o; o.look = -1; body(c, 0, 0, o);
    arm(c, -3.2f, -5.6f, -6.2f, -6.8f - i * 0.7f); arm(c, 3.2f, -5.6f, 6.2f, -6.8f - i * 0.7f);
    c.beginPath(); c.moveTo(-0.6, -2.9); c.lineTo(1.6, -3.1); c.lineWidth(0.4); c.strokeStyle(COL::line); c.stroke();
  } else if (p == "shrug") {
    feet(c, -2.2f, 1, 0, 0);
    sprout(c, 0, 0, "");
    BodyOpt o; o.look = -1; body(c, 0, 0, o);
    arm(c, -3.2f, -5.8f, -5.4f, -7.8f - i * 0.6f); arm(c, 3.2f, -5.8f, 5.4f, -7.8f - i * 0.6f);
  } else if (p == "build") {
    float d = i == 1 ? 0.6f : 0;
    feet(c, -2.2f, 0.6f, 0, 0);
    sprout(c, 0, d, "");
    BodyOpt o; o.lookY = 1; body(c, 0, d, o);
    float bx = i == 1 ? 3 : 3.6f, by = i == 1 ? -2.2f : -4.2f;
    brick(c, bx, by);
    arm(c, 2.6f, -5, bx + 0.3f, by + 0.8f);
  } else if (p == "bash") {
    feet(c, -3.2f, 0.2f, 0, 0);
    sprout(c, 0, 0, i < 2 ? "back" : "");
    body(c, 0, 0);
    static const float FX[4] = {3.8f, 6.4f, 6.6f, 5}, FY[4] = {-9.4f, -7.6f, -4.4f, -2};
    arm(c, 2.8f, -5.6f, FX[i], FY[i]);
  } else if (p == "mine") {
    float d = i == 2 ? 0.6f : 0;
    feet(c, -3.2f, 1, 0, 0);
    sprout(c, 0, d, "back");
    BodyOpt o; o.lookY = 1; body(c, 0, d, o);
    static const float ANG[4] = {-1.9f, -1.2f, 0.5f, -0.4f};
    float hx = 2.8f, hy = -5.2f + d;
    pickaxe(c, hx, hy, ANG[i]);
    arm(c, 2.2f, -5.4f + d, hx + 0.4f, hy + 0.2f);
  } else if (p == "dig") {
    float d = i % 2 ? 0.7f : 0;
    feet(c, -3.2f, 2, 0, 0);
    sprout(c, 0, d, "up");
    BodyOpt o; o.shut = d > 0; o.lookY = 1; body(c, 0, d, o);
    arm(c, -3, -4.4f + d, -4, -1.2f + d); arm(c, 3, -4.4f + d, 4, -1.2f + d);
    if (d) { c.fillStyle(COL::brickD); c.beginPath(); c.arc(-6, -2.6, 0.7, 0, PI * 2); c.arc(6.2, -3.6, 0.6, 0, PI * 2); c.fill(); }
  } else if (p == "exit") {
    static const float J[4] = {0, -1.6f, -2.6f, -1};
    float j = J[i];
    feet(c, -2.2f, 0.6f, j, j);
    sprout(c, 0, j, "up");
    BodyOpt o; o.shut = true; body(c, 0, j, o);
    arm(c, -3, -6.6f + j, -5.2f, -9.6f + j); arm(c, 3, -6.6f + j, 5.2f, -9.6f + j);
  } else if (p == "splat") {
    c.beginPath(); c.ellipse(0, -0.9, 4.2 + i * 0.8, 1.2, 0, 0, PI * 2); c.fillStyle(COL::body); c.fill(); c.lineWidth(LW); c.strokeStyle(COL::line); c.stroke();
    leaf(c, -1.f - i, -2.2f - i, 2.2f, -2.4f); leaf(c, 1.f + i, -3 - i * 1.2f, 2.2f, -0.8f);
  } else if (p == "drown") {
    float d = i * 1.8f + 0.8f;
    sprout(c, 0, d, "up");
    BodyOpt o; o.shut = true; body(c, 0, d, o);
    arm(c, -3, -6.6f + d, -5, -9.4f + i * 0.5f); arm(c, 3, -6.6f + d, 5, -9.4f + i * 0.5f);
  }
}
static std::map<Str, std::unique_ptr<Img>> cache;
// a picture of the frame (SZ×SZ cells at RES pixels each); the feet cell sits at (AX, AY)
const Img& frame(const Str& poseName, int n, int dir) {
  Str p = frames(poseName) ? poseName : "walk";
  int len = frames(p), fi = ((n % len) + len) % len;
  Str key = p + std::to_string(fi) + (dir < 0 ? "l" : "r");
  auto it = cache.find(key);
  if (it != cache.end()) return *it->second;
  auto im = std::make_unique<Img>();
  im->img.create(SZ * RES, SZ * RES, BL_FORMAT_PRGB32);
  im->w = (float)(SZ * RES); im->h = (float)(SZ * RES);
  Canvas c;
  c.begin(im->img, RES, 0);
  c.c.clear_all();
  // the feet cell is a whole cell: stand on its bottom edge, centred in it
  c.translate(AX + 0.5, AY + 1);
  if (dir < 0) c.scale(-1, 1);
  c.lineJoin(BL_STROKE_JOIN_ROUND); c.lineCap(BL_STROKE_CAP_ROUND);
  drawPose(c, p, fi);
  c.end();
  return *(cache[key] = std::move(im));
}
std::pair<Str, int> pose(const G::Moss& m) {
  const Str& st = m.st;
  if (st == "walk") return {"walk", m.anim >> 1};
  if (st == "fall") return {"fall", m.anim >> 2};
  if (st == "float") return {"float", m.anim >> 3};
  if (st == "climb") return {"climb", m.anim >> 1};
  if (st == "block") return {"block", m.anim >> 3};
  if (st == "shrug") return {"shrug", m.t >> 2};
  if (st == "build") return {"build", (m.t % 6) / 2};
  if (st == "bash") return {"bash", m.anim};
  if (st == "mine") return {"mine", (int)std::floor(m.t / 3.0 * 1.3)};
  if (st == "dig") return {"dig", m.anim >> 1};
  if (st == "exit") return {"exit", m.t >> 1};
  if (st == "splat") return {"splat", std::min(3, m.t >> 2)};
  if (st == "drown") return {"drown", std::min(3, m.t >> 2)};
  return {"walk", 0};
}

/* ---------- the burrow hatch and the home door, drawn as smooth shapes in cell units ---------- */
static void rr(Canvas& c, double x, double y, double w, double h, double r) { c.beginPath(); c.roundRect(x, y, w, h, r); }
void hatch(Canvas& c, float x, float y, float open, const Str&) {
  const char* INK = "#3a2210";
  c.save(); c.translate(x, y);
  // a hollow log hanging from the top, mouth facing down
  c.lineJoin(BL_STROKE_JOIN_ROUND);
  c.fillStyle("#6a4322"); c.strokeStyle(INK); c.lineWidth(0.8);
  rr(c, -15.5, -16.5, 31, 13, 3); c.fill(); c.stroke();
  c.fillStyle("#8a5a2e"); rr(c, -14.5, -16, 29, 2.5, 1.2); c.fill();
  c.strokeStyle("#56361b"); c.lineWidth(0.7); c.lineCap(BL_STROKE_CAP_ROUND);
  for (float i = -11; i <= 11; i += 5.5f) { c.beginPath(); c.moveTo(i, -13); c.quadraticCurveTo(i + 1, -9.5, i, -6); c.stroke(); }
  c.fillStyle("#4a2e16"); rr(c, -16.5, -6, 33, 3.2, 1.5); c.fill();
  // moss on top
  c.fillStyle("#5aa03a");
  static const float M[5][2] = {{-10, 2.2f}, {-6.5f, 1.6f}, {6.5f, 2.4f}, {10.5f, 1.5f}, {-1, 1.8f}};
  for (auto& m : M) { c.beginPath(); c.ellipse(m[0], -16.6, m[1], m[1] * 0.7, 0, PI, 0); c.fill(); }
  // the two flaps swing down when it opens
  float a = std::min(1.f, open), len = 13;
  c.fillStyle("#8a5a2e"); c.strokeStyle(INK); c.lineWidth(0.5);
  c.save(); c.translate(-13, -3); c.rotate(a * 1.35f); rr(c, 0, -0.2, len, 2.2, 1); c.fill(); c.stroke(); c.restore();
  c.save(); c.translate(13, -3); c.rotate(-a * 1.35f); rr(c, -len, -0.2, len, 2.2, 1); c.fill(); c.stroke(); c.restore();
  if (a > 0.3f) { c.fillStyle("rgba(20,10,4,0.75)"); rr(c, -11, -3, 22, 2, 1); c.fill(); }
  c.restore();
}
void door(Canvas& c, float x, float y, float t) {
  c.save(); c.translate(x, y + 1);
  // a mossy mound
  c.fillStyle("#7a5634"); c.beginPath(); c.ellipse(0, 0, 16.5, 22.5, 0, PI, 0); c.closePath(); c.fill();
  c.strokeStyle("#3a2210"); c.lineWidth(0.8); c.stroke();
  // the moss on top, clipped to the mound (as a polygon here)
  c.fillStyle("#5aa03a");
  D::fillPoly(c, D::clipConvex(D::ellipsePoly(0, -23, 13, 6), D::ellipsePoly(0, 0, 16.5, 22.5, 0, PI, 2 * PI, 64)));
  c.fillStyle("rgba(0,0,0,0.12)");
  static const float SP[4][3] = {{-10, -8, 1.6f}, {9, -12, 1.3f}, {-6, -15, 1.1f}, {11, -4, 1.2f}};
  for (auto& s : SP) { c.beginPath(); c.arc(s[0], s[1], s[2], 0, PI * 2); c.fill(); }
  // the round door, glowing from inside
  c.fillStyle("#2a1608"); c.beginPath(); c.ellipse(0, 0, 8.5, 15.5, 0, PI, 0); c.closePath(); c.fill();
  float glow = 0.55f + 0.25f * std::sin(t * 6) + 0.1f * std::sin(t * 17);
  c.fillStyle(radial(0, -3, 1, 0, -3, 12).stop(0, rgba(255, 214, 120, glow * 0.8f)).stop(1, rgba(255, 170, 70, glow * 0.15f)));
  c.beginPath(); c.ellipse(0, 0, 6.5, 13.5, 0, PI, 0); c.closePath(); c.fill();
  c.strokeStyle("#8a5a2e"); c.lineWidth(1); c.beginPath(); c.ellipse(0, 0, 8.5, 15.5, 0, PI, 0); c.stroke();
  // a lantern on a hook
  c.strokeStyle("#3a2a1a"); c.lineWidth(0.7); c.beginPath(); c.moveTo(11, -14); c.lineTo(11, -11); c.stroke();
  c.fillStyle(rgba(255, 190 + (int)std::lround(glow * 40), 90, 1)); rr(c, 9.2, -11, 3.6, 4.2, 1); c.fill();
  c.fillStyle(rgba(255, 220, 120, glow * 0.3f)); c.beginPath(); c.arc(11, -9, 4.5, 0, PI * 2); c.fill();
  c.fillStyle("#3a2a1a"); rr(c, 8.8, -7, 4.4, 1, 0.4); c.fill();
  c.restore();
}
}  // namespace S
}  // namespace ML
