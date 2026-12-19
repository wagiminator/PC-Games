// AVIATION GENERAL (native): unit types (js/data.js) and the rules (js/rules.js) – hex grid, terrain and mobility,
// line of sight, spotting, combat, logistics (FARP), mines, bridges, air defence, air assault and turn order.
// Nothing in here draws; the screens read the state and the event list.
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace AG {
/* ---------- random numbers: Math.random, or the seeded xorshift of U.rng ---------- */
namespace Rnd {
double random();
void seed(std::optional<uint32_t> n);  // nullopt: back to the free-running generator
struct Rng { uint32_t s; explicit Rng(uint32_t seed) : s(seed ? seed : 1) {} double operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; } };
inline double rand(double a = 1) { return random() * a; }
inline double rand(double a, double b) { return a + random() * (b - a); }
inline int randi(int a, int b) { return (int)std::floor(rand(a, b + 1.0)); }
int binom(int n, double p);
}  // namespace Rnd

/* ---------- unit types ---------- */
struct Type {
  std::string id, nat, name, cls, icon, mob;
  double move = 0, sight = 0, range = 0, soft = 0, hard = 0, air = 0, def = 0, ammo = 0, cost = 0, ind = 0, aaRange = 0, airSight = 0, airDef = 0, fuel = 0, aam = 0;
  int mines = 0, mineRemote = 0, drone = 0, cap = 0;
  bool aps = false, atgm = false, squad = false, airmobile = false, para = false, engineer = false, mineLay = false, recon = false, missile = false;
  bool heli = false, uav = false, bridge = false, amph = false, strike = false, farp = false, nlos = false, armor = false, isAir = false;
  std::string clear, loadout, loadoutName;
};
extern std::map<std::string, Type> TYPES;
extern std::vector<std::string> TYPE_ORDER;
extern const std::vector<std::string> SPRITES;
struct Rotor { double x, y, r, ry; int n; int dir = 1; bool top = false; double tx = 0, ty = 0, tr = 0, mast = 0; };
extern std::map<std::string, std::vector<Rotor>> ROTORS;
struct Nation { std::string name, army, adj, col, dark; };
extern std::map<std::string, Nation> NATIONS;
extern std::map<std::string, std::map<std::string, std::string>> ROLES;
void initData();

/* ---------- the state ---------- */
struct Mine { std::string side; bool remote = false, lane = false; int expires = 0; std::set<std::string> known; };
struct Objective { std::string name, owner; };
struct Hex {
  std::string t = "clear"; int e = 0; bool road = false, river = false, ford = false; std::string bridge; bool bridge0 = false; std::string bridgeSide;
  std::optional<Mine> mine; std::optional<Objective> obj; int v = 0; std::string name;
};
struct Unit {
  int id = 0; const Type* type = nullptr; std::string tid, side; int idx = -1; bool alive = true; int str = 10;
  double ammo = 0; int aam = 0; double fuel = 0; int mines = 0; bool carry = false; int exp = 0;
  int entrench = 0; bool moved = false, attacked = false, noAttack = false; double mpUsed = 0;
  bool landed = false, grounded = false; int cargo = 0, cargoOf = 0; int revealed = -1; std::set<int> firedAt;
  bool reserve = false, still = true; std::string name; bool dug = false, attackedNoMove = false; int strikeTurn = -1000;
  // for the screens (play.js): the move being shown, when a destroyed unit disappears, the strength shown while a hit
  // is still on its way, and when a unit dropped by parachute appears
  bool anim = false; std::vector<int> animPath; double animT0 = 0, animDur = 0;
  double deadT = 0; std::vector<std::pair<int, double>> strHold; double showAt = 0;
};
using UP = std::shared_ptr<Unit>;
struct AiCfg { std::string posture; bool farpFixed = false, noAirAssault = false; };
struct State;
struct Tools;
struct Scenario {
  std::string id, title, photo; int year = 2031, W = 0, H = 0, maxTurn = 0;
  std::string player, first, attacker; std::array<std::string, 2> sides;
  std::map<std::string, int> prestige, dropEdge;
  std::string briefing; std::vector<std::string> hints;
  std::function<void(State&)> build;
  std::map<std::string, AiCfg> ai;
  bool tutorial = false;
  // campaign battles: army and index (−1: no campaign battle), map seed and difficulty
  std::string campArmy; int campIndex = -1; uint32_t seed = 0; double difficulty = 0; bool hard = false; int nObj = 0; std::string theme;
};
struct LogLine { std::string s, col; int half; bool hidden; };
struct Ev {
  std::string type; double at = 0, dur = 0; int u = 0; std::string name; int i = -1; double size = 1; bool air = false; std::string txt;
  int from = -1, to = -1; std::string kind, side; bool fromAir = false, toAir = false; std::vector<int> path; int v = 0, n = 0; double drop = 0;
};
struct SideState { int prestige = 0; bool ai = false; std::set<int> captured; };
struct Memory { int idx; std::string tid; int half; };
struct Over { std::string winner, why; int turn; };
struct State {
  const Scenario* scen = nullptr; std::vector<Hex> hex; std::set<std::pair<int, int>> links; std::vector<UP> units;
  int nextId = 1, turn = 1, maxTurn = 0; std::string side, first; int half = 0;
  std::vector<LogLine> log; std::vector<Ev> ev; double clk = 0; std::optional<Over> over;
  std::map<std::string, SideState> sides; std::map<std::string, std::vector<uint8_t>> vis; std::map<std::string, std::set<int>> spot;
  std::map<std::string, std::map<int, Memory>> mem;
  Unit* actor = nullptr;
};

namespace G {
extern State* S;
extern int W, H, N;
extern std::array<std::string, 2> SIDES;
inline int idx(int c, int r) { return c < 0 || r < 0 || c >= W || r >= H ? -1 : r * W + c; }
inline int col(int i) { return i % W; }
inline int row(int i) { return i / W; }
const std::vector<int>& nb(int i);
int dist(int a, int b);
std::vector<int> line(int a, int b, double eps = 1e-6);
const std::vector<int>& within(int i, int r);
struct Ter { std::string name; int obst; bool close; };
extern std::map<std::string, Ter> TER;
inline Hex& hex(int i) { return S->hex[i]; }
inline int elev(int i) { return S->hex[i].e; }
bool isClose(int i);
std::string terName(int i);
bool roadLink(int a, int b);
std::string enemyOf(const std::string& side);
std::string baseClass(const Type& T, int i, const std::string& side);
double stepCost(const Type& T, int from, int to, const std::string& side);

bool alive(const Unit& u);
std::vector<UP> unitsOf(const std::string& side);
Unit* at(int i, bool air);
Unit* byId(int id);
UP sharedOf(const Unit* u);
int stars(const Unit& u);
bool isFlying(const Unit& u);
double value(const Unit& u);
extern const double H_EYE, H_HELO, H_POP, H_UAV, H_PLANE;
double eyeH(const Unit& u);
double airH(const Unit& u);
Unit* newUnit(const std::string& type, const std::string& side, int idx, int str = 10, int exp = 0, int entrench = 0, bool reserve = false, const std::string& name = "");

State* setup(const Scenario& scen);
std::string save();
bool load(const std::string& text);

void log(const std::string& s, const std::string& col = "#d8dee6", bool priv = false);
void beginAction();

bool los(int a, int b, double ha = 0.6, double hb = 0.6);
extern const int RECON_STEALTH, RECON_STEALTH_AIR;
void updateVis();
bool spotted(const std::string& side, const Unit& u);
std::vector<UP> enemiesSeen(const std::string& side);

bool canMove(const Unit& u);
bool stepwise(const Type& T);
double mpLeft(const Unit& u);
struct RouteStep { double c; int i; std::shared_ptr<RouteStep> from; int k = 0; };
struct Node { double cost; int prev; bool slow; bool pass = false; std::shared_ptr<RouteStep> route; };
// a Map in insertion order, as the browser version's
struct Reach {
  std::vector<int> order; std::map<int, Node> m;
  bool has(int i) const { return m.count(i) > 0; }
  Node* get(int i) { auto it = m.find(i); return it == m.end() ? nullptr : &it->second; }
  const Node* get(int i) const { auto it = m.find(i); return it == m.end() ? nullptr : &it->second; }
  void set(int i, const Node& n) { if (!m.count(i)) order.push_back(i); m[i] = n; }
  size_t size() const { return order.size(); }
};
Reach reach(Unit& u);
std::vector<int> pathTo(const Reach& r, int i);
bool move(Unit& u, int dest);

double hitProb(double d);
double atkValue(const Type& T, const Unit& t);
std::string fireMode(const Unit& u, const Unit& t);
bool canAttack(const Unit& u, const Unit& t);
std::vector<UP> targets(const Unit& u);
std::string weaponSound(const Unit& u, const Unit* t, const std::string& mode);
std::string whyNot(const Unit& u, const Unit& t);
struct Prediction { double kill, loss; std::string mode; };
Prediction predict(const Unit& u, const Unit& t);
void damage(Unit& u, int k);
bool attack(Unit& u, Unit& t);
struct AdOpt { double height = 0, airDef = 0; std::string label; };
void adReact(Unit& target, int i, const AdOpt& opt = {});
double threat(const std::string& side, int i, double height = 1.4);
bool droneStrike(Unit& u, Unit& t);

bool farpReady(const Unit& f);
Unit* farpNear(const Unit& u);
Unit* farpSettingUp(const Unit& u);
bool lzOK(int i);
struct Action { std::string id, label; std::vector<int> hexes, units; bool disabled = false; bool hasHexes = false; };
std::vector<Action> actions(Unit& u);
bool doAction(Unit& u, const std::string& id, int target);
std::vector<int> dropTargets(const Unit& u);
bool paradrop(Unit& u, int target);
std::vector<int> strikeTargets(const Unit& u);
bool canStrike(const Unit& u);
std::vector<int> strikeRoute(const Unit& u, int target);
bool uavStrike(Unit& u, int target);
int entrenchCap(const Unit& u, bool dug);
extern const int UAV_EVERY;
void endTurn();
std::vector<int> objectives();
bool objectivesHeld(const std::string& side);
void finish(const std::string& winner, const std::string& why);
void checkOver();
}  // namespace G

const Scenario* findScenario(const std::string& id);
extern std::vector<const Scenario*> SCENARIOS;  // the hand-made ones (the tutorial)
void initScenarios();
namespace Campaign {
extern const std::array<const char*, 4> ARMIES;
std::string enemy(const std::string& army);
extern const int COUNT, HARD;
int points(int index);
struct Battle { const char* title; bool attack; };
const Battle& battle(const std::string& army, int index);
int mapW(int index);
int mapH(int index);
// progress: the tutorial and per army the next open battle and the prestige carried over
struct Army { int next = 0, prestige = 0; };
bool tutDone();
Army army(const std::string& a);
void finished(const Scenario& scen, bool won, int prestige);
const Scenario* scenario(const std::string& army, int index);
const Scenario* byId(const std::string& id);
}  // namespace Campaign
}  // namespace AG
