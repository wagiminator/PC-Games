// STARLANE COMMAND (native): the game – drawing helpers (draw.js), the simulation (game.js), the computer commanders
// (ai.js), the operations and the map generator (maps.js), the tactical map (play.js) and the screens (ui.js).
#pragma once
#include <array>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "canvas.h"
#include "core.h"

namespace SL {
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
using Icon = std::function<void(Canvas&, double, double, double, Col)>;
struct Btn {
  float x = 0, y = 0, w = 0, h = 0;
  Str label, id, sub;
  Icon icon;
  bool back = false, disabled = false, custom = false, focusable = false, on = false, quiet = false;
  const char* color = nullptr;
  float size = 0;
  int idx = -1;
  std::function<void()> act;
};
namespace C {
extern const char *bg0, *bg1, *grid, *grid2, *lane, *text, *dim, *faint, *panel, *panelEdge, *accent, *warn, *ok, *gold, *neutral;
}
namespace D {
extern const char* OWNER[4];
extern const char* OWNER_DARK[4];
extern const char* OWNER_NAME[4];
Str col(int o);
Str ownerName(int o);
Str rgba(const Str& hex, double a);
void circle(Canvas& c, double x, double y, double r, Col fill, Col stroke = nullptr, double lw = 2);
void arc(Canvas& c, double x, double y, double r, double a0, double a1, Col col, double lw = 2);
void line(Canvas& c, double x0, double y0, double x1, double y1, Col col, double lw = 2);
void rect(Canvas& c, double x, double y, double w, double h, Col fill, Col stroke = nullptr, double lw = 1.5);
void chamfer(Canvas& c, double x, double y, double w, double h, double k, Col fill, Col stroke = nullptr, double lw = 1.5);
struct TextOpt { int weight = 600; bool logo = false; Baseline base = Baseline::Middle; double spacing = 0; Col glow = nullptr; double blur = 12; };
void text(Canvas& c, const Str& s, double x, double y, double size, Col col = C::text, Align align = Align::Left, TextOpt opt = {});
double measure(Canvas& c, const Str& s, double size, int weight = 600, bool logo = false);
Strs wrap(Canvas& c, const Str& s, double size, double w, int weight = 600);
double para(Canvas& c, const Str& s, double x, double y, double size, double w, Col col = C::text, double lh = 1.3, int weight = 600);
void background(Canvas& c, double t = 0);
void sysIcon(Canvas& c, const Str& type, double x, double y, double r, Col col);
struct FleetOpt { double lw = 2; bool sel = false; };
void fleet(Canvas& c, double x, double y, double s, double ang, char type, Col col, FleetOpt o = {});
struct PanelOpt { Str title; double tsize = 16; };
void panel(Canvas& c, double x, double y, double w, double h, PanelOpt o = {});
struct BtnOpt { bool disabled = false, on = false; const char* color = nullptr; float size = 0; };
void button(Canvas& c, const Btn& b, bool hover, BtnOpt o = {});
void bar(Canvas& c, double x, double y, double w, double h, double f, Col col, Col back = "rgba(255,255,255,0.08)");
void slider(Canvas& c, double x, double y, double w, double v, const Str& label, bool hover);
// the game's mouse pointer (also the hardware cursor): size in logical pixels with its glow, tip at (2, 2)
void pointer(Canvas& c, double x, double y);
constexpr double POINTER_W = 26, POINTER_H = 34;
namespace icons {
extern Icon pause, play, shield, station, raze, send, half, off, fleetB, fleetS, fleetI;
Icon fleetOf(char t);
}
}  // namespace D

/* ================= the simulation (game.js) ================= */
struct Units { double B = 0, S = 0, I = 0; double& operator[](char t) { return t == 'B' ? B : t == 'S' ? S : I; } double get(char t) const { return t == 'B' ? B : t == 'S' ? S : I; } };
struct Goal { Str type = "elim"; int n = 0; Strs sys; double time = 0, limit = 0; Str keep; };
struct SysDef {
  Str k, n, t = "out";
  double x = 0, y = 0;
  int o = -1;
  bool hasTr = false, hasCap = false, sh = false, st = false, hasF = false;
  double tr = 0, cap = 0;
  int f[3] = {0, 0, 0};  // starting fleets B, S, I
};
struct GenOpt { bool on = false; double seed = 0; int n = 24, players = 2; Strs ai; std::vector<double> bank; bool bankArr = false, bankSet = false; bool stations = true; };
struct MapDef {
  Str id, name, song, brief, hint;
  int players = 2;
  Strs ai;
  std::vector<double> bank;  // one number for all, or one per player
  bool bankArr = false, bankSet = false;
  std::vector<int> colors;
  std::vector<SysDef> systems;
  std::vector<std::pair<Str, Str>> lanes;
  Goal goal;
  GenOpt gen;
  std::map<Str, int> keyIdx;
};
using MissionPtr = std::shared_ptr<const MapDef>;  // nullptr = a skirmish

namespace G {
struct Def { bool on = false; double hp = 0; };
struct Sys {
  int id; Str k, name; double x, y; Str type; int owner;
  double cap, troops = 0, strct;
  Def shield, station;
  char mode = 'B';  // B S I, or 'o' for off
  double buildT = 0, resT = 0, baseT = 0, stock = 0;
  bool raze[4] = {false, false, false, false};
  double fight = 0, flash = 0, alertT = 0;
};
struct Lane { int a, b; double len; };
struct Edge { int to; double len; };
struct Fleet { int id, o; char t; int n; double hp; int at; std::vector<int> path; int from = -1, to = -1, dest = -1; double d = 0, len = 0, ang = -U::PI / 2; bool dead = false; };
struct Convoy { int o; double load; int from, to; std::vector<int> path; double d, len; bool dead = false; };
struct Fx { Str kind; double x, y; Str col; double t, life; };
struct Level { double every, margin; double mix[3]; double mult, defend, raze, grace; };
struct Player { int id; bool ai; Str level; double bank, mult = 1; bool alive = true; int col; const Level* L = nullptr; double aiT = 0; };
struct Over { bool win; Str why; double t; };
struct Stats { double built = 0, lost = 0, killed = 0, captured = 0, delivered = 0, razed = 0; };
struct Sim {
  std::shared_ptr<MapDef> def;
  double t = 0, holdT = 0;
  std::vector<Sys> sys;
  std::vector<Lane> lanes;
  std::vector<std::vector<Edge>> adj;
  std::vector<Fleet> fleets;
  std::vector<Convoy> convoys;
  std::vector<Fx> fx;
  int nextId = 1;
  std::vector<Player> players;
  std::optional<Over> over;
  Stats stats;
  Goal goal;
};
struct Ev { int owner = -1, from = -1, to = -1, n = 0, sys = -1, by = -1; char type = 0; bool blocked = false; double load = 0; Str why; };
extern Sim* s;  // the running simulation (G.s)
extern std::function<void(const Str&, const Ev&)> on;
std::unique_ptr<Sim> start(std::shared_ptr<MapDef> def);
Sys& sysByKey(const Str& k);
Fleet& addFleet(int sysId, int owner, char type, int n, double hp = -1);
Units unitsAt(int sysId, int owner);
struct Path { std::vector<int> p; double dist = 0; bool ok = false; };
Path path(int from, int to, const std::function<bool(int)>& allow = nullptr);
int order(int owner, int from, int to, const bool types[3], double frac = 1);
bool setMode(int owner, int sysId, char mode);
bool canBuy(int owner, int sysId, const Str& kind);
bool buy(int owner, int sysId, const Str& kind);
void setRaze(int owner, int sysId, bool on);
bool defended(const Sys& sys);
bool hostileFleetsAt(int sysId, int owner);
void update(double dt);
bool alive(int o);
struct Progress { Str text; double frac; };
Progress progress();
int colIdx(int o);
void addFx(const Str& kind, double x, double y, const Str& col);
}  // namespace G
extern const char* TYPE_NAME(char t);
extern const char* SYS_NAME(const Str& t);
Str fmtT(double sec);
constexpr int UNIT_HP = 10;
namespace R {
constexpr double SHIELD_HP = 40, STATION_HP = 50, BUILD_TIME = 5, STRUCT = 100;
double cost(const Str& k);
}

/* ================= the computer commanders (ai.js) ================= */
namespace AI {
void init(G::Sim& s);
void update(double dt);
}

/* ================= operations and map generator (maps.js) ================= */
extern std::vector<MissionPtr> MISSIONS;
void initMissions();
std::shared_ptr<MapDef> generate(const GenOpt& o);
std::shared_ptr<MapDef> buildMission(const MapDef& m);
struct SkirmishOpt { int players = 2; Str size = "medium", level = "normal"; double seed = 1; };
std::shared_ptr<MapDef> skirmish(const SkirmishOpt& o);
std::shared_ptr<MapDef> freshDef(const MissionPtr& m);
extern SkirmishOpt lastSkirmish;
void saveSkirmish();

/* ================= the tactical map (play.js) ================= */
namespace View {
extern const std::map<Str, double> RAD;
struct Opt { double time = 0; bool labels = true; int sel = -1, hover = -1, target = -1; const bool* selTypes = nullptr; const std::vector<int>* path = nullptr; };
void drawWorld(Canvas& c, G::Sim& s, const Opt& o);
}

/* ================= screens (ui.js) ================= */
namespace Prog {
int unlocked();
void unlock(int i);
double best(const Str& id);
bool setBest(const Str& id, double t);
}
namespace UI {
void init();
std::optional<Btn> runButtons(const std::vector<Btn>& btns);
void drawButtons(Canvas& c, const std::vector<Btn>& btns);
void navigate(const std::vector<Btn>& btns);
void backdrop(Canvas& c, double dark);
void demoUpdate(double dt);
void pausePlay();    // the window lost the focus
bool paused();       // the game is paused (menu or pause key), or the options or help were opened from the pause menu
void pointer(Canvas& c);
}

namespace Test {
// the state of the test run for the console
Str info();
}
}  // namespace SL
