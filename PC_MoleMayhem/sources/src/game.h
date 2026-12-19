// MOLE MAYHEM (native): the game – drawing helpers, the island, the moles, the simulation, the computer players
// and the screens. One header for the modules that port js/draw.js, terrain.js, moles.js, game.js, ai.js, play.js and ui.js.
#pragma once
#include <climits>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace MM {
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
  Str label, id;
  bool back = false, disabled = false, custom = false, focusable = false, on = false;
  const char* color = nullptr;
  float size = 0;
  std::function<void()> act;
};
namespace C {
extern const char *ink, *paper, *cream, *gold, *red, *dim, *faint, *panel, *panelD, *blue, *green;
}
namespace D {
extern const char* TEAM[4];
extern const char* TEAM_D[4];
extern const char* TEAM_NAME[4];
void circle(Canvas& c, double x, double y, double r, Col fill, Col stroke = nullptr, double lw = 3);
void ellipse(Canvas& c, double x, double y, double rx, double ry, Col fill, Col stroke = nullptr, double lw = 3, double rot = 0);
void rr(Canvas& c, double x, double y, double w, double h, double r, Col fill, Col stroke = nullptr, double lw = 3);
void line(Canvas& c, double x0, double y0, double x1, double y1, Col col, double lw = 3);
struct TextOpt { int weight = 800; bool head = false; double lw = 0; Col oc = nullptr; Baseline base = Baseline::Middle; };
TextOpt head(double lw = 0, int weight = 400);
TextOpt body(double lw = 0, int weight = 800);
void text(Canvas& c, const Str& s, double x, double y, double size, Col col, Align align = Align::Left, TextOpt opt = {});
double measure(Canvas& c, const Str& s, double size, int weight = 800, bool head = false);
Strs wrap(Canvas& c, const Str& s, double size, double w, int weight = 700);
double para(Canvas& c, const Str& s, double x, double y, double size, double w, Col col, double lh = 1.3, int weight = 700);
struct PanelOpt { const char* fill = nullptr; Str title; double tsize = 34; const char* tcol = nullptr; };
void panel(Canvas& c, double x, double y, double w, double h, PanelOpt o = {});
struct BtnOpt { bool disabled = false, on = false; const char* color = nullptr; float size = 0; };
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o = {});
BLRgba32 mix(const char* hex, double k);
BLRgba32 hsl(double h, double s, double l);
void slider(Canvas& c, double x, double y, double w, double v, const Str& label, bool hover);
void hand(Canvas& c, double x, double y);
// the game's mouse pointer (also the hardware cursor): size in logical pixels with its shadow, tip at (0, 0)
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 28, POINTER_H = 38;
void reticle(Canvas& c, double x, double y, const char* col = "#fff");
// a convex polygon clipped by another convex polygon (Blend2D clips to rectangles only)
using Poly = std::vector<BLPoint>;
Poly ellipsePoly(double cx, double cy, double rx, double ry, double rot = 0, int n = 48);
Poly clipConvex(const Poly& subject, const Poly& clip);
void fillPoly(Canvas& c, const Poly& p);
}  // namespace D

/* ================= the island (terrain.js) ================= */
namespace T {
constexpr int W = 2400, H = 1000, SEA = 930;
struct Theme {
  Str name;
  int top[2][3], body[3][3], edge[3], stone[3];
  const char* sky[2];
  const char* far;
  const char* mid;
  const char* water[2];
  int girder[3];
  bool lava = false;
};
extern const Strs THEME_IDS;
const Theme& theme(const Str& id);
double vnoise(double x, double y, double sc, double s);
struct Terrain {
  int w = W, h = H;
  std::vector<uint8_t> solid;  // 0 air, 1 ground, 2 girder
  const Theme* theme = nullptr;
  Str themeId;
  double seed = 1;
  std::vector<uint32_t> px;  // colour per pixel (0xAABBGGRR as in the browser's Uint32 view of the image data)
  Img img;
  bool dirty = false;
  int dx0 = 0, dy0 = 0, dx1 = 0, dy1 = 0;
};
struct GenOpt { double seed = 1; Str theme = "meadow", style = "islands"; int tries = 0; };
std::unique_ptr<Terrain> generate(GenOpt o);
bool solid(const Terrain& t, double x, double y);
int carve(Terrain& t, double cx, double cy, double r);
void girder(Terrain& t, double x0, double y0, double x1, double y1, double thick = 8);
bool free(const Terrain& t, double x, double y, double r);
struct Vec { double x, y; };
Vec normal(const Terrain& t, double x, double y);
void flush(Terrain& t);
}  // namespace T

/* ================= the simulation of one match (game.js) ================= */
namespace G {
constexpr double GRAV = 430;
constexpr int INF = INT_MAX;  // Infinity: weapons without limit
struct Weapon { Str name; bool aim = false, charge = false, target = false, fuse = false, wind = false, free = false; int count = 1, shots = 0; };
extern const std::map<Str, Weapon> WEAPONS;
extern const Strs WEAPON_ORDER, MOLE_NAMES;
struct Team;
struct Mole {
  int id = 0, team = 0, col = 0;
  Str name;
  double x = 0, y = 0, vx = 0, vy = 0;
  int hp = 100, dir = 1, dmg = 0, shown = 100;
  Str st = "air";
  double t = 0, fallY = 0, walkAcc = 0, sink = 0, fuel = 0;
  bool dead = false, walking = false, jetUp = false;
  int ropeSwing = 0, jetX = 0;
};
struct Pt { double x, y; };
struct Obj {
  int id = 0;
  Str type, kind;
  double x = 0, y = 0, vx = 0, vy = 0, age = 0;
  double fuseT = -1, armT = 0, burn = -1;  // -1: not set (undefined in the browser version)
  int hp = 0, owner = 0;
  bool rest = false, armed = false, chute = false, gone = false;
  std::optional<Pt> target;
};
using MoleP = std::shared_ptr<Mole>;
using ObjP = std::shared_ptr<Obj>;
// what the camera follows: a mole, an object or a point
struct Focus {
  MoleP m;
  ObjP o;
  bool pt = false;
  double x = 0, y = 0, hold = -1e9;  // hold: -1e9 = not set
  bool empty() const { return !m && !o && !pt; }
  bool gone() const { return o && o->gone; }
  double fx() const { return m ? m->x : o ? o->x : x; }
  double fy() const { return m ? m->y : o ? o->y : y; }
  bool hasHold() const { return pt && hold > -1e8; }
  static Focus of(const MoleP& m) { Focus f; f.m = m; return f; }
  static Focus of(const ObjP& o) { Focus f; f.o = o; return f; }
  static Focus point(double x, double y, double hold = -1e9) { Focus f; f.pt = true; f.x = x; f.y = y; f.hold = hold; return f; }
};
struct Team {
  int id = 0, col = 0, idx = -1;
  Str name, ctrl, level;
  std::vector<MoleP> moles;
  std::map<Str, int> inv;
  bool alive = true;
};
struct TeamCfg { int col; Str name, ctrl, level; };
struct Cfg {
  double seed = 1;
  Str theme = "meadow", style = "islands";
  std::vector<TeamCfg> teams;
  int moles = 4, hp = 100, turnTime = 45, sudden = 0, retreat = 4, barrels = 6;
  bool mines = false;
};
struct Fx { Str k; double x, y, vx = 0, vy = 0; bool vel = false; double t = 0, life = 1, r = 0; };
struct Text { double x, y; Str text; Str col, oc; double t = 0; };
struct Tool { Str kind; double t = 0, acc = 0; int dir = 1; double ang = 0; };
struct Rope { double x, y, len; };
struct Ev { MoleP m; ObjP o; Team* team = nullptr; int dmg = 0; Pt from{0, 0}, to{0, 0}; };
struct AIState;
struct Sim {
  Cfg cfg;
  std::unique_ptr<T::Terrain> t;
  std::vector<std::unique_ptr<Team>> teams;
  std::vector<MoleP> moles;
  std::vector<ObjP> objs;
  std::vector<Fx> fx;
  std::vector<Text> texts;
  double water = T::SEA;
  int wind = 0;
  Str phase = "start";
  double phaseT = 0, turnT = 0, aim = -0.3, power = 0, shake = 0, time = 0, girderAng = 0;
  int turnN = 0, team = -1, fuse = 3, shotsLeft = 0, nextId = 1;
  MoleP cur;
  Str weapon = "bazooka";
  bool charging = false, used = false, sudden = false;
  bool over = false;
  Team* winner = nullptr;
  Focus focus;
  std::optional<Tool> tool;
  std::optional<Rope> rope;
  std::optional<Pt> target;
  std::function<void(const Str&, const Ev&)> on;  // G.on: the events for sound and messages
  std::shared_ptr<AIState> ai;                     // the computer player's state of this match
};
// the match the functions below work on (the browser's G.s)
extern Sim* s;
std::unique_ptr<Sim> start(const Cfg& cfg);
void update(double dt);
void endTurn();
bool canFire();
void walk(int dir, double dt);
void jump(bool back);
void aimBy(double d);
bool setWeapon(const Str& k);
bool setTarget(double x, double y);
void firePress();
void fireRelease();
void chargeTick(double dt);
Pt aimVec();
void stopTool();
bool blocked(double x, double y);
void ropeLen(double d);
void jetUp();
double windAccel();
struct Hit { double x, y, t; bool water = false; MoleP mole; };
Hit predict(const Str& type, double x, double y, double vx, double vy, double fuse, std::optional<Pt> target);
int blastDamage(const Mole& m, double x, double y, double r, double dmg);
void explode(double x, double y, double r, double dmg);
}  // namespace G

/* ================= the computer players (ai.js) ================= */
namespace AI {
void reset();
void update(double dt);
extern int jobsPerFrame;
}

/* ================= the moles and things (moles.js) ================= */
namespace S {
struct MoleOpt { double t = 0; Str pose = "stand"; int team = 0; Str weapon; double aim = 0, charge = 0, look = 0; bool dead = false, hurt = false; };
void mole(Canvas& c, double x, double y, int dir, const MoleOpt& o);
void weapon(Canvas& c, const Str& w, double t, double charge);
void grave(Canvas& c, double x, double y, int team);
void barrel(Canvas& c, double x, double y, bool hot);
void mine(Canvas& c, double x, double y, double t, bool armed, bool lit);
void crate(Canvas& c, double x, double y, const Str& kind, bool falling, double t);
}  // namespace S

/* ================= the match screen and the menus (play.js, ui.js) ================= */
namespace View {
struct Cam { double x = 1200, y = 500, z = 0.8; };
struct Opt { bool noLabels = false, noWeapon = false; std::function<void(Canvas&)> extra; };
void drawWorld(Canvas& c, G::Sim& s, const Cam& cam, const Opt& o = {});
}  // namespace View
extern const std::map<Str, Str> SHORT, HINT;
void weaponIcon(Canvas& c, const Str& k, double x, double y);
// the match being played (the menu backdrop has a match of its own)
extern std::unique_ptr<G::Sim> match;
namespace UI {
void init();
void pausePlay();
bool playActive();  // the match screen without its pause menu
bool paused();      // the pause menu, or the options or help opened from it
void reopenMenu();  // back from the options or the help to the pause menu
std::optional<Btn> runButtons(const std::vector<Btn>& btns, bool nav = true);
void drawButtons(Canvas& c, const std::vector<Btn>& btns);
void navigate(const std::vector<Btn>& btns);
void backdrop(Canvas& c, double dark);
void demoUpdate(double dt);
G::Cfg matchCfg();
}  // namespace UI

namespace Test {
extern bool autoOn;
void frame();
Str info();
void scene(int n);
void freezePlay(double x, double y, double z);
}  // namespace Test
}  // namespace MM
