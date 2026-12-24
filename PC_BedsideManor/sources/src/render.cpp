// BEDSIDE MANOR (native): isometric drawing – floors, cut-away walls, furniture, people and their ailments
// (counterpart of js/render.js; the comments are mostly the browser version's).
// The floor is cached in one picture at 1.5 times the game's scale, as in the browser; with a graphics card it goes
// there as a texture (with a half and a quarter size copy for zoomed-out views) and is drawn under the CPU picture.
#include "render.h"
#include <unordered_map>
#include <SDL3/SDL.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <map>
#include "game.h"
#include "prof.h"

namespace BM {
namespace R {
using namespace Sim;
Cam cam;
bool showFx = true;
double profMs = 0;
bool gpu = false;
static const double TW = 64, TH = 32;
static const double CS = 1.5;  // scale of the cached floor
static const double WALL_IN = 40, WALL_LOW = 13, WALL_BACK = 78, WALL_FRONT = 12, DOOR_H = 50;
static double clockT = 0, frameDt = 0;

/* ---------- sprites ---------- */
bool spr(Canvas& c, const std::string& key, double x, double y, double s, bool flip, double alpha) {
  if (!Gfx::rect(key)) return false;
  c.save(); c.translate(x, y); c.scale(flip ? -s : s, s);
  if (alpha != 1) c.globalAlpha(c.globalAlpha() * alpha);
  Gfx::spr(c, key);
  c.restore();
  return true;
}
void icon(Canvas& c, const std::string& key, double x, double y, double size) {
  const float* f = Gfx::rect(key);
  if (!f) return;
  double s = std::min(size / f[2], size / f[3]);
  Gfx::drawFrame(c, key, x - (f[2] * s) / 2, y - (f[3] * s) / 2, f[2] * s, f[3] * s);
}

/* ---------- coordinates ---------- */
std::array<double, 2> iso(double i, double j) { return {(i - j) * (TW / 2), (i + j) * (TH / 2)}; }
std::array<double, 2> toScreen(double i, double j) { auto [x, y] = iso(i, j); return {(x - cam.x) * cam.z + W / 2, (y - cam.y) * cam.z + H / 2}; }
std::array<double, 2> toTile(double sx, double sy) {
  double wx = (sx - W / 2) / cam.z + cam.x, wy = (sy - H / 2) / cam.z + cam.y;
  return {(wx / (TW / 2) + wy / (TH / 2)) / 2, (wy / (TH / 2) - wx / (TW / 2)) / 2};
}
void centerOn(double i, double j) { auto [x, y] = iso(i, j); cam.x = x; cam.y = y; }
void clampCam() {
  auto x0 = iso(0, S->H)[0], x1 = iso(S->W, 0)[0], y1 = iso(S->W, S->H)[1];
  cam.x = std::max(x0 + 200, std::min(x1 - 200, cam.x)); cam.y = std::max(100.0, std::min(y1 - 100, cam.y));
}

/* ---------- the floor (cached; redrawn when the map changes) ---------- */
static BLImage fc, fcMip[2];
static int floorVer = -1, fcGen = 0;
static const Hosp* floorOf = nullptr;
static double fcOx = 0, fcOy = 0;
// texture index in floors.png and its size in tile-space units
static const int TEXQ[6] = {0, 1, 2, 3, 4, 5};
static const double TEXP[6] = {64, 128, 110, 128, 128, 180};  // corridor, lino, parquet, carpet, bath, grass
static BLRgba32 rgbOf(const std::string& hex, double k = 1) {
  unsigned n = (unsigned)std::strtoul(hex.c_str() + 1, nullptr, 16);
  auto ch = [&](int sh) { return (uint32_t)std::lround(((n >> sh) & 255) * k); };
  return BLRgba32(ch(16), ch(8), ch(0), 255);
}
static void halve(const BLImage& src, BLImage& dst) {
  int w = std::max(1, (src.width() + 1) / 2), h = std::max(1, (src.height() + 1) / 2);
  dst.create(w, h, BL_FORMAT_PRGB32);
  BLContext g(dst); g.set_comp_op(BL_COMP_OP_SRC_COPY); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
  g.blit_image(BLRect(0, 0, w, h), src); g.end();
}
static void buildFloor() {
  auto t0 = std::chrono::steady_clock::now();
  int w = (int)std::ceil((S->W + S->H) * 32 * CS) + 8, h = (int)std::ceil((S->W + S->H) * 16 * CS) + 8;
  if (fc.width() != w || fc.height() != h) fc.create(w, h, BL_FORMAT_PRGB32);
  BLContext g(fc, BLContextCreateInfo{});
  g.clear_all();
  double ox = S->H * 32 * CS + 4, oy = 4;
  fcOx = ox; fcOy = oy;
  // one texture per kind of floor, filled in tile space
  auto kind = [&](int i, int j) {
    int k = j * S->W + i;
    if (!S->inside[k]) return S->path[k] ? 6 : 5;  // 6: the path (corridor texture, darkened)
    RP r = S->room[k] ? roomById(S->room[k]) : nullptr;
    return r ? r->def().floor : 0;
  };
  std::map<int, BLPath> groups;
  for (int j = 0; j < S->H; j++) for (int i = 0; i < S->W; i++) {
    int k = kind(i, j), tk = k == 6 ? 0 : k; double P = TEXP[tk];
    groups[k].add_rect(i * P - 0.6, j * P - 0.6, P + 1.2, P + 1.2);
  }
  for (auto& [k, path] : groups) {
    int tk = k == 6 ? 0 : k; double P = TEXP[tk];
    double a = (32 * CS) / P, b = (16 * CS) / P;
    g.set_transform(BLMatrix2D(a, b, -a, b, ox, oy));
    BLPattern pat(Gfx::floorTex(TEXQ[tk]), BL_EXTEND_MODE_REPEAT);
    g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
    g.set_fill_style(pat);
    g.fill_path(path);
    if (k == 6) { g.set_fill_style(BLRgba32(90, 80, 70, 89)); g.fill_path(path); }
  }
  // soft shade along the walls (looks like the floor meets the wall)
  g.set_transform(BLMatrix2D(32 * CS, 16 * CS, -32 * CS, 16 * CS, ox, oy));
  for (int j = 0; j < S->H; j++) for (int i = 0; i < S->W; i++) {
    int v = eHat(i, j); if (!v || v == 2 || v == 5) continue;
    BLGradient gr(BLLinearGradientValues(0, j, 0, j + 0.35)); gr.add_stop(0, BLRgba32(40, 30, 50, 71)); gr.add_stop(1, BLRgba32(40, 30, 50, 0));
    g.set_fill_style(gr); g.fill_rect(BLRect(i, j, 1, 0.35));
  }
  for (int j = 0; j < S->H; j++) for (int i = 0; i < S->W; i++) {
    int v = eVat(i, j); if (!v || v == 2 || v == 5) continue;
    BLGradient gr(BLLinearGradientValues(i, 0, i + 0.35, 0)); gr.add_stop(0, BLRgba32(40, 30, 50, 71)); gr.add_stop(1, BLRgba32(40, 30, 50, 0));
    g.set_fill_style(gr); g.fill_rect(BLRect(i, j, 0.35, 1));
  }
  g.end();
  halve(fc, fcMip[0]); halve(fcMip[0], fcMip[1]);
  floorVer = S->mapVer; floorOf = S; fcGen++;
  profMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}
void invalidate() { floorVer = -1; }

/* ---------- walls ---------- */
static const char* COR_WALL = "#efe4cf";
static const char* OUT_WALL = "#e9d7bf";
// colour of the wall face that looks into tile (i,j)
static std::string faceCol(int i, int j) {
  if (!inMap(i, j) || !S->inside[idx(i, j)]) return OUT_WALL;
  RP r = S->room[idx(i, j)] ? roomById(S->room[idx(i, j)]) : nullptr;
  return r ? r->def().wall : COR_WALL;
}
struct Edge { int v, i, j; bool hz; };
static void quad(Canvas& c, const std::array<double, 2>& a, const std::array<double, 2>& b, const std::array<double, 2>& d, const std::array<double, 2>& e) {
  c.beginPath(); c.moveTo(a[0], a[1]); c.lineTo(b[0], b[1]); c.lineTo(d[0], d[1]); c.lineTo(e[0], e[1]); c.closePath(); c.fill();
}
static void doorDraw(Canvas& c, const Edge& e, double z, double h, const std::string& col);
// a wall slab along one tile edge: (ax,ay)-(bx,by) in tile space, face towards +n
static void wallDraw(Canvas& c, const Edge& e, double z) {
  int v = e.v, i = e.i, j = e.j; bool hz = e.hz;
  double ax = i, ay = j, bx = hz ? i + 1 : i, by = hz ? j : j + 1;
  bool outer = v >= 3;
  // a wall that would hide the inside of a room behind it is cut down low
  int bi = hz ? i : i - 1, bj = hz ? j - 1 : j;
  bool behindRoom = inMap(bi, bj) && S->room[idx(bi, bj)];
  double h = behindRoom ? WALL_LOW : WALL_IN;
  if (outer) { bool back = hz ? j == S->bld.j0 : i == S->bld.i0; h = back ? WALL_BACK : WALL_FRONT; }
  const double th = 0.09;  // half the thickness in tiles
  double nx = hz ? 0 : th, ny = hz ? th : 0;
  auto P = [&](double x, double y, double up) { auto s = toScreen(x, y); return std::array<double, 2>{s[0], s[1] - up * z}; };
  std::string col = faceCol(i, j);
  if (v == 2 || v == 5) { doorDraw(c, e, z, h, col); return; }
  auto a0 = P(ax + nx, ay + ny, 0), b0 = P(bx + nx, by + ny, 0), a1 = P(ax + nx, ay + ny, h), b1 = P(bx + nx, by + ny, h);
  auto a2 = P(ax - nx, ay - ny, h), b2 = P(bx - nx, by - ny, h);
  // front face
  c.fillStyle(rgbOf(col, hz ? 0.92 : 0.8)); quad(c, a0, b0, b1, a1);
  // skirting board
  double sk = std::min(5.0, h * 0.25) * z;
  c.fillStyle(rgbOf(col, 0.62)); quad(c, a0, b0, {b0[0], b0[1] - sk}, {a0[0], a0[1] - sk});
  if (v == 3 && h > 30) {
    // a window: frame and glass with a little sky
    double m = 0.22;
    auto P2 = [&](double f, double up) { return P(ax + (bx - ax) * f + nx * 1.05, ay + (by - ay) * f + ny * 1.05, up); };
    c.fillStyle("#f7f3ea"); quad(c, P2(m, h * 0.3), P2(1 - m, h * 0.3), P2(1 - m, h * 0.82), P2(m, h * 0.82));
    auto g0 = P2(m + 0.04, h * 0.34), g1 = P2(1 - m - 0.04, h * 0.34), g2 = P2(1 - m - 0.04, h * 0.78), g3 = P2(m + 0.04, h * 0.78);
    c.fillStyle(linear(0, g2[1], 0, g0[1]).stop(0, "#bfe6ff").stop(1, "#7ec3ea")); quad(c, g0, g1, g2, g3);
    c.strokeStyle("#f7f3ea"); c.lineWidth(1.6 * z);
    auto mid = P2(0.5, h * 0.34), mid2 = P2(0.5, h * 0.78);
    c.beginPath(); c.moveTo(mid[0], mid[1]); c.lineTo(mid2[0], mid2[1]); c.stroke();
  }
  // the top of the wall
  c.fillStyle("#8f8378"); quad(c, a1, b1, b2, a2);
  // outer end caps where a wall stops (keeps corners tidy)
  c.strokeStyle("rgba(60,45,40,0.35)"); c.lineWidth(1);
  c.beginPath(); c.moveTo(a1[0], a1[1]); c.lineTo(b1[0], b1[1]); c.stroke();
}
static void doorDraw(Canvas& c, const Edge& e, double z, double h, const std::string& col) {
  int i = e.i, j = e.j, v = e.v; bool hz = e.hz;
  const double th = 0.09; double nx = hz ? 0 : th, ny = hz ? th : 0;
  auto P = [&](double f, double up, double n = 1) { double x = hz ? i + f : i, y = hz ? j : j + f; auto s = toScreen(x + nx * n, y + ny * n); return std::array<double, 2>{s[0], s[1] - up * z}; };
  bool low = v == 2 && h <= WALL_LOW;
  double dh = v == 5 ? 62 : low ? WALL_LOW + 2 : DOOR_H;
  // wall stubs beside the door frame
  auto post = [&](double f0, double f1) { c.fillStyle(v == 5 ? BLRgba32(0xFF9A6A4A) : rgbOf(col, 0.7)); quad(c, P(f0, 0), P(f1, 0), P(f1, dh), P(f0, dh)); };
  post(0, 0.1); post(0.9, 1);
  if (low) {
    // a low wall: just the door posts and a mat in front of the door
    c.fillStyle("rgba(150,70,60,0.55)"); quad(c, P(0.18, 0, 5), P(0.82, 0, 5), P(0.82, 0, -5), P(0.18, 0, -5));
    return;
  }
  // lintel
  c.fillStyle(v == 5 ? "#8a5a3a" : "#7d6a5a"); quad(c, P(0, dh), P(1, dh), P(1, dh - 7), P(0, dh - 7));
  if (v == 5) {
    // glass double doors, open
    c.fillStyle("rgba(190,230,255,0.45)");
    for (auto [f0, f1] : {std::array<double, 2>{0.1, 0.32}, {0.68, 0.9}}) quad(c, P(f0, 0, 3), P(f1, 0, 3), P(f1, dh - 7, 3), P(f0, dh - 7, 3));
    // the sign above the door
    auto s = P(0.5, dh + 14);
    c.save(); c.translate(s[0], s[1]);
    c.fillStyle("#24464f"); c.beginPath(); c.roundRect(-46 * z, -9 * z, 92 * z, 18 * z, 4 * z); c.fill();
    c.fillStyle("#ffe9b0"); c.font(800, 10 * z, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle); c.fillText("BEDSIDE MANOR", 0, 0.5 * z);
    c.restore();
  } else {
    // an open door leaf against the frame
    c.fillStyle("#c58a52"); quad(c, P(0.1, 0, 2.2), P(0.42, 0, 4.5), P(0.42, dh - 7, 4.5), P(0.1, dh - 7, 2.2));
    c.strokeStyle("rgba(80,50,20,0.5)"); c.lineWidth(1); c.stroke();
  }
}

/* ---------- people ---------- */
static double SEAT_UP(const std::string& pose) { return pose == "lie" ? 12 : pose == "in" ? 6 : 0; }
// doctors and nurses visibly at work while a patient is being seen to in their room
static bool working(const Person& p) {
  if (p.kind != "staff") return false;
  // the handyman with his spanner at a machine
  if (p.role == "handyman") return p.working && p.task && p.task->kind == "fix";
  if (p.state != "duty") return false;
  // the receptionist stamps and writes while somebody stands at the desk, and now and then in between
  if (p.role == "receptionist") {
    PP q = !S->regQueue.empty() ? personById(S->regQueue[0]) : nullptr;
    return (q && q->atDesk) || std::sin(clockT * 0.45 + p.id) > 0.55;
  }
  if (p.role != "doctor" && p.role != "nurse") return false;
  RP r = roomById(p.job); if (!r) return false;
  if (r->type == "research") return true;  // the researcher types all day
  if (!r->patient) return false;
  PP q = personById(r->patient);
  return q && q->state == "inRoom" && q->room == r->id && !q->path;
}
static std::string personKey(const Person& p, bool front = false) {
  std::string fr = "i";
  std::string side = p.back && !front ? "b" : "f";
  if (working(p)) {
    std::string ph = (int)std::floor(clockT * 1.7 + p.id * 0.37) % 2 ? "b" : "a";
    if (p.pose == "sit") { if (Gfx::hasFrame(p.spr + "_ft" + ph)) return p.spr + "_ft" + ph; }
    else if (Gfx::hasFrame(p.spr + "_" + side + "w" + ph)) return p.spr + "_" + side + "w" + ph;
  }
  if (p.pose == "lie" && Gfx::hasFrame(p.spr + "_fl")) return p.spr + "_fl";  // flat on the back, the head at the head rest
  if (p.pose == "sit" || p.pose == "lie" || p.pose == "in") fr = "s";
  else if (p.moving) fr = std::to_string((int)std::floor(p.walk * 7.2) % 8);  // one full stride (both legs) every 1.1 tiles
  else if (p.kind == "staff" && p.role == "nurse" && p.state == "duty") fr = "c";
  std::string k = p.spr + "_" + side + fr;
  return Gfx::hasFrame(k) ? k : p.spr + "_" + side + "i";
}
static void shadowE(Canvas& c, double x, double y, double rx, double ry, double a = 0.25) { c.fillStyle(BLRgba32(30, 20, 40, (uint32_t)std::lround(a * 255))); c.beginPath(); c.ellipse(x, y, rx, ry, 0, 0, U::TAU); c.fill(); }
// depth of a point on the floor: everything on one tile lies after that tile's back walls (key i+j+0.5)
// and before its front walls (i+j+1.5); inside the tile the order follows x+y
static double tileKey(double x, double y) { double fi = std::floor(x), fj = std::floor(y); return fi + fj + 1 + ((x - fi) + (y - fj) - 1) * 0.1; }
static std::array<double, 2> objAnchor(const Obj& o) { auto [fw, fh] = foot(o); return toScreen(o.i + fw, o.j + fh); }
// seat points were measured on the drawings before they were fitted into their floor areas
static std::array<double, 2> seatAt(const Obj& o, const double* pt) {
  const float* f = Gfx::fix(o.def().spr); auto a = objAnchor(o);
  double x = f ? pt[0] * f[0] + f[1] : pt[0], y = f ? pt[1] * f[0] + f[2] : pt[1];
  return {a[0] + (o.turn ? -1 : 1) * x * cam.z, a[1] + y * cam.z};
}
static const double CHAIR_SEAT = -28;  // the seat of an office chair above its feet, in game pixels
struct SeatPt { double x, y; OP o; bool lying = false; double rot = 0, scale = 1; };
static std::optional<SeatPt> seatPoint(const Person& p) {
  if (p.pose == "sit") {
    std::string key;
    if (p.sitting && p.waitAt && !p.waitAt->seat.empty()) key = p.waitAt->seat;
    else if (p.state == "rest" && p.restAt && p.restAt->sit) key = p.restAt->k;
    if (!key.empty()) {
      size_t c = key.find(':'); int id = std::atoi(key.c_str()), n = c == std::string::npos ? -1 : std::atoi(key.c_str() + c + 1);
      OP o = objById(id);
      if (o && n >= 0 && n < (int)o->def().seatPx.size()) { double pt[2] = {o->def().seatPx[n][0], o->def().seatPx[n][1]}; auto s = seatAt(*o, pt); return SeatPt{s[0], s[1], o}; }
    }
    if (p.state == "duty" && p.sitObj) {
      OP o = objById(p.sitObj);
      if (o && !o->def().chair.empty()) { auto sp = spot(*o, 's'); auto cs = toScreen(sp->x, sp->y); return SeatPt{cs[0] + (o->turn ? -2 : 2) * cam.z, cs[1] + CHAIR_SEAT * cam.z, o}; }
      if (o && o->def().hasSitPx) { auto s = seatAt(*o, o->def().sitPx); return SeatPt{s[0], s[1], o}; }
    }
  }
  if ((p.pose == "lie" || p.pose == "in") && p.useObj) {
    OP o = objById(p.useObj);
    if (o && p.pose == "lie" && o->def().hasLiePx && Gfx::hasFrame(p.spr + "_fl")) { auto s = seatAt(*o, o->def().liePx); return SeatPt{s[0], s[1], o, true, o->def().lieRot * U::PI / 180}; }
    if (o && o->def().hasSitPx) { auto s = seatAt(*o, o->def().sitPx); double k = 1;
      if (o->def().inScale < 1) { const float *h = Gfx::hips(p.spr + "_fs"), *f = Gfx::rect(p.spr + "_fs"); k = std::min(o->def().inScale, o->def().inTop / (h && f ? h[1] - f[1] : 50)); }
      return SeatPt{s[0], s[1], o, false, 0, k};
    }
  }
  return std::nullopt;
}
static double hashf(int i) { return U::hash(i); }

/* ---------- machines at work ---------- */
// Each machine is drawn in layers (atlas3): the body, then the patient, then what is in front of the patient.
// All numbers are pixels of the painted machine; run goes from 0 to 1 when it starts up, ph is the time it has been running.
struct Mach { double run = 0, ph = 0; Person* q = nullptr; };
static std::unordered_map<int, Mach> anim;
static Mach* machOf(int id) { auto it = anim.find(id); return it == anim.end() ? nullptr : &it->second; }
static Mach& machStep(const Obj& o) {
  Mach& a = anim[o.id];
  RP r = o.room ? roomById(o.room) : nullptr; PP st = r && r->staff ? personById(r->staff) : nullptr;
  a.q = nullptr;
  for (auto& q : S->people) if (q->useObj == o.id && q->pose == "in") { a.q = q.get(); break; }
  bool on = a.q && !o.broken && st && st->state == "duty";
  a.run = std::min(1.0, std::max(0.0, a.run + (on ? 2 : -1.6) * frameDt)); a.ph += frameDt * a.run;
  return a;
}
// the gloves of the Snoot Shrinker: 0 open, 1 squeezing
static double grip(const Mach& a) { double u = std::fmod(a.ph * 0.72, 1); return a.run * (u < 0.3 ? 0 : u < 0.42 ? (u - 0.3) / 0.12 : u < 0.8 ? 1 : u < 0.86 ? (0.86 - u) / 0.06 : 0); }
// sunglasses for the patients: x and y from the nose, size
static const double* eyesOf(const std::string& spr) {
  static const double E[10][3] = {{2.5, -5, 0.29}, {-2, -3, 0.27}, {2.7, -4, 0.27}, {-1.7, -2.5, 0.28}, {2.3, -3.8, 0.27}, {1.2, -2.8, 0.25}, {0.8, -2.3, 0.2}, {1, -2.3, 0.22}, {0, -2.2, 0.22}, {0.5, -3, 0.21}}, D[3] = {1, -3, 0.24};
  return spr.size() == 4 && spr.compare(0, 3, "pat") == 0 && spr[3] >= '0' && spr[3] <= '9' ? E[spr[3] - '0'] : D;
}
static BLRgba32 rgba(int r, int g, int b, double a) { return BLRgba32(r, g, b, (uint32_t)std::lround(std::min(1.0, std::max(0.0, a)) * 255)); }
static void machSpace(Canvas& c, const Obj& o, const Mach& a, double z, double alpha) {
  const float *r = Gfx::rect(o.def().spr), *s = Gfx::size(o.def().spr); auto at = objAnchor(o); double j = std::sin(a.ph * 15) * 0.008 * a.run;
  c.save(); if (alpha != 1) c.globalAlpha(c.globalAlpha() * alpha);
  c.translate(at[0], at[1]); c.scale((o.turn ? -z : z) * (1 - j), z * (1 + j)); c.translate(r[0], r[1]); c.scale(r[2] / s[0], r[3] / s[1]);
}
static void part(Canvas& c, const char* key, double x, double y, double sx = 1, double sy = 1, double rot = 0, double alpha = 1) {
  if (sx == 0 || sy == 0 || alpha <= 0) return;
  c.save(); c.translate(x, y); c.scale(sx, sy); if (rot != 0) c.rotate(rot); if (alpha != 1) c.globalAlpha(c.globalAlpha() * alpha);
  Gfx::spr(c, key); c.restore();
}
// a round thing seen at an angle keeps its outline while it turns
static void turning(Canvas& c, const char* key, double x, double y, double flat, double rot) { c.save(); c.translate(x, y); c.scale(flat, 1); c.rotate(rot); c.scale(1 / flat, 1); Gfx::spr(c, key); c.restore(); }
static void hand(Canvas& c, double x, double y, double flat, double len, double ang) {
  c.save(); c.translate(x, y); c.scale(flat, 1); c.rotate(ang); c.strokeStyle("#3a1812"); c.lineCap(BL_STROKE_CAP_ROUND);
  c.lineWidth(2.6); c.beginPath(); c.moveTo(-len * 0.55, 0); c.lineTo(len, 0); c.stroke(); c.fillStyle("#3a1812"); c.beginPath(); c.arc(0, 0, 2.6, 0, U::TAU); c.fill(); c.restore();
}
static void glow(Canvas& c, double x, double y, double rx, double ry, BLRgba32 col) { c.save(); c.comp(Comp::Lighter); c.fillStyle(col); c.beginPath(); c.ellipse(x, y, rx, ry, 0, 0, U::TAU); c.fill(); c.restore(); }
static void line(Canvas& c, double x0, double y0, double x1, double y1, double w, BLRgba32 col) { c.strokeStyle(col); c.lineWidth(w); c.beginPath(); c.moveTo(x0, y0); c.lineTo(x1, y1); c.stroke(); }
static void rod(Canvas& c, double x0, double y0, double x1, double y1, double w) {
  c.lineCap(BL_STROKE_CAP_ROUND);
  if (x0 == x1 && y0 == y1) x1 += 0.01;
  line(c, x0, y0, x1, y1, w + 4, BLRgba32(42, 18, 10)); line(c, x0, y0, x1, y1, w, BLRgba32(185, 192, 204)); line(c, x0, y0 - w * 0.2, x1, y1 - w * 0.2, w * 0.3, BLRgba32(244, 247, 251));
}
static void machBack(Canvas& c, const Obj& o, const Mach& a, double z, double alpha) {
  machSpace(c, o, a, z, alpha);
  const double run = a.run, ph = a.ph;
  if (o.type == "sunlamp") {
    static const double TUBES[5][3] = {{52, 139, 195}, {99.5, 136, 190}, {134.5, 132, 160}, {148.5, 132, 162}, {164.5, 134, 216}};
    part(c, "sun_base", 0, 0);
    if (run > 0) for (int n = 0; n < 5; n++) {
      const double *q = TUBES[n], b = 0.5 + 0.5 * std::sin(ph * 10 - n * 1.25);
      c.save(); c.comp(Comp::Lighter); c.lineCap(BL_STROKE_CAP_ROUND);
      line(c, q[0], q[1] + 5, q[0], q[2] - 5, 15, rgba(255, 240, 150, 0.3 * run * b)); line(c, q[0], q[1] + 3, q[0], q[2] - 3, 7, rgba(255, 255, 220, 0.6 * run * b)); c.restore();
    }
  } else if (o.type == "shrinker") {
    part(c, "shr_base", 0, 0);
    double g = grip(a), w = ph * 2.6, dy = 5 * g;
    turning(c, "shr_gear2", 198.8, 160.4, 0.83, -ph * 3.3); turning(c, "shr_gear1", 190.8, 122.4, 0.78, ph * 2.2);
    // the hand wheel screws itself down with every squeeze
    c.lineCap(BL_STROKE_CAP_BUTT);
    for (int k = 0; k < 2; k++) for (int n = 0; n < 3; n++) { double q = w + 0.42 + n * U::TAU / 3; line(c, 105, 17 + dy, 105 + std::cos(q) * 33, 17.5 + dy + std::sin(q) * 13, k ? 4.2 : 7.5, k ? BLRgba32(232, 165, 68) : BLRgba32(42, 18, 10)); }
    part(c, "shr_hub", 105, 17 + dy); part(c, "shr_rim", 105, 17 + dy);
    hand(c, 21, 90.4, 0.82, 12, -0.8 + run * (0.9 * g + 1.3 + std::sin(ph * 31) * 0.12)); hand(c, 18.6, 141.6, 0.86, 6.5, -0.75 + run * std::sin(ph * 5) * 1.6);
    if (run > 0) { glow(c, 144, 116.5, 11, 12, rgba(255, 90, 190, 0.65 * run * g)); glow(c, 144.5, 148.5, 11, 12, rgba(170, 255, 60, 0.6 * run * (1 - g))); }
  } else {
    part(c, "sca_base", 0, 0);
    // the wave on the screen runs along
    c.strokeStyle("#f0ec4e"); c.lineWidth(1.8); c.lineCap(BL_STROKE_CAP_ROUND); c.lineJoin(BL_STROKE_JOIN_ROUND); c.beginPath();
    for (int n = 0; n <= 24; n++) { double x = 176.5 + n, w = std::sin(n * 0.52 - ph * 11) * (6 + run * 2.5 * std::sin(n * 1.7 + ph * 23)), y = 171 + n * 0.28 - w * 0.95; if (n) c.lineTo(x, y); else c.moveTo(x, y); }
    c.stroke();
    hand(c, 41.6, 154.2, 0.84, 10.5, -0.82 + run * (1.2 + std::sin(ph * 4) * 1.1 + std::sin(ph * 33) * 0.1)); hand(c, 30.5, 191, 0.84, 7.5, -0.75 - std::fmod(run * ph * 2.2, U::TAU));
    if (run > 0) {
      for (int n = 0; n < 3; n++) { double k = std::fmod(ph * 1.1 + n / 3.0, 1); glow(c, 28, 121 - k * 44, 15, 6, rgba(230, 150, 255, 0.75 * run * std::sin(k * U::PI))); }
      double b = 0.6 + 0.4 * std::sin(ph * 17) * std::sin(ph * 5.3);
      c.save(); c.comp(Comp::Lighter); c.fillStyle(rgba(255, 190, 110, 0.26 * run * b)); c.beginPath(); c.moveTo(118, 92); c.lineTo(152, 101); c.lineTo(168, 205); c.lineTo(72, 205); c.closePath(); c.fill(); c.restore();
      for (int n = 0; n < 6; n++) { double v = ph * 0.8 + n * 0.37, k = std::fmod(v, 1), s = 0.4 * std::sin(k * U::PI); int m = (int)std::floor(v) * 7 + n; part(c, "mc_star", 72 + hashf(m) * 120, 70 + hashf(m + 50) * 90, s, s, k * 2, run); }
      bool on = std::sin(ph * 12) > 0;
      glow(c, 176, 199, 7, 7, rgba(255, 120, 210, on ? 0.6 * run : 0)); glow(c, 190.5, 203, 7, 7, rgba(150, 255, 150, on ? 0 : 0.6 * run));
    }
  }
  c.restore();
}
static void puffs(Canvas& c, double x, double y, double ph, double run, double n0, int side) {
  for (int n = 0; n < 3; n++) { double k = std::fmod(ph * 0.8 + n / 3.0 + n0, 1); c.fillStyle(rgba(255, 255, 255, 0.75 * run * (1 - k))); c.beginPath(); c.arc(x + side * k * 14 + std::sin(k * 7 + n * 2) * 4, y - k * 46, 5 + k * 11, 0, U::TAU); c.fill(); }
}
static void machFront(Canvas& c, const Obj& o, const Mach& a, double z, double alpha) {
  machSpace(c, o, a, z, alpha);
  const double run = a.run, ph = a.ph; Person* p = a.q;
  // where the nose and the eyes of the patient are, in pixels of the machine
  double nx = 100, ny = 110, ex = 100, ey = 104;
  if (p && p->hasNose) {
    const float *r = Gfx::rect(o.def().spr), *s = Gfx::size(o.def().spr); auto at = objAnchor(o); double zx = o.turn ? -z : z;
    nx = ((p->nosePt[0] - at[0]) / zx - r[0]) * s[0] / r[2]; ny = ((p->nosePt[1] - at[1]) / z - r[1]) * s[1] / r[3];
    ex = ((p->eyePt[0] - at[0]) / zx - r[0]) * s[0] / r[2]; ey = ((p->eyePt[1] - at[1]) / z - r[1]) * s[1] / r[3];
  }
  if (o.type == "sunlamp") {
    part(c, "sun_front", 0, 0);
    std::string dfx = p && p->kind == "patient" ? DIS.at(p->disease).fx : "";
    if (run > 0) { puffs(c, 40, 62, ph, run, 0, -1); puffs(c, 168, 62, ph, run, 0.17, 1); }
    // the rain cloud is steamed out through the roof and gets smaller and smaller
    if (dfx == "cloud" || dfx == "fog") { double s = 1.5 * p->ns; part(c, "cloud", 170 + std::sin(ph * 2.3) * 7, 34 + std::sin(ph * 3.1) * 4, s, s * (1 + std::sin(ph * 13) * 0.06 * run)); }
    double s = 1 + run * (0.05 + 0.05 * std::sin(ph * 6));
    if (run > 0) { c.save(); c.comp(Comp::Lighter); part(c, "mc_glow", 95, 54.6, 1.75 * s, 1.75 * s, 0, 0.5 * run); c.restore(); }
    part(c, "sun_rays", 95, 54.6, s, s, ph * 1.3);
    // cool as a sun can be
    c.save(); c.translate(95, 54.6); c.rotate(std::sin(ph * 6) * 0.12 * run); part(c, "sun_face", 0, 0);
    if (run > 0) part(c, "mc_shades", -1.5, -5 - 42 * (1 - run) * (1 - run), 0.92, 0.92, 0.11, std::min(1.0, run * 2));
    c.restore();
  } else if (o.type == "shrinker" && run > 0) {
    double g = grip(a), u = std::fmod(ph * 0.72, 1), ns = p ? p->ns : 1, half = 5 + 7.5 * ns * (1 - 0.35 * g), open = (1 - g) * 17, so = std::min(1.0, run * 2);
    for (int side : {-1, 1}) {
      double from = side < 0 ? 58 : 141, to = nx + side * (half + open), tip = from + (to - from) * std::min(1.0, run * 1.4), gx = tip + side * 15;
      rod(c, from, ny, side < 0 ? std::max(from, gx - 8) : std::min(from, gx + 8), ny, 5);
      c.fillStyle("#2a120a"); c.beginPath(); c.ellipse(from, ny, 4.55 * so, 6.5 * so, 0, 0, U::TAU); c.fill(); c.fillStyle("#e8a544"); c.beginPath(); c.ellipse(from, ny, 3.08 * so, 4.4 * so, 0, 0, U::TAU); c.fill();
      part(c, "mc_glove", gx, ny, -side * 0.8 * run, 0.8 * run, side * 0.1 * std::sin(ph * 40) * g);
    }
    // pop!
    if (u > 0.84) { double k = (u - 0.84) / 0.16, s = 0.8 * (1 - k * 0.5); for (int n = 0; n < 5; n++) { double q = -U::PI / 2 + (n - 2) * 0.62; part(c, "mc_star", nx + std::cos(q) * (14 + k * 34), ny + std::sin(q) * (14 + k * 34), s, s, k * 3, run * (1 - k)); } }
    if (g > 0) { puffs(c, 48, 50, ph * 1.6, run * g, 0, -1); puffs(c, 154, 68, ph * 1.6, run * g, 0.2, 1); }
  } else if (o.type == "scanner" && run > 0) {
    // a lens comes down from the lamp and shows what is going on inside the head
    double k = 1 - (1 - run) * (1 - run), x = 134 + (ex + 3 - 134) * k + std::sin(ph * 2.1) * 1.5, y = 92 + (ey - 29 - 92) * k;
    rod(c, 134, 92, x, y - 14, 4);
    c.save(); c.translate(x, y); c.scale(0.74 * run, 0.74 * run); if (o.turn) c.scale(-1, 1);
    int what = ((int)std::floor(ph / 2.2) + (p ? p->id : 0)) % 5; double v = std::fmod(ph, 2.2);
    static const char* BACK[5] = {"#ffe9c4", "#c9d6e6", "#3b2f63", "#7fd4f2", "#55506e"};
    c.fillStyle(BACK[what]); c.beginPath(); c.arc(0, 0, 29, 0, U::TAU); c.fill();
    if (what == 0) { part(c, "mc_wheel", 0, 0, 0.98, 0.98, ph * 7); part(c, (int)std::floor(ph * 11) % 2 ? "mc_ham1" : "mc_ham0", 0, 6 - std::fabs(std::sin(ph * 17)) * 2, 0.86, 0.86, std::sin(ph * 17) * 0.06); }
    else if (what == 1) { turning(c, "shr_gear1", -8, 4, 0.8, ph * 3); turning(c, "shr_gear2", 14, -8, 0.8, -ph * 4.4); }
    else if (what == 2) { bool on = v > 0.9 && (v > 1.25 || (int)std::floor(v * 24) % 2); if (on) glow(c, 0, -5, 25, 25, rgba(255, 220, 90, 0.55)); part(c, "mc_bulb", 0, 1, 0.95, 0.95, 0, on ? 1 : 0.4); }
    else if (what == 3) {
      c.fillStyle("rgba(255,255,255,0.8)");
      for (int n = 0; n < 4; n++) { double q = std::fmod(ph * 0.7 + n / 4.0, 1); c.beginPath(); c.arc(-14 + n * 9 + std::sin(ph * 5 + n) * 2, 22 - q * 42, 1.6 + n % 2, 0, U::TAU); c.fill(); }
      part(c, "mc_fish", std::sin(ph * 2.4) * 7, std::sin(ph * 4) * 3, std::cos(ph * 2.4) >= 0 ? 0.86 : -0.86, 0.86, std::sin(ph * 14) * 0.08);
    } else { part(c, "mc_web", 1, -1, 0.72, 0.72); double q = 2 + std::sin(ph * 3.4) * 9; line(c, 3, -26, 3, q - 6, 1.4, BLRgba32(233, 236, 255)); part(c, "mc_spid", 3, q, 0.82, 0.82, std::sin(ph * 6) * 0.12); }
    part(c, "mc_lens", 0, 0); c.restore();
  }
  c.restore();
}

// the visible signs of each disease
static void diseaseFx(Canvas& c, const Person& p, const Disease& dd, double x, double y, double hgt, double t, double z, int lying = 0, const std::array<double, 2>* nose = nullptr) {
  OP inside = p.pose == "in" && p.useObj ? objById(p.useObj) : nullptr;
  if (inside && inside->type == "sunlamp" && (dd.fx == "cloud" || dd.fx == "fog")) return;  // driven out through the roof, see machFront
  double head = y - hgt + 8 * z; int dir = lying ? lying : p.flip ? 1 : -1; bool fwd = !p.back || lying;
  const std::string& fx = dd.fx;
  if (fx == "cloud") {
    double cy = y - hgt - 12 * z + std::sin(t * 2 + p.id) * 2 * z;
    spr(c, "cloud", x, cy, z * 0.8);
    c.strokeStyle("rgba(120,170,230,0.8)"); c.lineWidth(1.2 * z);
    for (int n = 0; n < 4; n++) { double ry = std::fmod(t * 40 + n * 9 + p.id * 7, 26) * z; c.beginPath(); c.moveTo(x - 9 * z + n * 6 * z, cy + 2 * z + ry); c.lineTo(x - 10 * z + n * 6 * z, cy + 6 * z + ry); c.stroke(); }
  } else if (fx == "nose") {
    if (nose) {
      c.save(); c.comp(Comp::Lighter); c.fillStyle(BLRgba32(255, 90, 90, (uint32_t)std::lround((0.25 + 0.15 * std::sin(t * 4 + p.id)) * 255))); c.beginPath(); c.arc((*nose)[0], (*nose)[1], 9 * z * p.ns, 0, U::TAU); c.fill(); c.restore();
      // between the two gloves it gets narrow and long
      const Mach* m = inside ? machOf(inside->id) : nullptr; double g = m ? grip(*m) : 0, k = z * 0.75 * p.ns;
      c.save(); c.translate((*nose)[0], (*nose)[1]); c.scale(k * (1 - 0.35 * g), k * (1 + 0.4 * g)); c.translate(0, 5.6); Gfx::spr(c, "nose"); c.restore();
    }
  } else if (fx == "dots") {
    c.fillStyle("rgba(70,200,90,0.85)");
    for (int n = 0; n < 7; n++) { double a = hashf(p.id * 13 + n) - 0.5, b = hashf(p.id * 7 + n * 3); c.beginPath(); c.arc(x + (lying ? lying * b * 44 - a * 7 : a * 16) * z, lying ? y + (b * 22 - 9 + a * 14) * z : y - hgt * (0.25 + b * 0.6), 1.9 * z, 0, U::TAU); c.fill(); }
  } else if (fx == "rings") {
    c.strokeStyle("rgba(160,120,255,0.7)"); c.lineWidth(1.3 * z);
    double ga = c.globalAlpha();
    for (int n = 0; n < 2; n++) { double r = std::fmod(t * 0.9 + n * 0.5 + p.id * 0.13, 1); c.globalAlpha(1 - r); c.beginPath(); c.ellipse(x, head, (6 + r * 14) * z, (4 + r * 7) * z, 0, 0, U::TAU); c.stroke(); }
    c.globalAlpha(ga);
  } else if (fx == "spark") {
    if ((int)std::floor(t * 6 + p.id) % 3 == 0) spr(c, "spark", x + (hashf((int)std::floor(t * 6) + p.id) - 0.5) * 10 * z, head - 4 * z, z * 0.6);
  } else if (fx == "fog") {
    // grey fog drifting round the head
    for (int n = 0; n < 5; n++) { double a = t * 0.8 + n * 1.3 + p.id; c.fillStyle(BLRgba32(190, 195, 205, (uint32_t)std::lround((0.35 + 0.15 * std::sin(a * 2)) * 255))); c.beginPath(); c.ellipse(x + std::cos(a) * 9 * z, head - 2 * z + std::sin(a * 1.3) * 3 * z, 7 * z, 4.5 * z, 0, 0, U::TAU); c.fill(); }
  } else if (fx == "spoon") {
    // a little silver spoon circling above the head
    double a = t * 2 + p.id, sx2 = x + std::cos(a) * 10 * z, sy2 = head - 14 * z + std::sin(a) * 3 * z;
    c.save(); c.translate(sx2, sy2); c.rotate(std::sin(a) * 0.6);
    c.fillStyle("#dfe6ee"); c.strokeStyle("#5c6878"); c.lineWidth(0.8 * z);
    c.beginPath(); c.ellipse(0, -3 * z, 2.6 * z, 3.6 * z, 0, 0, U::TAU); c.fill(); c.stroke();
    c.fillRect(-0.8 * z, 0, 1.6 * z, 7 * z); c.restore();
  } else if (fx == "note") {
    double k = std::fmod(t * 0.7 + p.id * 0.3, 1); spr(c, "note", x + (8 + k * 8) * z * -dir, head - k * 18 * z, z * 0.7, false, 1 - k);
  } else if (fx == "mirror") {
    if (fwd) spr(c, "mirror", x + dir * 8 * z, head + 14 * z, z * 0.7);
  }
}
static void personDraw(Canvas& c, Person& p, double t, double z, bool sel) {
  auto [x, y] = toScreen(p.x, p.y);
  const std::string& pose = p.pose;
  auto sp = seatPoint(p);
  const Mach* mach = sp && pose == "in" ? machOf(sp->o->id) : nullptr;
  if (sp) z *= sp->scale;  // behind the glass of a machine
  bool flip = p.flip;
  // the receptionist stands right at the inner edge of the counter (her tile is the one behind it)
  // she walks in and out of it
  if (p.role == "receptionist") {
    OP o = !sp && p.state == "duty" && p.job && !p.path ? objById(p.job) : nullptr;
    bool in = o && o->def().hasStaffDraw;
    if (in) { double a = o->def().staffDraw[0], b2 = o->def().staffDraw[1]; p.deskOff[0] = o->turn ? b2 : a; p.deskOff[1] = o->turn ? a : b2; }
    double k0 = p.deskIn, k = p.deskIn = std::min(1.0, std::max(0.0, k0 + (in ? 1.1 : -1.1) * frameDt));
    if (k > 0) { auto s = toScreen(p.x + p.deskOff[0] * k, p.y + p.deskOff[1] * k); x = s[0]; y = s[1]; }
    if (k != k0) { p.moving = true; p.walk += std::fabs(k - k0) * 1.6; if (k > k0) p.back = false; }
  }
  if (sp) {
    flip = sp->o->turn;  // on a seat one looks the way the seat faces
    const float* hp = Gfx::hips(personKey(p, true)); double hx = hp ? hp[0] : 10, hy = hp ? hp[1] : -14;
    x = sp->x - (flip ? -hx : hx) * z; y = sp->y - hy * z;
  } else if (pose == "lie" || pose == "in") y -= SEAT_UP(pose) * z;
  if (pose.empty()) shadowE(c, x, y, 9 * z, 4 * z);
  if (sel) { c.strokeStyle("#ffe070"); c.lineWidth(2); c.beginPath(); c.ellipse(x, y + (!pose.empty() ? SEAT_UP(pose) * z : 0), 14 * z, 7 * z, 0, 0, U::TAU); c.stroke(); }
  std::string key = personKey(p, (bool)sp);
  p.drawX = x; p.drawY = y; p.drawKey = key;  // where it was drawn, for clicking
  const Disease* dd = p.kind == "patient" && !p.cured ? &DIS.at(p.disease) : nullptr;
  double sx = 1, ox = 0, oy = 0;
  if (dd && dd->fx == "wobble") { sx = 1 + std::sin(t * 9 + p.id) * 0.06; ox = std::sin(t * 9 + p.id) * 1.5 * z; }
  if (dd && dd->fx == "note" && pose.empty()) oy = -std::fabs(std::sin(t * 7 + p.id)) * 5 * z;
  // squeezed by the Snoot Shrinker: a shudder and a stretch
  double sy = 1;
  if (mach && sp->o->type == "shrinker") { double g = grip(*mach); ox += std::sin(t * 60) * 0.7 * g * z; sy = 1 + 0.05 * g; sx *= 1 - 0.03 * g; }
  const float* f = Gfx::rect(key);
  if (!f) return;
  c.save(); c.translate(x + ox, y + oy); c.scale((flip ? -1 : 1) * sx * z, sy * z);
  if (sp && sp->rot) c.rotate(sp->rot);
  Gfx::spr(c, key);
  c.restore();
  // signs and marks belong to the head; of a lying person it is at the upper end of the picture
  double fh = -f[1]; int lying = sp && sp->lying ? (flip ? -1 : 1) : 0;
  auto turned = [&, x0 = x, y0 = y](double px, double py) { double r = sp ? sp->rot : 0, c1 = std::cos(r), s1 = std::sin(r); return std::array<double, 2>{x0 + ox + (flip ? -1 : 1) * (px * c1 - py * s1) * z, y0 + oy + (px * s1 + py * c1) * sy * z}; };
  std::array<double, 2> noseAt{}; const float* np = Gfx::nose(key); if (np) noseAt = turned(np[0], np[1]);
  p.hasNose = np;
  if (np) { const double* e = eyesOf(p.spr); auto q = turned(np[0] + e[0], np[1] + e[1]); p.nosePt[0] = noseAt[0]; p.nosePt[1] = noseAt[1]; p.eyePt[0] = q[0]; p.eyePt[1] = q[1]; }
  // the ailment gives way little by little while the machine works on it
  if (dd) {
    RP r = mach ? roomById(p.room) : nullptr;
    double want = r && dd->cure == r->type ? 1 - 0.65 * std::min(1.0, p.t / ROOMS.at(r->type).time) : p.state == "leaving" ? p.ns : 1;
    p.ns += (want - p.ns) * std::min(1.0, frameDt * 5);
  }
  // everybody gets sunglasses in the sunlamp
  if (mach && np && sp->o->type == "sunlamp" && mach->run > 0) spr(c, "mc_shades", p.eyePt[0], p.eyePt[1] - 24 * (1 - mach->run) * z, z * eyesOf(p.spr)[2], false, mach->run);
  if (lying) { auto h = turned(-20, f[1] + 20); x = h[0]; y = h[1]; fh = 20; }
  if (dd && showFx) diseaseFx(c, p, *dd, x + ox, y + oy, fh * z, t, z, lying, np ? &noseAt : nullptr);
  if (p.kind == "patient" && p.happy < 0.3 && p.state != "home" && (int)std::floor(t * 2 + p.id) % 4 == 0) spr(c, "steam", x + 10 * z, y - fh * z - 4 * z, z * 0.8);
  if (p.kind == "patient" && p.cured && p.state == "home") spr(c, "heart", x, y - (fh + 10) * z - std::sin(t * 4) * 2 * z, z * 0.8);
  double top = y - (fh + 8) * z;
  if (p.kind == "vip") {
    // a gold star over the visitor
    c.fillStyle("#ffd84a"); c.strokeStyle("rgba(90,60,0,0.8)"); c.lineWidth(1.2 * z); c.beginPath();
    for (int n = 0; n < 10; n++) { double a = -U::PI / 2 + n * U::PI / 5 + t, r = (n % 2 ? 3.2 : 7.5) * z; c.lineTo(x + std::cos(a) * r * 0.9, top - 6 * z + std::sin(a) * r * 0.6); }
    c.closePath(); c.fill(); c.stroke();
  }
  if (p.emergency && p.state != "home") {
    c.fillStyle("#e8453c"); c.beginPath(); c.arc(x, top - 6 * z, 6 * z, 0, U::TAU); c.fill();
    c.fillStyle("#fff"); c.font(900, 10 * z, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle); c.fillText("!", x, top - 5.5 * z);
  }
  if (p.infected && p.state != "home") {
    c.fillStyle("rgba(120,220,90,0.75)");
    double ga = c.globalAlpha();
    for (int n = 0; n < 4; n++) { double k = std::fmod(t * 0.7 + n / 4.0 + p.id * 0.1, 1); c.globalAlpha(1 - k); c.beginPath(); c.arc(x + std::sin(n * 2 + t * 2) * 9 * z, top + 6 * z - k * 16 * z, (1.5 + k * 2) * z, 0, U::TAU); c.fill(); }
    c.globalAlpha(ga);
  }
  if (p.kind == "staff" && p.fatigue > 0.72) {
    c.fillStyle("rgba(255,255,255,0.9)"); c.font(800, 12 * z, Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Alphabetic);
    c.fillText("z", x + 10 * z, y - (fh + 4 - std::sin(t * 3) * 3) * z);
  }
}

/* ---------- furniture ---------- */
static double objKey(const Obj& o) { auto [fw, fh] = foot(o); return o.i + o.j + std::max(fw, fh); }
// things of the same depth: whatever stands beyond the near edge of a longer piece is drawn after it
static std::unordered_map<const Obj*, double> objKeys() {
  std::unordered_map<const Obj*, double> keys; std::unordered_map<int, std::vector<const Obj*>> same;
  for (auto& o : S->objs) { double k = objKey(*o); keys[o.get()] = k; same[(int)k].push_back(o.get()); }
  auto behind = [](const Obj& a, const Obj& b) { auto [aw, ah] = foot(a); return a.i + aw <= b.i || a.j + ah <= b.j; };
  for (auto& [key, g] : same) {
    bool again = true;
    for (size_t n = 1; n < g.size() && again; n++) {
      again = false;
      for (auto* a : g) for (auto* b : g) if (a != b && behind(*a, *b) && !behind(*b, *a) && keys[b] < keys[a] + 0.03) { keys[b] = keys[a] + 0.03; again = true; }
    }
  }
  return keys;
}
void tileRect(Canvas& c, double i, double j, double w, double h, const std::string& col) {
  auto a = toScreen(i, j), b = toScreen(i + w, j), d = toScreen(i + w, j + h), e = toScreen(i, j + h);
  c.fillStyle(col); quad(c, a, b, d, e);
}
void tileOutline(Canvas& c, double i, double j, double w, double h, const std::string& col, double lw) {
  auto a = toScreen(i, j), b = toScreen(i + w, j), d = toScreen(i + w, j + h), e = toScreen(i, j + h);
  c.strokeStyle(col); c.lineWidth(lw); c.beginPath(); c.moveTo(a[0], a[1]); c.lineTo(b[0], b[1]); c.lineTo(d[0], d[1]); c.lineTo(e[0], e[1]); c.closePath(); c.stroke();
}
void objDraw(Canvas& c, const Obj& o, double t, double z, double alpha, const char* tint) {
  auto [fw, fh] = foot(o);
  auto [x, y] = toScreen(o.i + fw, o.j + fh);
  const ObjDef& d = o.def();
  if (tint) tileRect(c, o.i, o.j, fw, fh, tint);
  // a cubicle in use has its door shut
  bool inUse = false;
  if (o.type == "cubicle") for (auto& q : S->people) if (q->useObj == o.id && q->pose == "in") inUse = true;
  const Mach* a = o.id ? machOf(o.id) : nullptr;
  if (a && d.machine && (a->ph > 0 || a->q)) machBack(c, o, *a, z, alpha);
  else spr(c, inUse && Gfx::hasFrame("cubicle_closed") ? "cubicle_closed" : d.spr, x, y, z, o.turn, alpha);
  if (o.broken || o.wear > 0.75) {
    // smoke from a worn or broken machine
    for (int n = 0; n < 3; n++) {
      double k = std::fmod(t * 0.5 + n / 3.0, 1); int g = o.broken ? 70 : 140;
      c.fillStyle(BLRgba32(g, g, g, (uint32_t)std::lround(0.45 * (1 - k) * 255))); c.beginPath(); c.arc(x - 20 * z + n * 6 * z, y - (60 + k * 50) * z, (5 + k * 10) * z, 0, U::TAU); c.fill();
    }
    if (o.broken && (int)std::floor(t * 3) % 2) { c.fillStyle("#ff3b30"); c.beginPath(); c.arc(x, y - 100 * z, 5 * z, 0, U::TAU); c.fill(); }
  }
  if (o.type == "plant" && o.water < 0.35) {
    c.fillStyle("rgba(120,80,20,0.35)"); c.beginPath(); c.arc(x, y - 30 * z, 14 * z, 0, U::TAU); c.fill();
    c.fillStyle("#59b6ff"); c.beginPath(); c.arc(x + 10 * z, y - 58 * z, 4 * z, 0, U::TAU); c.fill();
  }
}

/* ---------- the frame ---------- */
struct Fx { double i, j; std::string s, col; double born = NAN, t = 0, d = 1.6; };
static std::vector<Fx> fx;
void text(double i, double j, const std::string& s, const std::string& col) { Fx f; f.i = i; f.j = j; f.s = s; f.col = col; fx.push_back(f); }
void clearFx() { fx.clear(); }
struct GpuFrame { bool active; double sx, sy, w, h; };
static GpuFrame gpuFrame{};
bool gpuActive() { return gpuFrame.active; }
struct Ent { double k; int kind; Edge e{}; const Obj* o = nullptr; const Litter* l = nullptr; Person* p = nullptr; Spot sp{}; };

void draw(Canvas& c, double t, const Opt& opt) {
  frameDt = U::clamp((float)(t - clockT), 0, 0.1f); clockT = t;
  double z = cam.z;
  if (floorVer != S->mapVer || floorOf != S) { PROF("floor"); buildFloor(); }
  {
    PROF("floor");
    auto [x0, y0] = toScreen(0, 0);
    double sx = x0 - fcOx / CS * z, sy = y0 - fcOy / CS * z, w = fc.width() / CS * z, h = fc.height() / CS * z;
    if (gpu) gpuFrame = {true, sx, sy, w, h};
    else {
      c.fillStyle("#6f9a4a"); c.fillRect(0, 0, W, H);
      double k = z * c.scale() / CS;  // floor pixels per screen pixel: 1 / k
      const BLImage& im = k < 0.25 ? fcMip[1] : k < 0.5 ? fcMip[0] : fc;
      c.c.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR);
      c.c.blit_image(BLRect(sx, sy, w, h), im);
    }
  }
  if (opt.under) opt.under(c);
  // everything that stands up, sorted back to front
  std::vector<Ent> list;
  auto keys = objKeys(); auto objKey = [&](const Obj& o) { return keys[&o]; };
  list.reserve(1024);
  auto vis = [&](double i, double j) { auto s = toScreen(i, j); return s[0] > -160 && s[0] < W + 160 && s[1] > -60 && s[1] < H + 240; };
  for (int j = 0; j <= S->H; j++) for (int i = 0; i < S->W; i++) { int v = eHat(i, j); if (v && vis(i + 0.5, j)) { Ent e; e.k = i + j + 0.5; e.kind = 0; e.e = {v, i, j, true}; list.push_back(e); } }
  for (int j = 0; j < S->H; j++) for (int i = 0; i <= S->W; i++) { int v = eVat(i, j); if (v && vis(i, j + 0.5)) { Ent e; e.k = i + j + 0.5; e.kind = 0; e.e = {v, i, j, false}; list.push_back(e); } }
  for (auto& o : S->objs) {
    Ent e; e.k = objKey(*o); e.kind = 1; e.o = o.get(); list.push_back(e);
    if (o->def().machine) { Mach& a = machStep(*o); if (a.ph > 0 || a.q) { Ent m; m.k = objKey(*o) + 0.012; m.kind = 5; m.o = o.get(); list.push_back(m); } }
    if (!o->def().chair.empty()) { auto sp = spot(*o, 's'); Ent ch; ch.k = tileKey(sp->x, sp->y) - 0.005; ch.kind = 4; ch.o = o.get(); ch.sp = *sp; list.push_back(ch); }
  }
  for (auto& l : S->litter) { Ent e; e.k = l.i + l.j - 0.2; e.kind = 3; e.l = &l; list.push_back(e); }
  for (auto& pp : S->people) {
    Person& p = *pp;
    if (p.away) continue;
    double k = tileKey(p.x, p.y);
    if (p.pose == "in" || p.pose == "lie") { OP o = objById(p.useObj); if (o) k = objKey(*o) + 0.01; }
    if (p.pose == "in" && p.useObj) { OP o = objById(p.useObj); if (o && o->type == "cubicle") continue; }
    if (p.sitting && p.waitAt && p.waitAt->obj) { OP o = objById(p.waitAt->obj); if (o) k = objKey(*o) + 0.02; }
    if (p.state == "rest" && p.pose == "sit") { OP o = p.restAt ? objById(std::atoi(p.restAt->k.c_str())) : nullptr; if (o) k = objKey(*o) + 0.02; }
    if (p.state == "duty" && p.pose == "sit" && p.sitObj) {
      OP o = objById(p.sitObj);
      if (o && !o->def().chair.empty()) { auto sp = spot(*o, 's'); k = tileKey(sp->x, sp->y); } else if (o) k = objKey(*o) + 0.02;
    }
    Ent e; e.k = k; e.kind = 2; e.p = &p; list.push_back(e);
  }
  // a single number per thing is not enough next to long furniture: whoever stands on the near side of a piece
  // (beyond its front edge in i or j) is drawn after it, whoever stands on the far side before it
  struct ORect { double x0, x1, y0, y1; int i0, j0, i1, j1; double k; };
  std::vector<ORect> orects;
  for (auto& o : S->objs) {
    const float* f = Gfx::rect(o->def().spr); if (!f) continue;
    auto a = objAnchor(*o); double x0 = o->turn ? a[0] - (f[0] + f[2]) * z : a[0] + f[0] * z;
    auto [fw, fh] = foot(*o);
    orects.push_back({x0, x0 + f[2] * z, a[1] + f[1] * z, a[1] + (f[1] + f[3]) * z, o->i, o->j, o->i + fw, o->j + fh, objKey(*o)});
  }
  for (auto& it : list) {
    if (it.kind != 2 || !it.p->pose.empty()) continue;
    Person& p = *it.p; auto ps = toScreen(p.x, p.y); double px = ps[0], py = ps[1], px0 = px - 13 * z, px1 = px + 13 * z, py0 = py - 70 * z;
    double lo = -1e9, hi = 1e9;
    for (auto& r : orects) {
      if (px1 < r.x0 || px0 > r.x1 || py < r.y0 || py0 > r.y1) continue;
      if (p.x >= r.i1 || p.y >= r.j1) lo = std::max(lo, r.k + 0.01);
      else if (p.x <= r.i0 || p.y <= r.j0) hi = std::min(hi, r.k - 0.01);
    }
    if (lo > -1e9) it.k = std::max(it.k, lo);
    if (hi < 1e9 && hi > lo) it.k = std::min(it.k, hi);
  }
  std::stable_sort(list.begin(), list.end(), [](const Ent& a, const Ent& b) { return a.k < b.k || (a.k == b.k && a.kind < b.kind); });
  {
    PROF("things");
    for (auto& it : list) {
      if (it.kind == 0) wallDraw(c, it.e, z);
      else if (it.kind == 1) objDraw(c, *it.o, t, z, opt.fade && opt.fade(*it.o) ? 0.45 : 1);
      else if (it.kind == 3) {
        const Litter& l = *it.l; auto [x, y] = toScreen(l.i, l.j);
        if (l.kind == "sick") {
          // a sorry little puddle
          c.fillStyle("rgba(150,190,60,0.85)");
          for (int n = 0; n < 5; n++) {
            double a = hashf(l.id * 5 + n) - 0.5, b = hashf(l.id * 3 + n) - 0.5;
            c.beginPath(); c.ellipse(x + a * 16 * z, y + b * 6 * z, (5 + hashf(l.id + n) * 5) * z, (2.5 + hashf(l.id + n * 7) * 2) * z, 0, 0, U::TAU); c.fill();
          }
          c.fillStyle("rgba(220,240,140,0.6)"); c.beginPath(); c.ellipse(x - 3 * z, y - 1 * z, 3 * z, 1.4 * z, 0, 0, U::TAU); c.fill();
        } else spr(c, "can", x, y, z * 0.9);
      } else if (it.kind == 4) {
        auto [x, y] = toScreen(it.sp.x, it.sp.y);
        spr(c, it.o->def().chair, x, y, z, it.o->turn, opt.fade && opt.fade(*it.o) ? 0.45 : 1);
      } else if (it.kind == 5) machFront(c, *it.o, *machOf(it.o->id), z, opt.fade && opt.fade(*it.o) ? 0.45 : 1);
      else { Person& p = *it.p; p.moving = p.path || (bool)p.stepOff; personDraw(c, p, t, z, opt.sel == &p); }
    }
  }
  if (opt.over) opt.over(c);
  // floating texts
  for (auto& f : fx) {
    if (std::isnan(f.born)) f.born = t;
    f.t = t - f.born;
    auto [x, y] = toScreen(f.i, f.j); double k = f.t / f.d;
    double ga = c.globalAlpha();
    c.globalAlpha(std::max(0.0, 1 - k));
    c.font(800, 16 * std::max(0.8, z), Family::Body); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle);
    c.lineWidth(3); c.strokeStyle("rgba(20,20,30,0.8)"); c.lineJoin(BL_STROKE_JOIN_MITER_BEVEL); c.strokeText(f.s, x, y - 60 * z - k * 30);
    c.fillStyle(f.col); c.fillText(f.s, x, y - 60 * z - k * 30);
    c.globalAlpha(ga);
  }
  fx.erase(std::remove_if(fx.begin(), fx.end(), [](const Fx& f) { return f.t >= f.d; }), fx.end());
}

// which person is under the mouse
PP pick(double sx, double sy) {
  double z = cam.z; PP best; double bd = 1e9;
  for (auto& pp : S->people) {
    Person& p = *pp;
    if (p.away) continue;
    if (p.pose == "in" && p.useObj) { OP o = objById(p.useObj); if (o && o->type == "cubicle") continue; }
    auto s = toScreen(p.x, p.y);
    double x = p.drawX < 1e8 ? p.drawX : s[0], y = p.drawY < 1e8 ? p.drawY : s[1];
    const float* f = Gfx::rect(!p.drawKey.empty() ? p.drawKey : personKey(p)); if (!f) continue;
    double top = y + f[1] * z, bot = y + std::max(0.f, f[1] + f[3]) * z, hw = std::max(14.f, p.pose == "lie" ? f[2] / 2 : 0.f) * z;
    if (sx > x - hw && sx < x + hw && sy > top && sy < bot + 4) { double d = std::fabs(sx - x) + (p.x + p.y) * -0.01; if (d < bd) { bd = d; best = pp; } }
  }
  return best;
}

/* ---------- the floor on the graphics card ---------- */
struct Tex { SDL_Texture* t = nullptr; int w = 0, h = 0; };
static Tex tFloor[3];
static int tGen = -1, maxTex = 0;
static SDL_Renderer* gpuR = nullptr;
static void drop(Tex& t) { if (t.t) SDL_DestroyTexture(t.t); t = Tex(); }
static void upload(Tex& t, const BLImage& img) {
  BLImageData d; img.get_data(&d);
  if (!t.t || t.w != d.size.w || t.h != d.size.h) {
    drop(t);
    t.t = SDL_CreateTexture(gpuR, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, d.size.w, d.size.h);
    if (!t.t) return;
    t.w = d.size.w; t.h = d.size.h;
    SDL_SetTextureBlendMode(t.t, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
    SDL_SetTextureScaleMode(t.t, SDL_SCALEMODE_LINEAR);
  }
  SDL_UpdateTexture(t.t, nullptr, d.pixel_data, (int)d.stride);
}
bool gpuInit(SDL_Renderer* r) {
  gpuR = r;
  const char* name = SDL_GetRendererName(r);
  if (!name || !std::strcmp(name, "software")) { gpu = false; return false; }
  maxTex = (int)SDL_GetNumberProperty(SDL_GetRendererProperties(r), SDL_PROP_RENDERER_MAX_TEXTURE_SIZE_NUMBER, 2048);
  // the largest floor (the huge sandbox hospital) must fit, else the CPU draws it
  gpu = maxTex >= (int)std::ceil((52 + 42) * 32 * CS) + 8;
  return gpu;
}
void gpuDraw(SDL_Renderer* r, const SDL_FRect& dst) {
  if (!gpuFrame.active) return;
  gpuFrame.active = false;
  if (tGen != fcGen && !fc.is_empty()) { upload(tFloor[0], fc); upload(tFloor[1], fcMip[0]); upload(tFloor[2], fcMip[1]); tGen = fcGen; }
  double k = dst.w / W;
  SDL_Rect clip{(int)std::lround(dst.x), (int)std::lround(dst.y), (int)std::lround(dst.w), (int)std::lround(dst.h)};
  SDL_SetRenderClipRect(r, &clip);
  SDL_SetRenderDrawColor(r, 0x6f, 0x9a, 0x4a, 255);
  SDL_RenderFillRect(r, &dst);
  double s = cam.z * k / CS;  // screen pixels per floor pixel
  Tex& t = s < 0.25 ? tFloor[2] : s < 0.5 ? tFloor[1] : tFloor[0];
  if (t.t) {
    SDL_FRect fr{(float)(dst.x + gpuFrame.sx * k), (float)(dst.y + gpuFrame.sy * k), (float)(gpuFrame.w * k), (float)(gpuFrame.h * k)};
    SDL_RenderTexture(r, t.t, nullptr, &fr);
  }
  SDL_SetRenderClipRect(r, nullptr);
}
}  // namespace R
}  // namespace BM
