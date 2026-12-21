// GEOSCOPE: language, cabinet, best results, buttons and the gamepad pointer
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <set>
#include "audio.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace GEO {
bool pausedFlag = false, inGame = false;
bool paused() { return pausedFlag; }
void pauseGame() { if (inGame && !pausedFlag) pausedFlag = true; }
namespace Test {
bool autoplay = false;
int level = -1;
std::function<std::string()> info;
}

/* ---------- language ---------- */
namespace Lang {
static int lang = -1;  // 0 English, 1 German
bool de() { if (lang < 0) lang = (int)Store::getNum("german", 0); return lang == 1; }
void set(bool g) { lang = g ? 1 : 0; Store::set("german", (double)lang); }
void initFromSystem() {
  if (Store::getNum("german", -1) >= 0) { lang = (int)Store::getNum("german", 0); return; }
  // first start: the language of the system
  int n = 0;
  SDL_Locale** loc = SDL_GetPreferredLocales(&n);
  bool g = false;
  if (loc && n > 0 && loc[0] && loc[0]->language) g = std::string(loc[0]->language) == "de";
  SDL_free(loc);
  set(g);
}
}  // namespace Lang
std::string num(double v, int d) {
  char b[64];
  std::snprintf(b, sizeof b, "%.*f", d, v);
  std::string s = b;
  if (Lang::de()) for (auto& c : s) if (c == '.') c = ',';
  return s;
}

/* ---------- the cabinet ---------- */
namespace Cabinet {
std::string fresh;
bool has(const std::string& id) { return Store::getBool("spec_" + id, false); }
bool add(const std::string& id) {
  if (has(id)) return false;
  Store::setBool("spec_" + id, true);
  fresh = id;
  return true;
}
int count(int kind) { int n = 0; for (auto& s : specs()) if ((kind < 0 || s.kind == kind) && has(s.id)) n++; return n; }
int total(int kind) { int n = 0; for (auto& s : specs()) if (kind < 0 || s.kind == kind) n++; return n; }
}  // namespace Cabinet
void found(const std::string& id) { if (Cabinet::add(id)) A::sfx("found", 0.7f); }
void bestStars(int game, int level, int st) {
  std::string k = "stars" + std::to_string(game) + "_" + std::to_string(level);
  if (st > Store::getNum(k, 0)) Store::set(k, (double)st);
}
int stars(int game, int level) { return (int)Store::getNum("stars" + std::to_string(game) + "_" + std::to_string(level), 0); }

const char* gameName(int g) {
  switch (g) {
    case FIELDLAB: return L("Field Lab", "Bestimmungslabor");
    case MICROSCOPE: return L("Under the Microscope", "Unter dem Mikroskop");
    case LAYERS: return L("Layer Cake", "Schichtkuchen");
    case LAVA: return L("Lava Barrier", "Lavadamm");
    case MAGMA: return L("Magma Kitchen", "Magmaküche");
    case WATCH: return L("Volcano Watch", "Vulkanwache");
    default: return L("Ocean Survey", "Meeresvermessung");
  }
}
const char* gameSong(int g) {
  static const char* S[GAMES] = {"fieldlab", "microscope", "layers", "lava", "magma", "watch", "ocean"};
  return g >= 0 && g < GAMES ? S[g] : "title";
}

/* ---------- buttons ---------- */
namespace UI {
struct Reg { int id; float x, y, w, h; bool enabled; };
static std::vector<Reg> last, cur;
static int focusId = -1;
static bool nav = true;
static bool padUsed = false;
void beginFrame() { last.swap(cur); cur.clear(); }
void clearFrame() { cur.clear(); }
void region(int id, float x, float y, float w, float h) { cur.push_back({id, x, y, w, h, true}); }
static void reg(int id, float x, float y, float w, float h, bool en) { cur.push_back({id, x, y, w, h, en}); }
bool keyNav(bool on) { bool o = nav; nav = on; return o; }
void focus(int id) { focusId = id; }
int hovered() {
  if (padUsed || I::lastDevice == "keyboard") return focusId;
  for (auto it = cur.rbegin(); it != cur.rend(); ++it) if (it->enabled && inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) return it->id;
  for (auto it = last.rbegin(); it != last.rend(); ++it) if (it->enabled && inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) return it->id;
  return -1;
}
static const Reg* byId(int id) { for (auto& r : last) if (r.id == id) return &r; return nullptr; }
int clicked() {
  // the pointer
  if (I::mouse.clicked) {
    for (auto it = last.rbegin(); it != last.rend(); ++it)
      if (it->enabled && inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) { focusId = it->id; return it->id; }
    return -1;
  }
  if (I::mouse.moved && I::lastDevice == "mouse") { padUsed = false; for (auto it = last.rbegin(); it != last.rend(); ++it) if (it->enabled && inRect(I::mouse.x, I::mouse.y, it->x, it->y, it->w, it->h)) { focusId = it->id; break; } }
  if (!nav || last.empty()) return -1;
  // the keyboard: arrows move the focus to the nearest button in that direction, Enter presses it
  const Reg* f = byId(focusId);
  int dx = 0, dy = 0;
  if (I::rep.count("ArrowLeft")) dx = -1;
  if (I::rep.count("ArrowRight")) dx = 1;
  if (I::rep.count("ArrowUp")) dy = -1;
  if (I::rep.count("ArrowDown")) dy = 1;
  if (dx || dy) {
    if (!f) { for (auto& r : last) if (r.enabled) { focusId = r.id; break; } }
    else {
      float cx = f->x + f->w / 2, cy = f->y + f->h / 2, best = 1e9; int bi = -1;
      for (auto& r : last) {
        if (!r.enabled || r.id == f->id) continue;
        float ox = r.x + r.w / 2 - cx, oy = r.y + r.h / 2 - cy;
        float along = ox * dx + oy * dy;
        if (along <= 4) continue;
        float across = std::fabs(dx ? oy : ox);
        float score = along + across * 2.5f;
        if (score < best) { best = score; bi = r.id; }
      }
      if (bi >= 0) { focusId = bi; A::sfx("move", 0.5f); }
    }
  }
  if ((I::pressed.count("Enter") || I::pressed.count("NumpadEnter")) && f && f->enabled) return f->id;
  return -1;
}
void padPointer(float dt) {
  // the first gamepad's left stick moves the pointer; A is a click (the D-pad stays for menus)
  if (I::pads.empty()) return;
  const auto& p = I::pads[0];
  float ax = std::fabs(p.axes[0]) > 0.18f ? p.axes[0] : 0, ay = std::fabs(p.axes[1]) > 0.18f ? p.axes[1] : 0;
  if (ax || ay) {
    float sp = 620 * dt;
    I::mouse.x = U::clamp(I::mouse.x + ax * std::fabs(ax) * sp, 0, W);
    I::mouse.y = U::clamp(I::mouse.y + ay * std::fabs(ay) * sp, 0, H);
    I::mouse.moved = true; I::mouse.inside = true;
    I::lastDevice = "mouse";
    padUsed = true;
  }
  if (p.pressed.count(0)) { I::mouse.clicked = true; I::mouse.buttons |= 1; padUsed = true; I::lastDevice = "mouse"; }
  else if (!p.buttons[0] && padUsed) I::mouse.buttons &= ~1;
  if (p.pressed.count(2)) I::mouse.rclicked = true;
}
void cursor(Canvas& ctx) {
  if (I::pads.empty() || !padUsed) return;
  float x = I::mouse.x, y = I::mouse.y;
  ctx.save();
  ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(x + 4, y + 20); ctx.lineTo(x + 9, y + 14); ctx.lineTo(x + 18, y + 16); ctx.closePath();
  ctx.fillStyle("#ffffff"); ctx.fill(); ctx.strokeStyle("rgba(20,20,20,0.9)"); ctx.lineWidth(2); ctx.stroke();
  ctx.restore();
}
// the font size at which a text fits into a width; test runs with GEO_CHECK_TEXT=1 report every text that had to shrink
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight, const char* what) {
  ctx.font(weight, size, Family::Sans);
  float w = (float)ctx.measureText(s);
  if (w <= maxW || w <= 0) return size;
  float k = maxW / w;
  static std::set<std::string> told;
  if (SDL_getenv("GEO_CHECK_TEXT") && told.insert(s).second)
    std::fprintf(stderr, "TEXT %s too wide by %.0f%%: \"%s\" (%.0f > %.0f)\n", what, (1 / k - 1) * 100, s.c_str(), w, maxW);
  return size * std::max(0.72f, k);
}
bool button(Canvas& ctx, int id, float x, float y, float w, float h, const std::string& label, int style, bool enabled, float size) {
  reg(id, x, y, w, h, enabled);
  bool hov = enabled && hovered() == id;
  ctx.save();
  float r = std::min(h / 2, 14.f);
  BLRgba32 bg, line;
  const char* fg = "#ffffff";
  switch (style) {
    case PRIMARY: bg = hov ? rgba(255, 170, 70, 0.98f) : rgba(232, 128, 44, 0.95f); line = rgba(255, 226, 180, 0.9f); break;
    case QUIET: bg = hov ? rgba(255, 255, 255, 0.22f) : rgba(255, 255, 255, 0.08f); line = rgba(255, 255, 255, 0.35f); break;
    case TOGGLE_ON: bg = hov ? rgba(80, 180, 170, 0.98f) : rgba(46, 140, 132, 0.95f); line = rgba(200, 255, 245, 0.9f); break;
    case CHOICE: bg = hov ? rgba(70, 92, 120, 0.95f) : rgba(40, 54, 74, 0.9f); line = rgba(170, 200, 230, 0.6f); break;
    default: bg = hov ? rgba(72, 84, 100, 0.96f) : rgba(36, 42, 52, 0.9f); line = rgba(220, 226, 236, 0.5f); break;
  }
  if (!enabled) { bg = rgba(40, 40, 44, 0.5f); line = rgba(160, 160, 160, 0.3f); fg = "#8a8a8a"; }
  ctx.fillStyle(bg); ctx.beginPath(); ctx.roundRect(x, y, w, h, r); ctx.fill();
  ctx.strokeStyle(line); ctx.lineWidth(hov ? 2.5 : 1.5); ctx.stroke();
  size = fit(ctx, label, w - 16, size, 800, "button");
  ctx.font(800, size, Family::Sans); ctx.textAlign(Align::Center); ctx.textBaseline(Baseline::Middle);
  ctx.fillStyle(fg); ctx.fillText(label, x + w / 2, y + h / 2 + 1);
  ctx.restore();
  return hov;
}
}  // namespace UI
}  // namespace GEO
