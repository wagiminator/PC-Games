// DINO HAVEN (native): the park simulation – island, building, enclosures, dinosaurs, guests and money
// (counterpart of js/sim.js). Objects that the browser version keeps references to (the prey of a hunter, the feeder of a
// dinosaur, the building a guest uses) are shared pointers, so that removed objects stay valid as they do with the GC.
#pragma once
#include <array>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace DH {
namespace Sim {
constexpr double DAY = 20;            // seconds per day
constexpr int MONTH_DAYS = 10, SEASON = 12;

/* ---------- data ---------- */
struct Species {
  std::string key, name; char diet; int lv; double price, upkeep, attr, space; int group[2]; double forest, speed, strength; int darts;
  double angry = 0;  // 0: not set (70)
  double water = 0;
  std::string info;
  double scale = 1;
};
struct Stage { std::vector<std::array<double, 3>> spots; double t; bool pay = false, hide = false, view = false, direct = false; };
struct Item {
  std::string key, name; double cost = 0; std::string kind; int lv = 1;
  int ft = 0; double hp = 0, armor = 0;          // fences
  int n = 1; std::string spr; char feeder = 0;   // objects
  std::string shop, attr; double price = 0, joy = 0, upkeep = 0, aura = 0; bool litter = false, kids = false;
  int d = 0;                                     // decoration
  std::string sp;                                // dinosaurs
  std::string info;
  std::vector<Stage> stages;
};
struct StaffDef { std::string key, name; double wage; std::string at, spr, info; };
struct Level { int level; std::string name; int size, seed; double money; int months; std::string text; std::vector<std::pair<std::string, std::string>> goals; };

extern std::vector<Species> SPECIES;     // in the order of the browser version
extern std::vector<std::string> ITEM_ORDER;
extern std::vector<StaffDef> STAFF;
extern const std::vector<Level> LEVELS;
extern const char* DECO[7];
const Species& sp(const std::string& k);
const Item& item(const std::string& k);
bool hasItem(const std::string& k);
const StaffDef& staff(const std::string& k);
void initData();

/* ---------- objects ---------- */
struct Guest;
struct Dino;
struct Building;
using BP = std::shared_ptr<Building>;
using GP = std::shared_ptr<Guest>;
using DP = std::shared_ptr<Dino>;

struct Building {
  int id = 0; std::string type; int i = 0, j = 0, n = 1; bool flip = false, fixed = false;
  int served = 0; double income = 0; int stock = 0; bool hasStock = false; int claim = 0;
  std::map<int, GP> taken;  // stage * 1000 + spot -> guest
};
struct Comfort { double total = 20, food = 0, space = 0, water = 0, forest = 0, social = 0, danger = 1; };
struct Dino {
  int id = 0; std::string sp; double x = 0, y = 0; int dir = 0; std::string state = "idle"; double t = 0;
  std::optional<std::vector<int>> path; int pi = 0;
  double hunger = 85, stress = 0, comfort = 70, age = 0; int darts = 0; double dartT = 0; bool escaped = false; int region = -1;
  int home[2] = {0, 0}; double starve = 0, anim = 0, hitT = 0, health = 100, waitT = 0;
  bool sick = false, dead = false, sold = false, moving = false, hunter = false, hasCf = false;
  DP prey; GP chase; BP feeder; int fenceK = -1; int claim = 0;
  Comfort cf;
};
struct Use {
  BP b; int stage = 0, spot = 0; std::string ph; double t = 0, ax = 0, ay = 0; int k = 0;
  std::vector<std::array<double, 3>> wp; size_t wi = 0; double fz = 0;
};
struct Guest {
  int id = 0; double x = 0, y = 0; int ti = 0, tj = 0, pi = 0, pj = 0, fi = 0, fj = 0; double p = 1; int v = 0;
  double side = 0, speed = 1, hunger = 0, thirst = 0, bladder = 0, joy = 60, money = 0;
  std::vector<std::string> seen; std::set<std::string> did;
  double t = 0, stay = 0; std::string st = "walk", goal; std::string thought; double thT = 0;
  std::optional<Use> use; double z = 0; int dir = 2; double ap = 0; bool moving = false, hidden = false;
  BP queue; double qT = 0, wx = 0, wy = 0;
  std::vector<int> route; int linger = 0; double pace = 1;  // tiles up to the next aim of the stroll, the next one last
  double& need(const std::string& n) { return n == "hunger" ? hunger : n == "thirst" ? thirst : bladder; }
  bool saw(const std::string& s) const { for (auto& k : seen) if (k == s) return true; return false; }
};
struct Task { std::string type; BP b; DP d; int k = -1; };
struct Staff {
  int id = 0; std::string role; double x = 0, y = 0; int dir = 0; double ap = 0; int home = 0; double t = 0.5;
  std::optional<std::vector<int>> path; int pi = 0; std::optional<Task> task; double work = 0; bool moving = false, gone = false;
};
struct Region {
  int id = 0; std::vector<int> tiles, walk; int paths = 0, shops = 0, water = 0; double cover = 0;
  std::vector<BP> feedH, feedC; std::vector<std::pair<int, int>> fenceAdj; bool encl = false; double forest = 0;
  std::vector<std::pair<std::string, int>> count; double need = 0; int carn = 0, herb = 0;
  std::vector<BP>& feed(char diet) { return diet == 'c' ? feedC : feedH; }
  int countOf(const std::string& s) const { for (auto& [k, v] : count) if (k == s) return v; return 0; }
};
struct Fin { double entry = 0, shops = 0, rides = 0, build = 0, upkeep = 0, staff = 0, food = 0, other = 0; int month = 0; double& at(const std::string& c); };
struct News { std::string text; double i = NAN, j = NAN; std::string kind = "info"; double t = 0; float rect[4] = {0, 0, 0, 0}; bool hasRect = false; };
struct Opts { int size = 48; double money = NAN; bool sandbox = false, escapes = true, hunt = true, unlock = false, upkeep = true; int level = -1; };
struct Boat { std::string st = "away"; double t = 3, x = 0, y = 0; std::string view = "b"; int load = 0; double spawnT = 0, moving = 0; };
struct Entrance { int i, j, si, sj, pi, pj; };
struct Exped { std::string sp; double t, total; };
struct GoalState { std::string text; bool done; std::string cur; };

struct Park {
  int N = 48;
  long mapVer = 0;
  Opts opts; bool sandbox = false;
  int seed = 0; double t = 0; int day = 0, month = 0; double dayT = 0, secT = 0;
  std::vector<uint8_t> terr, path, fence, deco, pier, fixed, litter;
  std::vector<float> fhp;
  std::vector<int> occ, region;
  std::vector<BP> buildings; std::vector<DP> dinos; std::vector<GP> guests; std::vector<Region> regions;
  int park = -1, nextId = 1;
  double money = 30000; int fee = 20; double stars = 0, starsRaw = 0, sat = 55, incidents = 0; int guestsTotal = 0; double dinoScore = 0;
  Fin fin; std::optional<Fin> lastFin; std::vector<News> news;
  std::map<std::string, std::vector<int16_t>> fields;
  std::vector<int> walks; int extent = 0;  // path tiles that guests can reach, distance of the farthest one from the ferry
  bool dirty = true; std::string over; double value = 0, wantGuests = 0;
  std::vector<std::pair<std::string, double>> thoughts;
  int level = -1; bool campaign = false; int monthsLimit = 0; bool won = false, broke = false, stepsDone = false, demo = false;
  std::map<std::string, double> dna; std::optional<Exped> exped;
  std::vector<Staff> staff; double storm = 0, stormT = 0; std::optional<double> vip; bool power = true;
  double emptyWarn = -1, fenceWarn = -1;
  std::set<int> claims;
  Entrance entrance{};
  Boat boat;
  int camI = 0, camJ = 0;
  std::vector<GoalState> goalState; bool hasGoalState = false;
};

extern int N;
Park* S();
inline int idx(int i, int j) { return j * N + i; }
inline bool inMap(int i, int j) { return i >= 0 && j >= 0 && i < N && j < N; }
int dirOf(double dx, double dy);

struct Check { bool ok = false; double cost = 0; std::string why; bool skip = false, repair = false; };
struct Foot { int i, j, n; };

// hooks (game.cpp): news, events of the park ("roar", "break", "scream", "horn", "storm", "dart", "coin"), month end
extern std::function<void(const std::string&, const std::string&)> onNews;
struct EventArg { Dino* d = nullptr; Guest* g = nullptr; double x = 0, y = 0, z = 0; double v = 0; };
extern std::function<void(const std::string&, const EventArg&)> onEvent;
extern std::function<void(const Fin&)> onMonth;

// opts.level >= 0: an island of the campaign (its own seed); otherwise seed < 0 picks a random one
Park* newPark(int seed, Opts opts);
Park* demo();
void update(double dt);
void recalc();
DP addDino(const std::string& spk, double x, double y);
bool avail(const std::string& key);
Check check(const std::string& key, int ci, int cj);
Check apply(const std::string& key, int ci, int cj, bool flip = false);
Foot footprint(const Item& it, int ci, int cj);
bool dart(Dino& d);
void sellDino(Dino& d);
Comfort comfortOf(const Dino& d);
Check refill(Building& b);
Check hire(const std::string& role);
void fire(const std::string& role);
Check expedition(const std::string& sp);
double expCost(const std::string& sp);
std::vector<GoalState> goals();
long long score();
BP byId(int id);
bool walkable(int k);
std::vector<int> accessTiles(int i0, int j0, int n);
void rating();
void setFee(int f);
bool hasBuilding(const std::string& type);
int countDinos(const std::string& sp);
// saving: the whole park as text (the browser version writes JSON into localStorage)
std::string serialize();
bool load(const std::string& text);
}  // namespace Sim
}  // namespace DH
