// LOW END: language, cabinet, best results, buttons and the gamepad pointer
#include <SDL3/SDL.h>
#include <cmath>
#include <cstdio>
#include <set>
#include "audio.h"
#include "band.h"
#include "bassin.h"
#include "game.h"
#include "input.h"
#include "states.h"
#include "store.h"

namespace I = Input;

namespace LE {
bool pausedFlag = false, inGame = false;
bool paused() { return pausedFlag; }
void pauseGame() { if (inGame && !pausedFlag) { pausedFlag = true; Band::setPaused(true); A::pauseSong(true); } }
namespace Test {
bool autoplay = false;
bool fakeBass = false;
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

/* ---------- music ---------- */
namespace Music {
std::string pcName(int pc, bool flat) {
  pc = ((pc % 12) + 12) % 12;
  static const char* EN_S[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  static const char* EN_F[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
  static const char* DE_S[12] = {"C", "Cis", "D", "Dis", "E", "F", "Fis", "G", "Gis", "A", "B", "H"};
  static const char* DE_F[12] = {"C", "Des", "D", "Es", "E", "F", "Ges", "G", "As", "A", "B", "H"};
  return Lang::de() ? (flat ? DE_F[pc] : DE_S[pc]) : (flat ? EN_F[pc] : EN_S[pc]);
}
std::string noteName(int midi, bool octave) { return pcName(midi, Store::getBool("flats", false)) + (octave ? std::to_string(midi / 12 - 1) : ""); }
const char* intervalName(int s) {
  static const char* EN[13] = {"unison", "minor second", "major second", "minor third", "major third", "fourth", "tritone", "fifth", "minor sixth", "major sixth", "minor seventh", "major seventh", "octave"};
  static const char* DE[13] = {"Prime", "kleine Sekunde", "große Sekunde", "kleine Terz", "große Terz", "Quarte", "Tritonus", "Quinte", "kleine Sexte", "große Sexte", "kleine Septime", "große Septime", "Oktave"};
  s = std::clamp(s, 0, 12);
  return L(EN[s], DE[s]);
}
int stringCount() { return look().five ? 5 : 4; }
int openString(int s) { static const int O5[5] = {23, 28, 33, 38, 43}; return look().five ? O5[s] : O5[s + 1]; }
int midiAt(int s, int fret) { return openString(s) + fret; }
}  // namespace Music

/* ---------- the player's bass ---------- */
static BassLook theLook; static bool lookLoaded = false;
BassLook& look() {
  if (!lookLoaded) {
    lookLoaded = true;
    theLook.shape = (int)Store::getNum("bassShape", 0); theLook.color = (int)Store::getNum("bassColor", 0);
    theLook.guard = (int)Store::getNum("bassGuard", 0); theLook.board = (int)Store::getNum("bassBoard", 0);
    theLook.five = Store::getBool("bassFive", false);
  }
  return theLook;
}
void saveLook() {
  Store::set("bassShape", (double)theLook.shape); Store::set("bassColor", (double)theLook.color);
  Store::set("bassGuard", (double)theLook.guard); Store::set("bassBoard", (double)theLook.board); Store::setBool("bassFive", theLook.five);
}
static const Rgb COLORS[] = {{200, 40, 40}, {20, 20, 22}, {236, 232, 220}, {40, 90, 190}, {120, 190, 160}, {230, 120, 40},
                             {150, 60, 170}, {230, 200, 40}, {90, 140, 60}, {240, 120, 170}, {70, 200, 220}, {176, 120, 60}};
static const char* COL_EN[] = {"cherry red", "black", "olympic white", "lake blue", "seafoam green", "fiesta orange", "purple", "taxi yellow", "olive", "bubblegum", "turquoise", "sunburst"};
static const char* COL_DE[] = {"Kirschrot", "Schwarz", "Olympiaweiß", "Seeblau", "Meeresgrün", "Fiesta-Orange", "Violett", "Taxigelb", "Oliv", "Kaugummirosa", "Türkis", "Sunburst"};
static const int COL_NEEDS[] = {0, 0, 0, 3, 6, 10, 15, 20, 25, 32, 40, 50};
Rgb bassColor(int i) { return COLORS[std::clamp(i, 0, 11)]; }
const char* colorName(int i) { i = std::clamp(i, 0, 11); return L(COL_EN[i], COL_DE[i]); }
int colorCount() { return 12; }
int colorNeeds(int i) { return COL_NEEDS[std::clamp(i, 0, 11)]; }
int shapeNeeds(int i) { static const int N[4] = {0, 8, 18, 30}; return N[std::clamp(i, 0, 3)]; }

/* ---------- stars and the career ---------- */
void bestStars(int game, int level, int st) {
  std::string k = "stars" + std::to_string(game) + "_" + std::to_string(level);
  if (st > Store::getNum(k, 0)) Store::set(k, (double)st);
}
int stars(int game, int level) { return (int)Store::getNum("stars" + std::to_string(game) + "_" + std::to_string(level), 0); }
int totalStars() { int n = 0; for (int g = 0; g < GAMES; g++) for (int l = 0; l < 8; l++) n += stars(g, l); for (size_t v = 0; v < venues().size(); v++) n += gigStars((int)v); return n + (int)Store::getNum("testStars", 0); }
const std::vector<Venue>& venues() {
  static const std::vector<Venue> V = {
    {"The rehearsal room", "Der Proberaum", "title", 0},
    {"The school party", "Das Schulfest", "school", 6},
    {"The youth centre", "Das Jugendzentrum", "youth", 15},
    {"The rock club", "Der Rockclub", "club", 28},
    {"The town festival", "Das Stadtfest", "cityfest", 42},
    {"The big festival", "Das große Festival", "festival", 60},
  };
  return V;
}
int venueReached() { int s = totalStars(), r = 0; for (size_t i = 0; i < venues().size(); i++) if (s >= venues()[i].needs) r = (int)i; return r; }
int gigStars(int v) { return (int)Store::getNum("gig" + std::to_string(v), 0); }
bool gigPlayed(int v) { return gigStars(v) > 0; }
void setGigPlayed(int v, int st) { if (st > gigStars(v)) Store::set("gig" + std::to_string(v), (double)st); }

const char* gameName(int g) {
  static const char* EN[GAMES] = {"Lock In", "Root Notes", "Walk the Line", "Fretboard Rush", "Ear Trainer", "Pedalboard", "Soundcheck"};
  static const char* DE[GAMES] = {"Lock In", "Grundtöne", "Walk the Line", "Griffbrett-Rallye", "Gehörbildung", "Pedalboard", "Soundcheck"};
  return L(EN[g], DE[g]);
}
const char* gameSong(int g) {
  static const char* S[GAMES] = {"", "", "", "rush", "", "", ""};
  return S[g];
}

/* ---------- notes from the real bass ---------- */
std::vector<Played> playedNotes() {
  std::vector<Played> v;
  BassIn::Note n;
  while (BassIn::pop(n)) v.push_back({Band::beatAtFrame(n.frame), n.midi});
  return v;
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
// the font size at which a text fits into a width; test runs with LE_CHECK_TEXT=1 report every text that had to shrink
float fit(Canvas& ctx, const std::string& s, float maxW, float size, int weight, const char* what) {
  ctx.font(weight, size, Family::Sans);
  float w = (float)ctx.measureText(s);
  if (w <= maxW || w <= 0) return size;
  float k = maxW / w;
  static std::set<std::string> told;
  if (SDL_getenv("LE_CHECK_TEXT") && told.insert(s).second)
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
}  // namespace LE
