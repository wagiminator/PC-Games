// COLD BEARING: text, buttons and the pointer of the gamepad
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

namespace CB {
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
std::string clockText(float t) { char b[16]; std::snprintf(b, sizeof b, "%02d:%02d", (int)t / 60, (int)t % 60); return b; }
std::string deg(float d) { char b[16]; std::snprintf(b, sizeof b, "%03d°", (int)std::lround(Sea::norm(d)) % 360); return b; }

namespace UI {
bool inRect(float mx, float my, float x, float y, float w, float h) { return mx >= x && mx <= x + w && my >= y && my <= y + h; }
static void report(const char* what, const std::string& s, float over) {
  static std::set<std::string> told;
  if (SDL_getenv("CB_CHECK_TEXT") && told.insert(s).second) std::fprintf(stderr, "TEXT %s smaller by %.0f%%: \"%s\"\n", what, over * 100, s.c_str());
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
  fit(ctx, s, maxW, size, 600, Family::Display);
  ctx.textAlign(align); ctx.textBaseline(Baseline::Middle); ctx.fillStyle(color); ctx.fillText(s, x, y);
}
float box(Canvas& ctx, const std::string& s, float x, float y, float w, float h, float size, const char* color, Align align, int weight, bool middle) {
  std::vector<std::string> ls;
  float sz = size, lh = 0;
  for (;;) {
    ls.clear(); lh = sz * 1.3f;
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
void panel(Canvas& ctx, float x, float y, float w, float h, float r) {
  ctx.beginPath(); ctx.roundRect(x, y, w, h, r);
  ctx.fillStyle(rgba(9, 14, 16, 0.93f)); ctx.fill();
  ctx.strokeStyle(rgba(242, 169, 59, 0.35f)); ctx.lineWidth(1.5); ctx.stroke();
}

/* ---------- buttons: drawn and registered during draw, answered during the next input ---------- */
struct Reg { int id; float x, y, w, h; bool enabled; };
static std::vector<Reg> last, cur;
static int focusId = -1, mainId = -1, mainNow = -1;
bool padUsed = false;
void beginFrame() { last.swap(cur); cur.clear(); mainId = mainNow; mainNow = -1; }
void region(int id, float x, float y, float w, float h, bool en) { cur.push_back({id, x, y, w, h, en}); }
void focus(int id) { focusId = id; }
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
  if (I::lastDevice == "keyboard" && Main::state != "room") for (auto& r : cur) if (r.id == focusId && r.enabled) {
    ctx.beginPath(); ctx.roundRect(r.x - 4, r.y - 4, r.w + 8, r.h + 8, 9); ctx.strokeStyle(AMBER); ctx.lineWidth(2.5); ctx.stroke();
    break;
  }
  if (I::pads.empty() || !padUsed || I::lastDevice != "mouse") return;
  float x = I::mouse.x, y = I::mouse.y;
  ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + 4, y + 22); ctx.lineTo(x + 10, y + 15); ctx.lineTo(x + 20, y + 17); ctx.closePath();
  ctx.fillStyle(CREAM); ctx.fill(); ctx.strokeStyle(INK); ctx.lineWidth(2.5); ctx.lineJoin(BL_STROKE_JOIN_ROUND); ctx.stroke();
}
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& s, int style, bool enabled, float size, const std::string& hint, bool lit) {
  region(id, x, y, w, h, enabled);
  if (style == PRIMARY && enabled) mainNow = id;
  bool hov = enabled && hovered() == id;
  BLRgba32 top = css("#2c3a3d"), bottom = css("#1b2527"); const char* fg = CREAM; BLRgba32 edge = css("#465558");
  if (style == PRIMARY) { top = css("#d98f2b"); bottom = css("#a9641a"); fg = "#170f05"; edge = css("#f5c06a"); }
  if (style == ALERT) { top = css("#a53322"); bottom = css("#701c12"); edge = css("#e0654e"); }
  if (style == QUIET) { top = css("#1a2325"); bottom = css("#141b1d"); }
  if (lit) { top = css("#6d4a16"); bottom = css("#46300f"); edge = css(AMBER); }
  if (!enabled) { top = css("#182022"); bottom = css("#141b1d"); fg = "#5a6764"; edge = css("#2a3537"); }
  ctx.beginPath(); ctx.roundRect(x, y + 2, w, h, 6); ctx.fillStyle(rgba(0, 0, 0, 0.45f)); ctx.fill();
  ctx.beginPath(); ctx.roundRect(x, y, w, h, 6);
  ctx.fillStyle(linear(0, y, 0, y + h).stop(0, top).stop(1, bottom)); ctx.fill();
  if (hov) { ctx.fillStyle(rgba(255, 255, 255, 0.10f)); ctx.fill(); }
  ctx.strokeStyle(edge); ctx.lineWidth(hov ? 2 : 1.3); ctx.stroke();
  if (hint.empty()) label(ctx, s, x + w / 2, y + h / 2 + 1, size, fg, Align::Center, w - 16);
  else {
    label(ctx, s, x + 12, y + h / 2 + 1, size, fg, Align::Left, w - 74);
    text(ctx, hint, x + w - 10, y + h / 2 + 1, 13, enabled ? (style == PRIMARY ? "#3b2408" : DIM) : "#4a5553", Align::Right, 600, 52);
  }
  return hov;
}
}  // namespace UI
}  // namespace CB
