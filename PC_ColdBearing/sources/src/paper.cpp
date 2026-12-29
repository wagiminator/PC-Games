// COLD BEARING: the desk with the chart. It is painted once for a battle and a screen size and then only copied.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "game.h"

namespace CB {
namespace Paper {
using namespace Sea;
// depth, smoothed (quadratic B-spline), so that the contour lines have no corners
static float soft(const Chart& c, float x, float y) {
  float gx = U::clamp(x / MW * Chart::GX - 0.5f, 1, Chart::GX - 2.01f), gy = U::clamp(y / MH * Chart::GY - 0.5f, 1, Chart::GY - 2.01f);
  int xi = (int)(gx + 0.5f), yi = (int)(gy + 0.5f); float fx = gx - xi, fy = gy - yi;
  float wx[3] = {0.5f * (0.5f - fx) * (0.5f - fx), 0.75f - fx * fx, 0.5f * (0.5f + fx) * (0.5f + fx)}, wy[3] = {0.5f * (0.5f - fy) * (0.5f - fy), 0.75f - fy * fy, 0.5f * (0.5f + fy) * (0.5f + fy)};
  float v = 0;
  for (int j = 0; j < 3; j++) { const float* q = &c.d[(yi + j - 1) * Chart::GX + xi - 1]; v += wy[j] * (wx[0] * q[0] + wx[1] * q[1] + wx[2] * q[2]); }
  return v;
}
static BLImage desk; static uint32_t deskSeed = 0; static double deskScale = 0; static bool deskEnglish = false;
static float grain(int x, int y) { return (float)U::hash(x * 7919 + y * 104729, 3); }

static void paint(const Chart& ch, double k) {
  int w = (int)std::lround(W * k), h = (int)std::lround(H * k);
  desk.create(w, h, BL_FORMAT_PRGB32);
  BLImageData d; desk.make_mutable(&d);
  const float x0 = 10, y0 = 8, x1 = 922, y1 = 634, mapR = MX + MW * K, mapB = MY + MH * K;
  float px = 1 / (float)(k * K);                       // one device pixel in km
  std::vector<float> row(w + 2), up(w + 2);
  for (int j = 0; j < h; j++) {
    uint32_t* o = (uint32_t*)((uint8_t*)d.pixel_data + (size_t)j * d.stride);
    float y = (j + 0.5f) / (float)k;
    for (int i = 0; i < w; i++) {
      float x = (i + 0.5f) / (float)k, r, g, b;
      if (x > x0 && x < x1 && y > y0 && y < y1) {
        float q = grain((int)(x * 0.9f), (int)(y * 0.9f)) * 0.5f + grain((int)(x * 0.21f), (int)(y * 0.33f)) * 0.5f;   // fibres
        r = 214; g = 201; b = 166;
        bool map = x > MX && x < mapR && y > MY && y < mapB;
        if (map) {
          float mx = (x - MX) / K, my = (y - MY) / K, v = soft(ch, mx, my);
          float gx = (soft(ch, mx + px, my) - v), gy = (soft(ch, mx, my + px) - v), gr = std::max(0.02f, std::hypot(gx, gy));
          auto side = [&](float lv) { return U::clamp((v - lv) / gr + 0.5f, 0, 1); };    // 0 shallower, 1 deeper
          auto mix = [&](float R, float G, float B, float a) { r += (R - r) * a; g += (G - g) * a; b += (B - b) * a; };
          mix(171, 190, 178, (1 - side(LAYER + 4)));
          mix(128, 166, 168, (1 - side(22)));
          mix(193, 160, 102, (1 - side(2)));
          auto line = [&](float lv, float wd, float R, float G, float B, float a) { float t = std::fabs(v - lv) / gr / (float)k; mix(R, G, B, a * U::clamp(wd - t + 0.5f, 0, 1)); };
          line(110, 0.5f, 60, 84, 96, 0.28f); line(140, 0.5f, 60, 84, 96, 0.28f); line(170, 0.5f, 60, 84, 96, 0.28f);
          line(22, 0.5f, 40, 78, 92, 0.45f); line(LAYER + 4, 0.9f, 36, 76, 98, 0.7f); line(2, 1.1f, 44, 34, 20, 0.95f);
          if (v < 2 && v > -90) { float s = std::fmod((x + y) * 0.16f, 1.f); if (s < 0.14f) mix(120, 92, 48, 0.22f); }     // hatching on land
        }
        float lamp = 1.06f - 0.62f * (((x - 440) / 560) * ((x - 440) / 560) + ((y - 290) / 430) * ((y - 290) / 430));
        lamp = std::max(0.34f, lamp) * (0.95f + q * 0.06f);
        r *= lamp; g *= lamp * 0.985f; b *= lamp * 0.95f;
      } else {
        float q = 0.93f + 0.07f * grain((int)(x * 1.5f), (int)(y * 0.05f) + 77);
        float e = 0;                                    // the shadow of the sheet and the light of the lamp on the desk
        float dx = std::max({x0 - x, x - x1, 0.f}), dy = std::max({y0 - y, y - y1, 0.f}); e = std::exp(-std::hypot(dx, dy) / 7) * 0.55f;
        float l = x > 928 ? 1.0f : 0.8f;
        r = 20 * l * q * (1 - e); g = 27 * l * q * (1 - e); b = 29 * l * q * (1 - e);
      }
      o[i] = 0xFF000000u | (uint32_t)U::clamp(r, 0, 255) << 16 | (uint32_t)U::clamp(g, 0, 255) << 8 | (uint32_t)U::clamp(b, 0, 255);
    }
  }
  Canvas c; c.begin(desk, k);
  // grid, letters and numbers as in the old paper game
  c.strokeStyle(rgba(29, 42, 48, 0.22f)); c.lineWidth(0.8);
  for (int i = 1; i < (int)MW; i++) { c.beginPath(); c.moveTo(sx(i), MY); c.lineTo(sx(i), mapB); c.stroke(); }
  for (int i = 1; i < (int)MH; i++) { c.beginPath(); c.moveTo(MX, sy(i)); c.lineTo(mapR, sy(i)); c.stroke(); }
  c.strokeStyle(rgba(29, 42, 48, 0.85f)); c.lineWidth(1.4); c.strokeRect(MX, MY, MW * K, MH * K);
  c.lineWidth(0.8); c.strokeRect(MX - 4, MY - 4, MW * K + 8, MH * K + 8);
  c.font(700, 19, Family::Chart); c.textAlign(Align::Center); c.textBaseline(Baseline::Middle); c.fillStyle(rgba(29, 42, 48, 0.9f));
  for (int i = 0; i < (int)MW; i++) c.fillText(std::string(1, (char)('A' + i)), sx(i + 0.5f), MY - 14);
  for (int i = 0; i < (int)MH; i++) c.fillText(std::to_string(i + 1), MX - 17, sy(i + 0.5f));
  // soundings
  c.font(700, 12, Family::Chart); c.fillStyle(rgba(29, 42, 48, 0.42f));
  for (int j = 0; j < 8; j++) for (int i = 0; i < 12; i++) {
    float mx = i + 0.18f + 0.64f * (float)U::hash(i * 31 + j, (int)ch.seed), my = j + 0.18f + 0.64f * (float)U::hash(i * 57 + j * 3, (int)ch.seed + 5), v = soft(ch, mx, my);
    if (v > 12) c.fillText(std::to_string((int)v), sx(mx), sy(my));
  }
  // compass rose
  { float cx = mapR - 46, cy = mapB - 48; c.strokeStyle(rgba(29, 42, 48, 0.4f)); c.lineWidth(0.9); c.beginPath(); c.arc(cx, cy, 25, 0, U::TAU); c.stroke();
    for (int i = 0; i < 8; i++) { float a = i * U::PI / 4, q = i % 2 ? 15 : 31; for (int s = -1; s <= 1; s += 2) { c.beginPath(); c.moveTo(cx, cy); c.lineTo(cx + std::sin(a) * q, cy - std::cos(a) * q); c.lineTo(cx + std::sin(a + s * 0.4f) * 7, cy - std::cos(a + s * 0.4f) * 7); c.closePath(); c.fillStyle(rgba(29, 42, 48, s > 0 ? 0.42f : 0.14f)); c.fill(); } }
    c.font(700, 13, Family::Chart); c.fillStyle(rgba(29, 42, 48, 0.6f)); c.fillText("N", cx, cy - 39); }
  c.font(700, 12.5, Family::Chart); c.fillStyle(rgba(29, 42, 48, 0.75f)); c.textAlign(Align::Left);
  char t[160]; std::snprintf(t, sizeof t, T("CHART No. %u  ·  one square = 1 km  ·  depths in metres  ·  tinted water is too shallow to dive below the layer", "SEEKARTE Nr. %u  ·  ein Feld = 1 km  ·  Tiefen in Metern  ·  getöntes Wasser ist zu flach, um unter die Schicht zu tauchen"), 1000 + ch.seed % 9000);
  c.fillText(t, MX, mapB + 12);
  c.end();
}
void draw(Canvas& ctx, const Chart& ch) {
  double k = ctx.scale();
  if (ch.seed != deskSeed || k != deskScale || deskEnglish != english || desk.is_empty()) { paint(ch, k); deskSeed = ch.seed; deskScale = k; deskEnglish = english; }
  ctx.c.save(); ctx.c.reset_transform(); ctx.c.blit_image(BLPointI(0, 0), desk); ctx.c.restore();
}
void boat(Canvas& ctx, V p, float course, const char* col, float s, bool below) {
  ctx.save();
  ctx.translate(sx(p.x), sy(p.y)); ctx.rotate(course * U::PI / 180); ctx.scale(s, s);
  ctx.beginPath(); ctx.moveTo(0, -15); ctx.bezierCurveTo(4.6, -11, 4.8, 3, 2.2, 12); ctx.lineTo(0, 14); ctx.lineTo(-2.2, 12); ctx.bezierCurveTo(-4.8, 3, -4.6, -11, 0, -15); ctx.closePath();
  if (below) { ctx.strokeStyle(col); ctx.lineWidth(1.8); ctx.stroke(); } else { ctx.fillStyle(col); ctx.fill(); }
  ctx.fillStyle(below ? col : CREAM); ctx.beginPath(); ctx.ellipse(0, -2, 1.5, 3.4, 0, 0, U::TAU); ctx.fill();
  ctx.strokeStyle(col); ctx.lineWidth(1.6); ctx.beginPath(); ctx.moveTo(-5.5, 12); ctx.lineTo(5.5, 12); ctx.stroke();
  ctx.restore();
}
void dashes(Canvas& ctx, float x0, float y0, float x1, float y1, float on, float off) {
  float l = std::hypot(x1 - x0, y1 - y0); if (l < 0.5f) return;
  float dx = (x1 - x0) / l, dy = (y1 - y0) / l;
  ctx.beginPath();
  for (float a = 0; a < l; a += on + off) { float b = std::min(l, a + on); ctx.moveTo(x0 + dx * a, y0 + dy * a); ctx.lineTo(x0 + dx * b, y0 + dy * b); }
  ctx.stroke();
}
void dashCircle(Canvas& ctx, float x, float y, float r, float on, float off) {
  if (r < 2) return;
  float n = std::max(6.f, std::floor(U::TAU * r / (on + off))), st = U::TAU / n;
  ctx.beginPath();
  for (int i = 0; i < (int)n; i++) { ctx.moveTo(x + std::cos(i * st) * r, y + std::sin(i * st) * r); ctx.arc(x, y, r, i * st, i * st + st * on / (on + off)); }
  ctx.stroke();
}
void track(Canvas& ctx, const std::vector<Mark>& t, float until, BLRgba32 col, float width) {
  ctx.strokeStyle(col); ctx.lineWidth(width); ctx.lineJoin(BL_STROKE_JOIN_ROUND);
  bool pen = false; ctx.beginPath();                      // solid above the layer, dashed below
  for (size_t i = 0; i < t.size() && t[i].t <= until; i++) {
    float x = sx(t[i].p.x), y = sy(t[i].p.y); bool gap = t[i].band && i % 8 >= 5;
    if (gap) pen = false; else if (!pen) { ctx.moveTo(x, y); pen = true; } else ctx.lineTo(x, y);
  }
  ctx.stroke();
}
}  // namespace Paper
}  // namespace CB
