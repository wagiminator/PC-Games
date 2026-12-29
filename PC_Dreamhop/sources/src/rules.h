// DREAMHOP (native): the rules of the dream - tiles, movement, Lulu, everything that lives in a level, the bosses and
// the levels (counterpart of core.js, things.js, bosses.js and levels.js). No drawing and no sound in here: what
// happens is told through a Hook. All numbers are doubles, as in JavaScript, so that a level runs exactly as in the browser.
#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "core.h"

namespace DH {
constexpr double TS = 64;
constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
inline bool undef(double v) { return std::isnan(v); }
inline double sgn(double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; }
inline int fl(double v) { return (int)std::floor(v); }
inline double jsRound(double v) { return std::floor(v + 0.5); }

namespace T {
enum : int { AIR, ROCK, STONE, BRICK, GEMB, POW, SURP, USED, HGEM, HUP, ONE, SPIKE, LIQ, WATER, UP, DOWN, UA, UB, DA, DB, CRUMB, RED, BLUE,
             CONVR, CONVL, VINE, ICE, JELLY, SPIKED, BEATA, BEATB, GLOW, VBLOCK, CLOUD, COUNT };
}
// slopes: height at the left and the right edge
struct Slope { double a, b; };
const Slope* slopeOf(int id);
bool isHard(int id);

namespace K { constexpr double GRAV = 3500, JUMP = -1350, RUN = 430, SLIDE = 860, FALL = 1250, W = 38, H = 78, BEAT = 1.5, GLIDE = 175; }

/* ---------- bodies ---------- */
struct Body {
  double x = 0, y = 0, w = 40, h = 40, vx = 0, vy = 0;  // x: middle, y: feet
  double g = NaN;                                       // direction of gravity (1 or -1)
  double land = 0;
  int slope = 0, tid = 0, on = 0;
  bool ground = false, drop = false;
  double _x = NaN, _y = NaN;  // place at the last step (for drawing between two steps)
};

enum Kind : int { K_gem, K_star, K_item, K_shot, K_spring, K_check, K_bed, K_sign, K_lamp, K_flip, K_burrow, K_door, K_cannon, K_loop, K_cart, K_cartend,
                  K_pillow, K_flyend, K_trig, K_grow, K_cstar, K_mill, K_deco, K_plat, K_bertha, K_gob, K_stal, K_stamp, K_es,
                  K_bug, K_gummy, K_snail, K_clocky, K_hedge, K_crab, K_sour, K_frog, K_muffin, K_ball, K_bee, K_donut, K_comet, K_mouse, K_bat, K_plane,
                  K_miner, K_lolly, K_soldier, K_nib, K_jellyf, K_ghost, K_cloudy, K_blimp, K_arena, K_fistp, K_zap, K_COUNT };

enum class Mode : int { None, Loop, Cannon, Shot, Warp, Fly, Climb, Cart };

struct Ent : Body {
  Kind k = K_gem;
  int id = 0;
  double t = 0, x0 = 0, y0 = 0;
  double A = NaN, per = 0, ph = 0, R = 0, w0 = 0, v = 0, L = 0, x1 = 0, y1 = NaN, y2 = NaN;
  double a = NaN, a0 = 0, da = 0, dx = 0, dy = 0, ang = 0, cx = 0, cy = 0, px = NaN, py = NaN, pw = 0, pdx = 0, pdy = 0;
  double st = 0, tt = 0, wt = 0, fy = 0, ft = 0, sq = 0, up = 0, dt = 0, H = 0, wk = 0, trig = 0, ly = 0, rum = 0, step = 0, kk = 0, life = 0;
  double cool = NaN, jt = NaN, go = 0, kt = 0, d = 0, face = 0, hang = 0, bty = 0, sh = NaN, pu = 0, hp = 0, flash = 0, span = 0, dur = 0, sc = 1, lean = 0;
  double x0a = 0, x1a = 0, fx = NaN, fyIn = NaN, rl = NaN, rr = NaN;
  int dir = 0, n = 0, i = 0, c = 0, r = 0, dead = 0;
  bool gone = false, awake = false, off = false, hardtop = false, lock = false, in = false, hits = false, thru = false, fly = false, spl = false, shy = false, ledge = true;
  std::string sk, ty, to, txt, it, fn, mode;
  std::vector<std::pair<int, int>> seg, wall;
};

struct Player : Body {
  double face = 1, coy = 0, buf = 0, inv = 1.2, dead = 0, pound = 0, cd = 0, shoot = 0, idle = 0, la = 0, lv = 0, mt = 0, run = 0, skid = 0, dropT = 0, tx = 0, ty = 0;
  int chain = 0, ref = -1;
  Mode mode = Mode::None;
  double ax = 0, ay = 0, avx = 0, avy = 0, aT = 0;  // the way from a cannon to its aim, aT = seconds, 0 = free flight
  bool held = false, glide = false, swim = false, slide = false, up = false, jumped = false, warped = false, up2 = false;
};

struct Run { double score = 0; int lives = 5, gems = 0, power = 0, hearts = 3, level = 0; bool cheated = false; };
struct Check { double x, y; int sw = 0; double g = 1; std::string mode; int got = 0; };
struct Fist { double x, y; int st; double t, d, v = 0, _x = NaN, _y = NaN; };
struct BossS : Body {
  int n = 0, k = 0;
  double fy = 0, x0 = 0, x1 = 0, hp = 0, max = 0, t = 0, tt = 0, inv = 0, dead = 0, face = -1, hx = NaN, hy = NaN, fl = 0, sq = 0, sad = 0, q = 0, rise = 0, L = 0, a = 0, d = 0, Lm = 0;
  std::string st = "in";
  bool ph = false, over = false, hug = false, low = false, warn = false;
  std::vector<Fist> f;
};
struct Rise { double v = 0, gap = 0, pull = 0, start = 0, y = 0, end = 0, _x = NaN, _y = NaN; bool on = false; };
struct Auto { double x = 0, v = 0, x1 = 0; bool stop = false; };
struct Arena { double x0, x1; };
struct Crumb { int c, r; double t; };

struct State {
  double t = 0; uint32_t rng = 1;
  std::vector<uint8_t> map;
  std::vector<std::unique_ptr<Ent>> ents;
  int nid = 1;
  Run* run = nullptr;
  bool clear = false;  // phase "clear" (otherwise "play")
  double phaseT = 0;
  int sw = 0;
  double light = 0, freeze = 0, shield = 0, shake = 0, flash = 0;
  int n = 0;
  std::vector<Crumb> crumb, bumps;
  std::unique_ptr<Rise> rise;
  std::unique_ptr<Auto> autoS;
  std::unique_ptr<Arena> arena;
  std::unique_ptr<BossS> boss;
  int got = 0;
  std::unique_ptr<Check> check;
  double time = 300;
  int hits = 0;
  std::string tip; double tipT = -10;
  bool wob = false;
  bool hasSafe = false; double safeX = 0, safeY = 0;
  Player p;
};

/* ---------- levels ---------- */
struct Zone { double x0, x1, y0, y1; double fx = 0, fy = 0, max = 0, per = 0, duty = 0, ph = 0; };
struct Room { int x0 = 0, x1 = 0, y0 = 0, y1 = 0; bool side = false, tall = false; };
struct Level;
struct LevelDef {
  std::string name, sub, music;
  int world = 0, sky = 1;
  double time = 300;
  bool storm = false, dark = false, rails = false, sea = false, slip = false, tower = false, flipJump = false, beat = false, fly = false;
  double grav = 0;
  bool hasRise = false; Rise rise;
  void (*build)(struct LevelDef&, Level&) = nullptr;
};
struct Level {
  int w = 0, h = 0, n = 0, stars = 0, topRow = 0;
  std::vector<uint8_t> map;
  std::vector<Ent> ents;
  std::vector<Zone> zones;
  std::map<std::string, std::pair<double, double>> marks;
  std::vector<Room> rooms;
  LevelDef def;
  double startX = 0, startY = 0;
};
namespace Levels {
extern const std::vector<std::string> WORLDS;
std::vector<LevelDef>& defs();
std::shared_ptr<Level> build(int n);
}

/* ---------- the running dream ---------- */
struct Inp { bool l = false, r = false, u = false, d = false, jump = false, jumpHit = false, fire = false, dHit = false; };
struct Hook {
  virtual ~Hook() = default;
  virtual void fx(const char* n, double x, double y, double a) = 0;
  virtual void text(double x, double y, const std::string& s) = 0;
  virtual void snd(const char* n) = 0;
  virtual void tile(int c, int r) = 0;
  virtual void died() = 0;
  virtual void cleared() = 0;
  virtual void bossdead() = 0;
  virtual void storm() = 0;
};

struct Def {
  const char* name = "";
  double w = 40, h = 40, range = 900;
  bool foe = false, air = false, tough = false, always = false, stomp = true;
  void (*init)(Ent&) = nullptr;
  void (*plat)(Ent&, double) = nullptr;
  void (*step)(Ent&, double, Player&) = nullptr;
  bool (*onStomp)(Ent&) = nullptr;
};

namespace C {
extern std::unique_ptr<State> s;
extern std::shared_ptr<Level> lv;
extern bool cheat;
extern Hook* hook;
extern Inp* inp;
const Def& def(Kind k);
inline const Def& def(const Ent& e) { return def(e.k); }
Kind kindOf(const std::string& n);

Run newRun();
State& start(std::shared_ptr<Level> level, Run& run, const Check* at = nullptr);
Ent& spawn(Kind k, double x, double y, const Ent& o = Ent());
Ent* byId(int id);
double rnd();
void fx(const char* n, double x = 0, double y = 0, double a = NaN);
void text(double x, double y, const std::string& s);
void snd(const char* n);
int tile(int c, int r);
void setTile(int c, int r, int v);
int beat();
bool solid(int id);
bool solidAt(double x, double y);
double slopeY(int id, int c, int r, double x);  // NaN where there is no slope
bool moveX(Body& b, double dx);
bool moveY(Body& b, double dy, bool who = false);
void bump(int c, int r);
void smash(int c, int r, bool quiet = false);
Ent& item(const std::string& k, double x, double y);
void score(double n, double x = NaN, double y = NaN);
void gem(int n);
void life();
void kill(Ent& e, bool flip, double pts);
bool hurt(double srcX = NaN);
void die(const std::string& how);
bool hit(const Ent& e, double m = 0);
void clear();
void checkpoint(const Ent& e);
void step(Inp& inp, double dt);
}  // namespace C

namespace Boss {
struct BDef { const char* name; double hp, w, h; };
extern const BDef DEF[5];
void step(BossS& b, double dt);
bool shot(BossS& b, Ent& q);
bool hit(BossS& b, double dmg);
void head(const BossS& b, double& x, double& y);
void neck(const BossS& b, double& x, double& y);
void arenaStep(Ent& e, double dt, Player& p);
void fistPlat(Ent& e, double dt);
void fistStep(Ent& e, double dt, Player& p);
void zapStep(Ent& e, double dt, Player& p);
}
}  // namespace DH
