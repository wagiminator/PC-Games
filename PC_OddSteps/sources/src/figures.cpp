// ODD STEPS: the painted figures. They are cut-out puppets: every part is a picture that is bent and turned while the game runs,
// so that cloak, scarf and petals also move while everybody stands still.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "game.h"

namespace OS {
// the light of every desert falls on everything that is painted
static const float LIGHT[8][3] = {{0.60f, 0.60f, 0.92f}, {1.14f, 0.98f, 0.86f}, {1.04f, 0.62f, 0.54f}, {1.22f, 1.10f, 0.92f}, {1.02f, 0.80f, 0.60f}, {0.82f, 0.72f, 0.92f}, {0.46f, 0.64f, 0.70f}, {1.14f, 0.94f, 0.84f}};
static BLImage read(const std::string& name) {
  BLImage a, m; std::string f = dataDir + "/img/" + name, col = f; if (f.size() > 2 && f.compare(f.size() - 2, 2, "_f") == 0) col.resize(f.size() - 2);   // _f: the near part of a figure, with its colours
  if (a.read_from_data(loadBytes(f + ".png")) == BL_SUCCESS) { a.convert(BL_FORMAT_PRGB32); return a; }
  if (a.read_from_data(loadBytes(col + ".jpg")) != BL_SUCCESS || m.read_from_data(loadBytes(f + "_a.png")) != BL_SUCCESS || a.width() != m.width() || a.height() != m.height()) return BLImage();   // colours and shape in two files
  a.convert(BL_FORMAT_PRGB32); m.convert(BL_FORMAT_PRGB32); BLImageData d, e; a.make_mutable(&d); m.get_data(&e);
  for (int y = 0; y < d.size.h; y++) { uint32_t* p = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride); const uint32_t* q = (const uint32_t*)((const uint8_t*)e.pixel_data + y * e.stride); for (int x = 0; x < d.size.w; x++) { uint32_t v = p[x], k = q[x] & 255, r = (v >> 16 & 255) * k / 255, g = (v >> 8 & 255) * k / 255, b = (v & 255) * k / 255; p[x] = k << 24 | r << 16 | g << 8 | b; } }
  return a;
}
BLImage sprite(const std::string& name, int mood, int w, float shade, float tint) {   // scaled and coloured once, w: its width in pixels of the screen
  static std::map<std::string, BLImage> all; char k[64]; std::snprintf(k, sizeof k, "@%d@%d@%d@%d", mood, w, (int)(shade * 100), (int)(tint * 100)); std::string key = name + k; auto it = all.find(key); if (it != all.end()) return it->second;
  if (all.size() > 30) all.clear();
  BLImage src = read(name); BLImage& out = all[key]; if (src.is_empty()) { std::fprintf(stderr, "missing picture %s\n", name.c_str()); return BLImage(); }
  while (src.width() > w * 2) { BLImage n; n.create(src.width() / 2, src.height() / 2, BL_FORMAT_PRGB32); BLContext g(n); g.set_comp_op(BL_COMP_OP_SRC_COPY); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, n.width(), n.height()), src); g.end(); src = n; }
  int h = std::max(1, (int)std::lround(src.height() * (double)w / src.width())); out.create(w, h, BL_FORMAT_PRGB32); { BLContext g(out); g.clear_all(); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, w, h), src); g.end(); }
  BLImageData d; out.make_mutable(&d); const Mood& m = MOODS[mood]; BLRgba32 lo = css(m.sand1), mi = css(m.sand0), hi = css(m.light); bool sand = tint < 0;   // sand: a grey picture that takes the colours of this desert
  for (int y = 0; y < h; y++) { uint32_t* p = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride); for (int x = 0; x < w; x++) { uint32_t v = p[x], a = v >> 24, q = 0; if (!a) continue; for (int c = 0; c < 3; c++) { int s = 16 - 8 * c; float u = (float)(v >> s & 255), z; if (sand) { float l = u / a; auto ch = [&](BLRgba32 r) { return (float)(r.value >> s & 255); }; z = (l < 0.72f ? U::lerp(ch(lo), ch(mi), U::clamp((l - 0.42f) / 0.30f, 0, 1)) : U::lerp(ch(mi), ch(hi), U::clamp((l - 0.72f) / 0.25f, 0, 1) * 0.6f)) * a / 255; } else z = u * (1 + (LIGHT[mood][c] - 1) * tint) * shade; q |= std::min(a, (uint32_t)std::max(0.f, z)) << s; } p[x] = a << 24 | q; } }
  return out;
}
// bends a picture: off(u, v, dx, dy) says how far the point u, v (0 to 1) moves, in pixels of the picture; m: empty edge around it for that
template <class F> static BLImage bend(const BLImage& src, int m, F off) {
  BLImageData s, d; src.get_data(&s); int sw = s.size.w, sh = s.size.h, w = sw + 2 * m, h = sh + 2 * m; BLImage out; out.create(w, h, BL_FORMAT_PRGB32); out.make_mutable(&d);
  const int C = 12; int gw = w / C + 2, gh = h / C + 2; static std::vector<float> gx, gy; gx.resize(gw * gh); gy.resize(gw * gh);
  for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) { float x = (float)(i * C - m), y = (float)(j * C - m), dx = 0, dy = 0; off(x / sw, y / sh, dx, dy); gx[j * gw + i] = x - dx; gy[j * gw + i] = y - dy; }
  auto at = [&](int x, int y) -> uint32_t { return x < 0 || y < 0 || x >= sw || y >= sh ? 0 : ((const uint32_t*)((const uint8_t*)s.pixel_data + y * s.stride))[x]; };
  for (int y = 0; y < h; y++) {
    uint32_t* p = (uint32_t*)((uint8_t*)d.pixel_data + y * d.stride); int j = y / C; float fy = (y - j * C) / (float)C;
    for (int i = 0; i * C < w; i++) {
      const float *a = &gx[j * gw + i], *b = &gy[j * gw + i]; float x0 = a[0] + (a[gw] - a[0]) * fy, x1 = a[1] + (a[gw + 1] - a[1]) * fy, y0 = b[0] + (b[gw] - b[0]) * fy, y1 = b[1] + (b[gw + 1] - b[1]) * fy; int n = std::min(C, w - i * C); int X = (int)std::lround(x0 * 256), Y = (int)std::lround(y0 * 256), DX = (int)std::lround((x1 - x0) * 256 / C), DY = (int)std::lround((y1 - y0) * 256 / C);
      for (int q = 0; q < n; q++, X += DX, Y += DY) { int ix = X >> 8, iy = Y >> 8; if (ix < -1 || iy < -1 || ix >= sw || iy >= sh) { p[i * C + q] = 0; continue; } uint32_t A = at(ix, iy), B = at(ix + 1, iy), D = at(ix, iy + 1), E = at(ix + 1, iy + 1); if (!(A | B | D | E)) { p[i * C + q] = 0; continue; } uint32_t u = X & 255, v = Y & 255, w0 = (256 - u) * (256 - v) >> 8, w1 = u * (256 - v) >> 8, w2 = (256 - u) * v >> 8, w3 = 256 - w0 - w1 - w2;
        uint32_t rb = ((A & 0xFF00FF) * w0 + (B & 0xFF00FF) * w1 + (D & 0xFF00FF) * w2 + (E & 0xFF00FF) * w3) >> 8 & 0xFF00FF, ag = ((A >> 8 & 0xFF00FF) * w0 + (B >> 8 & 0xFF00FF) * w1 + (D >> 8 & 0xFF00FF) * w2 + (E >> 8 & 0xFF00FF) * w3) & 0xFF00FF00; p[i * C + q] = rb | ag; }
    }
  }
  return out;
}
// draws a picture whose pixels are pixels of the screen at a place in the game, under the current transformation
static void put(Canvas& c, const BLImage& im, float x, float y) { double k = 1 / c.scale(); c.c.save(); c.c.translate(x, y); c.c.scale(k, k); c.c.blit_image(BLPoint(0, 0), im); c.c.restore(); }
static void putPart(Canvas& c, const BLImage& im, float x, float y, int top, int h) { double k = 1 / c.scale(); h = std::min(h, im.height() - top); if (h <= 0) return; c.c.save(); c.c.translate(x, y); c.c.scale(k, k); c.c.blit_image(BLPoint(0, top), im, BLRectI(0, top, im.width(), h)); c.c.restore(); }

/* ---------- the thumper: 96 high; the hammer is drawn up slowly between the poles and drops. beat: 1 when it has just hit the sand, 0 before the next blow ---------- */
void drawThumper(Canvas& c, int mood, float x, float y, float z, float beat, float t) {
  const Mood& m = MOODS[mood]; const float K = 96 * z / 580; const double S = c.scale(); auto px = [&](float w) { return std::max(8, (int)std::lround(w * K * S)); }; const BLImage back = sprite("th_back", mood, px(330), 0.86f), front = sprite("th_front", mood, px(330)), ham = sprite("th_hammer", mood, px(118)); if (back.is_empty() || front.is_empty() || ham.is_empty()) return;
  const float u = 1 - U::clamp(beat, 0, 1), up = u < 0.8f ? u / 0.8f * (2 - u / 0.8f) : 1 - (u - 0.8f) * (u - 0.8f) * 25, jolt = u < 0.16f ? (1 - u / 0.16f) * std::sin(u * 90) : 0; c.save(); c.translate(x, y);
  c.fillStyle(fade(m.shade, 0.42f)); c.beginPath(); c.ellipse((m.sunX > x ? -7 : 7) * z, 0, 34 * z, 6.5f * z, 0, 0, U::TAU); c.fill(); if (u < 0.55f) { const float q = u / 0.55f; c.strokeStyle(fade(m.light, 0.55f * (1 - q))); c.lineWidth(2.2f * z); c.beginPath(); c.ellipse(0, -2 * z, (12 + 34 * q) * z, (3 + 7.5f * q) * z, 0, 0, U::TAU); c.stroke(); }
  c.rotate(jolt * 0.012f); const float L = -165 * K, T = -580 * K, hx = -63 * K, hy = -12 * K - 346 * K - up * 150 * K + jolt * 1.2f * z; put(c, back, L, T);
  c.strokeStyle(m.dark); c.lineWidth(1.6f * z); c.beginPath(); c.moveTo(-3 * K, -400 * K); c.lineTo(-4 * K, hy + 14 * K); if (hy > -400 * K) c.stroke(); put(c, ham, hx, hy);
  const float w = (float)front.width(); const int e = (int)(w * 0.06f) + 2; put(c, bend(front, e, [&](float a, float b, float& dx, float& dy) { if (b > 0.42f || a < 0.60f) return; const float q = (a - 0.60f) / 0.25f, k = b < 0.315f ? 1.f : 0.25f; dy = k * q * w * 0.030f * std::sin(t * 4.2f - a * 11) + jolt * k * w * 0.02f; dx = k * q * w * 0.012f * std::sin(t * 2.9f - a * 7); }), L - (float)(e / S), T - (float)(e / S));   // the cloth flutters, the bell swings
  c.restore();
}

/* ---------- the walker: 156 high, he stands on 0, 0 ---------- */
void drawWalker(Canvas& c, int mood, float x, float y, float z, const Pose& o, float t) {
  const Mood& m = MOODS[mood]; const float K = 0.40f * z; double S = c.scale(); auto px = [&](float w) { return std::max(8, (int)std::lround(w * K * S)); };
  const BLImage body = sprite("w_body", mood, px(196)), leg = sprite("w_leg", mood, px(54)), leg2 = sprite("w_leg", mood, px(54), 0.62f), scarf = sprite("w_scarf", mood, px(220)), scarf2 = sprite("w_scarf", mood, px(176), 0.76f), back = sprite("w_back", mood, px(92)); if (body.is_empty() || leg.is_empty() || scarf.is_empty() || back.is_empty()) return;
  c.save(); c.translate(x, y); if (o.shadow) { c.fillStyle(fade(m.shade, 0.45f * (1 - o.sink))); c.beginPath(); c.ellipse((m.sunX > x ? -22 : 22) * z, 3, 46 * z, 7 * z, 0, 0, U::TAU); c.fill(); }
  if (o.sink > 0.01f) { c.clipRect(-300, -400, 600, 403); c.translate(0, o.sink * 116 * z); }
  float e = o.phase * o.phase * (3 - 2 * o.phase), lift = std::sin(o.phase * U::PI), stand = U::lerp(FOOT, -FOOT, e) * z, swing = -stand;   // one foot stays where it is on the sand, the other one passes it
  const float L1 = 100 * K, L2 = 91 * K; float hy = -std::sqrt(std::max(1.f, (L1 + L2) * (L1 + L2) * 0.972f - stand * stand)) - 1.0f * std::sin(t * 1.8f) * z, lean = 0.02f + 0.05f * lift + 0.07f * o.fear + 0.10f * o.wind;
  auto limb = [&](const BLImage& im, float fx, float up) {      // hip, knee and foot
    float ax = fx - 2 * K, ay = -3 * K - up, dx = ax, dy = ay - hy, d = std::min(L1 + L2 - 0.1f, std::sqrt(dx * dx + dy * dy)), base = std::atan2(dy, dx), k1 = std::acos(U::clamp((L1 * L1 + d * d - L2 * L2) / (2 * L1 * d), -1, 1)), a1 = base - k1, kx = L1 * std::cos(a1), ky = hy + L1 * std::sin(a1), a2 = std::atan2(ay - ky, ax - kx); int cut = (int)(im.height() * 0.50), kn = (int)(im.height() * 0.565);
    c.save(); c.translate(kx, ky); c.rotate(a2 - U::PI / 2 + 0.25f * up / (14 * z)); putPart(c, im, -15 * K, -114 * K, cut, im.height()); c.restore();
    c.save(); c.translate(0, hy); c.rotate(a1 - U::PI / 2 + 0.03f); putPart(c, im, -18 * K, -14 * K, 0, kn); c.restore(); };
  bool frontStands = o.foot != 0; float up = 13 * lift * z;
  limb(leg2, frontStands ? swing : stand, frontStands ? up : 0); limb(leg, frontStands ? stand : swing, frontStands ? 0 : up);
  c.translate(0, hy + 2 * z); c.rotate(lean); const float X0 = -138 * K, Y0 = -206 * K;                                                   // the neck stands above the hip
  float wind = 1 + 1.6f * o.wind, sp = 1 + 0.9f * o.wind;
  for (int n = 1; n >= 0; n--) {                                 // two ends of the scarf in the wind
    const BLImage& im = n ? scarf2 : scarf; float w = (float)im.width(), h = (float)im.height(); int mg = (int)(h * 0.9f);
    BLImage b = bend(im, mg, [&](float u, float v, float& dx, float& dy) { (void)v; float q = 1 - u; dy = h * 0.42f * wind * q * std::sin(t * 5.0f * sp - q * 4.6f + n * 1.9f) + (n ? h * 0.55f * q : -h * 0.10f * q) + 0.6f * h * lift * q * q; dx = w * 0.03f * q * std::sin(t * 3.1f + n); });
    put(c, b, X0 + 104 * K - (float)((w * 0.985f + mg) / S), Y0 + (n ? 98 : 90) * K - (float)((h * 0.52f + mg) / S)); }
  float w = (float)body.width(); int mg = (int)(w * 0.12f);
  BLImage b = bend(body, mg, [&](float u, float v, float& dx, float& dy) { float q = std::max(0.f, v - 0.36f), s = q * q * 1.6f; dx = w * (0.055f * wind * s * std::sin(t * 3.0f * sp + u * 3.2f - v * 4.0f) - 0.10f * s * lift - 0.16f * o.wind * s * (1.2f - u)); dy = w * 0.018f * wind * s * std::sin(t * 2.3f * sp + u * 7); if (v < 0.36f) dx += w * 0.010f * std::sin(t * 1.3f) * (0.36f - v) * 3; });
  bool look = o.fear > 0.45f && std::fmod(t, 4.6f) < 1.5f;
  if (look) { putPart(c, b, X0 - (float)(mg / S), Y0 - (float)(mg / S), mg + (int)(88 * K * S), b.height()); put(c, back, X0 + (136 - 46) * K, Y0 + (92 - 92) * K); }
  else { put(c, b, X0 - (float)(mg / S), Y0 - (float)(mg / S)); float ex = X0 + 154 * K, ey = Y0 + 45 * K; bool blink = std::fmod(t, 3.7f) < 0.12f; if (blink || o.fear > 0.3f) for (float d : {0.f, 16.5f}) { c.fillStyle(blink ? rgba(16, 9, 20, 1) : rgba(255, 246, 226, 1)); c.beginPath(); c.ellipse(ex + d * K, ey, (blink ? 4.4f : 3.4f + 1.8f * o.fear) * K, (blink ? 7.2f : 5.6f + 2.4f * o.fear) * K, 0, 0, U::TAU); c.fill(); if (blink) { c.fillStyle(rgba(255, 246, 226, 0.7f)); c.fillRect(ex + (d - 3) * K, ey, 6 * K, 1.4f * K); } } }
  c.restore();
}

/* ---------- the goat: hop 0 to 1 is its jump, crouch: it is about to ---------- */
void drawGoat(Canvas& c, int mood, float x, float y, float z, float hop, float crouch, float t, bool shadow) {
  const Mood& m = MOODS[mood]; double S = c.scale(); const float WD = 100 * z; const BLImage im = sprite("goat", mood, std::max(8, (int)std::lround(WD * S))); if (im.is_empty()) return; float w = (float)im.width(), h = (float)im.height(), a = std::sin(U::clamp(hop, 0, 1) * U::PI), H1 = (float)(h / S); int mg = (int)(w * 0.12f);
  c.save(); c.translate(x, y); if (shadow) { c.fillStyle(fade(m.shade, 0.42f * (1 - 0.4f * a))); c.beginPath(); c.ellipse(0, 1, 44 * z, 6.5f * z, 0, 0, U::TAU); c.fill(); }
  c.translate(0, -30 * z * a); c.rotate(-0.20f * std::sin(U::clamp(hop, 0, 1) * U::TAU)); float sq = 1 - 0.09f * crouch; c.scale(1 + 0.05f * crouch, sq);
  BLImage b = bend(im, mg, [&](float u, float v, float& dx, float& dy) { float leg = std::max(0.f, v - 0.60f) / 0.4f, head = std::max(0.f, u - 0.52f) * std::max(0.f, 0.52f - v) * 6, tail = std::max(0.f, 0.14f - u) * std::max(0.f, 0.55f - v) * 30; dx = w * ((u > 0.5f ? 0.15f : -0.13f) * a * leg * leg + 0.02f * head * std::sin(t * 1.7f)); dy = h * (0.030f * head * std::sin(t * 2.3f) + 0.05f * crouch * head - 0.05f * a * leg) + h * 0.03f * tail * std::sin(t * 9); });
  put(c, b, -WD / 2 - (float)(mg / S), -H1 - (float)(mg / S) + 2 * z); c.restore();
}

/* ---------- the listener ---------- */
// on its way below the sand. show 0: only a wave of sand, 1: back and bud of the head come out
void drawMound(Canvas& c, int mood, float x, float y, float z, float show, float t) {
  double S = c.scale(); float Z = std::max(1.12f, z); const float WD = 450 * Z; int w = std::max(16, (int)std::lround(WD * S)); const BLImage im = sprite("swim", mood, w), sand = sprite("swim_sand", mood, w, 1, -1); if (im.is_empty() || sand.is_empty()) return; float h = (float)im.height(), H1 = (float)(h / S), k = (float)w; int mg = (int)(h * 0.10f);
  c.save(); c.translate(x, y); c.scale(z / Z, z / Z); c.translate(-WD * 0.80f, -H1 * 0.80f);   // one size for all distances: it is made only once
  // skin and sand become one picture before it bends: at the foot both move alike, so that no arch leaves the sand or looks out below it
  BLImage both; both.create(im.width(), im.height(), BL_FORMAT_PRGB32);
  { BLContext g(both); g.clear_all(); if (show > 0.02f) { g.save(); g.clip_to_rect(BLRectI(0, 0, im.width(), (int)(h * 0.605f))); g.blit_image(BLPointI(0, (int)std::lround((1 - show) * h * 0.62f)), im); g.restore(); } g.blit_image(BLPointI(0, 0), sand); g.end(); }
  BLImage b = bend(both, mg, [&](float u, float v, float& dx, float& dy) {
    float s = U::clamp((v - 0.36f) / 0.18f, 0, 1); s = s * s * (3 - 2 * s);
    dy = h * U::lerp(0.075f * std::sin(t * 4.4f - u * 9), 0.030f * std::sin(t * 5.1f - u * 12), s);
    dx = k * U::lerp(0.006f * std::sin(t * 4.4f - u * 9 + 1.3f) + (u > 0.76f ? 0.05f * (u - 0.76f) * std::sin(t * 7 + v * 9) : 0), 0.008f * std::sin(t * 6 - u * 17), s); });
  put(c, b, -(float)(mg / S), -(float)(mg / S)); c.restore();
  for (int i = 0; i < 16; i++) { const Mood& m = MOODS[mood]; float q = std::fmod(t * 1.7f + (float)U::hash(i, 3), 1.f), dx = -20 + 90 * (float)U::hash(i, 4); c.fillStyle(fade(m.light, 0.75f * (1 - q))); c.beginPath(); c.arc(x + (dx - q * 50) * z, y - (20 + std::sin(q * U::PI) * 46 * (float)U::hash(i, 5) - q * 20) * z, 2.6f * (1 - q * 0.5f), 0, U::TAU); c.fill(); }
}
// It has no eyes. Its head is one enormous ear: a funnel of petals on a ringed neck. rise 0 to 1 out of the sand, bite 0 open to 1 closed.
// inside draws somebody who stands in its throat: he comes before the far petals and behind the near ones.
void drawListener(Canvas& c, int mood, float x, float y, float z, float rise, float bite, float t, const std::function<void(float)>& inside) {
  const Mood& m = MOODS[mood]; double S = c.scale(); const float WD = 452 * z, TH = 0.334f; int w = std::max(16, (int)std::lround(WD * S)); std::string name = bite < 0.12f ? "l_open" : bite < 0.75f ? "l_half" : "l_shut"; const BLImage im = sprite(name, mood, w); if (im.is_empty()) return; float H1 = (float)(im.height() / S), throat = U::lerp(H1 * 0.36f, -392 * z, rise);
  c.fillStyle(fade(m.shade, 0.55f)); c.beginPath(); c.ellipse(x, y, 200 * z, 46 * z, 0, 0, U::TAU); c.fill();
  float sq = 1 + 0.05f * std::sin(U::clamp(bite, 0, 1) * U::PI); BLPoint o = c.c.user_transform().map_point(x - WD / 2, y + throat - H1 * TH * sq); int ox = (int)std::floor(o.x), oy = (int)std::floor(o.y), step = std::max(2, (int)(3 * S));
  auto draw = [&](const BLImage& p, int rows) { c.save(); c.clipRect(x - WD, y - 900, WD * 2, 908); c.c.save(); c.c.reset_transform(); for (int r = 0; r < rows; r += step) { float q = r / (float)p.height(), sway = (float)S * (10 * std::sin(q * 4.2f + t * 2.6f) * (1 - 0.5f * q) + (q < 0.6f && bite < 0.1f ? 1.6f * std::sin(t * 9 + q * 26) : 0)); c.c.blit_image(BLPoint(ox + sway, oy + r), p, BLRectI(0, r, p.width(), std::min(step, p.height() - r))); } c.c.restore(); c.restore(); };
  draw(im, im.height()); if (inside && bite < 0.75f) { inside(throat); const BLImage f = sprite(name + "_f", mood, w); if (!f.is_empty()) draw(f, f.height()); }
  // the sand that runs down around it
  for (int i = 0; i < 46; i++) { float q = std::fmod(t * 0.9f + (float)U::hash(i, 21), 1.f), a = (float)U::hash(i, 22) * U::PI, d = 110 + 150 * (float)U::hash(i, 23); c.fillStyle(fade(i % 3 ? m.sand0 : m.light, 0.85f * (1 - q))); c.beginPath(); c.arc(x + std::cos(a) * d * (0.6f + q * 0.8f) * z, y + (8 - std::sin(q * U::PI) * 150 * (float)U::hash(i, 24) * rise) * z, (3 + 6 * (float)U::hash(i, 25) * (1 - q)) * z, 0, U::TAU); c.fill(); }
  c.save(); c.translate(x, y); c.scale(z, z); c.fillStyle(linear(0, -16, 0, 52).stop(0, m.light).stop(0.25, m.sand0).stop(1, fade(m.sand0, 0))); c.beginPath(); c.moveTo(-260, 30); c.quadraticCurveTo(-160, -26 * rise, -104, 4); c.quadraticCurveTo(-40, -10 * rise, 0, 6); c.quadraticCurveTo(46, -12 * rise, 104, 4); c.quadraticCurveTo(160, -26 * rise, 260, 30); c.quadraticCurveTo(0, 78, -260, 30); c.closePath(); c.fill(); c.restore();
}

/* ---------- rocks ---------- */
void drawRock(Canvas& c, int mood, float x, float y, float z, int seed) {      // 640 wide at size 1, x: its middle, y: its foot
  const Mood& m = MOODS[mood]; double k = c.scale(); float hw = 320 * z; if (x < -hw - 60 || x > W + hw + 60) return; const BLImage im = sprite(seed & 1 ? "rock1" : "rock0", mood, (int)std::lround(640 * z * k), 1, 1); if (im.is_empty()) return; float hh = (float)(im.height() / k);
  c.fillStyle(radial(x, y, 10, x, y, hw * 1.15f).stop(0, fade(m.shade, 0.55f)).stop(1, fade(m.shade, 0))); c.save(); c.translate(0, y * 0.88f); c.scale(1, 0.12f); c.beginPath(); c.arc(x, y, hw * 1.15f, 0, U::TAU); c.fill(); c.restore();
  BLPoint p = c.c.user_transform().map_point(x - hw, y - hh + 4); c.c.save(); c.c.reset_transform(); c.c.blit_image(BLPointI((int)std::lround(p.x), (int)std::lround(p.y)), im); c.c.restore();
  // sand has blown against its foot
  c.fillStyle(linear(0, y - 16, 0, y + 16).stop(0, mix(m.sand0, m.light, 0.18f)).stop(1, m.sand0)); c.beginPath(); c.moveTo(x - hw * 1.12f, y + 10); c.quadraticCurveTo(x - hw * 0.8f, y - 15 * z, x - hw * 0.42f, y + 2); c.quadraticCurveTo(x - hw * 0.05f, y + 12, x + hw * 0.3f, y - 3); c.quadraticCurveTo(x + hw * 0.75f, y - 19 * z, x + hw * 1.12f, y + 10); c.quadraticCurveTo(x, y + 19, x - hw * 1.12f, y + 10); c.closePath(); c.fill();
}
}  // namespace OS
