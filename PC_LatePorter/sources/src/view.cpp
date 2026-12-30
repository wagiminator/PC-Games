// THE LATE PORTER: pictures, the table and what moves on it
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "game.h"

namespace LP {
/* ---------- pictures ---------- */
static BLImage* load(const std::string& name, bool drop = false) {
  static std::map<std::string, BLImage> all;
  if (drop) { all.erase(name); return nullptr; }
  auto it = all.find(name);
  if (it == all.end()) {
    it = all.emplace(name, BLImage()).first;
    if (it->second.read_from_data(loadBytes(dataDir + "/img/" + name + ".jpg")) != BL_SUCCESS) std::fprintf(stderr, "missing picture %s\n", name.c_str());
    else it->second.convert(BL_FORMAT_PRGB32);
  }
  return it->second.is_empty() ? nullptr : &it->second;
}
void picture(Canvas& ctx, const std::string& name, float x, float y, float w, float h, float alpha) {
  // scaled once for the screen, then copied; what has not been used for longest goes first when there are too many pixels
  struct S { std::string name; int w, h; BLImage im; unsigned used; }; static std::vector<S> kept; static unsigned now = 0; now++;
  double k = ctx.scale(); int dw = (int)std::lround(w * k), dh = (int)std::lround(h * k);
  S* s = nullptr; for (auto& q : kept) if (q.name == name && q.w == dw && q.h == dh) s = &q;
  if (!s) {
    BLImage* src = load(name); if (!src) return;
    auto pixels = [&] { size_t n = (size_t)dw * dh; for (auto& q : kept) n += (size_t)q.w * q.h; return n; }; while (!kept.empty() && (kept.size() > 90 || pixels() > (size_t)(W * k) * (size_t)(H * k) * 3)) kept.erase(std::min_element(kept.begin(), kept.end(), [](const S& a, const S& b) { return a.used < b.used; }));
    kept.push_back({name, dw, dh, BLImage(), now}); s = &kept.back(); s->im.create(dw, dh, BL_FORMAT_PRGB32);
    double iw = src->width(), ih = src->height(), q = std::max(dw / iw, dh / ih), cw = dw / q, ch = dh / q;
    BLImage half; const BLImage* from = src; double sx = (iw - cw) / 2, sy = (ih - ch) / 2;
    while (q < 0.5) {                                          // large reductions in steps of two, otherwise fine lines flicker
      BLImage n; n.create(from->width() / 2, from->height() / 2, BL_FORMAT_PRGB32); BLContext g(n); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, n.width(), n.height()), *from); g.end();
      half = n; from = &half; q *= 2; sx /= 2; sy /= 2; cw /= 2; ch /= 2;
    }
    BLContext g(s->im); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.translate(-sx * q, -sy * q); g.scale(q, q); g.blit_image(BLPoint(0, 0), *from); g.end();
    if (iw * ih > 6e5) load(name, true);                       // large originals are not kept
  }
  s->used = now;
  BLPoint p = ctx.c.user_transform().map_point(x, y);
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.set_global_alpha(alpha * ctx.globalAlpha());
  ctx.c.blit_image(BLPointI((int)std::lround(p.x), (int)std::lround(p.y)), s->im); ctx.c.restore();
}
void starShape(Canvas& ctx, float x, float y, float r) {
  ctx.beginPath(); for (int i = 0; i < 10; i++) { float a = i * U::PI / 5 - U::PI / 2, q = i % 2 ? r * 0.46f : r; if (i) ctx.lineTo(x + std::cos(a) * q, y + std::sin(a) * q); else ctx.moveTo(x + std::cos(a) * q, y + std::sin(a) * q); } ctx.closePath();
}

std::string pic(const char* kind, int a, int b, int c) { std::string s = kind; for (int v : {a, b, c}) if (v >= 0) s += (char)(48 + v); return s; }

/* ---------- the room and the table, painted once ---------- */
static void corner(Canvas& c, float x, float y, float r, float a0, float ex, float ey) { c.beginPath(); c.moveTo(ex, ey); c.arc(x, y, r, a0, a0 + U::PI / 2); c.closePath(); }
static void rail(Canvas& c) { c.lineCap(BL_STROKE_CAP_ROUND); c.lineJoin(BL_STROKE_JOIN_ROUND); c.strokeStyle(rgba(0, 0, 0, 0.55f)); c.lineWidth(7); c.save(); c.translate(1.5, 3); c.stroke(); c.restore(); c.strokeStyle("#6b4a1c"); c.lineWidth(5); c.stroke(); c.strokeStyle("#e3c078"); c.lineWidth(2.2); c.stroke(); }
static void sign(Canvas& c, const char* s, float x, float y, Align al) { c.font(700, 11.5, Family::Sans); float w = (float)c.measureText(s) + 10, l = al == Align::Center ? x - w / 2 : al == Align::Right ? x - w : x; c.beginPath(); c.roundRect(l, y - 8, w, 16, 3); c.fillStyle("#241510"); c.fill(); c.strokeStyle("#c99f4e"); c.lineWidth(1); c.stroke(); UI::text(c, s, l + w / 2, y + 0.5f, 11.5f, "#f0d695", Align::Center, 700); }
static void paintRoom(Canvas& c, const Table& t) {
  int hs = t.which; const House& H1 = HOUSES[hs]; static const char* const CLOTH[3][2] = {{"#7c2a2e", "#471519"}, {"#2c4a5c", "#152733"}, {"#6a2348", "#371026"}}; static const char* const CASE[3] = {"#24130d", "#101a22", "#1d0f1a"};
  picture(c, pic("wall", hs), 0, 0, W, H);
  c.save(); c.translate(OX, OY);
  for (int i = 6; i > 0; i--) { c.fillStyle(rgba(0, 0, 0, 0.10f)); c.beginPath(); c.roundRect(-10 - i * 2, -6 - i, TW + 20 + i * 4, TH + 20 + i * 2, 30); c.fill(); }
  c.fillStyle(CASE[hs]); c.beginPath(); c.roundRect(-10, -8, TW + 20, TH + 30, 26); c.fill(); c.strokeStyle("#a57c38"); c.lineWidth(2); c.stroke();
  c.save(); c.clipRect(6, 6, 488, TH + 4); picture(c, pic("table", hs), AXIS - 262.5f, 0, 525, TH + 4); c.fillStyle(rgba(4, 12, 20, hs == TRAIN ? 0.30f : 0.20f)); c.fillRect(0, 0, TW, TH + 10);
  // a soft light over the lobby, dark outer lanes, the shaft of the lift
  c.fillStyle(radial(AXIS, 480, 20, AXIS, 480, 260).stop(0, rgba(255, 205, 120, 0.15f)).stop(1, rgba(255, 205, 120, 0))); c.fillRect(0, 200, TW, 510);
  c.fillStyle(rgba(0, 0, 0, 0.42f)); c.fillRect(462, 128, 32, 600);
  c.restore();
  c.fillStyle(CASE[hs]); corner(c, 126, 126, 120, U::PI, 5, 5); c.fill(); corner(c, 374, 126, 120, U::PI * 1.5f, 495, 5); c.fill();
  if (hs == HOTEL) for (int side = 0; side < 2; side++) {     // both halls
    auto& I = t.blocks[side]; auto path = [&](float dy) { c.beginPath(); for (int i = 0; i < 6; i++) { V2 q = I[i]; if (i) c.lineTo(q.x, q.y + dy); else c.moveTo(q.x, q.y + dy); } c.closePath(); };
    path(8); c.fillStyle(rgba(0, 0, 0, 0.45f)); c.fill(); path(0); c.fillStyle(linear(0, 150, 0, 300).stop(0, "#5a2026").stop(1, "#2a0f14")); c.fill(); rail(c);
    V2 q{side ? 2 * AXIS - 84 : 84, 198}; UI::label(c, side ? "2" : "1", q.x, q.y, 30, "#c99f4e", Align::Center); UI::text(c, T(side ? "2nd floor" : "1st floor", "Stock"), q.x, q.y + 24, 12, "#c99f4e", Align::Center, 600, 58);
  }
  if (hs == TRAIN) {                                            // the engine
    auto& I = t.blocks[0]; auto path = [&](float dy) { c.beginPath(); for (size_t i = 0; i < I.size(); i++) if (i) c.lineTo(I[i].x, I[i].y + dy); else c.moveTo(I[i].x, I[i].y + dy); c.closePath(); };
    path(9); c.fillStyle(rgba(0, 0, 0, 0.5f)); c.fill(); path(0); c.fillStyle(linear(130, 0, 336, 0).stop(0, "#16222b").stop(0.5, "#4a6270").stop(1, "#16222b")); c.fill();
    c.strokeStyle(rgba(227, 192, 120, 0.55f)); c.lineWidth(1.6); for (int i = -3; i <= 3; i++) { c.beginPath(); c.moveTo(AXIS + i * 9, 268); c.lineTo(AXIS + i * 5, 361); c.stroke(); } path(0); rail(c);
    c.fillStyle(radial(AXIS, 378, 2, AXIS, 378, 60).stop(0, rgba(255, 226, 150, 0.5f)).stop(1, rgba(255, 226, 150, 0))); c.beginPath(); c.arc(AXIS, 378, 60, 0, U::TAU); c.fill();
  }
  if (hs == THEATRE) {                                          // the arch above the revolving stage
    const V2 q[] = {{162, 296}, {162, 258}, {AXIS, 212}, {304, 258}, {304, 296}}; c.beginPath(); for (int i = 0; i < 5; i++) if (i) c.lineTo(q[i].x, q[i].y); else c.moveTo(q[i].x, q[i].y); c.closePath(); c.fillStyle(rgba(6, 3, 10, 0.75f)); c.fill();
    c.beginPath(); c.arc(t.stage.c.x + 2, t.stage.c.y + 7, t.stage.r + 3, 0, U::TAU); c.fillStyle(rgba(0, 0, 0, 0.45f)); c.fill();
  }
  // rails
  c.beginPath(); c.moveTo(6, 706); c.lineTo(6, 126); c.arc(126, 126, 120, U::PI, U::PI * 1.5f); c.lineTo(374, 6); c.arc(374, 126, 120, U::PI * 1.5f, U::PI * 2); c.lineTo(494, 706); rail(c);
  c.beginPath(); c.moveTo(461, 132); c.lineTo(461, 706); rail(c);
  c.beginPath(); for (auto& q : t.rails) for (size_t i = 0; i < q.size(); i++) if (i) c.lineTo(q[i].x, q[i].y); else c.moveTo(q[i].x, q[i].y); rail(c);
  // the slingshots: two luggage trolleys
  for (int side = 0; side < 2; side++) { auto P = [&](float x, float y) { return V2{side ? 2 * AXIS - x : x, y}; }; V2 a = P(74, 460), b = P(74, 522), d = P(132, 555);
    c.beginPath(); c.moveTo(a.x, a.y); c.lineTo(b.x, b.y); c.lineTo(d.x, d.y); c.closePath(); c.fillStyle(linear(0, 460, 0, 555).stop(0, CLOTH[hs][0]).stop(1, CLOTH[hs][1])); c.fill(); rail(c);
    for (V2 q : {a, b, d}) { c.beginPath(); c.arc(q.x, q.y, 5, 0, U::TAU); c.fillStyle("#e9d9b0"); c.fill(); c.strokeStyle("#5b3d18"); c.lineWidth(1.2); c.stroke(); } }
  // pockets, the desk, signs
  for (size_t k = 0; k < t.holes.size(); k++) { V2 h = t.holes[k].c; float r = k == 2 ? 10.5f : 12; if (k == 2 && hs == HOTEL) h.y += 3; c.beginPath(); c.arc(h.x, h.y, r, 0, U::TAU); c.fillStyle(radial(h.x, h.y - 3, 0, h.x, h.y, r).stop(0, "#000000").stop(1, "#1a1210")); c.fill(); c.strokeStyle(k == 2 && hs == TRAIN ? "#fff0c2" : BRASS); c.lineWidth(2); c.stroke(); }
  float sy = hs == THEATRE ? 362 : 330; sign(c, tr(H1.sign[0]), 10, sy, Align::Left); sign(c, tr(H1.sign[1]), 456, sy, Align::Right); sign(c, tr(H1.sign[2]), 38, 418, Align::Left); sign(c, tr(H1.sign[3]), 428, 418, Align::Right);
  V2 d = t.holes[DESK].c; sign(c, tr(H1.sign[4]), d.x, d.y + (hs == HOTEL ? 35 : 30), Align::Center); if (hs == THEATRE) { V2 k = t.holes[CRANK].c; sign(c, T("CRANK", "KURBEL"), k.x, k.y + 30, Align::Center); }
  c.restore();
}
void drawRoom(Canvas& ctx, int house) {
  static BLImage im; static double k = 0; static bool en = false; static int was = -1;
  if (k != ctx.scale() || en != english || was != house) { k = ctx.scale(); en = english; was = house; im.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32); static Canvas c; c.begin(im, k); c.smoothing(true); paintRoom(c, Table(house)); c.end(); }
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.blit_image(BLPointI(0, 0), im); ctx.c.restore();
}
/* ---------- what moves ---------- */
void drawStage(Canvas& c, const Stage& s) {
  if (!s.on) return;
  auto at = [&](int i, float k) { float a = s.angle + (i - 0.5f) * U::TAU / 6 + U::PI / 2; return s.c + V2{std::cos(a), std::sin(a)} * (s.r * k); };
  auto hexa = [&](float k) { c.beginPath(); for (int i = 0; i < 6; i++) { V2 q = at(i, k); if (i) c.lineTo(q.x, q.y); else c.moveTo(q.x, q.y); } c.closePath(); };
  hexa(1); c.fillStyle(radial(s.c.x, s.c.y, 4, s.c.x, s.c.y, s.r).stop(0, "#8a5a34").stop(1, "#4b2a1c")); c.fill(); rail(c);
  c.strokeStyle(rgba(20, 8, 6, 0.5f)); c.lineWidth(1.2); c.beginPath(); for (int i = 0; i < 6; i++) { V2 a = at(i, 0.25f), b = at(i, 0.98f); c.moveTo(a.x, a.y); c.lineTo(b.x, b.y); } c.stroke();
  hexa(0.25f); c.fillStyle("#2a1420"); c.fill(); c.strokeStyle("#e3c078"); c.lineWidth(1.6); c.stroke(); starShape(c, s.c.x, s.c.y, 9); c.fillStyle("#e3c078"); c.fill();
  for (int i = 0; i < 6; i++) { V2 q = at(i, 1); c.beginPath(); c.arc(q.x, q.y, 4, 0, U::TAU); c.fillStyle("#e9d9b0"); c.fill(); c.strokeStyle("#5b3d18"); c.lineWidth(1.2); c.stroke(); }
}
static void drawBuffer(Canvas& c, V2 p, float r, float f) {   // the train: a buffer, painted red, with a plate of steel
  float g = r + 5 * f; c.fillStyle("#0d151b"); c.beginPath(); c.arc(p.x, p.y, g + 1.5f, 0, U::TAU); c.fill(); c.fillStyle(r < 15 ? "#b98a34" : "#a3312f"); c.beginPath(); c.arc(p.x, p.y, g, 0, U::TAU); c.fill();
  c.fillStyle(radial(p.x - r * 0.3f, p.y - r * 0.35f, 0, p.x, p.y, g * 0.76f).stop(0, "#f2f6f8").stop(0.4, "#a9b8c1").stop(1, "#4c5c66")); c.beginPath(); c.arc(p.x, p.y, g * 0.76f, 0, U::TAU); c.fill();
  c.strokeStyle(rgba(30, 40, 48, 0.55f)); c.lineWidth(1.3); c.beginPath(); c.arc(p.x, p.y, g * 0.46f, 0, U::TAU); c.stroke(); c.fillStyle("#2b3942"); c.beginPath(); c.arc(p.x, p.y, g * 0.13f, 0, U::TAU); c.fill();
  c.fillStyle("#e6bd62"); for (int i = 0; i < 6; i++) { float a = i * U::TAU / 6 + 0.3f; c.beginPath(); c.arc(p.x + std::cos(a) * g * 0.88f, p.y + std::sin(a) * g * 0.88f, 1.5, 0, U::TAU); c.fill(); }
}
static void drawDrum(Canvas& c, V2 p, float r, float f) {     // the theatre: a kettledrum from above
  float g = r + 5 * f; c.fillStyle("#4a2412"); c.beginPath(); c.arc(p.x, p.y, g + 1.5f, 0, U::TAU); c.fill(); c.fillStyle(radial(p.x - r * 0.4f, p.y - r * 0.4f, 0, p.x, p.y, g).stop(0, "#e59a5e").stop(1, "#8b4a22")); c.beginPath(); c.arc(p.x, p.y, g, 0, U::TAU); c.fill();
  c.fillStyle(radial(p.x - r * 0.25f, p.y - r * 0.3f, 0, p.x, p.y, g * 0.8f).stop(0, "#fffaf0").stop(1, "#d8cbb2")); c.beginPath(); c.arc(p.x, p.y, g * 0.8f, 0, U::TAU); c.fill(); c.strokeStyle(rgba(120, 90, 60, 0.5f)); c.lineWidth(1.2); c.beginPath(); c.arc(p.x, p.y, g * (0.3f + 0.4f * f), 0, U::TAU); c.stroke();
  c.fillStyle("#f0d695"); for (int i = 0; i < 8; i++) { float a = i * U::TAU / 8; c.beginPath(); c.arc(p.x + std::cos(a) * g * 0.91f, p.y + std::sin(a) * g * 0.91f, 1.7, 0, U::TAU); c.fill(); }
}
void drawBumper(Canvas& c, int hs, V2 p, float r, float f) {
  float g = r + 5 * f; c.fillStyle(rgba(0, 0, 0, 0.4f)); c.beginPath(); c.arc(p.x + 2, p.y + 5, g + 1, 0, U::TAU); c.fill();
  if (f > 0) { c.fillStyle(radial(p.x, p.y, r * 0.5f, p.x, p.y, r * 2.6f).stop(0, rgba(255, 220, 130, 0.6f * f)).stop(1, rgba(255, 220, 130, 0))); c.beginPath(); c.arc(p.x, p.y, r * 2.6f, 0, U::TAU); c.fill(); }
  if (hs == TRAIN) return drawBuffer(c, p, r, f);
  if (hs == THEATRE) return drawDrum(c, p, r, f);
  c.fillStyle("#5a3a14"); c.beginPath(); c.arc(p.x, p.y, g + 1.5f, 0, U::TAU); c.fill();
  c.fillStyle(radial(p.x - r * 0.35f, p.y - r * 0.4f, 0, p.x, p.y, g).stop(0, "#fff3c8").stop(0.35, "#e6bd62").stop(0.8, "#a87527").stop(1, "#6b4515")); c.beginPath(); c.arc(p.x, p.y, g, 0, U::TAU); c.fill();
  c.strokeStyle(rgba(90, 55, 15, 0.6f)); c.lineWidth(1.4); c.beginPath(); c.arc(p.x, p.y, g * 0.62f, 0, U::TAU); c.stroke(); c.fillStyle("#7d5320"); c.beginPath(); c.arc(p.x, p.y, 5, 0, U::TAU); c.fill(); c.fillStyle("#f3d68a"); c.beginPath(); c.arc(p.x - 1, p.y - 1.4f, 3, 0, U::TAU); c.fill();
}
void drawFlipper(Canvas& c, const Flipper& f) {
  V2 q = f.tip(); float a = std::atan2(q.y - f.p.y, q.x - f.p.x);
  auto shape = [&](float g) { float r0 = Table::FR0 + g, r1 = Table::FR1 + g, L = Table::FLEN; c.beginPath(); c.arc(0, 0, r0, U::PI / 2, U::PI * 1.5f); c.lineTo(L, -r1); c.arc(L, 0, r1, -U::PI / 2, U::PI / 2); c.closePath(); };
  c.save(); c.translate(f.p.x + 2, f.p.y + 6); c.rotate(a); shape(0); c.fillStyle(rgba(0, 0, 0, 0.45f)); c.fill(); c.restore();
  c.save(); c.translate(f.p.x, f.p.y); c.rotate(a); shape(0); c.fillStyle("#f0dca8"); c.fill(); shape(-3); c.fillStyle(linear(0, -9, 0, 9).stop(0, f.side > 0 ? "#b5383d" : "#8c2429").stop(1, f.side > 0 ? "#8c2429" : "#b5383d")); c.fill();
  c.fillStyle("#d9b15c"); c.beginPath(); c.arc(0, 0, 5.2, 0, U::TAU); c.fill(); c.fillStyle("#4a2c10"); c.beginPath(); c.arc(0, 0, 2.2, 0, U::TAU); c.fill(); c.restore();
}
void drawGhost(Canvas& c, int hs, V2 p, V2 v, float t, float al) {
  float r = BALL; c.save(); c.globalAlpha(al);
  c.fillStyle(radial(p.x, p.y, r * 0.6f, p.x, p.y, r * 3.4f).stop(0, rgba(170, 236, 250, 0.55f)).stop(1, rgba(150, 225, 245, 0))); c.beginPath(); c.arc(p.x, p.y, r * 3.4f, 0, U::TAU); c.fill();
  c.fillStyle(radial(p.x - 2.5f, p.y - 3, 0, p.x, p.y, r).stop(0, "#ffffff").stop(0.6, "#d5f4fa").stop(1, "#86c9da")); c.beginPath(); c.arc(p.x, p.y, r, 0, U::TAU); c.fill();
  float lx = U::clamp(v.x / 500, -1, 1) * 2.4f, ly = U::clamp(v.y / 700, -1, 1) * 1.6f; c.fillStyle("#17404c"); bool blink = std::fmod(t, 3.1f) < 0.12f;
  for (int s = -1; s <= 1; s += 2) { c.beginPath(); c.ellipse(p.x + s * 2.9f + lx, p.y + 1 + ly, 1.35, blink ? 0.4 : 1.9, 0, 0, U::TAU); c.fill(); }
  // the hat he will not take off
  c.translate(p.x + 0.5f, p.y - r + 1.4f); c.rotate(U::clamp(v.x / 1500, -0.5f, 0.5f));
  if (hs == TRAIN) { c.fillStyle("#1c3556"); c.beginPath(); c.moveTo(-7.4f, -3.6f); c.lineTo(-5.4f, -6.2f); c.lineTo(5.4f, -6.2f); c.lineTo(7.4f, -3.6f); c.lineTo(5.4f, -1.4f); c.lineTo(-5.4f, -1.4f); c.closePath(); c.fill(); c.fillStyle("#e6bd62"); c.fillRect(-5.4f, -1.9f, 10.8f, 1.7f); c.fillStyle("#0a121c"); c.beginPath(); c.ellipse(0, 0.6f, 6.2f, 1.5f, 0, 0, U::TAU); c.fill(); c.restore(); return; }
  if (hs == THEATRE) { c.fillStyle("#2c2230"); c.beginPath(); c.arc(0, -1.6f, 5.6f, U::PI, U::TAU); c.closePath(); c.fill(); c.fillRect(-5.6f, -1.8f, 11.2f, 2); c.fillStyle("#8c2429"); c.fillRect(-5.6f, -1.8f, 11.2f, 1.4f); c.fillStyle("#1b141e"); c.beginPath(); c.ellipse(0, 0.3f, 8.4f, 1.6f, 0, 0, U::TAU); c.fill(); c.restore(); return; }
  c.fillStyle("#8c2429"); c.beginPath(); c.roundRect(-5.6, -5, 11.2, 6.4, 1.6); c.fill(); c.fillStyle("#e6bd62"); c.fillRect(-5.8, -0.6, 11.6, 1.9); c.restore();
}
}  // namespace LP
