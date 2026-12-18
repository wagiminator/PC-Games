// X-FATHOM (native): the game world – stages, the ship, hulls, weapons, satellites, enemies and bosses
// (counterpart of world.js; the enemies and bosses of the first four stages are in sea.cpp, the deep zone in deep.cpp)
#pragma once
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "gfx.h"

namespace G {
constexpr float W = U::W, H = U::H;
struct Pt { float x = 0, y = 0; };

/* ---------- stages ---------- */
struct Shape { float base = 0, amp = 0, scale = 1; };
struct Level {
  std::string name, sub, song, theme, boss, bossSong = "boss";
  float scroll = 72;
  int seed = 1;
  Shape floor, ceil;
  bool hasCeil = true;
  std::vector<std::string> seq;
};
extern std::vector<Level> LEVELS;
extern const Level* L;
// floor and ceiling of a stage
Terr makeTerrain(const Level& lv, bool live = true);

/* ---------- the run, the ship ---------- */
struct Hull { std::string id, name; int price; float energy, speed; int sats; float r, dmg; std::string desc; };
extern const std::vector<Hull> HULLS;
extern const std::vector<std::string> FORMATIONS;
extern const std::map<std::string, std::string> WEAPONS;
struct Run {
  double score = 0;
  long credits = 10000;
  int lives = 2, level = 0, next = 0;
  bool cheated = false;
  std::string weapon = "pulse";
  std::map<std::string, bool> owned;
  int power = 1, pods = 0, armor = 0, engine = 0, novas = 1, formation = 0, kills = 0, hull = 0;
  bool homing = false, torpedo = false, rear = false, side = false, shield = false;
  bool hulls[4] = {true, false, false, false};
  float energy = 90;
  Pt podPos[3] = {{10, -58}, {10, 58}, {-78, 0}};
  bool* flag(const std::string& id);
};
struct Player {
  float x = -70, y = H / 2, vx = 0, vy = 0, r = 8, inv = 3, respawn = 0, fireT = 0, homT = 0.5f, torT = 0.8f, rearT = 0, sideT = 0;
  float hitFl = 0, shield = 60, shieldT = 0, shieldFl = 0, tilt = 0, thrust = 0, slowK = 1, glue = 0;
  int anti = 0, latched = 0;
  bool dead = false, entering = true, exiting = false;
  std::vector<float> hist;
};
extern Run run;
extern Player player;
extern bool cheat, god, mouseMode;
const Hull& hull();
float maxEnergy();
int podMax();
void setHull(int i);
float shipHalf();
void newRun();
void startLevel(int i);
void addScore(double n, float x = NAN, float y = NAN, float creditShare = 0.5f);
void hurt(float dmg);
void cycleFormation();
void useNova();

/* ---------- creatures ---------- */
enum Side : uint8_t { NOSIDE, FLOOR, CEIL };
struct EDef;
struct Enemy;
using EP = std::shared_ptr<Enemy>;
struct Enemy {
  const EDef* d = nullptr;
  std::string type, spr;
  float x = W + 60, y = H / 2, vx = 0, vy = 0, t = 0, ang = 0, flash = 0, rx = 0, ry = 0, hp = 0, score = 0;
  bool dead = false, hidden = false, over = false, byPlayer = false, flip = false, noStat = false;
  Side side = NOSIDE;
  int group = 0, idx = 0;
  // state of the different kinds
  float baseY = 0, amp = NAN, freq = 0, ph = 0, fireT = 0, sc = 0, ox = 0, oy = 0, lastS = 0, lungeT = 0, leaveT = 0, sw = 0, lt = 0, ht = 0;
  float ripe = 0, rot = 0, hold = 0, grow = 0, cyc = 0, wall = 0, vr = 0, cool = 0, dropT = 0, ct = 0, face = 0, open = 0, jx = 0, jy = 0;
  float t0 = 0, dripT = 0, life = 0, fade = 0, hdg = NAN, runT = 0, germ = 0, lockT = 0, a = 0, spin = 0, st1 = 0, back = 0, jumpT = 0;
  float y0 = 0, tx = 0, ty = 0, shedT = 0, lashA = 0, lashT = 0;
  float x0 = 0, shootT = 0, hopT = 0, spd = 0, arm = -1, home = 0, cycle = 0, bt = 0, fireAt = 0, spawnT = 0, dir = 0, off = 0;
  int phase = 0, gen = 0, st = 0, shake = 0, fr = 0, beats = 0, last = -1, col = 0, runs = 0, burst = 0, flipped = -1;
  int state = 0, mode = 0, gi = 0, gn = 1;
  bool ripened = false, fired = false, popped = false, raged = false, side2 = false, germed = false, folded = false, armored = false;
  bool head = false, lash = false, lashHit = false;
  bool shot = false, shot2 = false, timeout = false, air = false, turn = false;
  EP lead, mate, headE;
  std::vector<EP> segs;
  std::vector<Pt> hist;
};
struct EDef {
  float hp = 1, rx = 10, ry = 10, score = 0;
  std::string spr;
  bool anchored = false, free = false, hazard = false, noDrop = false, noTouch = false, noScale = false, rooted = false, fragile = false;
  float touch = 0;
  int drop = 0;  // 1: power or energy, 2: any item
  std::function<void(Enemy&)> init, onDeath, burst;
  std::function<void(Enemy&, float)> update;
  std::function<void(Canvas&, Enemy&, bool)> draw;
  std::function<bool(Enemy&, float, float)> blocks;
};
extern std::map<std::string, EDef> ED;
EDef& def(const std::string& name, float hp, float rx, float ry, float score, const std::string& spr = "");

// options of a spawn: position and whatever else the caller sets before the creature's init
struct SO {
  float x = NAN, y = NAN;
  bool noStat = false;
  std::function<void(Enemy&)> f;
  SO() = default;
  SO(float x_, float y_) : x(x_), y(y_) {}
  SO& X(float v) { x = v; return *this; }
  SO& Y(float v) { y = v; return *this; }
  SO& ns() { noStat = true; return *this; }
  SO& set(std::function<void(Enemy&)> g) { f = std::move(g); return *this; }
};
EP spawn(const std::string& type, const SO& o = SO());
extern std::vector<EP> enemies;
void damageEnemy(Enemy& e, float dmg, float x, float y);
void killEnemy(Enemy& e, bool byPlayer);
void drop(float x, float y, const std::string& kind);

/* ---------- shots ---------- */
struct EO {
  std::string k = "e_orb";
  float r = 6, dmg = 20, g = 0, home = 0, drift = 0, sc = 1, spin = 0;
  bool solid = false, rot = false;
  std::function<void()> onHit;
  EO& K(const std::string& v) { k = v; return *this; }
  EO& R(float v) { r = v; return *this; }
  EO& D(float v) { dmg = v; return *this; }
  EO& Gr(float v) { g = v; return *this; }
  EO& Home(float v) { home = v; return *this; }
  EO& Drift(float v) { drift = v; return *this; }
  EO& Solid(float s = 1) { solid = true; sc = s; return *this; }
  EO& Spin(float v) { spin = v; return *this; }
  EO& Rot() { rot = true; return *this; }
  EO& Hit(std::function<void()> f) { onHit = std::move(f); return *this; }
};
struct EShot {
  float x, y, vx, vy, t = 0;
  EO o;
};
extern std::vector<EShot> eb;
void eshot(float x, float y, float a, float spd, const EO& o = EO());
// a shot with its own velocity (lobbed globs, nets, tar)
void eshotV(float x, float y, float vx, float vy, const EO& o);
void ring(float x, float y, int n, float spd, float off = 0, const EO& o = EO());

/* ---------- helpers for the creatures ---------- */
float floorAt(float x);
float ceilAt(float x);
float safeY(float y, float m, float x = W + 40);
float hpMul();
float bmul();
float aim(const Enemy& e);
float aimFrom(float x, float y);
bool canShoot(float x);
inline bool canShoot(const Enemy& e) { return canShoot(e.x); }
void place(Enemy& e, float off);
bool hitE(const Enemy& e, float x, float y, float r);
void q(float delay, std::function<void()> fn);
inline int lvl() { return run.level; }
inline int more(int n) { return n + lvl() / 2; }
// a red splash instead of a fiery explosion: cells burst, they do not burn
void splat(float x, float y, float size, Rgb rgb = Rgb(200, 20, 40), Rgb ringCol = Rgb(255, 150, 160), bool quiet = false);
float segDist(float px, float py, float x1, float y1, float x2, float y2);

/* ---------- attack patterns ---------- */
struct Pat { float dur; std::function<void()> run; };
extern std::map<std::string, Pat> PAT;

/* ---------- bosses ---------- */
struct Hit { int k = 0; void* part = nullptr; };  // 0 nothing, 1 weak spot, 2 armour, 3 a part (hitPart)
inline Hit weak() { return Hit{1, nullptr}; }
inline Hit armor() { return Hit{2, nullptr}; }
inline Hit part(void* p) { return Hit{3, p}; }
struct Bounds { float x, y, rx, ry; };
struct Circ { float x, y, r; };
inline bool circHit(const Circ& c, float x, float y, float r) { return U::dist2(c.x, c.y, x, y) < (c.r + r) * (c.r + r); }
struct Boss {
  std::string name, call;
  float hp = 1, maxHp = 1, x = W + 300, y = H / 2, t = 0, flash = 0, atkT = 0, nt = 0, cool = 2.5f, dieT = 0, cx = 0, vulnMul = 1, bonus = 20000;
  int atk = -1, n = 0, step = 0;
  bool entered = false, dying = false, rooted = false;
  float t0 = NAN, x0 = 0;  // where the entry ended (sway)
  virtual ~Boss() = default;
  virtual void update(float dt) = 0;
  virtual void draw(Canvas& ctx) = 0;
  virtual void drawFront(Canvas&) {}
  virtual Hit test(float x, float y, float r) = 0;
  virtual void hitPart(void*, float, float, float) {}
  virtual bool touch(const Player& p) = 0;
  virtual Bounds bounds() = 0;
  virtual Circ core() = 0;
};
extern std::unique_ptr<Boss> boss;
extern std::map<std::string, std::function<std::unique_ptr<Boss>()>> BOSSES;
void bossDamage(float dmg, bool nova = false);
void endAtk(Boss& b, float cool);

/* ---------- state ---------- */
enum Phase { INTRO, FIGHT, WARNING, BOSS, BOSSDEATH, CLEAR };
extern Phase phase;
extern float phaseT, camX, scroll, flow, t, gameOverT, nextPattern;
extern int seqIndex;
extern Terr terr;
extern const Gfx::Theme* theme;
struct Stats { int spawned = 0, killed = 0; };
extern Stats stats;
struct ClearBonus { double boss = 0, perfect = 0; float ratio = 0; bool set = false; };
extern ClearBonus clearBonus;
extern std::function<void()> onGameOver;
// fixed obstacles (deep zone): indestructible, they block shots and the ship
// from "floor"/"ceil": a column that stands on the terrain, len = visible length; from "free": a floating block at y
struct Obstacle {
  std::string kind = "girder", from = "floor";
  float wx = 0, w = 48, y0 = 0, y1 = 0;
  std::shared_ptr<Img> pic;  // drawn once (obstacles do not change)
  float pad = 24;
};
struct ObstOpt {
  std::string kind = "girder", from = "floor";
  float w = 48, len = 200, gap = 200, h = 30, y = NAN, ytop = NAN, ybot = NAN;
};
extern std::vector<Obstacle> obstacles;
Obstacle& addObstacle(const ObstOpt& o);
bool obstHit(float x, float y, float r);
// red arrows at the screen edge before an enemy arrives from there
struct Warn { float x, y, a, t = 0, life = 0.9f; };
extern std::vector<Warn> warns;
void edgeWarn(float x, float y);
void setPhase(Phase p);
float progress();
void initWorld();
void update(float dt);
void draw(Canvas& ctx);
void drawEnemy(Canvas& ctx, Enemy& e);

/* ---------- the stages (sea.cpp: stages 1-4, deep.cpp: the deep zone, stages 5-8) ---------- */
void initSea();
void initDeep();
void chain(const std::string& type, int n, float y);
// side-to-side drift of a boss after it has swum in, starting exactly where the entry ended
float sway(Boss& b, float w, float amp);
inline bool ellHit(const Bounds& c, float x, float y, float r) { float dx = (x - c.x) / (c.rx + r), dy = (y - c.y) / (c.ry + r); return dx * dx + dy * dy < 1; }
// a glowing eye or core in a socket of a boss bitmap, its pupil follows the player
void drawEye(Canvas& ctx, Boss& b, const Circ& c, const char* c0, const char* c1, const char* c2, Rgb glow, Rgb shield, bool slitH = false);
void drawObstacle(Canvas& ctx, Obstacle& o, float x);
void drawWarn(Canvas& ctx, const Warn& w);
}  // namespace G
