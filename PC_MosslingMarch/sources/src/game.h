// MOSSLING MARCH (native): the game – drawing helpers, terrain, the simulation, sprites, the levels and the screens.
// One header for the modules that port js/draw.js, terrain.js, game.js, sprites.js, levels.js, play.js and ui.js.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace ML {
using U::H;
using U::W;
using Str = std::string;
using Strs = std::vector<std::string>;

/* ================= drawing helpers (draw.js) ================= */
// a colour that may be absent (null in the browser version)
struct Col {
  bool on = false;
  BLRgba32 v{0};
  Col() = default;
  Col(std::nullptr_t) {}
  Col(const char* s) : on(s != nullptr), v(s ? css(s) : BLRgba32(0)) {}
  Col(const Str& s) : on(!s.empty()), v(s.empty() ? BLRgba32(0) : css(s)) {}
  Col(BLRgba32 c) : on(true), v(c) {}
};
struct Btn {
  float x = 0, y = 0, w = 0, h = 0;
  Str label, id, skill;
  bool back = false, disabled = false, custom = false, focusable = false, on = false, hold = false;
  const char* color = nullptr;
  const char* dark = nullptr;
  float size = 0;
  int lvl = -1;
  std::function<void()> act;
};
namespace C {
extern const char *cream, *ink, *wood, *woodD, *woodL, *leaf, *leafD, *leafL, *gold, *red, *dim, *faint, *sky;
}
namespace D {
void circle(Canvas& c, float x, float y, float r, Col fill, Col stroke = nullptr, float lw = 3);
void rr(Canvas& c, float x, float y, float w, float h, float r, Col fill, Col stroke = nullptr, float lw = 3);
void line(Canvas& c, float x0, float y0, float x1, float y1, Col col, float lw = 3);
struct TextOpt { int weight = 600; float lw = 0; const char* oc = nullptr; Baseline base = Baseline::Middle; };
TextOpt w(int weight, float lw = 0, const char* oc = nullptr);
void text(Canvas& c, const Str& s, float x, float y, float size, Col col, Align align = Align::Left, TextOpt opt = {});
float measure(Canvas& c, const Str& s, float size, int weight = 600);
Strs wrap(Canvas& c, const Str& s, float size, float w, int weight = 500);
float para(Canvas& c, const Str& s, float x, float y, float size, float w, Col col, float lh = 1.32f, int weight = 500);
void board(Canvas& c, float x, float y, float w, float h, const Str& title = "", float tsize = 30);
struct BtnOpt { bool disabled = false, on = false; const char* color = nullptr; const char* dark = nullptr; float size = 0; };
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o = {});
void slider(Canvas& c, float x, float y, float w, float v, const Str& label, bool hover);
void hand(Canvas& c, float x, float y);
// the pointer: as hardware cursor for the mouse (larger than the system's), drawn by the game for keyboard and gamepad
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
void crosshair(Canvas& c, float x, float y, bool hot);
// a convex polygon clipped by another convex polygon (Blend2D clips to rectangles only)
using Poly = std::vector<BLPoint>;
Poly ellipsePoly(double cx, double cy, double rx, double ry, double rot = 0, double a0 = 0, double a1 = 6.283185307179586, int n = 48);
Poly clipConvex(const Poly& subject, const Poly& clip);
void fillPoly(Canvas& c, const Poly& p);
}  // namespace D

/* ================= terrain (terrain.js) ================= */
namespace T {
constexpr int H = 180, R = 3;
enum M : uint8_t { EMPTY = 0, EARTH = 1, STEEL = 2, ONE_L = 3, ONE_R = 4, BRICK = 5 };
struct Theme {
  Str name;
  int earth[3][3], top[2][3], deep[3], rock[2][3];
  const char* sky[2];
  const char* hills[2];
  int brick[3];
};
const Theme& theme(const Str& name);
float vnoise(float x, float y, float sc, int s);
struct Op { Str k; std::vector<float> a; std::vector<float> pts; Str m; };
struct Level;
struct Terrain {
  int w = 0, h = H;
  std::vector<uint8_t> type;
  const Theme* th = nullptr;
  int seed = 1;
  std::vector<uint32_t> px;  // colour per cell (0xAABBGGRR as in the browser's Uint32 view)
  std::vector<float> occ;
  Img img;                   // R×R pixels per cell
  bool dirty = false;
  int dx0 = 0, dy0 = 0, dx1 = 0, dy1 = 0;
  struct Decor { int x, y; float k, size; };
  bool hasDecor = false;
  std::vector<Decor> decor;
};
std::unique_ptr<Terrain> create(const Level& lv);
int get(const Terrain& t, int x, int y);
inline bool solid(const Terrain& t, int x, int y) { return get(t, x, y) != EMPTY; }
int erase(Terrain& t, int x, int y, int dir);
void addBrick(Terrain& t, int x, int y);
bool blocked(const Terrain& t, int x0, int y0, int x1, int y1, int dir);
void flush(Terrain& t);
}  // namespace T

/* ================= the levels (levels.js) ================= */
struct Hazard { int x, y, w, h; Str kind; };
struct SolStep { Str skill; int x; int dir = 0; Str st; int n = 1; int tol = 0; int y = -1; int ytol = 0; int after = 0; };
namespace T {
struct Level {
  Str name, theme, tip;
  int w = 640, count = 10, need = 8, rate = 50, time = 300, seed = 1, dir = 0, wind = 0;
  std::map<Str, int> skills;
  int ex = 0, ey = 0, edir = 0;  // entrance
  int xx = 0, xy = 0;            // exit
  std::vector<Hazard> hazards;
  std::vector<Op> ops;
  std::vector<SolStep> sol;
};
}  // namespace T
using Level = T::Level;
extern std::vector<Level> LEVELS;
void initLevels();

/* ================= the simulation (game.js) ================= */
namespace G {
constexpr float TICK = 1.f / 16;
extern const Strs SKILLS;
struct Moss {
  int id = 0, x = 0, y = 0, dir = 1;
  Str st = "fall";
  int t = 0, fall = 0, bomb = -1, bricks = 0, anim = 0;
  bool climb = false, flt = false;
  Str hz;
};
struct Fx { float x, y, vx, vy; int life; const char* col; bool dirt; };
struct Over { bool win = false; int saved = 0; bool timeUp = false, gaveUp = false; };
struct Sim {
  const Level* lv = nullptr;
  std::unique_ptr<T::Terrain> t;
  std::vector<std::shared_ptr<Moss>> ms;
  int tick = 0, released = 0, saved = 0, nextId = 1, rate = 50, minRate = 50, relT = 0, hatch = 0, used = 0;
  float time = 300;
  std::map<Str, int> skills;
  bool nuke = false;
  bool over = false;
  Over res;
  std::vector<Fx> fx;
  std::function<void(const Str&, Moss*, int)> on;  // event type, mossling, number (bricks left)
  std::function<void(Sim&)> afterTick;              // test runs: the autopilot
};
std::shared_ptr<Sim> start(const Level& lv);
int interval(int rate);
void update(Sim& s);
bool gone(const Str& st);
bool canAssign(const Moss* m, const Str& skill);
bool assign(Sim& s, Moss* m, const Str& skill);
void setRate(Sim& s, int r);
void nuke(Sim& s);
Moss* pick(Sim& s, float cx, float cy, const Str& skill);
int alive(const Sim& s);
}  // namespace G

/* ================= sprites (sprites.js) ================= */
namespace S {
constexpr int SZ = 24, AX = 12, AY = 20;
const Img& frame(const Str& pose, int n, int dir);
std::pair<Str, int> pose(const G::Moss& m);
void hatch(Canvas& c, float x, float y, float open, const Str& theme);
void door(Canvas& c, float x, float y, float t);
}  // namespace S

/* ================= the play field and the screens (play.js, ui.js) ================= */
namespace View {
constexpr float SC = 3, FH = 540, VIEW = W / SC;
struct Opt { bool whole = false; };
void drawWorld(Canvas& c, G::Sim& s, float cam, float t, Opt o = {});
}
extern const std::map<Str, Str> SKILL_NAME, SKILL_LABEL;
namespace G {
extern std::shared_ptr<Sim> cur;  // the level being played (the browser's G.s; the menu backdrop has a simulation of its own)
}
namespace UI {
void init();
void pausePlay();
bool playActive();  // the play state without its pause menu
bool fromPlay();    // options or help were opened from the pause menu
bool paused();      // the game is paused: its menu or pause, or options or help opened from the menu (the screen saver may run)
void reopenMenu();  // back from the options to the pause menu
std::optional<Btn> runButtons(const std::vector<Btn>& btns);
void drawButtons(Canvas& c, const std::vector<Btn>& btns);
void backdrop(Canvas& c, float dark);
void demoUpdate(float dt);
}  // namespace UI

namespace Test {
extern bool autoOn;
void frame();  // once per frame in test runs: attaches the autopilot, moves on from the screens between levels
Str info();
void scene(int level);
void solveAll();
}  // namespace Test
}  // namespace ML
