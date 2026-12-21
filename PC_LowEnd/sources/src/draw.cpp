// LOW END: drawn things – the player's bass (four body shapes, colours, pickguards, fretboards, 4 or 5 strings),
// the fretboard of the games, meters and the badge of the input
#include <algorithm>
#include <cmath>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"

namespace LE {
using namespace UI;

namespace {
Rgb boardCol(int b) { return b == 1 ? Rgb{226, 196, 140} : b == 2 ? Rgb{36, 30, 28} : Rgb{92, 56, 38}; }
BLRgba32 hex(Rgb c) { return rgba(c.r, c.g, c.b, 1); }
Rgb mix(Rgb a, Rgb b, float t) { return {(int)U::lerp(a.r, b.r, t), (int)U::lerp(a.g, b.g, t), (int)U::lerp(a.b, b.b, t)}; }
// the outline of a body, in local units (the body's middle at 0,0; the neck leaves to the left)
void bodyPath(Canvas& ctx, int shape) {
  ctx.beginPath();
  switch (shape) {
    case 1:   // offset: longer upper horn, the waist shifted
      ctx.moveTo(-70, -22);
      ctx.bezierCurveTo(-110, -40, -150, -80, -120, -95);
      ctx.bezierCurveTo(-80, -112, -30, -78, 10, -80);
      ctx.bezierCurveTo(70, -84, 130, -92, 140, -40);
      ctx.bezierCurveTo(150, 10, 150, 60, 110, 92);
      ctx.bezierCurveTo(70, 118, -10, 112, -50, 96);
      ctx.bezierCurveTo(-90, 80, -110, 80, -100, 50);
      ctx.bezierCurveTo(-92, 30, -80, 25, -70, 22);
      break;
    case 2:   // bird: a long angular body, the neck runs through
      ctx.moveTo(-70, -18);
      ctx.lineTo(-160, -70); ctx.lineTo(-60, -60); ctx.lineTo(40, -95); ctx.lineTo(150, -55);
      ctx.bezierCurveTo(170, -20, 170, 30, 140, 60);
      ctx.lineTo(40, 100); ctx.lineTo(-20, 70); ctx.lineTo(-90, 60); ctx.lineTo(-70, 18);
      break;
    case 3:   // short scale: small and round, one cutaway
      ctx.moveTo(-60, -20);
      ctx.bezierCurveTo(-80, -45, -60, -80, -20, -78);
      ctx.bezierCurveTo(30, -76, 40, -90, 80, -86);
      ctx.bezierCurveTo(130, -80, 140, -30, 135, 0);
      ctx.bezierCurveTo(140, 40, 120, 92, 60, 92);
      ctx.bezierCurveTo(10, 92, 0, 72, -30, 74);
      ctx.bezierCurveTo(-80, 76, -80, 30, -60, 20);
      break;
    default:  // classic: two rounded horns, a full lower bout
      ctx.moveTo(-70, -22);
      ctx.bezierCurveTo(-100, -36, -128, -70, -100, -86);
      ctx.bezierCurveTo(-70, -100, -30, -76, 0, -80);
      ctx.bezierCurveTo(60, -86, 130, -88, 136, -36);
      ctx.bezierCurveTo(142, 0, 150, 60, 105, 94);
      ctx.bezierCurveTo(60, 120, -20, 110, -50, 92);
      ctx.bezierCurveTo(-80, 74, -96, 64, -84, 40);
      ctx.bezierCurveTo(-78, 30, -76, 26, -70, 22);
  }
  ctx.closePath();
}
}  // namespace

namespace Draw {
void bass(Canvas& ctx, float x, float y, float s, float ang, const BassLook& b) {
  ctx.save();
  ctx.translate(x, y); ctx.rotate(ang); ctx.scale(s, s);
  int nS = b.five ? 5 : 4;
  Rgb col = bassColor(b.color);
  bool burst = b.color == 11;
  float nutX = b.shape == 3 ? -330 : -420, neckEnd = -60;
  float wNut = b.five ? 34 : 26, wEnd = b.five ? 44 : 36;
  // shadow
  ctx.save(); ctx.translate(8, 10); ctx.fillStyle("rgba(0,0,0,0.35)"); bodyPath(ctx, b.shape); ctx.fill();
  ctx.fillRect(nutX - 90, -wNut / 2, neckEnd - nutX + 90, wEnd); ctx.restore();
  // headstock
  ctx.fillStyle(b.board == 1 ? "#d9b57c" : "#c89a5e");
  ctx.beginPath();
  ctx.moveTo(nutX, -wNut / 2); ctx.lineTo(nutX - 30, -wNut / 2 - 8); ctx.bezierCurveTo(nutX - 70, -wNut / 2 - 18, nutX - 100, -wNut / 2 - 14, nutX - 110, -wNut / 2 + 2);
  ctx.lineTo(nutX - 104, wNut / 2 + 4); ctx.lineTo(nutX, wNut / 2); ctx.closePath(); ctx.fill();
  ctx.strokeStyle("rgba(0,0,0,0.35)"); ctx.lineWidth(1.2f); ctx.stroke();
  for (int i = 0; i < nS; i++) {   // tuners
    float tx = nutX - 20 - i * 18;
    ctx.fillStyle("#d8dce2"); ctx.beginPath(); ctx.arc(tx, -wNut / 2 - 14, 5.5f, 0, U::TAU); ctx.fill();
    ctx.fillStyle("#9aa0a8"); ctx.fillRect(tx - 3, -wNut / 2 - 26, 6, 10);
  }
  // body
  if (burst) ctx.fillStyle(radial(20, 0, 10, 20, 0, 150).stop(0, "#f2c050").stop(0.55, "#c0601c").stop(1, "#2a1206"));
  else ctx.fillStyle(linear(0, -100, 0, 110).stop(0, hex(mix(col, Rgb{255, 255, 255}, 0.18f))).stop(1, hex(mix(col, Rgb{0, 0, 0}, 0.25f))));
  bodyPath(ctx, b.shape); ctx.fill();
  ctx.strokeStyle("rgba(0,0,0,0.5)"); ctx.lineWidth(2); ctx.stroke();
  // pickguard
  if (b.guard != 3 && b.shape != 2) {
    ctx.save(); bodyPath(ctx, b.shape); ctx.restore();
    const char* gc = b.guard == 1 ? "#18181a" : b.guard == 2 ? "#6a2a14" : "#f2efe6";
    ctx.fillStyle(gc);
    ctx.beginPath();
    ctx.moveTo(-72, -20); ctx.bezierCurveTo(-95, -40, -100, -70, -80, -76); ctx.bezierCurveTo(-50, -84, -10, -60, 20, -48);
    ctx.lineTo(40, -30); ctx.lineTo(40, 30); ctx.bezierCurveTo(30, 70, -20, 80, -50, 70); ctx.bezierCurveTo(-75, 60, -80, 40, -72, 20); ctx.closePath(); ctx.fill();
    if (b.guard == 2) { for (int i = 0; i < 18; i++) { ctx.fillStyle("rgba(30,10,4,0.35)"); ctx.beginPath(); ctx.arc(-70 + (float)U::hash(i, 3) * 100, -60 + (float)U::hash(i, 4) * 120, 3 + (float)U::hash(i, 5) * 5, 0, U::TAU); ctx.fill(); } }
    ctx.strokeStyle("rgba(0,0,0,0.25)"); ctx.lineWidth(1); ctx.stroke();
  }
  // neck and fretboard
  ctx.fillStyle(hex(boardCol(b.board)));
  ctx.beginPath(); ctx.moveTo(nutX, -wNut / 2); ctx.lineTo(neckEnd, -wEnd / 2); ctx.lineTo(neckEnd, wEnd / 2); ctx.lineTo(nutX, wNut / 2); ctx.closePath(); ctx.fill();
  float scaleLen = (b.shape == 3 ? 30 : 34) * 11.0f;   // pixels for the whole string length
  ctx.strokeStyle("rgba(220,220,224,0.9)"); ctx.lineWidth(1.4f);
  for (int k = 1; k <= 21; k++) {
    float fx = nutX + scaleLen * (1 - std::pow(2.f, -k / 12.f));
    if (fx > neckEnd) break;
    float t = (fx - nutX) / (neckEnd - nutX), hw = U::lerp(wNut, wEnd, t) / 2;
    ctx.beginPath(); ctx.moveTo(fx, -hw); ctx.lineTo(fx, hw); ctx.stroke();
  }
  ctx.fillStyle(b.board == 1 ? "#1c1c1c" : "#ece6d8");
  for (int k : {3, 5, 7, 9, 12, 15, 17}) {
    float a = nutX + scaleLen * (1 - std::pow(2.f, -(k - 1) / 12.f)), c = nutX + scaleLen * (1 - std::pow(2.f, -k / 12.f));
    if (c > neckEnd) break;
    float m = (a + c) / 2;
    if (k == 12) { ctx.beginPath(); ctx.arc(m, -6, 2.6f, 0, U::TAU); ctx.arc(m, 6, 2.6f, 0, U::TAU); ctx.fill(); }
    else { ctx.beginPath(); ctx.arc(m, 0, 2.8f, 0, U::TAU); ctx.fill(); }
  }
  ctx.fillStyle("#efe8d8"); ctx.fillRect(nutX - 3, -wNut / 2, 4, wNut);
  // pickups
  ctx.fillStyle("#151515");
  if (b.shape == 0) { ctx.beginPath(); ctx.roundRect(-10, -18, 16, 20, 4); ctx.fill(); ctx.beginPath(); ctx.roundRect(-2, 0, 16, 20, 4); ctx.fill(); }
  else if (b.shape == 1) { ctx.beginPath(); ctx.roundRect(-20, -20, 12, 40, 4); ctx.fill(); ctx.beginPath(); ctx.roundRect(40, -20, 12, 40, 4); ctx.fill(); }
  else if (b.shape == 2) { for (int k = 0; k < 2; k++) { ctx.beginPath(); ctx.roundRect(-30 + k * 60, -22, 24, 44, 5); ctx.fill(); ctx.fillStyle("#9aa0a8"); for (int j = 0; j < nS; j++) { ctx.beginPath(); ctx.arc(-18 + k * 60, -15 + j * 30.f / (nS - 1), 2, 0, U::TAU); ctx.fill(); } ctx.fillStyle("#151515"); } }
  else { ctx.beginPath(); ctx.roundRect(-30, -20, 22, 40, 6); ctx.fill(); }
  // bridge and knobs
  ctx.fillStyle("#c8ccd2"); ctx.beginPath(); ctx.roundRect(78, -22, 26, 44, 3); ctx.fill();
  ctx.fillStyle("#8a9096"); for (int j = 0; j < nS; j++) ctx.fillRect(82, -18 + j * 36.f / (nS - 1) - 2, 18, 4);
  for (int k = 0; k < (b.shape == 2 ? 3 : 2); k++) { ctx.fillStyle("#1c1c1e"); ctx.beginPath(); ctx.arc(70 + k * 24.f, 58 - k * 6.f, 8, 0, U::TAU); ctx.fill(); ctx.fillStyle("#bfc4ca"); ctx.beginPath(); ctx.arc(70 + k * 24.f, 58 - k * 6.f, 3, 0, U::TAU); ctx.fill(); }
  // strings
  for (int j = 0; j < nS; j++) {
    float f = (float)j / (nS - 1);
    float y0 = -wNut / 2 + 4 + f * (wNut - 8), y1 = -18 + f * 36;
    ctx.strokeStyle(j < 2 ? "#cfc6b0" : "#e4e0d6"); ctx.lineWidth(1.9f - f * 0.8f);
    ctx.beginPath(); ctx.moveTo(nutX - 20 - (nS - 1 - j) * 18, -wNut / 2 - 14); ctx.lineTo(nutX, y0); ctx.lineTo(90, y1); ctx.stroke();
  }
  // gloss
  ctx.save(); bodyPath(ctx, b.shape); ctx.restore();
  ctx.fillStyle(linear(-80, -100, 40, 40).stop(0, "rgba(255,255,255,0.22)").stop(0.4, "rgba(255,255,255,0)"));
  bodyPath(ctx, b.shape); ctx.fill();
  ctx.restore();
}
}  // namespace Draw

/* ---------- the fretboard of the games ---------- */
int Neck::strings() const { return Music::stringCount(); }
static float wireX(const Neck& n, int k) {
  float x0 = n.x + 56, len = n.w - 56;
  float k12 = 1 - std::pow(2.f, -n.frets / 12.f);
  return x0 + len * (1 - std::pow(2.f, -k / 12.f)) / k12;
}
float Neck::fretX(int f) const { if (f == 0) return x + 26; return (wireX(*this, f - 1) + wireX(*this, f)) / 2; }
float Neck::stringY(int s) const { int n = strings(); return y + h - h / n * (s + 0.5f); }
bool Neck::hit(float mx, float my, int& s, int& f) const {
  if (mx < x || mx > x + w || my < y || my > y + h) return false;
  int n = strings();
  s = std::clamp((int)((y + h - my) / (h / n)), 0, n - 1);
  if (mx < x + 56) { f = 0; return true; }
  for (int k = 1; k <= frets; k++) if (mx < wireX(*this, k)) { f = k; return true; }
  f = frets; return true;
}
void Neck::draw(Canvas& ctx, bool names) const {
  const BassLook& b = look();
  int n = strings();
  ctx.fillStyle("rgba(0,0,0,0.4)"); ctx.beginPath(); ctx.roundRect(x + 6, y + 8, w, h, 8); ctx.fill();
  Rgb bc = boardCol(b.board);
  ctx.fillStyle(linear(0, y, 0, y + h).stop(0, hex(mix(bc, Rgb{255, 255, 255}, 0.08f))).stop(1, hex(mix(bc, Rgb{0, 0, 0}, 0.2f))));
  ctx.beginPath(); ctx.roundRect(x + 50, y, w - 50, h, 4); ctx.fill();
  // the open strings' area
  ctx.fillStyle("rgba(20,16,14,0.65)"); ctx.beginPath(); ctx.roundRect(x, y, 46, h, 6); ctx.fill();
  ctx.fillStyle("#efe8d8"); ctx.fillRect(x + 48, y, 8, h);   // the nut
  // inlays
  ctx.fillStyle(b.board == 1 ? "#1c1c1c" : "#ece6d8");
  for (int k : {3, 5, 7, 9, 12, 15, 17, 19, 21}) {
    if (k > frets) break;
    float m = fretX(k);
    if (k == 12) { ctx.beginPath(); ctx.arc(m, y + h * 0.3f, 6, 0, U::TAU); ctx.arc(m, y + h * 0.7f, 6, 0, U::TAU); ctx.fill(); }
    else { ctx.beginPath(); ctx.arc(m, y + h / 2, 6, 0, U::TAU); ctx.fill(); }
  }
  // fret wires and numbers
  for (int k = 1; k <= frets; k++) {
    float fx = wireX(*this, k);
    ctx.fillStyle("#c9ccd2"); ctx.fillRect(fx - 1.5f, y, 3, h);
    text(ctx, std::to_string(k), fretX(k), y + h + 16, 14, "#d8d0c0", Align::Center, 700);
  }
  text(ctx, "0", fretX(0), y + h + 16, 14, "#d8d0c0", Align::Center, 700);
  // strings, thick at the bottom
  for (int s = 0; s < n; s++) {
    float sy = stringY(s);
    float th = 4.2f - 2.6f * s / std::max(1, n - 1);
    ctx.strokeStyle("rgba(0,0,0,0.35)"); ctx.lineWidth(th + 1.5f); ctx.beginPath(); ctx.moveTo(x, sy + 1.5f); ctx.lineTo(x + w, sy + 1.5f); ctx.stroke();
    ctx.strokeStyle(linear(0, sy - th, 0, sy + th).stop(0, "#f6f2ea").stop(0.5, "#b8b2a6").stop(1, "#8a8478"));
    ctx.lineWidth(th); ctx.beginPath(); ctx.moveTo(x, sy); ctx.lineTo(x + w, sy); ctx.stroke();
    if (names) text(ctx, Music::noteName(Music::openString(s)), x - 18, sy, 16, "#ffe6b0", Align::Center, 800);
  }
}
void Neck::dot(Canvas& ctx, int s, int f, Rgb c, const std::string& label, float r) const {
  float cx = fretX(f), cy = stringY(s);
  ctx.fillStyle("rgba(0,0,0,0.35)"); ctx.beginPath(); ctx.arc(cx + 1.5f, cy + 2, r, 0, U::TAU); ctx.fill();
  ctx.fillStyle(hex(c)); ctx.beginPath(); ctx.arc(cx, cy, r, 0, U::TAU); ctx.fill();
  ctx.strokeStyle("rgba(255,255,255,0.8)"); ctx.lineWidth(2); ctx.stroke();
  if (!label.empty()) plain(ctx, label, cx, cy, r * 0.95f, "#14100c", Align::Center, 800, r * 1.9f);
}

namespace UI {
void meter(Canvas& ctx, float x, float y, float w, float h, float v, Rgb c) {
  ctx.fillStyle("rgba(0,0,0,0.45)"); ctx.beginPath(); ctx.roundRect(x, y, w, h, h / 2); ctx.fill();
  float k = U::clamp(v, 0, 1);
  if (k > 0.005f) { ctx.fillStyle(hex(c)); ctx.beginPath(); ctx.roundRect(x, y, std::max(h, w * k), h, h / 2); ctx.fill(); }
}
void bassBadge(Canvas& ctx, float x, float y) {
  if (!BassIn::active()) return;
  ctx.fillStyle("rgba(10,12,16,0.72)"); ctx.beginPath(); ctx.roundRect(x, y, 200, 46, 10); ctx.fill();
  plain(ctx, L("BASS IN", "BASS-EINGANG"), x + 12, y + 14, 11.5f, "#9fd0b0", Align::Left, 800);
  float lv = BassIn::level();
  meter(ctx, x + 12, y + 26, 110, 9, std::sqrt(lv) * 1.3f, lv > 0.8f ? Rgb{240, 90, 70} : Rgb{110, 220, 140});
  float p = BassIn::pitch();
  if (p > 0) plain(ctx, Music::noteName((int)std::lround(p), true), x + 186, y + 24, 18, "#fff0c8", Align::Right, 800);
}
}  // namespace UI
}  // namespace LE
