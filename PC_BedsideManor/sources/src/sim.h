// BEDSIDE MANOR (native): the hospital – data, map, walls and rooms, paths, patients, staff, money, reputation, events
// (counterpart of js/data.js and js/sim.js)
#pragma once
#include <array>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace BM {
extern bool cheat;
namespace Sim {
constexpr double DAY = 10, MONTH = 30, THRESH = 0.8;
extern const char* MONTHS[12];

/* ---------- data ---------- */
struct Use { bool has = false; double a = 0, b = 0; std::string pose; };
struct ObjDef {
  std::string key, name, spr; int fw = 1, fh = 1; double cost = 0;
  bool corridor = false, inRooms = false;
  Use s, p, s2;     // staff, patient, second member of staff
  std::vector<std::array<double, 2>> seats, seatPx, platePx;
  bool hasStandPx = false, hasRunPx = false; double standPx[2] = {0, 0}, runPx[2] = {0, 0};  // machines one stands or runs in
  bool front = false; std::string sheet;   // a layer in front of the people sitting there; the picture of somebody lying under a sheet
  bool hasSitPx = false; double sitPx[2] = {0, 0};
  bool hasLiePx = false; double liePx[2] = {0, 0}, lieRot = 0, inScale = 1, inTop = 1e9;  // the middle of a person lying on it
  bool hasStaffDraw = false; double staffDraw[2] = {0, 0};
  std::string chair;
  std::vector<std::string> rooms;
  bool plant = false, bin = false, fun = false, warm = false, tidy = false, smart = false, cosy = false, clean = false, perk = false, machine = false, gel = false, sweet = false;
  double price = 0;
  std::string info;
  bool flag(const std::string& f) const;
};
struct RoomDef {
  std::string key, name, shortName; double cost = 0; int w = 0, h = 0; std::string staff; bool psych = false, surgeon = false, teacher = false; int staffN = 1; std::string multi, kind; double diag = 0;
  int floor = 0; std::string wall; double time = 0; bool machine = false;   // multi: the piece of furniture that takes one patient each
  std::vector<std::string> items; std::string main; std::vector<std::string> need; std::string info;
};
struct Disease { std::string key, name, cure; double fee, diff; std::string fx, text; bool op = false; };
struct StaffDef { std::string key, name; std::vector<std::string> sprites; double wage[2]; double speed; };
struct MapDef { int W, H, b[4], door; };
struct Events { double emergency = 0, vip = 0, epidemic = 0, quake = 0; bool demands = false; };
struct Level {
  std::string name; double money, rep; int months; double loanMax, maxCollapse;
  MapDef map; bool hasGoals = true; double goalCured = 0, goalRep = 0, goalMoney = 0;
  std::vector<std::string> rooms, locked, diseases;
  std::vector<std::pair<std::string, double>> unlock;
  Events events; std::string intro;
  bool sandbox = false, bankrupt = false, noWinter = false; double crowd = 0, rate = 0;
  double unlockDay(const std::string& k) const { for (auto& u : unlock) if (u.first == k) return u.second; return 0; }
};
struct Diff { std::string key, name; double money, patience, cost, rate, rep; };

extern std::map<std::string, ObjDef> OBJ;
extern std::map<std::string, RoomDef> ROOMS;
extern std::map<std::string, Disease> DIS;
extern std::map<std::string, StaffDef> STAFF;
extern std::vector<std::string> CORRIDOR, EQUIP, ROOM_ORDER, DIS_ORDER, CATCHING, PATIENT_SPRITES, VIPS, SB_SIZES;
extern std::map<std::string, double> RESEARCH;
extern const double IMPROVE;
extern std::vector<Level> LEVELS;
extern std::map<std::string, Diff> DIFF;
extern std::vector<std::pair<std::string, std::string>> PA;  // key, text
std::string paText(const std::string& key);
bool female(const std::string& spr);
void initData();

// the sandbox choices (index into each list)
struct SandboxOpts { int size = 1, money = 1, rep = 1, patients = 1, ailments = 0, research = 0, emergency = 2, vip = 2, epidemic = 0, quake = 0, demands = 0, winter = 1, bankrupt = 1; };
extern const double SB_MONEY[5], SB_REP[4], SB_RATE[4];
Level sandboxLevel(const SandboxOpts& o);

/* ---------- the hospital ---------- */
struct Obj {
  int id = 0; std::string type; int i = 0, j = 0; bool turn = false; int room = 0;
  double wear = 0, water = 1; bool broken = false; double busy = 0;
  int extra = -1;   // -1 not set, 0 a required piece, 1 a bought extra
  int staff = 0, uses = 0; bool call = false;   // how often it was used; the handyman is called
  const ObjDef& def() const { return OBJ.at(type); }
};
using OP = std::shared_ptr<Obj>;
struct Door { char side = 'n'; int i = 0, j = 0; };
struct Room {
  int id = 0; std::string type; int i0, j0, w, h; Door door; int staff = 0, staff2 = 0, patient = 0; double idle = 0;
  std::vector<int> users, queue; double timer = 0, cost = 0, made = 0; bool building = false;
  const RoomDef& def() const { return ROOMS.at(type); }
};
using RP = std::shared_ptr<Room>;
struct Pt { double x = 0, y = 0; };
struct Spot { double x = 0, y = 0; std::string pose; bool on = false; int obj = 0; bool hasFace = false; Pt face; };
struct WaitAt { double x = 0, y = 0; std::string seat; int obj = 0; bool hasFront = false; Pt front; bool turn = false, door = false; };
struct StepOff { double x0, y0, x1, y1, k; };
struct Task { std::string kind; int id = 0; };
struct RestAt { double x, y; std::string k; bool sit = false, turn = false; int r = 0; };
struct EatAt { std::string k; int obj = 0; double x = 0, y = 0; bool turn = false; };
struct Stop { int i, j, r = 0; };
struct Person {
  int id = 0; std::string kind, name, spr;
  double x = 0, y = 0; bool flip = false, back = false;
  bool path = false; Pt goal; std::string state; double t = 0, walk = 0, speed = 2; std::string pose; double stuck = 0, idleT = 0; bool moving = false, gone = false;
  // patients
  std::string disease; int room = 0; double cert = 0, health = 1, happy = 1, thirst = 0, bladder = 0, hunger = 0;
  std::set<std::string> seen; int gpVisits = 0; double waitDays = 0, arrived = 0, paid = 0; std::string need; int queueRoom = 0;
  bool known = false, emergency = false, urgent = false, called = false, goingIn = false, goingDesk = false, atDesk = false, inLine = false;
  double needSince = 0, patience = 0, deskSince = 0, arrivedHall = 0, sitT = 0, drinkT = 0; int regK = -1;
  std::optional<WaitAt> waitAt; bool onSeat = false, sitting = false; int useObj = 0;
  std::string errand; int drinkObj = 0; bool atMachine = false; int queueBack = 0, bookObj = 0, meal = 0; bool rested = false; std::optional<EatAt> eat;
  bool infected = false, cured = false, angry = false, carried = false; std::string why;
  std::optional<StepOff> stepOff;
  // staff
  std::string role; int skill = 1; bool psych = false, surgeon = false; double wage = 0; int job = 0; double fatigue = 0, hired = 0, morale = 0.8; bool fired = false, away = false;
  std::string course; double courseUntil = 0; std::optional<Task> task; std::optional<Pt> taskAt; bool working = false; std::optional<RestAt> restAt; int sitObj = 0;
  double asked = -1e9, learn = 0; int classObj = 0; std::string focus;   // in class; what a handyman does first
  // the visitor
  std::vector<Stop> stops; std::optional<Stop> at; bool looking = false;
  struct { double litter = 0, broken = 0, wilted = 0, queue = 0, mood = 0, rooms = 0, looks = 0; } vseen;
  // where the figure was drawn last (for clicking)
  double deskIn = 0, deskOff[2] = {0, 0};
  // in a machine: how much is left of the ailment, where nose and eyes were drawn
  double ns = 1, nosePt[2] = {0, 0}, eyePt[2] = {0, 0}; bool hasNose = false; double drawX = 1e9, drawY = 1e9; std::string drawKey;
};
using PP = std::shared_ptr<Person>;
struct Cand { std::string role, name; int skill; bool psych; double wage; std::string spr; bool surgeon = false; };
struct Litter { double i, j; int id; double rot; std::string kind; };
struct Mouse { int id; double x, y, tx, ty, t = 0, dx = 1, dy = 0; bool run = false; };
struct News { std::string s, kind; double t = 0; };
struct MonthBook { std::map<std::string, double> in, out; int cured = 0; };
struct History { int m; MonthBook b; double rep, money; };
struct Fax { std::string kind; int id = 0; double ask = 0; std::string dis; int n = 0; double days = 0, bonus = 0, fine = 0; std::string title, text, yes, no; };
struct Emerg { std::string dis; int n, cured; double until, bonus; };
struct Epi { std::string dis; double until; int cured; double fine; bool declared; };
struct Stats { int arrived = 0, registered = 0, cured = 0, failed = 0, left = 0, collapsed = 0, mice = 0; std::map<std::string, int> why; };
struct Research { double pts = 0; std::set<std::string> done; double cure = 0, diag = 0; int steps = 0; };

struct Hosp {
  int level = 0; std::string diff = "normal"; std::optional<Level> custom;
  double money = 0, rep = 0, day = 0; int mapVer = 0, nextId = 1, nextRoom = 1;
  std::vector<RP> rooms; std::vector<OP> objs; std::vector<PP> people; std::vector<Litter> litter; std::vector<int> regQueue;
  std::map<std::string, int> seatTaken;
  std::vector<News> news; std::map<std::string, double> newsSeen, paSeen; double spawnAcc = 0, secAcc = 0;
  Stats stats; MonthBook month; std::vector<History> history; bool won = false, lost = false, endless = false; std::string lostWhy;
  std::map<std::string, std::vector<Cand>> cands;
  double charge = 1; struct { double guess = 0.6, rest = 0.28; } policy; Research research; double loan = 0;
  std::deque<Fax> fax; std::map<std::string, double> next;
  std::optional<Emerg> emerg; std::optional<Epi> epi; struct VipRef { int id; std::string name; }; std::optional<VipRef> vip;
  std::map<std::string, std::array<int, 2>> book; std::map<std::string, double> prices; std::vector<Mouse> mice; std::array<int, 4> awardStats{0, 0, 0, 0};
  std::set<std::string> seenDis; bool dirty = false, stepsDone = false;
  // map
  int W = 0, H = 0; struct { int i0, j0, i1, j1, door; } bld;
  std::vector<uint8_t> inside, path, eH, eV; std::vector<int16_t> room; std::vector<int32_t> block;
  struct { int i, j; } ent, spawn, exit, cam;
};
extern Hosp* S;

/* ---------- interface ---------- */
inline int idx(int i, int j) { return j * S->W + i; }
inline bool inMap(int i, int j) { return i >= 0 && j >= 0 && i < S->W && j < S->H; }
inline int eHat(int i, int j) { return S->eH[j * S->W + i]; }
inline int eVat(int i, int j) { return S->eV[j * (S->W + 1) + i]; }
const std::vector<int16_t>& field(int t);
bool reachable(int fi, int fj, int ti, int tj);
std::array<int, 2> foot(const Obj& o);
std::array<int, 2> foot(const std::string& type, bool turn);
std::optional<Spot> spot(const Obj& o, char who);   // 'p' patient, 's' staff, '2' second member of staff
struct Seat { double x, y; int n; };
std::vector<Seat> seats(const Obj& o);
OP objAt(int i, int j);
OP objById(int id);
RP roomAt(int i, int j);
RP roomById(int id);
PP personById(int id);
Pt doorFront(const Room& r);
Pt doorInner(const Room& r);

struct Check { bool ok = false; std::string why; double cost = 0; bool free = false; RP r; OP obj; RP room; };
Check checkObj(const std::string& type, int i, int j, bool turn, const RP& room = nullptr);
Check placeObj(const std::string& type, int i, int j, bool turn, const RP& room = nullptr);
int needLeft(const RP& r, const std::string& type);
struct Need { std::string type; int want, have; };
std::vector<Need> needs(const Room& r);
std::optional<std::pair<std::string, bool>> pickUp(const OP& o);
Check finishRoom(const RP& r);
Check autoFurnish(const RP& r);
void cancelRoom(const RP& r);
bool canSell(const Obj& o);
void sellObj(const OP& o);
Check checkRoom(const std::string& type, int i0, int j0, int w, int h);
struct Rect { int i0, j0, w, h; };
bool doorOk(const Rect& rc, char side, int i, int j);
Check buildRoom(const std::string& type, int i0, int j0, int w, int h, Door door, bool manual);
void sellRoom(const RP& r);
std::vector<OP> roomObjs(const Room& r);
OP mainObj(const Room& r);
std::vector<RP> roomsOf(const std::string& type);
int perk(const RP& r, const std::string& flag);

std::vector<Cand> candidates(const std::string& role);
PP hire(const Cand& c);
void fire(Person& p);
void unassign(Person& p);
std::vector<std::string> knownDiseases();
const Level& level();
const Diff& diffSet();
bool roomLocked(const std::string& type);
bool roomOffered(const std::string& type);
double fee(double v);
bool treatFirst(Person& p);
std::string rank(const Person& p);
double borrow(double v);
double repay(double v);
double courseCost(const Person& p, const std::string& kind);
bool canCourse(const Person& p, const std::string& kind);
bool sendCourse(Person& p, const std::string& kind);
struct Goal { std::string kind, type; double need; };
std::optional<Goal> researchGoal();
void answerFax(bool yes);
std::vector<PP> infected();
bool staffReady(const Room& r);
std::string cureRoom(const Person& p);
double price(const std::string& dis);
double cureFee(const std::string& dis);
double replaceCost(const Room& r);
bool replaceMachine(const Room& r);
bool callHandyman(const Room& r);
int freeDesks();
bool canClass(const Person& p, const std::string& kind);
bool sendClass(Person& p, const std::string& kind);
void leaveClass(Person& p);
void catchMouse(int id);
bool winter();
void news(const std::string& s, const std::string& kind = "info");
void repAdd(double v);

Hosp* newGame(int level = 0, const std::string& diff = "normal", const Level* custom = nullptr);
void update(double dt);
struct GoalRow { std::string label; double have, want; };
std::vector<GoalRow> goals();
struct Date { int day, month, year, m; };
Date date();
std::string serialize();
bool load(const std::string& text);

// hooks for sound, speech and effects
extern std::function<void(const std::string&)> onPA;
extern std::function<void(const std::string&, const std::string&)> onNews;
extern std::function<void(double, double, const std::string&, const std::string&)> onText;
extern std::function<void(const Person&, const Room&)> onCure;
extern std::function<void(const Person&)> onDrink, onSick, onCollapse;
extern std::function<void(const History&)> onMonth;
extern std::function<void(bool)> onEnd;
extern std::function<void()> onFax, onQuake, onResearch;
extern std::function<void(const Obj&)> onBoom;
}  // namespace Sim
}  // namespace BM
