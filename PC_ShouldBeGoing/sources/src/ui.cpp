// SHOULD BE GOING: text, buttons and the pointer of the gamepad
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

namespace WG {
bool touchUI = false, english = true, paused = false;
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

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }
static void report(const char* what, const std::string& s, float over) {
  static std::set<std::string> told;
  if (SDL_getenv("WG_CHECK_TEXT") && told.insert(s).second) std::fprintf(stderr, "TEXT %s smaller by %.0f%%: \"%s\"\n", what, over * 100, s.c_str());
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
  const float z = fit(ctx, s, maxW, size, 400, Family::Display); ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.lineJoin(BL_STROKE_JOIN_ROUND);
  ctx.strokeStyle(DARK); ctx.lineWidth(std::max(3.f, z * 0.2f)); ctx.strokeText(s, x, y + z * 0.05f); ctx.strokeText(s, x, y); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color, Align align, bool middle, int weight) {
  std::vector<std::string> ls;
  float sz = size, lh = 0;
  for (;;) {
    ls.clear(); lh = sz * 1.24f;
    ctx.font(weight, sz, Family::Sans);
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
void panel(Canvas& ctx, float x, float y, float w, float h) {
  ctx.beginPath(); ctx.roundRect(x, y + 6, w, h, 22); ctx.fillStyle(rgba(10, 6, 14, 0.45f)); ctx.fill();
  ctx.beginPath(); ctx.roundRect(x, y, w, h, 22); ctx.fillStyle(linear(0, y, 0, y + h).stop(0, rgba(44, 78, 74, 0.95f)).stop(1, rgba(24, 44, 52, 0.97f))); ctx.fill(); ctx.strokeStyle("#f0b765"); ctx.lineWidth(4); ctx.stroke();
  ctx.beginPath(); ctx.roundRect(x + 9, y + 9, w - 18, h - 18, 15); ctx.strokeStyle(rgba(255, 220, 150, 0.45f)); ctx.lineWidth(2); ctx.lineDash({5.5, 4.5}); ctx.stroke(); ctx.lineDash({});
}
void paper(Canvas& ctx, float x, float y, float w, float h, float r) {
  ctx.beginPath(); ctx.roundRect(x, y + 4, w, h, r); ctx.fillStyle(rgba(20, 10, 16, 0.5f)); ctx.fill();
  ctx.beginPath(); ctx.roundRect(x, y, w, h, r); ctx.fillStyle(linear(0, y, 0, y + h).stop(0, "#fff4d9").stop(1, "#f3dcb0")); ctx.fill(); ctx.strokeStyle(DARK); ctx.lineWidth(3); ctx.stroke();
}

/* ---------- buttons: drawn and registered during draw, answered during the next input ---------- */
struct Reg { int id; float x, y, w, h; bool enabled; };
static std::vector<Reg> last, cur;
static int focusId = -1, mainId = -1, mainNow = -1;
void beginFrame() { last.swap(cur); cur.clear(); mainId = mainNow; mainNow = -1; }
void region(int id, float x, float y, float w, float h, bool en) { cur.push_back({id, x, y, w, h, en}); }
int focused() { return focusId; }
void focus(int id) { focusId = id; last.clear(); cur.clear(); }           // the old fields are gone, otherwise the focus would jump back to one of them
static const Reg* under(const std::vector<Reg>& v) { for (auto it = v.rbegin(); it != v.rend(); ++it) if (inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) return &*it; return nullptr; }
int hovered() {
  if (I::lastDevice != "mouse") return focusId;
  if (const Reg* r = under(cur)) return r->enabled ? r->id : -1;
  if (const Reg* r = under(last)) return r->enabled ? r->id : -1;
  return -1;
}
static const Reg* byId(int id) { for (auto& r : last) if (r.id == id) return &r; return nullptr; }
// arrows: the arrow keys move from button to button and Enter presses one (menus, not during a battle)
int over() { const Reg* r = under(cur.empty() ? last : cur); return r && r->enabled ? r->id : -1; }
int clicked(bool arrows) {
  if (I::mouse.clicked) { const Reg* r = under(last); if (r && r->enabled) { focusId = r->id; return r->id; } return -1; }
  if (!arrows) return -1;
  if (I::mouse.moved && I::lastDevice == "mouse") { const Reg* r = under(last); if (r && r->enabled) focusId = r->id; }
  if (last.empty()) return -1;
  const Reg* f = byId(focusId);
  if (!f || !f->enabled) { const Reg* m = byId(mainId); if (!m || !m->enabled) { m = nullptr; for (auto& r : last) if (r.enabled) { m = &r; break; } } if (m) { focusId = m->id; f = m; } }
  int dx = I::hit("right") - I::hit("left"), dy = I::hit("down") - I::hit("up");
  if ((dx || dy) && f) {
    if (I::lastDevice == "mouse") I::lastDevice = "keyboard";
    float cx = f->x + f->w / 2, cy = f->y + f->h / 2, best = 1e9; int bi = -1;
    for (auto& r : last) {
      if (!r.enabled || r.id == f->id) continue;
      float ox = r.x + r.w / 2 - cx, oy = r.y + r.h / 2 - cy, along = ox * dx + oy * dy;
      if (along <= 4) continue;
      const bool beside = dx ? r.y < f->y + f->h && r.y + r.h > f->y : r.x < f->x + f->w && r.x + r.w > f->x; if (dx && !beside) continue;   // sideways only within a row
      float score = along + std::fabs(dx ? oy : ox) * (beside ? 0.3f : 2.5f);
      if (score < best) { best = score; bi = r.id; }
    }
    if (bi >= 0) { focusId = bi; A::sfx("tick", 0.5f); }
  }
  if (I::hit("confirm") && f && f->enabled) return f->id;
  return -1;
}
void cursor(Canvas& ctx) {
  if (I::lastDevice != "mouse") for (auto& r : cur) if (r.id == focusId && r.enabled) {
    ctx.beginPath(); ctx.roundRect(r.x - 6, r.y - 6, r.w + 12, r.h + 12, 22); ctx.strokeStyle(YELLOW); ctx.lineWidth(4); ctx.stroke();
    break;
  }
}
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& s, int style, bool enabled, float size) {
  region(id, x, y, w, h, enabled);
  if (style == PRIMARY && enabled) mainNow = id;
  const bool hov = enabled && hovered() == id; const float r = std::min(18.f, h / 2), d = hov ? 2 : 0;
  BLRgba32 a = rgba(86, 146, 104, 1), b = rgba(54, 104, 78, 1); if (style == PRIMARY) { a = rgba(255, 164, 78, 1); b = rgba(226, 104, 44, 1); } if (style == QUIET) { a = rgba(64, 98, 104, 1); b = rgba(42, 68, 78, 1); } if (!enabled) { a = rgba(70, 76, 80, 1); b = rgba(54, 60, 64, 1); }
  ctx.beginPath(); ctx.roundRect(x, y + 5, w, h, r); ctx.fillStyle(DARK); ctx.fill();
  ctx.beginPath(); ctx.roundRect(x, y + d, w, h, r); ctx.fillStyle(linear(0, y, 0, y + h).stop(0, a).stop(1, b)); ctx.fill(); if (hov) { ctx.fillStyle(rgba(255, 255, 255, 0.16f)); ctx.fill(); }
  ctx.strokeStyle(enabled ? css("#ffe3ad") : rgba(130, 134, 138, 1)); ctx.lineWidth(3); ctx.stroke();
  label(ctx, s, x + w / 2, y + d + h / 2, size, enabled ? WHITE : "#a9adb0", Align::Center, w - 24);
  return hov;
}
}  // namespace UI
}  // namespace WG
