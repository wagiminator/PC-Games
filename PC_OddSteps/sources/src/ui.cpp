// ODD STEPS: text, buttons and the pointer of the gamepad
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "store.h"

namespace I = Input;

namespace OS {
bool touchUI = false, english = true;
std::string dataDir = "data";
void initLanguage() {
  std::string l = Store::getStr("lang", "");
  if (l.empty()) {
    int n = 0; SDL_Locale** v = SDL_GetPreferredLocales(&n);
    l = v && n > 0 && v[0]->language && std::string(v[0]->language) == "de" ? "de" : "en";
    SDL_free(v);
  }
  english = l != "de";
}
void setEnglish(bool on) { english = on; Store::set("lang", on ? "en" : "de"); }
std::string clockText(float t) { char b[16]; std::snprintf(b, sizeof b, "%d:%02d", (int)t / 60, (int)t % 60); return b; }

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }
static void report(const char* what, const std::string& s, float over) {
  static std::set<std::string> told;
  if (SDL_getenv("OS_CHECK_TEXT") && told.insert(s).second) std::fprintf(stderr, "TEXT %s smaller by %.0f%%: \"%s\"\n", what, over * 100, s.c_str());
}
static float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight, Family fam) {
  ctx.font(weight, size, fam);
  if (maxW <= 0) return size;
  float w = (float)ctx.measureText(s);
  if (w <= maxW || w <= 0) return size;
  float k = std::max(0.6f, maxW / w);
  report("line", s, 1 - k);
  ctx.font(weight, size * k, fam);
  return size * k;
}
void text(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, int weight, float maxW) {
  fit(ctx, s, maxW, size, weight, Family::Sans);
  ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void label(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, float maxW) {
  fit(ctx, s, maxW, size, 400, Family::Display);
  ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
void hand(Canvas& ctx, const std::string& s, float x, float y, float size, const char* color, Align align, float maxW) {
  fit(ctx, s, maxW, size, 400, Family::Hand);
  ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color, Align align, bool middle, Family fam) {
  std::vector<std::string> ls;
  float sz = size, lh = 0;
  for (;;) {
    ls.clear(); lh = sz * (fam == Family::Hand ? 1.12f : 1.26f);
    ctx.font(500, sz, fam);
    std::istringstream paras(s); std::string p; bool wide = false;
    while (std::getline(paras, p)) {
      std::string line, wd; std::istringstream in(p);
      while (in >> wd) {
        if (ctx.measureText(wd) > w) wide = true;
        std::string t = line.empty() ? wd : line + " " + wd;
        if (!line.empty() && ctx.measureText(t) > w) { ls.push_back(line); line = wd; } else line = t;
      }
      ls.push_back(line);
    }
    if ((ls.size() * lh <= h + 1 && !wide) || sz < size * 0.6f) break;
    sz -= 0.5f;
  }
  if (sz < size) report("box", s, 1 - sz / size);
  float th = ls.size() * lh, yy = y + (middle ? (h - th) / 2 : 0) + lh / 2;
  ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color);
  float xx = align == Align::Center ? x + w / 2 : align == Align::Right ? x + w : x;
  for (auto& l : ls) { if (!l.empty()) ctx.fillText(l, xx, yy); yy += lh; }
  return y + (middle ? (h - th) / 2 : 0) + th;
}
void paper(Canvas& ctx, float x, float y, float w, float h, const char* color, float tilt) {
  ctx.save(); ctx.translate(x + w / 2, y + h / 2); ctx.rotate(tilt); ctx.translate(-w / 2, -h / 2);
  for (int i = 3; i > 0; i--) { ctx.fillStyle(rgba(0, 0, 0, 0.13f)); ctx.beginPath(); ctx.roundRect(i * 1.5f, i * 2.5f, w, h, 3); ctx.fill(); }
  ctx.fillStyle(color); ctx.beginPath(); ctx.roundRect(0, 0, w, h, 3); ctx.fill();
  ctx.fillStyle(linear(0, 0, w, h).stop(0, rgba(255, 255, 255, 0.16f)).stop(1, rgba(90, 60, 10, 0.12f))); ctx.fill();
  ctx.restore();
}

void flower(Canvas& c, float x, float y, float r, bool open) {
  for (int i = 0; i < 9; i++) { float a = i * U::TAU / 9 - U::PI / 2, dx = std::cos(a), dy = std::sin(a), px = -dy * r * 0.30f, py = dx * r * 0.30f; c.beginPath(); c.moveTo(x + dx * r * 0.34f, y + dy * r * 0.34f); c.quadraticCurveTo(x + dx * r * 0.62f + px, y + dy * r * 0.62f + py, x + dx * r, y + dy * r); c.quadraticCurveTo(x + dx * r * 0.62f - px, y + dy * r * 0.62f - py, x + dx * r * 0.34f, y + dy * r * 0.34f); c.closePath(); c.fillStyle(open ? (i & 1 ? "#d98872" : "#eda88e") : "#8d7f7c"); if (!open) c.globalAlpha(c.globalAlpha() * 0.45f); c.fill(); if (!open) c.globalAlpha(c.globalAlpha() / 0.45f); if (open) { c.strokeStyle(rgba(84, 30, 40, 0.75f)); c.lineWidth(std::max(0.8f, r * 0.06f)); c.stroke(); } }
  c.beginPath(); c.arc(x, y, r * 0.36f, 0, U::TAU); c.fillStyle(open ? "#5a2230" : "#6d625f"); if (open) c.fill();
}
/* ---------- buttons: drawn and registered during draw, answered during the next input ---------- */
struct Reg { int id; float x, y, w, h; bool enabled; };
static std::vector<Reg> last, cur;
static int focusId = -1, mainId = -1, mainNow = -1;
bool padUsed = false;
void beginFrame() { last.swap(cur); cur.clear(); mainId = mainNow; mainNow = -1; }
void region(int id, float x, float y, float w, float h, bool en) { cur.push_back({id, x, y, w, h, en}); }
void focus(int id) { focusId = id; last.clear(); cur.clear(); }           // the old fields are gone, otherwise the focus would jump back to one of them
static const Reg* under(const std::vector<Reg>& v) { for (auto it = v.rbegin(); it != v.rend(); ++it) if (inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) return &*it; return nullptr; }
int hovered() {
  if (I::lastDevice == "keyboard") return focusId;
  if (const Reg* r = under(cur)) return r->enabled ? r->id : -1;
  if (const Reg* r = under(last)) return r->enabled ? r->id : -1;
  return -1;
}
static const Reg* byId(int id) { for (auto& r : last) if (r.id == id) return &r; return nullptr; }
// arrows: the arrow keys move from button to button and Enter presses one (menus, not during a battle)
int clicked(bool arrows) {
  if (I::mouse.clicked) { const Reg* r = under(last); if (r && r->enabled) { focusId = r->id; return r->id; } return -1; }
  if (!arrows) return -1;
  if (I::mouse.moved && I::lastDevice == "mouse") { const Reg* r = under(last); if (r && r->enabled) focusId = r->id; }
  if (last.empty()) return -1;
  const Reg* f = byId(focusId);
  if (!f || !f->enabled) { const Reg* m = byId(mainId); if (!m || !m->enabled) { m = nullptr; for (auto& r : last) if (r.enabled) { m = &r; break; } } if (m) { focusId = m->id; f = m; } }
  int dx = I::hit("right") - I::hit("left"), dy = I::hit("down") - I::hit("up");
  if ((dx || dy) && f) {
    I::lastDevice = "keyboard"; padUsed = false;
    float cx = f->x + f->w / 2, cy = f->y + f->h / 2, best = 1e9; int bi = -1;
    for (auto& r : last) {
      if (!r.enabled || r.id == f->id) continue;
      float ox = r.x + r.w / 2 - cx, oy = r.y + r.h / 2 - cy, along = ox * dx + oy * dy;
      if (along <= 4) continue;
      float score = along + std::fabs(dx ? oy : ox) * 2.5f;
      if (score < best) { best = score; bi = r.id; }
    }
    if (bi >= 0) { focusId = bi; A::sfx("tick", 0.5f); }
  }
  if (I::hit("confirm") && f && f->enabled) return f->id;
  return -1;
}
void padPointer(float dt) {
  // the left stick moves the pointer; A is the left button, B the right one
  if (I::pads.empty()) return;
  const auto& p = I::pads[0];
  float ax = std::fabs(p.axes[0]) > 0.18f ? p.axes[0] : 0, ay = std::fabs(p.axes[1]) > 0.18f ? p.axes[1] : 0;
  if (ax || ay) {
    float sp = 720 * dt;
    I::mouse.x = U::clamp(I::mouse.x + ax * std::fabs(ax) * sp, 0, W); I::mouse.y = U::clamp(I::mouse.y + ay * std::fabs(ay) * sp, 0, H);
    I::mouse.moved = true; I::mouse.inside = true; I::lastDevice = "mouse"; padUsed = true;
  }
  if (!padUsed || I::lastDevice == "keyboard") return;
  I::lastDevice = "mouse";
  if (p.pressed.count(0)) I::mouse.clicked = true;
  if (p.pressed.count(1)) I::mouse.rclicked = true;
  if (p.buttons[1]) I::mouse.buttons |= 4; else I::mouse.buttons &= ~4;
}
void cursor(Canvas& ctx) {
  if (I::lastDevice == "keyboard" && true) for (auto& r : cur) if (r.id == focusId && r.enabled) {
    ctx.beginPath(); ctx.roundRect(r.x - 4, r.y - 4, r.w + 8, r.h + 8, 9); ctx.strokeStyle(ORANGE); ctx.lineWidth(3); ctx.stroke();
    break;
  }
  if (I::pads.empty() || !padUsed || I::lastDevice != "mouse") return;
  float x = I::mouse.x, y = I::mouse.y;
  ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + 4, y + 22); ctx.lineTo(x + 10, y + 15); ctx.lineTo(x + 20, y + 17); ctx.closePath();
  ctx.fillStyle(PAPER); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
}
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& s, int style, bool enabled, float size) {
  region(id, x, y, w, h, enabled);
  if (style == PRIMARY && enabled) mainNow = id;
  bool hov = enabled && hovered() == id;
  const char *fill = PAPER, *fg = INK;
  if (style == PRIMARY) { fill = RED; fg = "#fbeed0"; }
  if (style == QUIET) { fill = "#2b1c30"; fg = "#f3dcb8"; }
  if (!enabled) { fill = "#3b302a"; fg = "#857767"; }
  ctx.beginPath(); ctx.roundRect(x, y + 4, w, h, 9); ctx.fillStyle(rgba(0, 0, 0, 0.42f)); ctx.fill();
  float d = hov ? 1.5f : 0;
  ctx.beginPath(); ctx.roundRect(x, y + d, w, h, 9); ctx.fillStyle(fill); ctx.fill();
  if (hov) { ctx.fillStyle(rgba(255, 255, 255, 0.18f)); ctx.fill(); }
  ctx.strokeStyle(rgba(43, 42, 38, 0.55f)); ctx.lineWidth(1.4); ctx.stroke();
  hand(ctx, s, x + w / 2, y + d + h / 2 - 1, size * 1.12f, fg, Align::Center, w - 14);
  return hov;
}
}  // namespace UI
}  // namespace OS
