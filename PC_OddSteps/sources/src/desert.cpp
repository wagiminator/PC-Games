// ODD STEPS: the desert. The skies are pictures, everything that moves is painted with curves.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include "game.h"

namespace OS {
const Mood MOODS[8] = {   // night, morning, evening, noon, sandstorm, canyon, starlight, sunrise
  {"#4a5590", "#4b4f86", "#3c3f72", "#5d5788", "#3f3d6c", "#1b1d42", "#8a7690", "#332f58", "#f3dcc8", "#1d1a3c", 1000},
  {"#ffdca8", "#dba57c", "#cb9068", "#e3a873", "#c98a5a", "#8d5644", "#efbd86", "#c0804f", "#fff3d6", "#9a5f40", 1000},
  {"#ff8a40", "#9c3f38", "#7e3032", "#b44f30", "#8a342c", "#3a1528", "#cf6a3c", "#64242e", "#ffd592", "#471a2a", 945},
  {"#fff2cf", "#e4c794", "#d6b482", "#e6c288", "#d0a66e", "#a47a52", "#f4d9a4", "#cd9d66", "#fffbec", "#ad7f52", 940},
  {"#b47a4c", "#8a5a48", "#74483f", "#a56a48", "#80503f", "#4a2c33", "#c88f5c", "#7c4a3c", "#ffdca4", "#54303a", 860},
  {"#c79a92", "#6a5a78", "#544a6c", "#7d6a80", "#5a4e70", "#2e2848", "#a88a94", "#4c4468", "#ffe6d2", "#2f2a4c", 690},
  {"#3c6a66", "#26474c", "#1e3a42", "#2f5456", "#1d3a42", "#0d2029", "#51787a", "#183039", "#d6f2dc", "#0c1d27", 470},
  {"#ffd9a0", "#c79482", "#b0807a", "#dca07c", "#b57f74", "#6e4c62", "#efbb8c", "#a8746c", "#fff4d2", "#7a5264", 800}};
float rowScale(float y) { return (0.16f + (y - GROUND) / (H - GROUND)) / (0.16f + (FEET - GROUND) / (H - GROUND)); }

/* one dune: a long bright slope to the wind, a sharp crest that winds down to the viewer, a dark face behind it */
static void dune(Canvas& c, float x, float base, float w, float h, BLRgba32 lit, BLRgba32 low, BLRgba32 dark, float bend) {
  float px = x + w * 0.16f, py = base - h, rx = x + w, lx = x - w;
  c.beginPath(); c.moveTo(lx, base); c.bezierCurveTo(lx + w * 0.45f, base - h * 0.10f, px - w * 0.42f, py + h * 0.12f, px, py); c.bezierCurveTo(px + w * 0.20f, py + h * 0.34f, rx - w * 0.30f, base - h * 0.14f, rx, base); c.closePath();
  c.fillStyle(linear(0, py, 0, base).stop(0, lit).stop(1, low)); c.fill();
  c.beginPath(); c.moveTo(px, py); c.bezierCurveTo(px + w * 0.20f, py + h * 0.34f, rx - w * 0.30f, base - h * 0.14f, rx, base); c.lineTo(px + w * (0.02f + bend), base); c.bezierCurveTo(px + w * (0.20f + bend), base - h * 0.30f, px - w * 0.16f, base - h * 0.52f, px, py); c.closePath();
  BLRgba32 d0(dark.r(), dark.g(), dark.b(), 235), d1(dark.r(), dark.g(), dark.b(), 70); c.fillStyle(linear(0, py, 0, base).stop(0, d0).stop(1, d1)); c.fill();
}
/* ---------- pictures ---------- */
static const BLImage* scaled(const std::string& name, int w, int h) {   // scaled once for the screen; the originals are not kept
  static std::map<std::string, BLImage> all; std::string key = name + "@" + std::to_string(w); auto it = all.find(key); if (it != all.end()) return it->second.is_empty() ? nullptr : &it->second;
  if (all.size() > (w > 2700 ? 2u : 5u)) all.clear();
  BLImage& out = all[key]; BLImage src; if (src.read_from_data(loadBytes(dataDir + "/img/" + name + ".jpg")) != BL_SUCCESS) { std::fprintf(stderr, "missing picture %s\n", name.c_str()); return nullptr; }
  src.convert(BL_FORMAT_PRGB32); out.create(w, h, BL_FORMAT_PRGB32);
  while (src.width() > w * 2) { BLImage n; n.create(src.width() / 2, src.height() / 2, BL_FORMAT_PRGB32); BLContext g(n); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, n.width(), n.height()), src); g.end(); src = n; }
  BLContext g(out); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, w, h), src); g.end(); return &out;
}
void picture(Canvas& c, const char* name) { double k = c.scale(); if (const BLImage* im = scaled(name, (int)std::lround(W * k), (int)std::lround(H * k))) { c.c.save(); c.c.reset_transform(); c.c.set_global_alpha(c.globalAlpha()); c.c.blit_image(BLPointI(0, 0), *im); c.c.restore(); } }
void thumb(Canvas& c, int mood, float x, float y, float w, float h) {
  static std::map<int, BLImage> all; double k = c.scale(); int pw = (int)std::lround(w * k), ph = (int)std::lround(h * k), key = pw * 8 + mood; auto it = all.find(key);
  if (it == all.end()) { if (all.size() > 24) all.clear(); BLImage src; BLImage& out = all[key]; if (src.read_from_data(loadBytes(dataDir + "/img/sky" + std::to_string(mood) + ".jpg")) != BL_SUCCESS) return; src.convert(BL_FORMAT_PRGB32); double cut = std::min((double)src.width(), src.height() * w / (double)h); while (cut > pw * 2) { BLImage n; n.create(src.width() / 2, src.height() / 2, BL_FORMAT_PRGB32); BLContext g(n); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, n.width(), n.height()), src); g.end(); src = n; cut /= 2; }
    double hh = cut * h / w; int x0 = (int)((src.width() - cut) * (mood == 5 ? 0.35 : mood == 6 ? 0.30 : 0.85)); out.create(pw, ph, BL_FORMAT_PRGB32); BLContext g(out); g.set_pattern_quality(BL_PATTERN_QUALITY_BILINEAR); g.blit_image(BLRect(0, 0, pw, ph), src, BLRectI(x0, src.height() - (int)hh, (int)cut, (int)hh)); g.end(); it = all.find(key); }
  if (it->second.is_empty()) return; BLPoint p = c.c.user_transform().map_point(x, y); c.c.save(); c.c.reset_transform(); c.c.blit_image(BLPointI((int)std::lround(p.x), (int)std::lround(p.y)), it->second); c.c.restore();
}
// soft bands of sand that the wind drives along the ground
static void drift(Canvas& c, const Mood& m, float cam, float t, float gust) {   // against him; gust 0 to 1
  for (int i = 0; i < 16 + (int)(gust * 14); i++) { float s = 0.5f + (float)U::hash(i, 61), y = GROUND + 34 + 250 * (float)U::hash(i, 62), z = rowScale(y), span = W + 700, x = std::fmod((float)U::hash(i, 63) * span - t * 150 * s * z - cam * PACE * z + 40000 * span, span) - 350, w = (120 + 190 * (float)U::hash(i, 64)) * z, a = (1 + 1.6f * gust) * (0.10f + 0.10f * std::sin(t * 0.7f + i * 2.1f));
    c.fillStyle(linear(x - w, 0, x + w, 0).stop(0, fade(m.light, 0)).stop(0.6, fade(m.light, std::max(0.f, a))).stop(1, fade(m.light, 0))); c.beginPath(); c.moveTo(x - w, y); c.quadraticCurveTo(x - w * 0.2f, y - 9 * z, x + w, y - 3 * z); c.quadraticCurveTo(x, y + 5 * z, x - w, y); c.closePath(); c.fill(); }
  // grains that catch the light
  for (int row = 0; row < 3; row++) { float y0 = GROUND + 60 + row * 90, z = rowScale(y0), off = cam * PACE * z; int i0 = (int)std::floor(off / 38), n = (int)(W / 38) + 2; for (int i = i0; i < i0 + n; i++) { float g = std::pow(std::max(0.f, std::sin(t * (0.8f + (float)U::hash(i, row + 70)) + 6.3f * (float)U::hash(i, row + 74))), 14.f); if (g < 0.05f) continue; float x = i * 38 + 30 * (float)U::hash(i, row + 78) - off, y = y0 + 74 * (float)U::hash(i, row + 82); c.fillStyle(fade(m.light, 0.85f * g)); c.beginPath(); c.arc(x, y, 0.8f + 0.9f * z * g, 0, U::TAU); c.fill(); } }
}
void drawDesert(Canvas& c, int mood, float cam, float t, float gust) {
  const Mood& m = MOODS[mood];
  double k = c.scale(); const float SW = 1340, SH = 446; char name[8]; std::snprintf(name, sizeof name, "sky%d", mood); float way = 30 - 30 * std::cos(cam * 0.028f);
  c.fillStyle(m.sky2); c.fillRect(-16, SH - 4, W + 32, 40); if (const BLImage* im = scaled(name, (int)std::lround(SW * k), (int)std::lround(SH * k))) { c.c.save(); c.c.reset_transform(); c.c.blit_image(BLPointI(-(int)std::lround(way * k), 0), *im); c.c.restore(); }
  // two rows of dunes in front of the painted ones, the nearer the faster
  struct Row { float speed, step, base, w, h; int seed; float near; };
  static const Row R[] = {{7.5f, 400, GROUND + 10, 350, 66, 23, 0.5f}, {15, 600, GROUND + 26, 470, 62, 37, 1}};
  for (auto& r : R) {
    float off = cam * r.speed; int i0 = (int)std::floor((off - r.w * 1.3f) / r.step), i1 = (int)std::ceil((off + W + r.w * 1.3f) / r.step);
    for (int i = i0; i <= i1; i++) { float a = (float)U::hash(i, r.seed), b = (float)U::hash(i, r.seed + 1), x = i * r.step + a * r.step * 0.6f - off, w = r.w * (0.7f + 0.6f * b), h = r.h * (0.45f + 0.75f * a);
      dune(c, x, r.base + 6 * b, w, h, r.near > 0.7f ? mix(m.mid0, m.light, 0.16f) : mix(m.far0, m.mid0, r.near), r.near > 0.7f ? css(m.mid1) : mix(m.far1, m.mid1, r.near), css(m.dark), b * 0.3f - 0.2f); }
  }
  // the sand on which he walks, with the ripples of the wind
  c.save();
  c.fillStyle(linear(0, GROUND + 14, 0, H).stop(0, m.mid1).stop(0.10, m.sand0).stop(1, m.sand1)); c.fillRect(-16, GROUND + 16, W + 32, H - GROUND + 20);
  c.fillStyle(linear(0, GROUND - 26, 0, GROUND + 76).stop(0, fade(m.mid1, 0)).stop(0.41, mix(m.mid1, m.sand0, 0.35f)).stop(1, fade(m.sand0, 0))); c.fillRect(-16, GROUND - 26, W + 32, 102);   // the feet of the dunes run out softly into the plain
  c.fillStyle(linear(0, GROUND - 16, 0, GROUND + 40).stop(0, fade(m.sky2, 0)).stop(0.5, fade(m.sky2, 0.35f)).stop(1, fade(m.sky2, 0))); c.fillRect(-16, GROUND - 16, W + 32, 56);
  float gx = m.sunX; c.fillStyle(radial(gx, GROUND + 30, 0, gx, GROUND + 30, 430).stop(0, fade(m.light, 0.26f)).stop(1, fade(m.light, 0))); c.fillRect(-16, GROUND + 16, W + 32, 280);
  for (int i = 1; i < 27; i++) {
    float q = i / 26.f, y = GROUND + 22 + std::pow(q, 1.55f) * 275, s = rowScale(y), off = cam * PACE * s, a = 0.10f + 0.20f * q, amp = 5.5f * s, len = 190 * s + 40;
    for (int side = 0; side < 2; side++) {
      c.beginPath(); bool pen = false; float o = side * (1 + 1.3f * s);
      for (float x = -44; x <= W + 24; x += 24) { float u = (x + off) / len; float gap = std::sin(u * 0.83f + i * 5.1f) + 0.55f * std::sin(u * 2.17f + i * 1.7f), yy = y + o + amp * (std::sin(u * 2.9f + i * 2.4f) + 0.5f * std::sin(u * 6.1f + i)); if (gap < -0.55f) { pen = false; continue; } if (pen) c.lineTo(x, yy); else c.moveTo(x, yy); pen = true; }
      c.strokeStyle(fade(side ? m.shade : m.light, side ? a : a * 0.85f)); c.lineWidth(0.8f + 1.3f * s); c.stroke();
    }
  }
  drift(c, m, cam, t, gust); c.restore();
}
// a dune quite near the viewer, out of focus: it passes by faster than he walks
void drawNear(Canvas& c, int mood, float cam) {
  const Mood& m = MOODS[mood]; const float step = 1500; float off = cam * PACE * 1.7f; int i0 = (int)std::floor((off - 700) / step), i1 = (int)std::ceil((off + W + 700) / step);
  for (int i = i0; i <= i1; i++) { float a = (float)U::hash(i, 91), x = i * step + a * 700 - off, w = 460 + 240 * a, h = 34 + 34 * (float)U::hash(i, 92);
    for (int b = 4; b >= 0; b--) { float hh = h + b * 3.5f; c.beginPath(); c.moveTo(x - w - b * 14, H + 6); c.bezierCurveTo(x - w * 0.5f, H - hh * 0.3f, x - w * 0.25f, H - hh, x + w * 0.1f, H - hh); c.bezierCurveTo(x + w * 0.35f, H - hh, x + w * 0.45f, H - hh * 0.2f, x + w + b * 10, H + 6); c.closePath(); c.fillStyle(fade(m.dark, b ? 0.12f : 0.55f)); c.fill(); } }
}

/* ---------- on the sand ---------- */
void drawDrum(Canvas& c, int mood, float x, float y, float z, float t, float hit) {   // sand that booms: a polished plate with fine circles
  const Mood& m = MOODS[mood]; c.save(); c.translate(x, y); c.scale(z, z * 0.34f); c.fillStyle(radial(0, 0, 10, 0, 0, 92).stop(0, fade(m.light, 0.50f + 0.4f * hit)).stop(0.75, fade(m.light, 0.24f)).stop(1, fade(m.light, 0))); c.beginPath(); c.arc(0, 0, 92, 0, U::TAU); c.fill();
  for (int i = 0; i < 4; i++) { float r = 22 + i * 19 + 5 * hit * std::sin(t * 40 + i); c.strokeStyle(fade(m.shade, 0.50f - i * 0.08f)); c.lineWidth(3); c.beginPath(); c.arc(0, 0, r, 0, U::TAU); c.stroke(); } c.restore();
}
void drawSink(Canvas& c, int mood, float x, float y, float z, float t) {               // quicksand: dark, violet, slowly turning
  c.save(); c.translate(x, y); c.scale(z, z * 0.34f); (void)mood; c.fillStyle(radial(0, 0, 6, 0, 0, 96).stop(0, rgba(38, 16, 58, 0.85f)).stop(0.7, rgba(70, 34, 96, 0.5f)).stop(1, rgba(70, 34, 96, 0))); c.beginPath(); c.arc(0, 0, 96, 0, U::TAU); c.fill();
  c.strokeStyle(rgba(225, 190, 255, 0.42f)); c.lineWidth(4); for (int k = 0; k < 3; k++) { c.beginPath(); for (int i = 0; i <= 26; i++) { float q = i / 26.f, a = k * U::TAU / 3 + q * 4.2f - t * 0.9f, r = 82 * (1 - q) + 5; if (i) c.lineTo(std::cos(a) * r, std::sin(a) * r); else c.moveTo(std::cos(a) * r, std::sin(a) * r); } c.stroke(); } c.restore();
}
void drawThumper(Canvas& c, int mood, float x, float y, float z, float beat) {
  const Mood& m = MOODS[mood]; c.save(); c.translate(x, y); c.scale(z, z); c.fillStyle(fade(m.shade, 0.5f)); c.beginPath(); c.ellipse(0, 2, 26, 7, 0, 0, U::TAU); c.fill();
  c.strokeStyle(m.dark); c.lineWidth(5); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); c.moveTo(-15, 2); c.lineTo(0, -66); c.lineTo(15, 2); c.stroke(); float h = -58 + 40 * beat; c.fillStyle("#d98a3c"); c.beginPath(); c.roundRect(-9, h, 18, 22, 4); c.fill(); c.strokeStyle("#5a2a18"); c.lineWidth(2); c.stroke(); c.fillStyle(ORANGE); c.beginPath(); c.arc(0, -68, 4, 0, U::TAU); c.fill(); c.restore();
}

// a gust of the sandstorm: the air itself turns to sand and hides what lies on the ground
void drawGust(Canvas& c, int mood, float g, float t) {
  if (g < 0.01f) return; const Mood& m = MOODS[mood]; BLRgba32 q = css(m.sand0); auto col = [&](float a) { return BLRgba32(q.r(), q.g(), q.b(), (uint32_t)(255 * U::clamp(a * g, 0, 1))); };
  c.fillStyle(linear(0, 120, 0, H).stop(0, col(0.20f)).stop(0.55, col(0.62f)).stop(1, col(0.72f))); c.fillRect(0, 0, W, H);
  for (int i = 0; i < 22; i++) { float s = 0.7f + 0.8f * (float)U::hash(i, 41), r = 90 + 190 * (float)U::hash(i, 42), span = W + 2 * r + 200, x = std::fmod((float)U::hash(i, 43) * span - t * 900 * s + 90000 * span, span) - r - 100, y = 150 + 560 * (float)U::hash(i, 44) + 24 * std::sin(t * 2 * s + i); c.save(); c.translate(x, y); c.scale(2.2f, 0.55f); c.fillStyle(radial(0, 0, 0, 0, 0, r * 0.62f).stop(0, i % 3 ? col(0.40f) : fade(m.light, 0.26f * g)).stop(1, col(0))); c.beginPath(); c.arc(0, 0, r * 0.62f, 0, U::TAU); c.fill(); c.restore(); }
  c.strokeStyle(fade(m.light, 0.34f * g)); c.lineWidth(1.6f); c.lineCap(BL_STROKE_CAP_ROUND); c.beginPath(); for (int i = 0; i < 70; i++) { float s = 0.7f + 0.9f * (float)U::hash(i, 51), span = W + 160, x = std::fmod((float)U::hash(i, 52) * span - t * 1500 * s + 90000 * span, span) - 80, y = 110 + 600 * (float)U::hash(i, 53) + 10 * std::sin(t * 5 + i); c.moveTo(x, y); c.lineTo(x + 26 + 34 * s, y - 3); } c.stroke();
}
}  // namespace OS
