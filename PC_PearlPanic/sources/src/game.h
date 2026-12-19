// PEARL PANIC (native): the game – drawing helpers, the worlds and levels, the simulation, the sprites and the screens.
// One header for the modules that port js/draw.js, levels.js, game.js, sprites.js, play.js and ui.js.
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace PP {
using U::H;
using U::W;
using Str = std::string;
using Strs = std::vector<std::string>;

/* ================= drawing helpers (draw.js) ================= */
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
  Str label, id;
  bool back = false, disabled = false, custom = false, focusable = false, on = false;
  const char* color = nullptr;
  float size = 0;
  int idx = -1;
  std::function<void()> act;
};
namespace C {
extern const char *ink, *paper, *cream, *gold, *red, *dim, *faint, *panel, *panelD, *blue, *green, *coral;
}
namespace D {
void circle(Canvas& c, double x, double y, double r, Col fill, Col stroke = nullptr, double lw = 3);
void ellipse(Canvas& c, double x, double y, double rx, double ry, Col fill, Col stroke = nullptr, double lw = 3, double rot = 0);
void rr(Canvas& c, double x, double y, double w, double h, double r, Col fill, Col stroke = nullptr, double lw = 3);
void line(Canvas& c, double x0, double y0, double x1, double y1, Col col, double lw = 3);
struct TextOpt { int weight = 0; bool head = false; double lw = 0; Col oc = nullptr; Baseline base = Baseline::Middle; };
TextOpt head(double lw = 0);
TextOpt body(double lw = 0, int weight = 0);
void text(Canvas& c, const Str& s, double x, double y, double size, Col col, Align align = Align::Left, TextOpt opt = {});
Strs wrap(Canvas& c, const Str& s, double size, double w, int weight = 700);
double para(Canvas& c, const Str& s, double x, double y, double size, double w, Col col, double lh = 1.3, int weight = 700);
struct PanelOpt { const char* fill = nullptr; Str title; double tsize = 36; const char* tcol = nullptr; };
void panel(Canvas& c, double x, double y, double w, double h, PanelOpt o = {});
struct BtnOpt { bool disabled = false, on = false; const char* color = nullptr; float size = 0; };
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o = {});
BLRgba32 mix(BLRgba32 c, double k);
inline BLRgba32 mix(const char* hex, double k) { return mix(css(hex), k); }
void slider(Canvas& c, double x, double y, double w, double v, const Str& label, bool hover);
void hand(Canvas& c, double x, double y);
void reticle(Canvas& c, double x, double y, Col col = "#fff");
// the game's mouse pointer (also the hardware cursor): size in logical pixels with its shadow, tip at (0, 0)
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
using Poly = std::vector<BLPoint>;
Poly ellipsePoly(double cx, double cy, double rx, double ry, double rot = 0, int n = 48);
Poly clipConvex(const Poly& subject, const Poly& clip);
void fillPoly(Canvas& c, const Poly& p);
}  // namespace D

/* ================= worlds and levels (levels.js) ================= */
struct World { Str id, name, song; const char* sky[2]; const char* sand; const char* groove[2]; Str deco; };
extern const std::vector<World> WORLDS;
using Pts = std::vector<std::pair<double, double>>;
struct TrackDef { std::function<Pts()> pts; int count; };
struct Level { int world; Str name; int colors; double speed; double powers = 0.035; double sx, sy; std::vector<TrackDef> tracks; };
extern std::vector<Level> LEVELS;
void initLevels();

/* ================= the simulation (game.js) ================= */
namespace G {
constexpr double DIA = 34;  // pearl diameter (G.D)
extern const char* COLORS[6];
extern const Strs POWERS;
struct Path { std::vector<float> xs, ys; double len = 0; };  // Float32Array in the browser
struct Pos { double x, y, a; };
struct Ball { int c = 0; double d = 0, vd = 0, roll = 0, ins = 0; Str power; bool pop = false; bool from = false; double fromX = 0, fromY = 0; };
struct Track { Path path; std::vector<Ball> balls; int spawned = 0, quota = 0; int rush = 1; Pos end{0, 0, 0}; };
struct Shot { int c; double x, y, vx, vy; bool gone = false; };
struct Fx { Str k; double x, y, vx = 0, vy = 0; bool vel = false; double t = 0, life = 1, r = 0; Str col; };
struct Text { double x, y; Str text; double t = 0; Str col; bool big = false; };
struct Coin { double x, y, t = 0, life = 7; bool got = false; };
struct Over { bool win = false, ace = false, perfect = false, lifeLost = false, out = false; double time = 0, par = 0; int clearBonus = 0, timeBonus = 0, perfectBonus = 0, stars = 0, q = 0; };
struct Shooter { double x, y, ang = -M_PI / 2, kick = 0, cool = 0; int cur = 0, next = 0; };
struct Keep { int score = 0, lives = 3, deaths = 0; };
struct Sim {
  int idx = 0;
  const Level* lv = nullptr;
  const World* world = nullptr;
  std::vector<Track> tracks;
  std::vector<Shot> shots;
  std::vector<Fx> fx;
  std::vector<Text> texts;
  std::vector<Coin> coins;
  int score = 0, lives = 3, deaths = 0, combo = 0, streak = 0;
  double slowT = 0, backT = 0, aimT = 0, t = 0, coinT = 15, danger = 0;
  std::optional<Over> over;
  bool dying = false;
  int dyingTr = -1;
  double dyingT = 0;
  Shooter shooter;
  U::Rng rng{1};
};
extern std::unique_ptr<Sim> s;
struct Ev { int n = 0, combo = 0; Str kind; const Over* over = nullptr; };
extern std::function<void(const Str&, const Ev&)> on;
Sim& start(int idx, std::optional<Keep> keep = std::nullopt);
Pos pos(const Track& tr, double d);
void update(double dt);
void aimAt(double x, double y);
void turn(double d);
void swap();
bool fire();
struct Ray { double x, y, d; bool hit; };
Ray ray(double x, double y, double ang);
double par(const Level& lv);
double progress();
}  // namespace G

/* ================= sprites (sprites.js) ================= */
namespace S {
struct PearlOpt { double scale = 1; Str power; double glow = 0; };
void pearl(Canvas& c, double x, double y, int ci, double roll = 0, const PearlOpt& o = {});
void symbol(Canvas& c, int ci, double s = 1);
void powerIcon(Canvas& c, const Str& kind, double x, double y, double s = 1);
extern const std::map<Str, Str> POWER_NAME;
struct PufferOpt { double t = 0, kick = 0; int cur = -1, next = -1; bool blink = false; };
void puffer(Canvas& c, double x, double y, double ang, const PufferOpt& o = {});
void clam(Canvas& c, double x, double y, double ang, double open, double t);
void spout(Canvas& c, double x, double y, double ang);
void coin(Canvas& c, double x, double y, double t, double fade);
struct WorldOpt { bool noBubbles = false; };
void world(Canvas& c, const World& w, double t, const WorldOpt& o = {});
void tracks(Canvas& c, const G::Sim& s);
void resetTracks();
void initDeco();
}  // namespace S

/* ================= the screens (play.js, ui.js) ================= */
namespace UI {
void init();
void pausePlay();
bool paused();         // the pause menu, or the options or help opened from it
bool cursorHidden();   // the level screen draws its own aiming cursor
std::optional<Btn> runButtons(const std::vector<Btn>& btns, bool nav = true);
void drawButtons(Canvas& c, const std::vector<Btn>& btns);
void navigate(const std::vector<Btn>& btns);
void backdrop(Canvas& c, double dark = 0.25, int world = 0);
void decoUpdate(double dt);
}  // namespace UI

namespace Test {
extern bool autoOn;
void frame();
Str info();
void scene(int n);
}  // namespace Test
}  // namespace PP
