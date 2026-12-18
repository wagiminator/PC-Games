// KUMITE CROWN (native): drawing helpers – pixel text, panels, medals, stars (counterpart of draw.js)
#include "game.h"

namespace KC {
namespace Draw {
static void fillMax(Canvas& ctx, const std::string& s, float x, float y, float mw) {
  double w = ctx.measureText(s);
  if (w <= mw) { ctx.fillText(s, x, y); return; }
  // a line that is too long is squeezed horizontally, as fillText(text, x, y, maxWidth) does
  ctx.save(); ctx.translate(x, y); ctx.scale(mw / w, 1); ctx.fillText(s, 0, 0); ctx.restore();
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, BLRgba32 color, Align align, bool outline) {
  ctx.font(400, size, Family::PressStart);
  ctx.textAlign(align);
  ctx.textBaseline(Baseline::Top);
  x = std::round(x); y = std::round(y);
  // never run past the edge of the screen
  const float m = 6;
  float room = align == Align::Left ? W - m - x : align == Align::Right ? x - m : 2 * std::min(x - m, W - m - x);
  float mw = std::max(8.f, room);
  if (outline) {
    float o = std::max(1.f, std::round(size / 10));
    ctx.fillStyle("#120a14");
    for (float dx = -o; dx <= o; dx += o)
      for (float dy = -o; dy <= o + 1; dy += o)
        if (dx != 0 || dy != 0) fillMax(ctx, s, x + dx, y + dy, mw);
  } else {
    ctx.fillStyle(BLRgba32(10, 6, 16, 217));
    fillMax(ctx, s, x + 1, y + 1, mw);
  }
  ctx.fillStyle(color);
  fillMax(ctx, s, x, y, mw);
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, bool outline) {
  text(ctx, s, x, y, size, css(color), align, outline);
}
float measure(Canvas& ctx, const std::string& s, float size) { ctx.font(400, size, Family::PressStart); return (float)ctx.measureText(s); }

void medal(Canvas& ctx, float x, float y, bool won) {
  ctx.fillStyle("#1a0e10"); ctx.beginPath(); ctx.arc(x, y + 5, 6, 0, U::TAU); ctx.fill();
  ctx.fillStyle(won ? "#ffd21f" : "#4a3a40"); ctx.beginPath(); ctx.arc(x, y + 5, 4.5, 0, U::TAU); ctx.fill();
  if (won) { ctx.fillStyle("#fff6b0"); ctx.fillRect(x - 2, y + 2, 2, 2); }
}
void star(Canvas& ctx, float x, float y, float r, const char* color) {
  ctx.fillStyle(color);
  ctx.beginPath();
  for (int i = 0; i < 10; i++) {
    float a = i * U::PI / 5 - U::PI / 2, rr = i % 2 ? r * 0.45f : r;
    ctx.lineTo(x + std::cos(a) * rr, y + std::sin(a) * rr);
  }
  ctx.closePath(); ctx.fill();
}
// a simple panel
void panel(Canvas& ctx, float x, float y, float w, float h, float alpha) {
  ctx.fillStyle(rgba(12, 8, 24, alpha)); ctx.fillRect(x, y, w, h);
  ctx.strokeStyle("#c8a040"); ctx.lineWidth(2); ctx.strokeRect(x + 1, y + 1, w - 2, h - 2);
  ctx.strokeStyle("#5a3a1a"); ctx.lineWidth(1); ctx.strokeRect(x + 4.5f, y + 4.5f, w - 9, h - 9);
}
}  // namespace Draw

/* ---------- stages: parallax sky, buildings with the crowd, a raster-scrolled perspective floor and weather ---------- */
static const float MID_BOTTOM = 262, FLOOR_TOP = 252, FAR_F = 0.2f;

Stage::Stage(int n_) : n(n_), def(&STAGES[n_]), info(Assets::stages[n_]) {
  farImg = &Assets::img("stage" + std::to_string(n) + "_far");
  midImg = &Assets::img("stage" + std::to_string(n) + "_mid");
  floorImg = &Assets::img("stage" + std::to_string(n) + "_floor");
  static const char* DUST[] = {"", "#c9c2b8", "#e8f2ff", "#b8a890", "#b09060", "#c0a0d0", "#e8f2ff", "#c8b8a0", "#80a0a0"};
  dustColor = DUST[n];
  for (int i = 0; i < 60; i++) parts.push_back(newPart(true));
}
Stage::Part Stage::newPart(bool any) {
  const std::string& kind = def->fx;
  Part p{U::rand(-40, WORLD + 40), any ? U::rand(-20, H) : U::rand(-30, -4), U::rand(0.5f, 1.4f), U::rand(0, 6.28f), 0, 0, "", false};
  auto pick = [](std::vector<std::string> l) { return U::pick(l); };
  if (kind == "petals") { p.vx = U::rand(0.2f, 0.8f); p.vy = U::rand(0.35f, 0.8f); p.c = pick({"#ffc3d8", "#ff9fc0", "#ffe0ea"}); }
  else if (kind == "snow") { p.vx = U::rand(-0.3f, 0.3f); p.vy = U::rand(0.4f, 1.0f); p.c = pick({"#ffffff", "#dceeff"}); }
  else if (kind == "roses") { p.vx = U::rand(0.2f, 0.7f); p.vy = U::rand(0.35f, 0.8f); p.c = pick({"#d0203a", "#ff5a6a", "#a01028"}); }
  else if (kind == "spores") { p.vx = U::rand(-0.2f, 0.2f); p.vy = -U::rand(0.2f, 0.6f); p.y = any ? U::rand(0, H) : H + 6; p.c = pick({"#5affc8", "#40e0ff", "#b0ff60"}); }
  else if (kind == "confetti") { p.vx = U::rand(-0.4f, 0.4f); p.vy = U::rand(0.5f, 1.1f); p.c = pick({"#ff4a6a", "#ffd23f", "#3ad0ff", "#5aff8a", "#ff8a2a", "#c46aff"}); }
  else { p.vx = U::rand(0.3f, 0.9f); p.vy = U::rand(-0.08f, 0.08f); p.y = U::rand(150, H); p.x = any ? p.x : -20; p.c = pick({"#d8c090", "#c0a070", "#f0e0b0"}); }
  p.front = U::random() < 0.25f;
  return p;
}
void Stage::update() {
  const std::string& kind = def->fx;
  for (auto& p : parts) {
    p.ph += 0.05f;
    p.x += p.vx * p.z + (kind == "petals" || kind == "snow" ? std::sin(p.ph) * 0.3f : 0);
    p.y += p.vy * p.z;
    if (p.y > H + 10 || p.y < -20 || p.x > WORLD + 60 || p.x < -60) p = newPart(false);
  }
  // fireworks over the carnival
  if (n == 3 && U::random() < 0.012f) flashes.push_back({U::rand(60, 700), U::rand(20, 110), 0, U::pick(std::vector<std::string>{"#ff4a6a", "#ffd23f", "#3ad0ff", "#5aff8a"})});
  for (auto& f : flashes) f.t++;
  flashes.erase(std::remove_if(flashes.begin(), flashes.end(), [](const Flash& f) { return f.t >= 50; }), flashes.end());
}
void Stage::draw(Canvas& ctx, float cam) {
  ctx.fillStyle(def->sky);
  ctx.fillRect(0, 0, W, H);
  // far layer
  float fx = std::round(cam * FAR_F + (info.farW - W - (WORLD - W) * FAR_F) / 2);
  ctx.drawImage(*farImg, fx, 0, W, 300, 0, 0, W, 300);
  for (auto& f : flashes) {
    float r = f.t * 1.2f, a = 1 - f.t / 50.f;
    ctx.fillStyle(f.c); ctx.globalAlpha(a);
    for (int i = 0; i < 12; i++) {
      float ang = i * U::PI / 6;
      ctx.fillRect(std::round(f.x - cam * FAR_F * 0.5f + std::cos(ang) * r), std::round(f.y + std::sin(ang) * r + f.t * 0.2f), 2, 2);
    }
    ctx.globalAlpha(1);
  }
  // mid layer (buildings and crowd)
  float mw = info.midW, mh = info.midH;
  float midF = (mw - W) / (WORLD - W);
  float mx = std::round(cam * midF);
  ctx.drawImage(*midImg, mx, 0, W, mh, 0, MID_BOTTOM - mh, W, mh);
  // floor: every row scrolls at its own speed, which gives the perspective of the classic raster floors
  float fw = info.floorW, fh = info.floorH;
  int rows = H - (int)FLOOR_TOP;
  for (int i = 0; i < rows; i++) {
    float t = (float)i / (rows - 1);
    float k = U::lerp(0.55f, 1.12f, t);
    float base = (fw - (W + (WORLD - W) * k)) / 2;
    float sx = cam * k + base;
    float sy = std::floor(std::pow(t, 0.9f) * (fh - 1));
    ctx.drawImage(*floorImg, std::floor(sx + 0.5f), sy, W, 1, 0, FLOOR_TOP + i, W, 1);
  }
  // soft shadow where the buildings meet the floor
  Grad g = linear(0, FLOOR_TOP, 0, FLOOR_TOP + 16);
  g.stop(0, BLRgba32(0, 0, 0, 89)).stop(1, BLRgba32(0, 0, 0, 0));
  ctx.fillStyle(g); ctx.fillRect(0, FLOOR_TOP, W, 16);
  drawParts(ctx, cam, false);
}
void Stage::drawFront(Canvas& ctx, float cam) { drawParts(ctx, cam, true); }
void Stage::drawParts(Canvas& ctx, float cam, bool front) {
  const std::string& kind = def->fx;
  for (auto& p : parts) {
    if (p.front != front) continue;
    float x = std::round(p.x - cam * (front ? 1.1f : 0.9f)), y = std::round(p.y);
    if (x < -4 || x > W + 4) continue;
    ctx.fillStyle(p.c);
    float s = front ? 3 : 2;
    if (kind == "confetti") ctx.fillRect(x, y, std::sin(p.ph) > 0 ? s : 1, s);
    else if (kind == "spores") { ctx.globalAlpha(0.5f + 0.5f * std::sin(p.ph * 2)); ctx.fillRect(x, y, s - 1, s - 1); ctx.globalAlpha(1); }
    else if (kind == "petals" || kind == "roses") ctx.fillRect(x, y, s, std::sin(p.ph) > 0 ? s - 1 : s);
    else ctx.fillRect(x, y, s - (kind == "dust" ? 1 : 0), s - (kind == "dust" ? 1 : 0));
  }
}
}  // namespace KC
