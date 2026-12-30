// MAGIC SMOKE: pictures and the board. Bench, board, traces and parts are painted once per board and then only copied.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "game.h"

namespace MS {
/* ---------- pictures ---------- */
static BLImage* load(const std::string& name) {
  static std::map<std::string, BLImage> all;
  auto it = all.find(name);
  if (it == all.end()) {
    it = all.emplace(name, BLImage()).first;
    if (it->second.read_from_data(loadBytes(dataDir + "/img/" + name + ".jpg")) != BL_SUCCESS) std::fprintf(stderr, "missing picture %s\n", name.c_str());
    else it->second.convert(BL_FORMAT_PRGB32);
  }
  return it->second.is_empty() ? nullptr : &it->second;
}
void picture(Canvas& ctx, const std::string& name, float x, float y, float w, float h, float alpha) {
  // scaled once for the screen, then copied; only the last few sizes are kept
  struct S { std::string name; int w, h; BLImage im; }; static std::vector<S> kept;
  double k = ctx.scale(); int dw = (int)std::lround(w * k), dh = (int)std::lround(h * k);
  S* s = nullptr; for (auto& q : kept) if (q.name == name && q.w == dw && q.h == dh) s = &q;
  if (!s) {
    BLImage* src = load(name); if (!src) return;
    if (kept.size() > 7) kept.erase(kept.begin());
    kept.push_back({name, dw, dh, BLImage()}); s = &kept.back(); s->im.create(dw, dh, BL_FORMAT_PRGB32);
    double iw = src->width(), ih = src->height(), q = std::max(dw / iw, dh / ih), cw = dw / q, ch = dh / q;
    BLImage half; const BLImage* from = src; double sx = (iw - cw) / 2, sy = (ih - ch) / 2;
    while (q < 0.5) {                                          // large reductions in steps of two, otherwise fine lines flicker
      BLImage n; n.create(from->width() / 2, from->height() / 2, BL_FORMAT_PRGB32); BLContext g(n); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, n.width(), n.height()), *from); g.end();
      half = n; from = &half; q *= 2; sx /= 2; sy /= 2; cw /= 2; ch /= 2;
    }
    BLContext g(s->im); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.translate(-sx * q, -sy * q); g.scale(q, q); g.blit_image(BLPoint(0, 0), *from); g.end();
  }
  BLPoint p = ctx.c.user_transform().map_point(x, y);
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.set_global_alpha(alpha * ctx.globalAlpha());
  ctx.c.blit_image(BLPointI((int)std::lround(p.x), (int)std::lround(p.y)), s->im); ctx.c.restore();
}
void starShape(Canvas& ctx, float x, float y, float r) {
  ctx.beginPath(); for (int i = 0; i < 10; i++) { float a = i * U::PI / 5 - U::PI / 2, q = i % 2 ? r * 0.46f : r; if (i) ctx.lineTo(x + std::cos(a) * q, y + std::sin(a) * q); else ctx.moveTo(x + std::cos(a) * q, y + std::sin(a) * q); } ctx.closePath();
}

/* ---------- the board ---------- */
struct Mask { const char *base, *trace, *edge; };
static const Mask MASKS[] = {{"#1f7148", "#3fa070", "#12482d"}, {"#8c2f2c", "#c2605a", "#5a1a18"}, {"#1c5a92", "#4c93cc", "#103a60"}, {"#4d3480", "#8468ba", "#2f1f52"}, {"#25292e", "#59626b", "#111417"}};
static const float AX = 336, AY = 84, AW = 928, AH = 618;     // the free part of the bench

void View::place(const Board& board, int c, const std::string& t) {
  b = &board; colour = c; title = t; version++;
  px = std::min(132.f, (AW - 60) / b->cols); py = std::min(128.f, (AH - 76) / b->rows);
  if (b->cols <= 5) { px = std::min(158.f, px * 1.2f); py = std::min(142.f, (AH - 76) / b->rows); }
  rad = std::min(px, py) * 0.265f;
  bw = px * b->cols + 44; bh = py * b->rows + 60; bx = AX + (AW - bw) / 2; by = AY + (AH - bh) / 2;
}
float View::x(int i) const { const Part& p = b->parts[i]; return bx + 22 + (p.gx + 0.5f) * px + p.ox * px * 0.07f; }
float View::y(int i) const { const Part& p = b->parts[i]; return by + 22 + (p.gy + 0.5f) * py + p.oy * py * 0.07f; }
static void dirOf(const Board& b, int a, int c, float& dx, float& dy) { dx = (float)(b.parts[c].gx - b.parts[a].gx); dy = (float)(b.parts[c].gy - b.parts[a].gy); }
static void padOf(const View& v, int a, int c, float& x, float& y) {
  float dx, dy; dirOf(*v.b, a, c, dx, dy); float l = std::hypot(dx, dy), k = v.b->parts[a].kind == CHIP ? (dx && dy ? 1.16f : 1.24f) * v.r() : 1.28f * v.r() / l;
  x = v.x(a) + dx * k; y = v.y(a) + dy * k;
}
void View::trace(Canvas& ctx, int a, int c) const {
  if (a > c) std::swap(a, c);
  float x0, y0, x1, y1; padOf(*this, a, c, x0, y0); padOf(*this, c, a, x1, y1);
  float dx = x1 - x0, dy = y1 - y0, ax = std::fabs(dx), ay = std::fabs(dy), sx = dx < 0 ? -1.f : 1.f, sy = dy < 0 ? -1.f : 1.f;
  ctx.moveTo(x0, y0);
  if (ax >= ay) { float s = (ax - ay) / 2; ctx.lineTo(x0 + sx * s, y0); ctx.lineTo(x0 + sx * (s + ay), y1); } else { float s = (ay - ax) / 2; ctx.lineTo(x0, y0 + sy * s); ctx.lineTo(x1, y0 + sy * (s + ax)); }
  ctx.lineTo(x1, y1);
}
int View::at(float mx, float my) const {
  int best = -1; float bd = rad * 1.45f; for (int i = 0; b && i < (int)b->parts.size(); i++) { float d = std::hypot(mx - x(i), my - y(i)); if (d < bd) { bd = d; best = i; } } return best;
}
static void shadow(Canvas& c, std::function<void()> shape) { c.save(); c.translate(3, 4.5f); shape(); c.fillStyle(rgba(0, 0, 0, 0.32f)); c.fill(); c.restore(); shape(); }
static void legs(Canvas& c, const View& v, int i, float inner) {
  for (int k : v.b->parts[i].links) {
    float x, y; padOf(v, i, k, x, y); float cx = v.x(i), cy = v.y(i), l = std::hypot(x - cx, y - cy), q = inner / l;
    c.strokeStyle(rgba(0, 0, 0, 0.3f)); c.lineWidth(5); c.beginPath(); c.moveTo(cx + (x - cx) * q + 1.5f, cy + (y - cy) * q + 2.5f); c.lineTo(x + 1.5f, y + 2.5f); c.stroke();
    c.strokeStyle("#aeb4b5"); c.lineWidth(4.4); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(cx + (x - cx) * q, cy + (y - cy) * q); c.lineTo(x, y); c.stroke();
    c.strokeStyle("#e9eded"); c.lineWidth(1.5); c.beginPath(); c.moveTo(cx + (x - cx) * q - 0.8f, cy + (y - cy) * q - 0.8f); c.lineTo(x - 0.8f, y - 0.8f); c.stroke(); c.lineCap(BL_STROKE_CAP_BUTT);
  }
}
static void body(Canvas& c, const View& v, int i) {
  const Part& p = v.b->parts[i]; float x = v.x(i), y = v.y(i), r = v.r();
  auto cyl = [&](float len, float wid, const char* top, const char* bot) {       // an axial part lies between its two legs
    float dx, dy; dirOf(*v.b, i, p.links[0], dx, dy); c.save(); c.translate(x, y); c.rotate(std::atan2(dy, dx));
    shadow(c, [&] { c.beginPath(); c.roundRect(-len, -wid, len * 2, wid * 2, wid * 0.75f); });
    c.fillStyle(linear(0, -wid, 0, wid).stop(0, top).stop(0.35, top).stop(1, bot)); c.fill(); };
  switch (p.kind) {
    case RESISTOR: {
      legs(c, v, i, r * 0.7f); cyl(r * 0.92f, r * 0.42f, "#e8cfa0", "#a98650");
      static const char* COL[] = {"#6b3a1a", "#b03024", "#d9791f", "#d8b52a", "#3c7a3a", "#2f5b9c", "#6d3f8f", "#1c1c1c", "#c9a24a"};
      for (int k = 0; k < 4; k++) { c.fillStyle(COL[k == 3 ? 8 : (p.no * 7 + k * 3 + (int)v.b->seed) % 8]); c.fillRect(-r * 0.62f + k * r * 0.33f + (k == 3 ? r * 0.12f : 0), -r * 0.42f, r * 0.15f, r * 0.84f); }
      c.fillStyle(rgba(255, 255, 255, 0.28f)); c.beginPath(); c.roundRect(-r * 0.8f, -r * 0.32f, r * 1.6f, r * 0.13f, 2); c.fill(); c.restore(); break;
    }
    case DIODE: {
      legs(c, v, i, r * 0.7f); cyl(r * 0.86f, r * 0.40f, "#4a4c50", "#17181a");
      { float s = p.to == p.links[0] ? 1.f : -1.f; c.fillStyle("#e6e8e8"); c.fillRect(s > 0 ? r * 0.48f : -r * 0.66f, -r * 0.40f, r * 0.18f, r * 0.80f); }
      c.fillStyle(rgba(255, 255, 255, 0.18f)); c.beginPath(); c.roundRect(-r * 0.74f, -r * 0.30f, r * 1.48f, r * 0.12f, 2); c.fill(); c.restore();
      { float qx, qy; padOf(v, i, p.to, qx, qy); float ux = qx - x, uy = qy - y, l = std::hypot(ux, uy); ux /= l; uy /= l; float bx = x - uy * r * 0.72f, by = y + ux * r * 0.72f;   // the arrow in the print beside it
        if (uy > 0.5f || (std::fabs(uy) <= 0.5f && ux * 1.f < 0)) { bx = x + uy * r * 0.72f; by = y - ux * r * 0.72f; }
        c.strokeStyle("#f4f1e4"); c.lineWidth(2.2); c.beginPath(); c.moveTo(bx - ux * r * 0.55f, by - uy * r * 0.55f); c.lineTo(bx + ux * r * 0.5f, by + uy * r * 0.5f); c.stroke();
        c.fillStyle("#f4f1e4"); c.beginPath(); c.moveTo(bx + ux * r * 0.82f, by + uy * r * 0.82f); c.lineTo(bx + ux * r * 0.38f - uy * r * 0.22f, by + uy * r * 0.38f + ux * r * 0.22f); c.lineTo(bx + ux * r * 0.38f + uy * r * 0.22f, by + uy * r * 0.38f - ux * r * 0.22f); c.closePath(); c.fill(); }
      break;
    }
    case CAPACITOR: {
      legs(c, v, i, r * 0.5f); static const char* CAN[][2] = {{"#3d6ea8", "#1d3c63"}, {"#2c2f36", "#111318"}, {"#3a8a86", "#1b4c4a"}}; int q = p.no % 3;
      shadow(c, [&] { c.beginPath(); c.arc(x, y, r * 0.74f, 0, U::TAU); }); c.fillStyle(CAN[q][1]); c.fill();
      c.fillStyle(CAN[q][0]); c.beginPath(); c.arc(x - 0.8f, y - 1, r * 0.71f, 0, U::TAU); c.fill(); c.fillStyle(rgba(240, 240, 235, 0.85f)); c.beginPath(); c.arc(x, y, r * 0.73f, -0.75f, 0.75f); c.closePath(); c.fill();
      c.fillStyle(radial(x - r * 0.2f, y - r * 0.25f, 0, x, y, r * 0.52f).stop(0, "#f2f4f4").stop(1, "#9aa3a6")); c.beginPath(); c.arc(x, y, r * 0.52f, 0, U::TAU); c.fill();
      c.strokeStyle(rgba(60, 70, 74, 0.55f)); c.lineWidth(1.6); c.beginPath(); c.moveTo(x - r * 0.36f, y); c.lineTo(x + r * 0.36f, y); c.moveTo(x, y - r * 0.36f); c.lineTo(x, y + r * 0.36f); c.stroke(); break;
    }
    case LED: {
      legs(c, v, i, r * 0.5f); shadow(c, [&] { c.beginPath(); c.arc(x, y, r * 0.70f, 0, U::TAU); }); c.fillStyle("#8d9488"); c.fill();
      c.fillStyle(radial(x - r * 0.2f, y - r * 0.22f, 0, x, y, r * 0.62f).stop(0, "#f6f5ec").stop(0.6, "#c6c9bb").stop(1, "#9aa092")); c.beginPath(); c.arc(x, y, r * 0.60f, 0, U::TAU); c.fill(); break;
    }
    case TRANSISTOR: {
      legs(c, v, i, r * 0.5f);
      shadow(c, [&] { c.beginPath(); c.arc(x, y, r * 0.74f, U::PI * 0.18f, U::PI * 0.82f, true); c.closePath(); }); c.fillStyle(linear(x, y - r * 0.7f, x, y + r * 0.5f).stop(0, "#4b4e52").stop(1, "#1b1c1f")); c.fill();
      c.strokeStyle(rgba(255, 255, 255, 0.16f)); c.lineWidth(1.5); c.beginPath(); c.arc(x, y, r * 0.62f, U::PI * 1.1f, U::PI * 1.8f); c.stroke(); break;
    }
    case CHIP: {
      legs(c, v, i, r * 0.8f); float q = r * 0.95f; shadow(c, [&] { c.beginPath(); c.roundRect(x - q, y - q, q * 2, q * 2, 4); }); c.fillStyle(linear(x - q, y - q, x + q, y + q).stop(0, "#43474c").stop(1, "#17191b")); c.fill();
      c.strokeStyle(rgba(255, 255, 255, 0.12f)); c.lineWidth(1.4); c.beginPath(); c.roundRect(x - q + 3, y - q + 3, q * 2 - 6, q * 2 - 6, 3); c.stroke();
      c.fillStyle("#0e0f10"); c.beginPath(); c.arc(x - q * 0.62f, y - q * 0.62f, q * 0.13f, 0, U::TAU); c.fill(); break;
    }
    case TESTPOINT: {
      legs(c, v, i, r * 0.4f); shadow(c, [&] { c.beginPath(); c.roundRect(x - r * 0.72f, y - r * 0.44f, r * 1.44f, r * 0.88f, r * 0.42f); }); c.fillStyle(linear(x, y - r * 0.4f, x, y + r * 0.4f).stop(0, "#f0f3f3").stop(1, "#8f999c")); c.fill();
      c.strokeStyle(rgba(70, 80, 84, 0.7f)); c.lineWidth(1.3); c.beginPath(); c.roundRect(x - r * 0.58f, y - r * 0.32f, r * 1.16f, r * 0.64f, r * 0.3f); c.stroke(); break;
    }
  }
}
void View::draw(Canvas& ctx) {
  static BLImage pic; static uint32_t have = 0; static const Board* hb = nullptr; static double hk = 0;
  double k = ctx.scale();
  if (have != version || hb != b || hk != k) {
    have = version; hb = b; hk = k; pic.create((int)std::lround(W * k), (int)std::lround(H * k), BL_FORMAT_PRGB32);
    Canvas c; c.begin(pic, k); picture(c, "bench", 0, 0, W, H);
    const Mask& m = MASKS[colour % 5];
    for (int i = 5; i > 0; i--) { c.fillStyle(rgba(0, 0, 0, 0.09f)); c.beginPath(); c.roundRect(bx + i * 2, by + i * 3, bw, bh, 16); c.fill(); }
    c.fillStyle(m.edge); c.beginPath(); c.roundRect(bx, by, bw, bh + 3, 15); c.fill();
    c.fillStyle(m.base); c.beginPath(); c.roundRect(bx, by, bw, bh, 15); c.fill();
    c.fillStyle(linear(bx, by, bx + bw, by + bh).stop(0, rgba(255, 244, 210, 0.17f)).stop(0.5, rgba(255, 244, 210, 0.02f)).stop(1, rgba(0, 0, 0, 0.16f))); c.fill();
    c.strokeStyle(rgba(255, 255, 255, 0.20f)); c.lineWidth(1.2); c.beginPath(); c.roundRect(bx + 1, by + 1, bw - 2, bh - 2, 14); c.stroke();
    // screw holes
    for (int q = 0; q < 4; q++) { float hx = bx + (q % 2 ? bw - 17 : 17), hy = by + (q / 2 ? bh - 17 : 17); c.fillStyle("#d9b45a"); c.beginPath(); c.arc(hx, hy, 9, 0, U::TAU); c.fill(); c.fillStyle("#123c33"); c.beginPath(); c.arc(hx, hy, 5, 0, U::TAU); c.fill(); }
    // traces: a dark rim, the copper under the mask, a light upper edge
    int n = (int)b->parts.size(); c.lineJoin(BL_STROKE_JOIN_ROUND);
    for (int pass = 0; pass < 2; pass++) { c.beginPath(); for (int i = 0; i < n; i++) for (int j : b->parts[i].links) if (j > i) trace(c, i, j); c.strokeStyle(pass ? m.trace : m.edge); c.lineWidth(pass ? 7.5 : 11); c.stroke(); }
    // print
    c.strokeStyle(rgba(244, 241, 228, 0.5f)); c.lineWidth(1.4);
    for (int i = 0; i < n; i++) if (b->parts[i].kind != CHIP) { c.beginPath(); c.arc(x(i), y(i), rad * 0.98f, 0, U::TAU); c.stroke(); }
    for (int i = 0; i < n; i++) for (int j : b->parts[i].links) { float qx, qy; padOf(*this, i, j, qx, qy); c.fillStyle("#e0b957"); c.beginPath(); c.arc(qx, qy, 7.5f, 0, U::TAU); c.fill(); c.fillStyle("#cfd6d6"); c.beginPath(); c.arc(qx, qy, 5, 0, U::TAU); c.fill(); }
    for (int i = 0; i < n; i++) body(c, *this, i);
    c.font(600, std::max(11.f, rad * 0.40f), Family::Sans); c.fillStyle("#f4f1e4"); c.textBaseline(Baseline::Middle); c.textAlign(Align::Center);
    for (int i = 0; i < n; i++) {                              // names where no trace runs
      static const float P[8][2] = {{0.92f, -0.92f}, {-0.92f, -0.92f}, {0.92f, 0.92f}, {-0.92f, 0.92f}, {0, -1.36f}, {0, 1.36f}, {1.5f, 0}, {-1.5f, 0}}; static const int D[8][2] = {{1, -1}, {-1, -1}, {1, 1}, {-1, 1}, {0, -1}, {0, 1}, {1, 0}, {-1, 0}};
      for (int q = 0; q < 8; q++) { bool used = false; for (int j : b->parts[i].links) { float dx, dy; dirOf(*b, i, j, dx, dy); used |= dx == D[q][0] && dy == D[q][1]; } if (used) continue; float e = b->parts[i].kind == CHIP && q < 4 ? 1.35f : 1; c.fillText(b->name(i), x(i) + P[q][0] * rad * e * 1.12f, y(i) + P[q][1] * rad * e * 1.06f); break; }
    }
    c.font(600, 13, Family::Sans); c.textAlign(Align::Left); c.fillStyle(rgba(244, 241, 228, 0.85f)); c.fillText(title, bx + 34, by + bh - 16);
    c.textAlign(Align::Right); c.fillText(T("CONTAINS MAGIC SMOKE – DO NOT RELEASE", "ENTHÄLT MAGISCHEN RAUCH – NICHT ENTWEICHEN LASSEN"), bx + bw - 34, by + bh - 16);
    c.end();
  }
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.blit_image(BLPointI(0, 0), pic); ctx.c.restore();
}
}  // namespace MS
