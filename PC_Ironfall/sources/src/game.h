// IRONFALL (native): the game - player, weapons, items, camera, stage flow (game.js), enemies (enemies.js, bestiary.js) and bosses (bosses.js)
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include "audio.h"
#include "gfx.h"
#include "phys.h"
#include "theme.h"

namespace IR {
// a short word that names a state ("walk", "hidden" ...)
struct Tag {
  const char* s = "";
  Tag() = default;
  Tag(const char* v) : s(v) {}
  bool operator==(const char* o) const { return s == o || std::string_view(s) == o; }
  bool operator!=(const char* o) const { return !(*this == o); }
};

/* ---------- shots ---------- */
enum class PK { spread, laser, bounce, flame, homing, mine };
struct PBullet { PK kind; double x, y, vx, vy, life = 1, dmg = 1, r = 6, t = 0, max = 1; int lvl = 1, pierce = 0, bounces = 0; bool hasHits = false; std::vector<uint32_t> hits; };
enum class EK { orb, bolt, missile, bomb, shard, spore, fire };
struct EBullet { double x, y, vx, vy, t = 0, life = 4, r = 6, dmg = 9; EK kind = EK::orb; double g = 0, homing = 0; int64_t rgb = -1; };
// the options of a hostile shot: only what is set replaces the defaults
struct Sh {
  EK kind = EK::orb; double r = 6, life = 4, g = 0, homing = 0, dmg = -1; int64_t rgb = -1;
  Sh() = default;
  Sh(EK k) : kind(k) {}
  Sh& R(double v) { r = v; return *this; }
  Sh& L(double v) { life = v; return *this; }
  Sh& G(double v) { g = v; return *this; }
  Sh& H(double v) { homing = v; return *this; }
  Sh& D(double v) { dmg = v; return *this; }
  Sh& C(uint32_t v) { rgb = v; return *this; }
};

/* ---------- enemies ---------- */
struct Enemy;
using EP = std::shared_ptr<Enemy>;
struct Def {
  const char* name = "";
  bool isWorm = false;
  std::function<void(Enemy&)> init;
  std::function<void(Enemy&, double)> update;
  std::function<void(Canvas&, Enemy&)> draw;
  std::function<void(Enemy&, double, double)> onHit;
  std::function<void(Enemy&)> onDeath;
  std::function<bool(Enemy&, double, double)> armorHit;
};
struct Spawn { std::string type; double x = 0, y = 0; int state = 0; };  // state: 0 idle, 1 alive, 2 dead
struct Enemy {
  const Def* def = nullptr;
  uint32_t id = 0;
  double x = 0, y = 0, vx = 0, vy = 0, t = 0, hp = 1, maxHp = 1, w = 30, h = 30, r = 18, face = -1, flash = 0, score = 100, dmg = 15, st = 0, cd = 0;
  bool dead = false, invuln = false, harmless = false, noHome = false, armor = false, onGround = false;
  int64_t debris = -1, boomRGB = -1;
  const char* drop = nullptr;
  Spawn* spawn = nullptr;
  double gyroCd = 0;
  int ghost = -1;  // flyers: 1 = passes through walls, 0 = does not, -1 = not decided yet
  // what the single kinds keep in mind
  Tag mode;        // "state" or "mode" in the browser version
  double hx = 0, hy = 0, ph = 0, dir = 0, y0 = 0, aim = 0, burst = 0, base = 0, rise = 0, spit = 0, turn = 1, gy = 0, sway = 0, headX = 0, headY = 0, baseX = 0, fuse = -1, stop = 0, ox = 0, oy = 0, open = 0, jumpT = 0,
         spd = 0, bite = 0, len = 0, alpha = 1, zap = 0, charge = 0, stroke = 0, kick = 0, rot = 0, side = 1, bt = 0;
  int idx = 0;
  bool wake = false, hit = false, leap = false, hop = false, ink = false, shotUp = false, hasBase = false;
  std::vector<EP> kids;
};
struct SpawnOpt { double vx = 0, vy = 0, dir = 0; int idx = 0; Spawn* spawn = nullptr; };
namespace Enemies {
void init();
const Def* find(const std::string& type);
}

/* ---------- bosses ---------- */
struct Part { double x = 0, y = 0, r = 0; bool weak = false, closed = false; double hp = -1, flash = 0; bool hasHp = false; };
struct Boss {
  std::string type, name;
  double x = 0, y = 0, hp = 500, maxHp = 500, t = 0, st = 0, flash = 0, dying = 0, score = 20000, vulnMul = 1;
  Tag state = "enter";
  bool entered = false, dead = false;
  Arena a;
  std::vector<Part*> parts;
  struct Wave { double x, dir, speed, life; };
  struct Beam { double y, warn, dur, h, t; bool fired; };
  struct Timer { double d; std::function<void()> fn; };
  std::vector<Wave> waves;
  std::vector<Beam> beams;
  std::vector<Timer> timers;
  virtual ~Boss() = default;
  virtual void update(double dt) = 0;
  virtual void draw(Canvas& g) = 0;
  virtual void drawBack(Canvas&) {}
  virtual void smokeStep() {}                  // decoration once per step
  virtual void onPartDestroyed(Part&) {}
  virtual std::string vulnText() { return ""; }
  int hitTest(double x, double y, double r);   // 0 miss, 1 armour, 2 weak spot
  void damage(double dmg, double x, double y);
  void damageSeg(double x0, double y0, double x1, double y1, double dmg);
  void lineHit(double dmg);
  bool target(double& x, double& y);
  void die();
  bool baseUpdate(double dt);
  void wave(double x, double dir, double speed = 520) { waves.push_back({x, dir, speed, 2.6}); }
  void beam(double y, double warn = 0.9, double dur = 0.8, double h = 26);
  void drawHazards(Canvas& g);
};
namespace Bosses { std::unique_ptr<Boss> create(const std::string& type, const Arena& a); }

/* ---------- the rest of the world ---------- */
struct Item { std::string type; double x = 0, y = 0, vx = 0, vy = 0, p = 0; bool fixed = true; double life = 1e9, delay = 0; };
struct CrusherS { double x, top, floor, w; int state; double st, h; };  // 0 up, 1 warn, 2 down, 3 hold, 4 rise
struct Check { double x, y; bool on; double t; };
struct Line { double x, d, t; std::vector<uint32_t> hit; bool bossHit; };
struct Mine { double x, y, vx, vy, t; };
struct Crumble { int k, tx, ty; double t; bool gone; };
struct Run {
  double score = 0; int lives = 5, stage = 0; bool cheated = false; int diamonds = 0; double nextLife = 100000;
  std::string weapon = "spread"; int power = 1, lines = 3, gyros = 3; double energy = 100; int kills = 0;
};
struct Intent { bool left = false, right = false, up = false, down = false, jump = false, jumpHit = false, fire = false, beam = false, line = false, gyro = false, aimed = false; double aim = 0; };
struct Msg { std::string s; double t = 0; };

namespace G {
constexpr double MAX_E = 100;
extern bool cheat, showMap, bossDone, mouseMode, decor;
extern Run run;
extern std::shared_ptr<Level> lv;
extern double t, phaseT, zoom, vw, vh, time, jetX, gameOverT;
extern Tag phase;
extern Pt cam, cp;
extern Player player;
extern std::vector<EP> enemies;
extern std::vector<PBullet> pb;
extern std::vector<EBullet> eb;
extern std::vector<Line> lines;
extern std::vector<Mine> mines;
extern std::vector<Mote> ambient;
extern std::vector<Item> items;
extern std::vector<Mover> movers;
extern std::vector<CrusherS> crushers;
extern std::vector<Check> checkpoints;
extern std::vector<Spawn> spawns;
extern std::unique_ptr<Boss> boss;
extern Arena arena;
extern bool hasArena;
extern Msg msg;
extern struct Bonus { double time = 0, boss = 0, ratio = 0; } clearBonus;
extern struct Stats { int spawned = 0, killed = 0; } stats;
extern std::function<Intent()> bot;
extern std::function<void()> onGameOver;

const std::vector<std::pair<std::string, std::string>>& weapons();  // key and name in the order of the cheat key
std::string weaponName(const std::string& key);
void newRun(int stage = 0);
int reached();
void addScore(double n);
void addScore(double n, double x, double y);
void startStage(int index);
void update(double dt);
void drawnStep();
void draw(Canvas& g);
bool toBoss();
double progress();
bool locked();

bool solidAt(double px, double py);
bool boxSolid(double x0, double y0, double x1, double y1);
MoveRes moveBody(Body& b, double dt, bool useArena = false, bool oneway = true);
bool onSolidGround(double x, double y, double hw = 4);
bool sees(double x0, double y0, double x1, double y1);
struct Box { double x0, y0, x1, y1; };
Box playerBox();
void hurtPlayer(double dmg);                   // from nowhere in particular
void hurtPlayer(double dmg, double fromX);
EP spawnEnemy(const std::string& type, double x, double y, const SpawnOpt& o = SpawnOpt());
void damageEnemy(Enemy& e, double dmg, double x, double y, const char* kind);
void killEnemy(Enemy& e);
void eshoot(double x, double y, double vx, double vy, const Sh& o = Sh());
double aimAt(double x, double y, double speed, double spread, double& vx, double& vy);  // returns the angle
bool segCircle(double x0, double y0, double x1, double y1, double cx, double cy, double r);
void dropItem(const std::string& type, double x, double y, double vx = 0, double vy = -380);
}  // namespace G

namespace Spr {
struct PlayerOpt { double face = 1; Tag state; double t = 0, aim = 0, run = 0; bool back = false; double vy = 0; bool jet = false; double muzzle = 0; uint32_t muzzleRGB = 0; double roll = 0; bool flash = false; };
void player(Canvas& g, double x, double y, const PlayerOpt& o);
void item(Canvas& g, const Item& it, double t);
void pbullet(Canvas& g, const PBullet& b);
void mine(Canvas& g, const Mine& m);
void ebullet(Canvas& g, const EBullet& b);
}
}  // namespace IR
