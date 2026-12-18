// PRIMORDIA 2 (native): game world – levels, player and weapon add-ons, enemies, bosses (counterpart of world.js)
#pragma once
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "gfx.h"

namespace G {
constexpr float PW = 720, PH = 720;
constexpr float PX = (U::W - PW) / 2;  // left edge of the playfield on screen

struct Enemy;
using EP = std::shared_ptr<Enemy>;

struct EDef {
  float hp = 1, rx = 10, ry = 10, score = 0;
  std::string spr;
  bool noScale = false, anchored = false, free = false, fragile = false;
  std::string drop;
  int coins = 0;
  float touch = 0;
  std::function<void(Enemy&)> init;
  std::function<void(Enemy&, float)> update;
  std::function<void(Canvas&, Enemy&, bool)> draw;
  std::function<void(Enemy&)> onDeath;
};

struct Enemy {
  std::string type;
  const EDef* d = nullptr;
  float x = PW / 2, y = -40, vx = 0, vy = 0, t = 0, ang = 0, flash = 0;
  bool dead = false, hidden = false;
  std::string spr;
  float rx = 10, ry = 10, hp = 1, score = 0;
  // fields of the different enemy types
  float x0 = 0, ph = 0, fireT = 0, ty = 0, a = 0, amp = 0, w0 = 0;
  int dir = 0, group = 0, idx = 0, id = 0, gi = 0, gn = 0, side = 0;
  std::string sideLR;
  bool noStat = false;
  // fields of the later ages
  float y0 = 0, st = 0, fireAt = 0, life = 0, spd = 0, bt = 0, off = 0;
  int state = 0, mode = 0, burst = 0, ci = 0, cn = 0;
  bool shot = false, timeout = false;
  std::vector<float> shots;
  std::map<std::string, float> v;
};

struct SpawnOpt {
  std::optional<float> x, y, t, vx, vy;
  float off = 0;
  int ci = 0, cn = 0;
  float ph = 0, a = 0;
  int dir = 0, group = 0, idx = 0, id = 0, gi = 0, gn = 0, side = 0;
  std::string sideLR;
  bool noStat = false;
  std::map<std::string, float> v;
};

struct Shot {  // player bullet
  float x = 0, y = 0, vx = 0, vy = -1000, r = 6, dmg = 10, t = 0, life = 2.5f, len = 0, retarget = 0;
  std::string k = "shot";
  int pierce = 0;
  std::set<const Enemy*> hits;
  std::weak_ptr<Enemy> target;
  bool hasTarget = false;
  float tx = 0, ty = 0;
};
struct EShot {  // enemy bullet
  float x = 0, y = 0, vx = 0, vy = 0, r = 6, dmg = 20, t = 0, home = 0;
  std::string k = "e_orb";
  bool spin = false, rot = false;
};
struct EShotOpt {
  std::string k = "e_orb";
  float r = 6, dmg = 20, home = 0;
  bool spin = false, rot = false;
};
struct Pickup { std::string kind; float x, y, vx, vy, t; };
struct Mine { float x, y, t; };
struct Bolt { float x0, y0, x1, y1, life; };
struct Drone { float x, y, t; };
struct Warn { float x, y, a, t, life; };
// fixed obstacle of the later ages: a spur from a wall ("L"/"R") or a free block, wb = world coordinate of its bottom
struct Obstacle { std::string kind, from; float wb, h, x, w; };
struct ObstacleOpt { std::string kind = "machine", from = "free"; float h = 40, ahead = 0, gap = 170, len = 200, w = 160; std::optional<float> x0, x1, cx; };
struct Rect { float x, y, w, h; };
struct Pt { float x, y, r; };
struct Ell { float x, y, rx, ry; };

struct Player {
  float x = PW / 2, y = PH + 60, vx = 0, vy = 0, r = 8, inv = 3, respawn = 0, hitFl = 0, bank = 0;
  bool dead = false, entering = true, exiting = false;
  std::deque<float> hist;
  std::map<std::string, float> t{{"main", 0}, {"side", 0}, {"rear", 0}, {"cannon", 0}, {"laser", 0}, {"homing", 0.5f}, {"mines", 0.5f}, {"zapper", 0.3f}};
};

enum Hit { HIT_NONE = 0, HIT_ARMOR = 1, HIT_WEAK = 2 };

struct Boss {
  std::string name, call;
  float hp = 1, maxHp = 1, bonus = 0;
  float x = PW / 2, y = -200, t = 0, flash = 0, atkT = 0, nt = 0, cool = 2.5f, vulnMul = 1, dieT = 0;
  int atk = -1, n = 0, step = 0;
  bool entered = false, dying = false;
  std::optional<float> t0;
  virtual ~Boss() = default;
  virtual Pt target() = 0;
  virtual Ell bounds() = 0;
  virtual Hit test(float x, float y, float r) = 0;
  virtual bool touch(const Player& p) = 0;
  virtual void update(float dt) = 0;
  virtual void draw(Canvas& ctx) = 0;
};

struct Level {
  std::string name, theme, song, bossSong, boss, sub;
  float speed;
  int seed;
  WallDef walls;
  std::vector<std::vector<std::string>> halves;
};

struct Next { int level = 0, half = 0; };
struct Run {
  double score = 0;
  int credits = 2000, lives = 2, level = 0, half = 0, bombs = 1, kills = 0;
  bool cheated = false, overPending = false;
  float energy = 100;
  std::map<std::string, int> w;
  Next next;
};
struct Group { int n, killed; };
struct Queued { float at; std::function<void()> fn; };
struct ClearBonus { double boss = 0, perfect = 0; float ratio = 0; };
struct Stats { int spawned = 0, killed = 0; };

enum class Phase { Intro, Fight, Warning, Boss, BossDeath, Clear, SectionClear };

// weapon names in display order and their maximum levels
extern const std::vector<std::string> WKEYS;
extern std::map<std::string, int> WMAX;
extern std::map<std::string, std::string> WNAME;
extern std::vector<Level> LEVELS;
extern std::map<std::string, EDef> ED;

extern bool cheat;
extern bool god;  // test mode: the ship takes no damage, the score still counts
extern Run run;
extern const Level* L;
extern std::string theme;
extern Walls walls;
extern std::vector<EP> enemies;
extern std::vector<Shot> pb;
extern std::vector<EShot> eb;
extern std::vector<Pickup> pickups;
extern std::vector<Mine> mines;
extern std::vector<Bolt> bolts;
extern std::vector<Drone> drones;
extern std::vector<Queued> queue;
extern std::vector<Warn> warns;
extern std::vector<Obstacle> obstacles;
extern std::vector<Pt> electro;
extern std::map<int, Group> groups;
extern float dist, speed, t, phaseT, over, gameOverT;
extern Phase phase;
extern bool mouseMode, jingled;
extern std::unique_ptr<Boss> boss;
extern Player player;
extern Stats stats;
extern ClearBonus clearBonus;
extern std::vector<std::string> seq;
extern size_t seqIndex;
extern float nextPattern;
extern std::function<void()> onGameOver;

inline float wAt(float y) { return dist + PH - y; }
inline float leftAt(float y) { return walls.L(wAt(y)); }
inline float rightAt(float y) { return PW - walls.R(wAt(y)); }
inline float hpMul() { return 1 + 0.25f * run.level; }
inline float bmul() { return 1 + 0.1f * run.level; }
int lv(const std::string& k);
inline float maxEnergy() { return 100.f + 30 * run.w["armor"]; }

void newRun();
void startSection(int level, int half);
void addScore(double n, std::optional<float> x = {}, std::optional<float> y = {});
void hurt(float dmg);
void useBomb();
void update(float dt);
void draw(Canvas& ctx);
void drawShip(Canvas& ctx, float x, float y, const std::map<std::string, int>& w, float bank, float alpha = 1, bool white = false);
float progress();
void setPhase(Phase p);
Rect obstRect(const Obstacle& o);
Obstacle& addObstacle(const ObstacleOpt& o);
const Obstacle* obstHit(float x, float y, float r);
void edgeWarn(float x, float y);
void initDeep();  // stages 5-8 (deep.cpp)
void initWorld();
void drawObstacle(Canvas& ctx, const Obstacle& o, float x, float y, float w, float h, float t);
void drawWarn(Canvas& ctx, const Warn& w);

// building blocks (also for the later ages)
EP spawn(const std::string& type, SpawnOpt o = {});
void eshot(float x, float y, float a, float spd, EShotOpt o = {});
void ring(float x, float y, int n, float spd, float off = 0, EShotOpt o = {});
float aim(const Enemy& e);
bool canShoot(const Enemy& e);
float safeX(float x, float m, float y = -40);
void q(float delay, std::function<void()> fn);
int group(int n);
void killEnemy(Enemy& e, bool byPlayer);
void damageEnemy(Enemy& e, float dmg, float x, float y, bool quiet = false);
void drop(float x, float y, const std::string& kind);
bool hitE(const Enemy& e, float x, float y, float r);
void bossDamage(float dmg, bool bomb = false);
inline bool circHit(const Pt& c, float x, float y, float r) { return U::dist2(c.x, c.y, x, y) < (c.r + r) * (c.r + r); }
inline bool ellHit(const Ell& c, float x, float y, float r) { float dx = (x - c.x) / (c.rx + r), dy = (y - c.y) / (c.ry + r); return dx * dx + dy * dy < 1; }
float swayT(Boss& b);
void enter(Boss& b, float dt, float ty);
inline void endAtk(Boss& b, float cool) { b.atk = -1; b.cool = cool; }
inline void startAtk(Boss& b, int n) { b.atk = b.step++ % n; b.atkT = 0; b.n = 0; b.nt = 0; }
void beamHit(float x, float y, float a);
void drawBeam(Canvas& ctx, float x, float y, float a, bool on, float t);
struct Pattern { float dur; std::function<void()> run; };
extern std::map<std::string, Pattern> PAT;
extern std::map<std::string, std::function<std::unique_ptr<Boss>()>> BOSSES;
}  // namespace G
