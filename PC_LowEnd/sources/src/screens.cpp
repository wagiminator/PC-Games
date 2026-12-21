// LOW END: drawing helpers, menus, the pause panel
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace LE {
namespace UI {
/* ---------- drawing helpers ---------- */
void title(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align) {
  ctx.save();
  ctx.font(700, size, Family::Display); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.shadow(BLRgba32(0, 0, 0, 180), size * 0.16f);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
  ctx.restore();
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight) {
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(14,16,22,0.75)"); ctx.strokeText(s, x, y);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void plain(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight, float maxW) {
  if (maxW > 0) size = fit(ctx, s, maxW, size, weight, "text");
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void panel(Canvas& ctx, float x, float y, float w, float h, float a, float r) {
  ctx.fillStyle(rgba(18, 22, 30, a)); ctx.beginPath(); ctx.roundRect(x, y, w, h, r); ctx.fill();
  ctx.strokeStyle("rgba(230,236,245,0.35)"); ctx.lineWidth(1.5); ctx.stroke();
}
float wrap(Canvas& ctx, const std::string& s, float x, float y, float maxW, float lh, float size, const char* col, Align align, int weight, bool outline) {
  ctx.font(weight, size, Family::Sans); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle);
  float yy = y;
  // paragraphs separated by \n
  std::string para;
  std::istringstream lines(s);
  while (std::getline(lines, para)) {
    std::string line, w;
    std::istringstream in(para);
    auto out = [&](const std::string& t) {
      if (outline) { ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.lineWidth(std::max(3.f, size / 5.5f)); ctx.strokeStyle("rgba(14,16,22,0.75)"); ctx.strokeText(t, x, yy); }
      ctx.fillStyle(col); ctx.fillText(t, x, yy);
    };
    while (in >> w) {
      std::string t = line.empty() ? w : line + " " + w;
      if (ctx.measureText(t) > maxW && !line.empty()) { out(line); line = w; yy += lh; }
      else line = t;
    }
    if (!line.empty()) out(line);
    yy += lh;
  }
  return yy;
}
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }

/* ---------- menus ---------- */
void menuInput(Menu& m) {
  int n = (int)m.items.size();
  if (!n) return;
  if (I::hit("up")) { m.sel = (m.sel + n - 1) % n; A::sfx("move", 0.7f); }
  if (I::hit("down")) { m.sel = (m.sel + 1) % n; A::sfx("move", 0.7f); }
  int hi = -1;
  for (int i = 0; i < n; i++) if (inRect(I::mouse.x, I::mouse.y, m.cx - m.w / 2, m.y + i * (m.h + m.gap), m.w, m.h)) hi = i;
  if (I::mouse.moved && hi >= 0 && hi != m.sel) { m.sel = hi; A::sfx("move", 0.7f); }
  Item& it = m.items[m.sel];
  if (it.adjust) {
    if (I::hit("left")) it.adjust(-1);
    if (I::hit("right")) it.adjust(1);
    if (I::mouse.wheel && hi == m.sel) it.adjust(I::mouse.wheel > 0 ? -1 : 1);
  }
  if (I::hit("confirm") || (I::mouse.clicked && hi == m.sel && hi >= 0)) {
    if (it.action) { A::sfx("ok", 0.8f); it.action(); }
    else if (it.adjust) it.adjust(I::mouse.clicked && I::mouse.x < m.cx ? -1 : 1);
  }
}
void menuDraw(Canvas& ctx, Menu& m, float t) {
  for (int i = 0; i < (int)m.items.size(); i++) {
    float y = m.y + i * (m.h + m.gap);
    bool sel = i == m.sel;
    if (sel) {
      ctx.fillStyle(rgba(255, 190, 110, 0.32f + 0.06f * std::sin(t * 4))); ctx.beginPath(); ctx.roundRect(m.cx - m.w / 2, y, m.w, m.h, m.h / 2); ctx.fill();
      ctx.strokeStyle("rgba(255,230,200,0.7)"); ctx.lineWidth(1.5); ctx.stroke();
    }
    text(ctx, m.items[i].label(), m.cx, y + m.h / 2 + 1, sel ? 25 : 23, sel ? "#ffffff" : "#e6e2da", Align::Center, 800);
  }
}

/* ---------- pause ---------- */
int Pause::input() {
  bool start = I::pressed.count("Escape") || I::pressed.count("KeyP") || I::pad.pressed.count(9);
  if (help) { if (start || I::mouse.clicked || I::hit("confirm") || I::hit("back")) { help = false; A::sfx("back"); } return 0; }
  if (start) { A::sfx("ok"); return 1; }
  int c = clicked();
  if (c == 9001) return 1;
  if (c == 9002) { help = true; return 0; }
  if (c == 9003) return 3;
  return 0;
}
void Pause::draw(Canvas& ctx, float) {
  ctx.fillStyle(rgba(8, 10, 14, 0.7f)); ctx.fillRect(0, 0, W, H);
  if (help) {
    if (helpPage) helpPage(ctx);
    text(ctx, L("click or any key: back", "Klick oder Taste: zurück"), W / 2, 694, 16, "#c8cdd6", Align::Center, 600);
    return;
  }
  title(ctx, L("Pause", "Pause"), W / 2, 200, 64);
  button(ctx, 9001, W / 2 - 200, 290, 400, 54, L("GO ON", "WEITER"), PRIMARY, true, 22);
  button(ctx, 9002, W / 2 - 200, 356, 400, 54, L("HOW TO PLAY", "SO GEHT'S"), NORMAL, true, 22);
  button(ctx, 9003, W / 2 - 200, 422, 400, 54, L("MAIN MENU", "HAUPTMENÜ"), NORMAL, true, 22);
}

}  // namespace UI
}  // namespace LE
