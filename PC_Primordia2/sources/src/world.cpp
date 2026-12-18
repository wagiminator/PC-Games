#include "world.h"
#include <cctype>
#include "audio.h"
#include "input.h"
#include "prof.h"

namespace A = Audio;
namespace I = Input;

namespace G {
using U::TAU;
using U::PI;

bool cheat = false;
bool god = false;
Run run;
const Level* L = nullptr;
std::string theme = "ocean";
Walls walls;
std::vector<EP> enemies;
std::vector<Shot> pb;
std::vector<EShot> eb;
std::vector<Pickup> pickups;
std::vector<Mine> mines;
std::vector<Bolt> bolts;
std::vector<Drone> drones;
std::vector<Queued> queue;
std::vector<Warn> warns;
std::vector<Obstacle> obstacles;
std::vector<Pt> electro;
std::map<int, Group> groups;
float dist = 0, speed = 70, t = 0, phaseT = 0, over = 0, gameOverT = 0;
Phase phase = Phase::Intro;
bool mouseMode = false, jingled = false;
std::unique_ptr<Boss> boss;
Player player;
Stats stats;
ClearBonus clearBonus;
std::vector<std::string> seq;
size_t seqIndex = 0;
float nextPattern = 0;
std::function<void()> onGameOver;

/* ---------- levels ---------- */
std::vector<Level> LEVELS = {
  {"Primeval Ocean", "ocean", "level1", "", "ammonex", "", 70, 11, {40, 110, 520},
   {{"bugs", "bubbles", "ammos", "flies", "bugs", "eggs", "jellies", "darters", "flies", "ammos", "worm", "nautilus"},
    {"flies", "eyes", "bugs", "jellies", "bubbles", "worm", "darters", "eggs", "flies", "ammos", "beetle", "jellies", "flies"}}},
  {"Fossil Depths", "fossil", "level2", "", "ossarius", "", 75, 23, {60, 120, 460},
   {{"darters", "bugs", "eyes", "flies", "eggs", "beetle", "ammos", "bubbles", "worm", "eyes", "flies", "nautilus"},
    {"bugs", "eyes", "darters", "worm", "jellies", "eggs", "beetle", "flies", "bubbles", "eyes", "ammos", "worm", "nautilus"}}},
  {"Spore Jungle", "spore", "level3", "", "venombloom", "", 80, 37, {70, 130, 400},
   {{"spores", "flies", "eyes", "bugs", "spores", "bubbles", "beetle", "darters", "worm", "spores", "eggs", "nautilus"},
    {"flies", "spores", "eyes", "beetle", "jellies", "bubbles", "worm", "spores", "darters", "eyes", "flies", "beetle", "spores"}}},
  {"Bio Core", "core", "level4", "", "overmind", "", 85, 53, {70, 130, 380},
   {{"darters", "flies", "eyes", "beetle", "spores", "worm", "bubbles", "nautilus", "flies", "eyes", "darters", "beetle"},
    {"worm", "eyes", "flies", "nautilus", "spores", "bubbles", "beetle", "darters", "eyes", "worm", "flies", "nautilus", "beetle"}}},
};

/* ---------- weapons ---------- */
const std::vector<std::string> WKEYS = {"main", "side", "rear", "cannon", "laser", "homing", "electro", "drone", "mines", "zapper", "rapid", "speed", "armor"};
std::map<std::string, int> WMAX = {{"main", 5}, {"side", 2}, {"rear", 2}, {"cannon", 3}, {"laser", 3}, {"homing", 3}, {"electro", 2}, {"drone", 2}, {"mines", 2}, {"zapper", 2}, {"rapid", 2}, {"speed", 3}, {"armor", 2}};
std::map<std::string, std::string> WNAME = {{"main", "Blaster"}, {"side", "Side Shot"}, {"rear", "Rear Shot"}, {"cannon", "Cannon"}, {"laser", "Laser"}, {"homing", "Homing Missiles"}, {"electro", "Electro Balls"}, {"drone", "Drones"}, {"mines", "Mines"}, {"zapper", "Zapper"}, {"rapid", "Rapid Fire"}, {"speed", "Speed Up"}, {"armor", "Armour"}};
int lv(const std::string& k) { return over > 0 && k != "speed" && k != "armor" ? WMAX[k] : run.w[k]; }

void newRun() {
  run = Run();
  run.cheated = cheat;
  for (auto& k : WKEYS) run.w[k] = 0;
  run.w["main"] = 1;
}

void setPhase(Phase p) { phase = p; phaseT = 0; }

static Player newPlayer() { return Player(); }

void startSection(int level, int half) {
  L = &LEVELS[level];
  run.level = level; run.half = half;
  theme = L->theme;
  walls = makeWalls(L->seed, L->walls);
  dist = half * 6000.f; speed = L->speed; t = 0;
  enemies.clear(); pb.clear(); eb.clear(); pickups.clear(); mines.clear(); bolts.clear(); drones.clear(); queue.clear(); groups.clear(); warns.clear(); electro.clear(); obstacles.clear();
  boss.reset(); seq = L->halves[half]; seqIndex = 0; nextPattern = 2.5f; gameOverT = 0;
  stats = Stats();
  player = newPlayer();
  over = 0;
  if (run.overPending) { run.overPending = false; over = 20; }
  setPhase(Phase::Intro);
  Fx::clear();
  A::playSong(L->song);
}

void addScore(double n, std::optional<float> x, std::optional<float> y) {
  if (cheat) { run.cheated = true; return; }
  long long before = (long long)std::floor(run.score / 60000);
  run.score += n;
  if (x && n >= 300) Fx::text(*x, *y, "+" + U::fmt(n));
  if ((long long)std::floor(run.score / 60000) > before && run.lives < 9) {
    run.lives++; A::sfx("extra"); Fx::text(player.x, player.y - 50, "EXTRA LIFE", Rgb(120, 255, 180), 20);
  }
}

/* ---------- player ---------- */
static void fire(float dt);
static void killPlayer();
static void wallHit(float x, float y) { Fx::hitSpark(x, y, Rgb(255, 220, 160), 3); hurt(16); }

/* ---------- fixed obstacles (stages 5-8): indestructible, block the ship and all shots ---------- */
Rect obstRect(const Obstacle& o) { float yb = PH - (o.wb - dist); return {o.x, yb - o.h, o.w, o.h}; }
Obstacle& addObstacle(const ObstacleOpt& o) {
  float h = o.h, wb = dist + PH + 20 + o.ahead;
  float maxL = 0, minR = PW;
  for (float w = wb; w <= wb + h; w += 6) { maxL = std::max(maxL, walls.L(w)); minR = std::min(minR, PW - walls.R(w)); }
  float gap = o.gap;
  Obstacle ob{o.kind, o.from, wb, h, 0, 0};
  if (ob.from == "L") { float x1 = std::min(o.x1 ? *o.x1 : maxL + o.len, minR - gap); ob.x = -20; ob.w = std::max(maxL + 30, x1) + 20; }
  else if (ob.from == "R") { float x0 = std::max(o.x0 ? *o.x0 : minR - o.len, maxL + gap); ob.x = std::min(minR - 30, x0); ob.w = PW + 20 - ob.x; }
  else {
    float w = std::min(o.w, minR - maxL - gap * 2);
    ob.w = std::max(40.f, w);
    float lo = maxL + gap, hi = minR - gap - ob.w;
    float cx = o.cx ? *o.cx : PW / 2;
    // like U.clamp: the lower bound wins when the corridor is too narrow
    ob.x = cx - ob.w / 2 < lo ? lo : cx - ob.w / 2 > hi ? hi : cx - ob.w / 2;
  }
  obstacles.push_back(ob);
  return obstacles.back();
}
const Obstacle* obstHit(float x, float y, float r) {
  for (auto& o : obstacles) { Rect R = obstRect(o); if (x + r > R.x && x - r < R.x + R.w && y + r > R.y && y - r < R.y + R.h) return &o; }
  return nullptr;
}
static void obstaclePush(Player& p) {
  const float RR = 16;
  for (auto& o : obstacles) {
    Rect R = obstRect(o);
    if (!(p.x + RR > R.x && p.x - RR < R.x + R.w && p.y + RR > R.y && p.y - RR < R.y + R.h)) continue;
    std::vector<std::pair<float, float>> opts = {{R.x - RR - p.x, 0}, {R.x + R.w + RR - p.x, 0}, {0, R.y - RR - p.y}, {0, R.y + R.h + RR - p.y}}, ok;
    for (auto& [dx, dy] : opts)
      if (p.x + dx >= std::max(26.f, leftAt(p.y + dy) + 20) && p.x + dx <= std::min(PW - 26, rightAt(p.y + dy) - 20) && p.y + dy >= 40 && p.y + dy <= PH - 36) ok.push_back({dx, dy});
    if (ok.empty()) continue;
    std::stable_sort(ok.begin(), ok.end(), [](auto& a, auto& b) { return std::fabs(a.first) + std::fabs(a.second) < std::fabs(b.first) + std::fabs(b.second); });
    float dx = ok[0].first, dy = ok[0].second;
    p.x += dx; p.y += dy;
    if (dx != 0) p.vx = U::sign(dx) * 140; else p.vy = U::sign(dy) * 140;
    Fx::hitSpark(p.x - U::sign(dx) * RR, p.y - U::sign(dy) * RR, Rgb(255, 220, 160), 3);
    hurt(22);
  }
}
// red arrows at the playfield edge before an enemy arrives from there
void edgeWarn(float x, float y) {
  float cx = U::clamp(x, 26, PW - 26), cy = U::clamp(y, 26, PH - 26);
  warns.push_back({cx, cy, std::atan2(y - cy, x - cx) + PI, 0, 0.9f});
}

static void playerUpdate(float dt) {
  Player& p = player;
  if (p.dead) {
    p.respawn -= dt;
    if (p.respawn <= 0 && gameOverT <= 0 && phase != Phase::Clear && phase != Phase::SectionClear) { p = newPlayer(); run.energy = maxEnergy(); }
    return;
  }
  p.inv = std::max(0.f, p.inv - dt);
  p.hitFl = std::max(0.f, p.hitFl - dt);
  float spd = 300.f + 50 * run.w["speed"];
  float tvx = 0, tvy = 0;
  if (p.entering) { tvy = -380; p.inv = std::max(p.inv, 1.2f); if (p.y < PH - 140) p.entering = false; }
  else if (p.exiting) tvy = p.vy - 900 * dt;
  else {
    float mx = 0, my = 0;
    if (I::held("left")) mx -= 1;
    if (I::held("right")) mx += 1;
    if (I::held("up")) my -= 1;
    if (I::held("down")) my += 1;
    float ax = I::pad.axes[0], ay = I::pad.axes[1];
    if (ax != 0 || ay != 0) { mx += ax; my += ay; }
    if (mx != 0 || my != 0) mouseMode = false;
    else if (I::mouse.moved && I::mouse.inside) mouseMode = true;
    if (mouseMode) {
      float dx = I::mouse.x - PX - p.x, dy = I::mouse.y - p.y, d = std::hypot(dx, dy), s = std::min(spd, d * 9);
      if (d > 1) { tvx = dx / d * s; tvy = dy / d * s; }
    } else {
      float l = std::hypot(mx, my);
      if (l > 1) { mx /= l; my /= l; }
      tvx = mx * spd; tvy = my * spd;
    }
  }
  float k = std::min(1.f, dt * 16);
  p.vx += (tvx - p.vx) * k; p.vy += (tvy - p.vy) * k;
  p.x += p.vx * dt; p.y += p.vy * dt;
  p.bank = U::lerp(p.bank, U::clamp(p.vx / spd, -1, 1), std::min(1.f, dt * 10));
  if (!p.entering && !p.exiting) p.y = U::clamp(p.y, 40, PH - 36);
  p.x = U::clamp(p.x, 26, PW - 26);
  float lx = leftAt(p.y), rx = rightAt(p.y);
  if (p.x < lx + 22) { p.x = lx + 22; p.vx = 150; wallHit(lx, p.y); }
  if (p.x > rx - 22) { p.x = rx - 22; p.vx = -150; wallHit(rx, p.y); }
  if (!obstacles.empty()) obstaclePush(p);
  p.hist.push_front(p.y);
  p.hist.push_front(p.x);
  size_t hmax = 100 * (size_t)std::max(1.f, std::round(1 / U::stepK));
  while (p.hist.size() > hmax) p.hist.pop_back();
  if (!p.entering && !p.exiting && phase != Phase::Clear && phase != Phase::SectionClear) fire(dt);
}

void hurt(float dmg) {
  Player& p = player;
  if (p.dead || p.inv > 0 || p.entering || god) return;
  if (cheat) { run.cheated = true; Fx::hitSpark(p.x, p.y, Rgb(150, 220, 255), 3); p.inv = 0.3f; return; }
  run.energy -= dmg; p.hitFl = 0.18f; p.inv = 0.5f;
  A::sfx("playerHit");
  Fx::shake = std::max(Fx::shake, 9.f);
  Fx::hitSpark(p.x, p.y, Rgb(255, 120, 80), 8);
  if (run.energy <= 0) killPlayer();
}

static void killPlayer() {
  Player& p = player;
  run.energy = 0; p.dead = true; p.respawn = 2.4f;
  Fx::explode(p.x, p.y, 70, {true, Rgb(120, 220, 255)});
  A::sfx("playerDie"); Fx::shake = 26;
  // like the original: losing a ship costs some of the add-ons
  if (run.w["main"] > 1) run.w["main"]--;
  std::vector<std::string> lost;
  for (auto& k : WKEYS) if (k != "main" && k != "armor" && k != "speed" && run.w[k] > 0) lost.push_back(k);
  if (!lost.empty()) run.w[U::pick(lost)]--;
  over = 0;
  if (run.lives > 0) run.lives--; else gameOverT = 3;
}

/* ---------- weapons ---------- */
static const float UP = -PI / 2;
static void pshot(Shot s) { pb.push_back(std::move(s)); }
static Shot S0(float x, float y) { Shot s; s.x = x; s.y = y; return s; }
static void dirShot(float x, float y, float a, float sp, Shot s) { s.x = x; s.y = y; s.vx = std::cos(a) * sp; s.vy = std::sin(a) * sp; pshot(s); }
static void damageEnemyRef(Enemy& e, float dmg, float x, float y) { damageEnemy(e, dmg, x, y); }

static void fire(float dt) {
  Player& p = player;
  auto& T = p.t;
  float rate = 1 - 0.15f * lv("rapid");
  for (auto& [k, v] : T) v -= dt;
  bool firing = I::held("fire");
  if (!firing) return;
  float x = p.x, y = p.y - 34;
  if (T["main"] <= 0) {
    T["main"] = 0.11f * rate;
    int m = lv("main");
    static const std::vector<std::vector<float>> OFFS = {{0}, {-7, 7}, {-9, 0, 9}, {-12, -4, 4, 12}, {-14, -5, 5, 14}};
    for (float o : OFFS[std::max(1, std::min(5, m)) - 1]) { Shot s = S0(x + o, y); s.dmg = 10; pshot(s); }
    Shot d; d.dmg = 9;
    if (m >= 3) { dirShot(x - 10, y + 6, UP - 0.16f, 1000, d); dirShot(x + 10, y + 6, UP + 0.16f, 1000, d); }
    if (m >= 5) { dirShot(x - 14, y + 10, UP - 0.32f, 980, d); dirShot(x + 14, y + 10, UP + 0.32f, 980, d); }
    A::sfx("shot");
  }
  Shot side; side.k = "side"; side.dmg = 8;
  if (lv("side") && T["side"] <= 0) {
    T["side"] = 0.26f * rate;
    for (int s : {-1, 1}) {
      dirShot(x + s * 30, p.y + 4, s > 0 ? 0 : PI, 900, side);
      if (lv("side") >= 2) dirShot(x + s * 30, p.y, UP + s * 0.75f, 900, side);
    }
    A::sfx("side");
  }
  if (lv("rear") && T["rear"] <= 0) {
    T["rear"] = 0.28f * rate;
    dirShot(x, p.y + 38, PI / 2, 900, side);
    if (lv("rear") >= 2) { dirShot(x - 8, p.y + 36, PI / 2 + 0.3f, 900, side); dirShot(x + 8, p.y + 36, PI / 2 - 0.3f, 900, side); }
  }
  if (lv("cannon") && T["cannon"] <= 0) {
    int c = lv("cannon");
    static const float CT[] = {0, 0.55f, 0.45f, 0.38f};
    T["cannon"] = CT[c] * rate;
    std::vector<float> xs = c >= 3 ? std::vector<float>{-16, 16} : std::vector<float>{0};
    for (float o : xs) { Shot s = S0(x + o, y - 4); s.vy = -620; s.k = "cannon"; s.r = 11; s.dmg = 30; s.pierce = 2 + c; pshot(s); }
    A::sfx("cannon");
  }
  if (lv("laser") && T["laser"] <= 0) {
    int l = lv("laser");
    T["laser"] = 0.24f * rate;
    static const std::vector<std::vector<float>> XS = {{0}, {-26, 26}, {-26, 0, 26}};
    for (float o : XS[l - 1]) { Shot s = S0(x + o, y + (o != 0 ? 18 : -6)); s.vy = -1600; s.k = "laser"; s.r = 6; s.dmg = 13.f + l * 3; s.pierce = 3; s.len = 70.f + l * 15; pshot(s); }
    A::sfx("laser");
  }
  if (lv("homing") && T["homing"] <= 0) {
    int h = lv("homing");
    T["homing"] = 0.85f * rate;
    for (int i = 0; i < h * 2; i++) {
      int s = i % 2 ? 1 : -1;
      Shot m; m.k = "missile"; m.r = 7; m.dmg = 22; m.life = 3; m.retarget = 0;
      dirShot(x + s * 20, p.y + 6, UP + s * (0.9f + (i / 2) * 0.35f), 280, m);
    }
    A::sfx("missile");
  }
  if (lv("mines") && T["mines"] <= 0) {
    static const float MT[] = {0, 1.2f, 0.8f};
    T["mines"] = MT[lv("mines")];
    mines.push_back({x + U::rand(-10, 10), p.y + 30, 0});
    A::sfx("mine");
  }
  if (lv("zapper") && T["zapper"] <= 0) {
    int z = lv("zapper");
    static const float ZT[] = {0, 0.55f, 0.38f};
    T["zapper"] = ZT[z];
    float fx = p.x, fy = p.y - 20;
    std::set<const Enemy*> hit;
    for (int n = 0; n < (z >= 2 ? 3 : 1); n++) {
      EP best;
      float bd = n == 0 ? 300.f * 300 : 180.f * 180;
      for (auto& e : enemies) { if (e->dead || e->hidden || hit.count(e.get())) continue; float d = U::dist2(e->x, e->y, fx, fy); if (d < bd) { bd = d; best = e; } }
      if (!best) {
        if (n == 0 && boss && boss->entered && !boss->dying) {
          Pt tg = boss->target();
          if (U::dist2(tg.x, tg.y, fx, fy) < 300 * 300) { bolts.push_back({fx, fy, tg.x, tg.y, 0.14f}); bossDamage(18); A::sfx("zap"); }
        }
        break;
      }
      hit.insert(best.get());
      bolts.push_back({fx, fy, best->x, best->y, 0.14f});
      damageEnemyRef(*best, 20, best->x, best->y);
      fx = best->x; fy = best->y;
      A::sfx("zap");
    }
  }
}

void useBomb() {
  Player& p = player;
  if (run.bombs <= 0 || p.dead || phase == Phase::Clear) return;
  run.bombs--;
  A::sfx("bomb");
  Fx::flash = 0.9f; Fx::flashRGB = Rgb(230, 240, 255); Fx::shake = 22;
  { Fx::P r; r.k = Fx::RING; r.x = p.x; r.y = p.y; r.size = 20; r.size2 = PW * 1.3f; r.life = 1.0f; r.rgb = Rgb(220, 240, 255); r.w = 40; Fx::add(r); }
  for (auto& b : eb) Fx::glow(b.x, b.y, 10, 26, Rgb(200, 230, 255), 0.4f);
  eb.clear();
  auto copy = enemies;
  for (auto& e : copy) if (!e->hidden && e->y > -20) damageEnemy(*e, 150, e->x, e->y);
  if (boss) bossDamage(160, true);
  p.inv = std::max(p.inv, 0.6f);
}

static void dronesUpdate(float dt) {
  int n = lv("drone");
  Player& p = player;
  while ((int)drones.size() < n) drones.push_back({p.x, p.y + 40, U::random() * 0.2f});
  while ((int)drones.size() > n) drones.pop_back();
  for (size_t i = 0; i < drones.size(); i++) {
    Drone& d = drones[i];
    int k = std::min((int)p.hist.size() - 2, 2 * (int)std::round((i + 1) * 11 / U::stepK));
    float hx = k >= 0 && k < (int)p.hist.size() ? p.hist[k] : p.x, hy = k + 1 >= 0 && k + 1 < (int)p.hist.size() ? p.hist[k + 1] : p.y;
    float tx = hx + (i ? 34 : -34), ty = hy + 26;
    d.x += (tx - d.x) * std::min(1.f, dt * 10); d.y += (ty - d.y) * std::min(1.f, dt * 10);
    d.t -= dt;
    if (d.t <= 0 && !p.dead && I::held("fire") && !p.entering && phase != Phase::Clear) { d.t = 0.24f; Shot s = S0(d.x, d.y - 14); s.dmg = 7; s.k = "side"; s.r = 5; pshot(s); }
  }
  // electro balls
  static const int EBN[] = {0, 2, 4};
  int ebn = EBN[lv("electro")];
  electro.clear();
  if (!p.dead) for (int i = 0; i < ebn; i++) { float a = t * 4.2f + i * TAU / ebn; electro.push_back({p.x + std::cos(a) * 56, p.y + std::sin(a) * 56, 0}); }
  for (auto& b : electro) {
    for (size_t i = 0; i < enemies.size(); i++) { EP e = enemies[i]; if (!e->dead && !e->hidden && hitE(*e, b.x, b.y, 10)) damageEnemy(*e, 70 * dt, b.x, b.y, true); }
    if (boss && boss->test(b.x, b.y, 10) == HIT_WEAK) bossDamage(50 * dt);
    for (int j = (int)eb.size() - 1; j >= 0; j--) {
      EShot& q = eb[j];
      if (U::dist2(q.x, q.y, b.x, b.y) < (12 + q.r) * (12 + q.r)) { Fx::hitSpark(q.x, q.y, Rgb(150, 220, 255), 3); eb.erase(eb.begin() + j); }
    }
  }
}

/* ---------- enemies ---------- */
bool hitE(const Enemy& e, float x, float y, float r) { float dx = (x - e.x) / (e.rx + r), dy = (y - e.y) / (e.ry + r); return dx * dx + dy * dy < 1; }
float aim(const Enemy& e) { return std::atan2(player.y - e.y, player.x - e.x); }
bool canShoot(const Enemy& e) { return !player.dead && e.y > 10 && e.y < PH - 120 && phase != Phase::Clear && phase != Phase::SectionClear; }
void eshot(float x, float y, float a, float spd, EShotOpt o) {
  EShot s; s.x = x; s.y = y; s.vx = std::cos(a) * spd; s.vy = std::sin(a) * spd; s.r = o.r; s.k = o.k; s.dmg = o.dmg; s.home = o.home; s.spin = o.spin; s.rot = o.rot;
  eb.push_back(s);
}
void ring(float x, float y, int n, float spd, float off, EShotOpt o) { for (int i = 0; i < n; i++) eshot(x, y, off + i * TAU / n, spd, o); }
float safeX(float x, float m, float y) { float l = leftAt(y) + m, r = rightAt(y) - m; return l > r ? (l + r) / 2 : U::clamp(x, l, r); }
static float S() { return speed; }

static void place(Enemy& e) {
  e.y = PH - (e.w0 - dist);
  if (e.sideLR == "R") e.x = std::min(PW - 22, rightAt(e.y) + 4);
  else e.x = std::max(22.f, leftAt(e.y) - 4);
}

static EShotOpt K(const char* k) { EShotOpt o; o.k = k; return o; }

std::map<std::string, EDef> ED;
static void initED() {
  EDef d;
  d = EDef(); d.hp = 14; d.rx = 16; d.ry = 22; d.score = 100; d.spr = "tribug";
  d.init = [](Enemy& e) { e.x0 = e.x; e.vy = 130 + U::rand(0, 30); };
  d.update = [](Enemy& e, float dt) { e.y += e.vy * dt; e.x = e.x0 + std::sin(e.t * 2 + e.ph) * 50; e.ang = -std::cos(e.t * 2 + e.ph) * 0.35f; };
  ED["tribug"] = d;

  d = EDef(); d.hp = 22; d.rx = 21; d.ry = 21; d.score = 200; d.spr = "ammo";
  d.init = [](Enemy& e) { e.x0 = e.x; e.fireT = U::rand(1, 2.5f); };
  d.update = [](Enemy& e, float dt) {
    e.y += 100 * dt; e.x = e.x0 + std::cos(e.t * 1.8f) * 70; e.ang += dt * 2.5f;
    e.fireT -= dt; if (e.fireT <= 0) { e.fireT = 2.6f; if (canShoot(e)) { eshot(e.x, e.y, aim(e), 230 * bmul()); A::sfx("eshot"); } }
  };
  ED["ammo"] = d;

  d = EDef(); d.hp = 30; d.rx = 23; d.ry = 20; d.score = 300; d.spr = "jelly";
  d.init = [](Enemy& e) { e.x0 = e.x; e.fireT = U::rand(1, 2); };
  d.update = [](Enemy& e, float dt) {
    e.y += (55 + std::max(0.f, std::sin(e.t * 3)) * 60) * dt; e.x = e.x0 + std::sin(e.t * 0.9f) * 40;
    e.fireT -= dt; if (e.fireT <= 0) { e.fireT = 2.4f; if (canShoot(e)) { ring(e.x, e.y, 8 + run.level * 2, 160 * bmul(), e.t, K("e_acid")); A::sfx("eshot"); } }
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    ctx.strokeStyle("rgba(160,255,240,0.5)"); ctx.lineWidth(2);
    for (int i = 0; i < 5; i++) { float x0 = e.x - 16 + i * 8; ctx.beginPath(); ctx.moveTo(x0, e.y + 8); for (int k = 1; k <= 4; k++) ctx.lineTo(x0 + std::sin(e.t * 4 + i + k) * 4, e.y + 8 + k * 8); ctx.stroke(); }
    float pul = 1 + std::sin(e.t * 5) * 0.06f;
    ctx.save(); ctx.translate(e.x, e.y); ctx.scale(pul, 1 / pul); Gfx::draw(ctx, "jelly", 0, 0, 0, 1, white); ctx.restore();
  };
  ED["jelly"] = d;

  d = EDef(); d.hp = 8; d.rx = 16; d.ry = 16; d.score = 120; d.spr = "fly";
  d.init = [](Enemy& e) { e.vx = e.dir * 330.f; e.vy = 30; };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 0) { e.hidden = true; return; }
    if (e.hidden) e.hidden = false;
    e.vy += 300 * dt; e.vx *= 1 - 0.9f * dt;
    e.x += e.vx * dt; e.y += e.vy * dt;
    e.ang = std::atan2(e.vy, e.vx) - PI / 2;
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "fly", e.x, e.y, e.ang, 1, white); };
  ED["fly"] = d;

  d = EDef(); d.hp = 26; d.rx = 18; d.ry = 18; d.score = 250; d.spr = "spore";
  d.init = [](Enemy& e) { e.x0 = e.x; };
  d.update = [](Enemy& e, float dt) { e.y += 75 * dt; e.x = e.x0 + std::sin(e.t * 1.4f) * 30; e.ang += dt; };
  d.onDeath = [](Enemy& e) {
    if (phase != Phase::BossDeath) for (int i = 0; i < 6; i++) { SpawnOpt o; o.x = e.x; o.y = e.y; o.a = i * TAU / 6; o.noStat = true; spawn("sporelet", o); }
  };
  ED["spore"] = d;

  d = EDef(); d.hp = 3; d.rx = 7; d.ry = 7; d.score = 20; d.spr = "sporelet"; d.noScale = true;
  d.init = [](Enemy& e) { e.vx = std::cos(e.a) * 160; e.vy = std::sin(e.a) * 160; };
  d.update = [](Enemy& e, float dt) {
    if (e.t > 0.4f && e.t < 4 && !player.dead) { float a = aim(e); e.vx += std::cos(a) * 220 * dt; e.vy += std::sin(a) * 220 * dt; }
    float sp = std::hypot(e.vx, e.vy); if (sp > 170) { e.vx *= 170 / sp; e.vy *= 170 / sp; }
    e.x += e.vx * dt; e.y += e.vy * dt;
  };
  ED["sporelet"] = d;

  d = EDef(); d.hp = 110; d.rx = 30; d.ry = 26; d.score = 1200; d.spr = "beetle"; d.drop = "item";
  d.init = [](Enemy& e) { e.ty = U::rand(110, 210); e.fireT = 1.5f; e.x0 = e.x; };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 9) { e.y += (e.ty - e.y) * std::min(1.f, dt * 1.3f); e.x = safeX(e.x0 + std::sin(e.t * 0.8f) * 160, 40, e.y); }
    else e.y += 140 * dt;
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 1.6f / bmul(); if (canShoot(e)) { float a = aim(e); for (int k = -1; k <= 1; k++) eshot(e.x, e.y + 26, a + k * 0.16f, 250 * bmul()); A::sfx("eshot2"); } }
  };
  ED["beetle"] = d;

  d = EDef(); d.hp = 12; d.rx = 13; d.ry = 13; d.score = 120; d.spr = "wormseg";
  d.init = [](Enemy& e) { e.x0 = e.x; e.amp = std::min(130.f, (rightAt(0) - leftAt(0)) / 2 - 50); e.fireT = 1.4f; if (e.idx == 0) { e.spr = "wormhead"; e.rx = 18; e.ry = 18; } };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 0) { e.hidden = true; return; }
    e.hidden = false;
    e.y = -40 + 150 * e.t; e.x = e.x0 + std::sin(e.t * 2.6f) * e.amp;
    if (e.idx == 0) { e.fireT -= dt; if (e.fireT <= 0) { e.fireT = 1.4f; if (canShoot(e)) { eshot(e.x, e.y + 16, aim(e), 260 * bmul()); A::sfx("eshot"); } } }
  };
  ED["worm"] = d;

  d = EDef(); d.hp = 40; d.rx = 18; d.ry = 18; d.score = 400; d.spr = "eye"; d.anchored = true;
  d.init = [](Enemy& e) { e.w0 = dist + PH + 40; e.fireT = 1.2f; place(e); };
  d.update = [](Enemy& e, float dt) {
    place(e);
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 1.8f / bmul(); if (canShoot(e)) { eshot(e.x, e.y, aim(e), 270 * bmul()); A::sfx("eshot"); } }
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) { Gfx::draw(ctx, "eye", e.x, e.y, 0, 1, white); };
  ED["eye"] = d;

  d = EDef(); d.hp = 60; d.rx = 32; d.ry = 26; d.score = 300; d.spr = "egg"; d.anchored = true; d.coins = 4;
  d.init = [](Enemy& e) { e.w0 = dist + PH + 40; };
  d.update = [](Enemy& e, float) { e.y = PH - (e.w0 - dist); };
  ED["egg"] = d;

  d = EDef(); d.hp = 260; d.rx = 44; d.ry = 44; d.score = 2500; d.spr = "nautilus"; d.drop = "power"; d.coins = 8;
  d.init = [](Enemy& e) { e.ty = U::rand(140, 200); e.fireT = 1.5f; e.x0 = e.x; };
  d.update = [](Enemy& e, float dt) {
    if (e.t < 11) { e.y += (e.ty - e.y) * std::min(1.f, dt); e.x = safeX(e.x0 + std::sin(e.t * 0.6f) * 120, 60, e.y); }
    else e.y += 110 * dt;
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 2.2f / bmul(); if (canShoot(e)) { ring(e.x, e.y + 20, 14, 180 * bmul(), e.t, K("e_fire")); A::sfx("eshot2"); } }
    if (std::floor(e.t * 1.3f) != std::floor((e.t - dt) * 1.3f) && canShoot(e)) { float a = aim(e); for (int k = -2; k <= 2; k++) eshot(e.x, e.y + 40, a + k * 0.12f, 260 * bmul()); }
  };
  ED["nautilus"] = d;

  d = EDef(); d.hp = 6; d.rx = 10; d.ry = 20; d.score = 150; d.spr = "darter";
  d.init = [](Enemy& e) { float a = std::atan2(player.y - e.y, player.x - e.x); e.vx = std::cos(a) * 140; e.vy = 520 * bmul(); e.ang = -e.vx / 1200; };
  d.update = [](Enemy& e, float dt) { e.x += e.vx * dt; e.y += e.vy * dt; if (U::chance(0.5f)) Fx::glow(e.x, e.y - 22, 4, 9, Rgb(255, 140, 60), 0.25f); };
  ED["darter"] = d;

  d = EDef(); d.hp = 12; d.rx = 18; d.ry = 18; d.score = 200; d.spr = "bubble"; d.drop = "item";
  d.init = [](Enemy& e) { e.x0 = e.x; };
  d.update = [](Enemy& e, float dt) { e.y += 60 * dt; e.x = e.x0 + std::sin(e.t * 2) * 30; };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    static const char* KS[] = {"p_power", "p_weapon", "p_health", "p_speed"};
    Gfx::draw(ctx, KS[e.id % 4], e.x, e.y, 0, 0.8f);
    Gfx::draw(ctx, "bubble", e.x, e.y, 0, 1 + std::sin(e.t * 4) * 0.04f, white);
  };
  ED["bubble"] = d;

  d = EDef(); d.hp = 80; d.rx = 20; d.ry = 20; d.score = 600; d.spr = "spore"; d.noScale = true;
  d.init = [](Enemy& e) { e.fireT = U::rand(1.5f, 3.5f); };
  d.update = [](Enemy& e, float dt) {
    e.ang += dt * 2; e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = U::rand(2.2f, 3.6f); if (canShoot(e)) { eshot(e.x, e.y, aim(e), 230, K("e_acid")); A::sfx("eshot"); } }
  };
  ED["guard"] = d;

  d = EDef(); d.hp = 450; d.rx = 34; d.ry = 34; d.score = 3000; d.spr = ""; d.noScale = true;
  d.init = [](Enemy& e) { e.fireT = 1.5f; };
  d.update = [](Enemy& e, float dt) {
    e.fireT -= dt;
    if (e.fireT <= 0) { e.fireT = 1.4f; if (canShoot(e)) { float a = aim(e); for (int k = -1; k <= 1; k++) eshot(e.x, e.y + 30, a + k * 0.14f, 280, K("e_violet")); A::sfx("eshot2"); } }
  };
  d.draw = [](Canvas& ctx, Enemy& e, bool white) {
    float a = aim(e);
    Gfx::draw(ctx, "claw", e.x, e.y, a - PI / 2, 1, white);
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 90, 220), e.x + std::cos(a) * 26, e.y + std::sin(a) * 26, 20, 0.6f + 0.2f * std::sin(e.t * 9), true); ctx.comp(Comp::SourceOver);
  };
  ED["arm"] = d;
}

EP spawn(const std::string& type, SpawnOpt o) {
  const EDef& d = ED.at(type);
  auto e = std::make_shared<Enemy>();
  e->type = type; e->d = &d; e->spr = d.spr;
  if (o.x) e->x = *o.x;
  if (o.y) e->y = *o.y;
  if (o.t) e->t = *o.t;
  if (o.vx) e->vx = *o.vx;
  if (o.vy) e->vy = *o.vy;
  e->off = o.off; e->ci = o.ci; e->cn = o.cn;
  e->ph = o.ph; e->a = o.a; e->dir = o.dir; e->group = o.group; e->idx = o.idx; e->id = o.id; e->gi = o.gi; e->gn = o.gn; e->side = o.side; e->sideLR = o.sideLR; e->noStat = o.noStat; e->v = o.v;
  e->rx = d.rx; e->ry = d.ry;
  e->hp = d.hp * (d.noScale ? 1 : hpMul());
  e->score = d.score;
  if (!d.anchored && !d.free && o.x && type != "sporelet" && type != "fly" && type != "guard" && type != "arm") e->x = safeX(*o.x, e->rx + 16, e->y);
  if (d.init) d.init(*e);
  enemies.push_back(e);
  if (!o.noStat) stats.spawned++;
  return e;
}

void damageEnemy(Enemy& e, float dmg, float x, float y, bool quiet) {
  if (e.dead || e.hidden) return;
  e.hp -= dmg;
  e.flash = 0.07f;
  if (e.hp <= 0) killEnemy(e, true);
  else if (!quiet) { Fx::hitSpark(x, y, Rgb(255, 230, 160), 2); A::sfx("hit"); }
}

void killEnemy(Enemy& e, bool byPlayer) {
  if (e.dead) return;
  e.dead = true;
  const EDef& d = *e.d;
  float size = std::max(e.rx, e.ry);
  Fx::explode(e.x, e.y, size * 1.3f);
  A::sfx(size > 30 ? "boomBig" : "boom");
  if (byPlayer) {
    addScore(e.score, e.x, e.y);
    stats.killed++; run.kills++;
    if (d.drop == "power") drop(e.x, e.y, "power");
    else if (d.drop == "item") drop(e.x, e.y, U::pick(std::vector<std::string>{"power", "weapon", "health", "speed", "weapon", "bomb", "power", "over"}));
    int coins = d.coins ? d.coins : (U::random() < 0.45f ? 1 : 0);
    for (int i = 0; i < coins; i++) drop(e.x + U::rand(-16, 16), e.y + U::rand(-16, 16), "coin");
    if (e.group) {
      Group& g = groups[e.group];
      g.killed++;
      if (g.killed == g.n) {
        addScore(1000);
        Fx::text(e.x, e.y - 20, "WAVE BONUS", Rgb(120, 255, 200), 18);
        for (int i = 0; i < 3; i++) drop(e.x + U::rand(-20, 20), e.y, "coin");
        if (U::random() < 0.4f) drop(e.x, e.y, U::pick(std::vector<std::string>{"power", "weapon"}));
        A::sfx("pickup");
      }
    }
  }
  if (d.onDeath) d.onDeath(e);
}

/* ---------- pickups ---------- */
void drop(float x, float y, const std::string& kind) { pickups.push_back({kind, x, y, U::rand(-50, 50), U::rand(-90, -30), 0}); }
static const std::map<std::string, std::string> PSPR = {{"coin", "coin"}, {"power", "p_power"}, {"weapon", "p_weapon"}, {"health", "p_health"}, {"speed", "p_speed"}, {"over", "p_over"}, {"bomb", "p_bomb"}, {"life", "p_life"}};

static std::string upper(std::string s) { for (auto& c : s) c = (char)std::toupper((unsigned char)c); return s; }

static std::string giveRandomWeapon(float x, float y) {
  std::vector<std::string> opts;
  for (const char* k : {"side", "rear", "cannon", "laser", "homing", "electro", "drone", "mines", "zapper", "rapid"}) if (run.w[k] < WMAX[k]) opts.push_back(k);
  if (opts.empty()) { addScore(3000, x, y); return "Bonus"; }
  std::string k = U::pick(opts);
  run.w[k]++;
  int lvl = run.w[k];
  Fx::text(x, y - 24, upper(WNAME[k]) + (lvl > 1 ? " " + std::to_string(lvl) : ""), Rgb(255, 150, 240), 16);
  return WNAME[k] + (lvl > 1 ? " level " + std::to_string(lvl) : "");
}

static void pickupsUpdate(float dt) {
  Player& p = player;
  for (int i = (int)pickups.size() - 1; i >= 0; i--) {
    Pickup& k = pickups[i];
    k.t += dt;
    float d2 = p.dead ? 1e9f : U::dist2(k.x, k.y, p.x, p.y);
    float rr = k.kind == "coin" ? 150.f : 90.f;
    if (d2 < rr * rr) { float a = std::atan2(p.y - k.y, p.x - k.x); k.vx += std::cos(a) * 1600 * dt; k.vy += std::sin(a) * 1600 * dt; k.vx *= 0.92f; k.vy *= 0.92f; }
    else { k.vx *= 0.97f; k.vy += (S() + 20 - k.vy) * dt * 2; }
    k.x += k.vx * dt; k.y += k.vy * dt;
    if (d2 < 32 * 32) {
      Pickup c = k;
      pickups.erase(pickups.begin() + i);
      const std::string& kind = c.kind;
      if (kind == "coin") { run.credits += 150; addScore(50); A::sfx("credit"); }
      else if (kind == "power") {
        if (run.w["main"] < 5) { run.w["main"]++; Fx::text(c.x, c.y - 20, "POWER UP", Rgb(255, 190, 90), 16); A::say(run.w["main"] == 5 ? "Maximum power!" : "Power up!"); }
        else { addScore(2000, c.x, c.y); A::say("Bonus"); }
        A::sfx("power");
      } else if (kind == "weapon") { A::say(giveRandomWeapon(c.x, c.y)); A::sfx("power"); }
      else if (kind == "health") { run.energy = std::min(maxEnergy(), run.energy + 40); Fx::text(c.x, c.y - 20, "HEALTH", Rgb(120, 255, 160), 14); A::sfx("pickup"); A::say("Health"); }
      else if (kind == "speed") {
        if (run.w["speed"] < 3) { run.w["speed"]++; Fx::text(c.x, c.y - 20, "SPEED UP", Rgb(120, 220, 255), 14); A::say("Speed up!"); }
        else { addScore(1000, c.x, c.y); A::say("Bonus"); }
        A::sfx("pickup");
      } else if (kind == "over") { over = std::max(over, 15.f); Fx::text(c.x, c.y - 20, "OVERDRIVE!", Rgb(255, 240, 120), 20); A::sfx("overdrive"); A::say("Overdrive!"); }
      else if (kind == "bomb") { if (run.bombs < 5) run.bombs++; Fx::text(c.x, c.y - 20, "BOMB", Rgb(220, 220, 255), 14); A::sfx("pickup"); A::say("Smart bomb"); }
      else if (kind == "life") { if (run.lives < 9) run.lives++; A::sfx("extra"); A::say("Extra life!"); }
      continue;
    }
    if (k.y > PH + 40 || k.t > 18) pickups.erase(pickups.begin() + i);
  }
}

/* ---------- attack patterns ---------- */
void q(float delay, std::function<void()> fn) { queue.push_back({t + delay, std::move(fn)}); }
static int groupId = 0, bubbleId = 0;
int group(int n) { int id = ++groupId; groups[id] = {n, 0}; return id; }
static float rx() { return U::rand(leftAt(-40) + 60, rightAt(-40) - 60); }
static SpawnOpt X(float x) { SpawnOpt o; o.x = x; return o; }

std::map<std::string, Pattern> PAT;
static void initPAT() {
  PAT["bugs"] = {4.5f, [] { float x = rx(); for (int i = 0; i < 6; i++) q(i * 0.32f, [x, i] { SpawnOpt o = X(x); o.ph = i * 0.5f; spawn("tribug", o); }); }};
  PAT["ammos"] = {4.5f, [] { for (int i = 0; i < 4; i++) q(i * 0.7f, [] { spawn("ammo", X(rx())); }); }};
  PAT["jellies"] = {5, [] { for (int i = 0; i < 3; i++) q(i * 0.9f, [] { spawn("jelly", X(rx())); }); }};
  PAT["flies"] = {4.5f, [] {
    int dir = U::random() < 0.5f ? 1 : -1, id = group(7);
    float y = U::rand(40, 140);
    for (int i = 0; i < 7; i++) { SpawnOpt o; o.x = dir > 0 ? -30.f : PW + 30; o.y = y; o.dir = dir; o.t = -i * 0.16f; o.group = id; spawn("fly", o); }
  }};
  PAT["spores"] = {4.5f, [] { for (int i = 0; i < 3; i++) q(i * 1.0f, [] { spawn("spore", X(rx())); }); }};
  PAT["beetle"] = {6, [] { spawn("beetle", X(rx())); if (run.level >= 2) q(2.5f, [] { spawn("beetle", X(rx())); }); }};
  PAT["worm"] = {5, [] {
    int id = group(9);
    float x = PW / 2 + U::rand(-60, 60);
    for (int i = 0; i < 9; i++) { SpawnOpt o; o.x = x; o.t = -i * 0.11f; o.group = id; o.idx = i; spawn("worm", o); }
  }};
  PAT["eyes"] = {5, [] {
    for (int i = 0; i < 4; i++) q(i * 0.9f, [i] { SpawnOpt o; o.sideLR = i % 2 ? "R" : "L"; spawn("eye", o); });
    q(1, [] { PAT["bugs"].run(); });
  }};
  PAT["eggs"] = {5, [] {
    for (int i = 0; i < 3; i++) q(i * 1.1f, [] { spawn("egg", X(rx())); });
    q(1.5f, [] { for (int i = 0; i < 3; i++) q(i * 0.5f, [] { spawn("darter", X(rx())); }); });
  }};
  PAT["nautilus"] = {9, [] { spawn("nautilus", X(PW / 2)); q(3, [] { PAT["flies"].run(); }); }};
  PAT["darters"] = {4, [] { for (int i = 0; i < 5 + run.level; i++) q(i * 0.45f, [] { spawn("darter", X(rx())); }); }};
  PAT["bubbles"] = {4, [] {
    for (int i = 0; i < 2; i++) q(i * 1.2f, [] { SpawnOpt o = X(rx()); o.id = bubbleId++; spawn("bubble", o); });
    q(0.5f, [] { PAT["bugs"].run(); });
  }};
}

/* ---------- bosses ---------- */
float swayT(Boss& b) { if (!b.t0) b.t0 = b.t; return b.t - *b.t0; }
void enter(Boss& b, float dt, float ty) { if (!b.entered) { b.y += (ty - b.y) * std::min(1.f, dt * 1.1f); if (b.y > ty - 6) { b.entered = true; A::sfx("roar"); } } }
void beamHit(float x, float y, float a) {
  Player& p = player;
  float dx = p.x - x, dy = p.y - y;
  float along = dx * std::cos(a) + dy * std::sin(a), perp = std::fabs(-dx * std::sin(a) + dy * std::cos(a));
  if (along > 0 && perp < 20) hurt(30);
}
void drawBeam(Canvas& ctx, float x, float y, float a, bool on, float tt) {
  float ex = x + std::cos(a) * 1200, ey = y + std::sin(a) * 1200;
  ctx.comp(Comp::Lighter);
  if (on) {
    const std::pair<float, const char*> L3[] = {{44.f, "rgba(255,60,120,0.25)"}, {20.f, "rgba(255,160,180,0.6)"}, {7.f, "rgba(255,255,255,0.95)"}};
    for (auto& [w, col] : L3) {
      ctx.strokeStyle(col); ctx.lineWidth(w * (0.9f + U::random() * 0.2f));
      ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(ex, ey); ctx.stroke();
    }
    Gfx::glowAt(ctx, Rgb(255, 180, 200), x, y, 60, 0.9f, true);
  } else {
    ctx.strokeStyle(rgba(255, 120, 160, 0.3f + 0.3f * std::sin(tt * 30))); ctx.lineWidth(2);
    ctx.lineDash({12, 10}); ctx.beginPath(); ctx.moveTo(x, y); ctx.lineTo(ex, ey); ctx.stroke(); ctx.lineDash({});
  }
  ctx.comp(Comp::SourceOver);
}

struct Ammonex : Boss {
  Ammonex() { name = "AMMONEX"; hp = maxHp = 2400; bonus = 25000; }
  Pt eye() { return {x, y + 92, 26}; }
  Pt target() override { return eye(); }
  Ell bounds() override { return {x, y, 110, 100}; }
  Hit test(float px, float py, float r) override { return circHit(eye(), px, py, r) ? HIT_WEAK : circHit({x, y, 110}, px, py, r) ? HIT_ARMOR : HIT_NONE; }
  bool touch(const Player& p) override { return circHit({x, y, 105}, p.x, p.y, 6); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 140);
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.5f) * 150;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    Pt E = eye();
    if (atk < 0) { cool -= dt; if (cool <= 0) startAtk(*this, P2 ? 4 : 3); return; }
    atkT += dt; nt -= dt;
    if (atk == 0) {
      if (nt <= 0) { nt = P2 ? 0.06f : 0.08f; float a = atkT * 3; eshot(E.x, E.y, a, 200, K("e_acid")); eshot(E.x, E.y, a + PI, 200, K("e_acid")); A::sfx("eshot"); }
      if (atkT > 3) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (nt <= 0) { nt = 0.6f; n++; float a = std::atan2(player.y - E.y, player.x - E.x); for (int k = -4; k <= 4; k++) eshot(E.x, E.y, a + k * 0.14f, 250); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.2f); }
    } else if (atk == 2) {
      if (nt <= 0) { nt = 0.45f; n++; SpawnOpt o; o.x = x + (n % 2 ? -90.f : 90.f); o.y = y + 60; o.noStat = true; spawn("ammo", o); if (n >= 4) endAtk(*this, 1.0f); }
    } else {
      if (nt <= 0) { nt = 0.5f; n++; ring(E.x, E.y, 20, 190, n * 0.16f, K("e_fire")); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    // tentacles of bitmap segments, swaying behind the shell
    for (int i = 0; i < 6; i++) {
      float px = x - 75 + i * 30, py = y + 72;
      for (int k = 1; k <= 5; k++) {
        float nx = x - 75 + i * 30 + std::sin(t * 2.5f + i + k * 0.7f) * k * 6 + (i - 2.5f) * k * 4, ny = y + 72 + k * 24;
        Gfx::segment(ctx, "tentacle", px, py, nx, ny, 16 - k * 1.6f, 0.06f, 0.94f, flash);
        px = nx; py = ny;
      }
    }
    Gfx::boss(ctx, "bossAmmonex", x, y, 0.5f, 0.5f, 1, flash, std::sin(t * 0.7f) * 0.03f);
    Pt E = eye();
    float pa = std::atan2(player.y - E.y, player.x - E.x);
    Gfx::draw(ctx, "eyeCore", E.x, E.y, pa - PI / 2, E.r * 1.7f / 52, flash > 0);
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 120, 60), E.x, E.y, 60, 0.35f); ctx.comp(Comp::SourceOver);
  }
};

struct BeamS { float x, y, a; };
struct Ossarius : Boss {
  float jaw = 0, jawT = 0;
  std::vector<BeamS> beams;
  bool beamOn = false;
  Ossarius() { name = "OSSARIUS"; hp = maxHp = 3000; bonus = 35000; }
  std::vector<Pt> eyes() { return {{x - 52, y - 4, 24}, {x + 52, y - 4, 24}}; }
  Pt target() override { return eyes()[std::fmod(G::t, 2.f) < 1 ? 0 : 1]; }
  Ell bounds() override { return {x, y, 140, 110}; }
  Hit test(float px, float py, float r) override {
    for (auto& e : eyes()) if (circHit(e, px, py, r)) return HIT_WEAK;
    return ellHit({x, y - 60, 150, 70}, px, py, r) ? HIT_ARMOR : HIT_NONE;
  }
  bool touch(const Player& p) override { return ellHit({x, y + 10, 140, 115}, p.x, p.y, 6); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 150);
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.4f) * 120;
    jaw = U::lerp(jaw, jawT, std::min(1.f, dt * 8));
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    if (atk < 0) { cool -= dt; jawT = 0; if (cool <= 0) startAtk(*this, P2 ? 4 : 3); return; }
    atkT += dt; nt -= dt;
    EShotOpt bone; bone.k = "e_bone"; bone.r = 6; bone.spin = true;
    if (atk == 0) {
      jawT = 1;
      if (atkT > 0.4f && nt <= 0) { nt = 0.5f; n++; float mx = x, my = y + 110, a0 = std::atan2(player.y - my, player.x - mx); for (int k = 0; k < 11; k++) eshot(mx, my, a0 - 0.8f + k * 0.16f, 240, bone); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.2f); }
    } else if (atk == 1) {
      if (beams.empty()) { for (auto& e : eyes()) beams.push_back({e.x, e.y, std::atan2(player.y - e.y, player.x - e.x) + (e.x < x ? -0.12f : 0.12f)}); A::sfx("charge"); }
      auto ey = eyes();
      for (size_t i = 0; i < beams.size(); i++) { beams[i].x = ey[i].x; beams[i].y = ey[i].y; }
      if (atkT > 1.0f) {
        if (!beamOn) { beamOn = true; A::sfx("beam"); Fx::shake = 8; }
        for (auto& bm : beams) { bm.a += U::clamp(U::angDiff(std::atan2(player.y - bm.y, player.x - bm.x), bm.a), -0.35f * dt, 0.35f * dt); beamHit(bm.x, bm.y, bm.a); }
      }
      if (atkT > 2.4f) { beams.clear(); beamOn = false; endAtk(*this, 1.2f); }
    } else if (atk == 2) {
      if (n == 0) { n = 1; PAT["flies"].run(); q(0.8f, [] { PAT["flies"].run(); }); }
      if (atkT > 1.5f) endAtk(*this, 1.0f);
    } else {
      jawT = 1;
      if (nt <= 0) { nt = 0.45f; n++; ring(x, y + 100, 18, 200, n * 0.17f, bone); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    Gfx::boss(ctx, "jaw", x, y + 92 + jaw * 34, 0.5f, 0.22f, 1.35f, flash);
    Gfx::boss(ctx, "bossOssarius", x, y - 20, 0.5f, 0.5f, 1.25f, flash);
    for (auto& e : eyes()) {
      Gfx::draw(ctx, "eyeCore", e.x, e.y, std::atan2(player.y - e.y, player.x - e.x) - PI / 2, 0.8f, flash > 0);
      ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, flash > 0 ? Rgb(255, 255, 255) : Rgb(255, 90, 40), e.x, e.y, e.r * 1.6f, 0.55f, true); ctx.comp(Comp::SourceOver);
    }
    for (auto& bm : beams) drawBeam(ctx, bm.x, bm.y, bm.a, beamOn, t);
  }
};

struct Venombloom : Boss {
  std::vector<EP> guards;
  bool respawned = false, started = false;
  struct Lane { float x; bool on; };
  std::optional<Lane> lane;
  Venombloom() { name = "VENOMBLOOM"; hp = maxHp = 3400; bonus = 45000; }
  Pt core() { return {x, y, 44}; }
  Pt target() override { return core(); }
  Ell bounds() override { return {x, y, 130, 120}; }
  Hit test(float px, float py, float r) override { return circHit(core(), px, py, r) ? HIT_WEAK : HIT_NONE; }
  bool touch(const Player& p) override { return circHit({x, y, 85}, p.x, p.y, 6); }
  void makeGuards(int k) { for (int i = 0; i < k; i++) { SpawnOpt o; o.x = x; o.y = y; o.gi = i; o.gn = k; o.noStat = true; guards.push_back(spawn("guard", o)); } }
  void update(float dt) override {
    t += dt; enter(*this, dt, 170);
    if (entered && guards.empty() && !started) { started = true; makeGuards(6); }
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.35f) * 110;
    guards.erase(std::remove_if(guards.begin(), guards.end(), [](const EP& e) { return e->dead; }), guards.end());
    for (auto& e : guards) { float a = t * 0.6f + e->gi * TAU / e->gn; bool big = Gfx::has("bossVenom"); e->x = x + std::cos(a) * (big ? 172 : 130); e->y = y + std::sin(a) * (big ? 152 : 110); }
    vulnMul = guards.size() >= 3 ? 0.2f : 1;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    if (P2 && !respawned) { respawned = true; makeGuards(4); A::sfx("roar"); }
    if (atk < 0) { cool -= dt; if (cool <= 0) startAtk(*this, P2 ? 4 : 3); return; }
    atkT += dt; nt -= dt;
    if (atk == 0) {
      if (nt <= 0) { nt = 0.07f; float a = atkT * 2.6f; for (int k = 0; k < 3; k++) eshot(x, y, a + k * TAU / 3, 190, K("e_acid")); A::sfx("eshot"); }
      if (atkT > 2.8f) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (!lane) { lane = Lane{player.x, false}; A::sfx("charge"); }
      if (atkT > 0.9f && !lane->on) { lane->on = true; A::sfx("roar"); Fx::shake = 14; }
      if (lane->on && !player.dead && std::fabs(player.x - lane->x) < 34) hurt(35);
      if (atkT > 1.5f) { lane.reset(); n++; if (n >= (P2 ? 3 : 2)) endAtk(*this, 1.0f); else atkT = 0; }
    } else if (atk == 2) {
      if (nt <= 0) { nt = 0.6f; n++; SpawnOpt o; o.x = x + U::rand(-120, 120); o.y = y + 60; o.noStat = true; spawn("spore", o); if (n >= 3) endAtk(*this, 1.2f); }
    } else {
      if (nt <= 0) { nt = 0.4f; n++; float a = std::atan2(player.y - y, player.x - x); for (int k = -3; k <= 3; k++) eshot(x, y + 40, a + k * 0.12f, 260, K("e_acid")); A::sfx("eshot2"); if (n >= 4) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    if (lane) {
      if (lane->on) {
        ctx.fillStyle("#2a5a12"); ctx.fillRect(lane->x - 30, 0, 60, PH);
        ctx.strokeStyle("#7ac83a"); ctx.lineWidth(6);
        for (int k = -1; k <= 1; k++) { ctx.beginPath(); ctx.moveTo(lane->x + k * 16, 0); for (float yy = 0; yy < PH; yy += 40) ctx.lineTo(lane->x + k * 16 + std::sin(yy * 0.05f + t * 20) * 8, yy); ctx.stroke(); }
      } else {
        ctx.fillStyle(rgba(160, 255, 80, 0.12f + 0.1f * std::sin(t * 30))); ctx.fillRect(lane->x - 30, 0, 60, PH);
      }
    }
    Gfx::boss(ctx, "bossVenom", x, y + 4, 0.5f, 0.5f, 1, flash, std::sin(t * 0.6f) * 0.08f);
    ctx.fillStyle(radial(x - 10, y - 10, 4, x, y, 60).stop(0, flash > 0 ? "#fff" : "#fff8c0").stop(0.4, flash > 0 ? "#fff" : "#a0e020").stop(1, "#1a3a04"));
    ctx.beginPath(); ctx.arc(x, y, 50, 0, TAU); ctx.fill();
    ctx.fillStyle("#0a1404"); ctx.beginPath(); ctx.ellipse(x, y + 6, 22, 10 + std::fabs(std::sin(t * 3)) * 10, 0, 0, TAU); ctx.fill();
    if (vulnMul < 1) { ctx.comp(Comp::Lighter); ctx.strokeStyle(rgba(200, 255, 150, 0.45f + 0.2f * std::sin(t * 8))); ctx.lineWidth(4); ctx.beginPath(); ctx.arc(x, y, 62, 0, TAU); ctx.stroke(); ctx.comp(Comp::SourceOver); }
  }
};

struct Overmind : Boss {
  std::vector<EP> arms;
  bool armsMade = false;
  struct Beam { float a; bool on; };
  std::optional<Beam> beam;
  Overmind() { name = "OVERMIND"; hp = maxHp = 4400; bonus = 70000; }
  Pt brain() { return {x, y + 20, 50}; }
  Pt target() override { return brain(); }
  Ell bounds() override { return {x, y, 150, 100}; }
  Hit test(float px, float py, float r) override { return circHit(brain(), px, py, r) ? HIT_WEAK : ellHit({x, y - 30, 140, 68}, px, py, r) ? HIT_ARMOR : HIT_NONE; }
  bool touch(const Player& p) override { return ellHit({x, y, 135, 90}, p.x, p.y, 6); }
  void update(float dt) override {
    t += dt; enter(*this, dt, 150);
    if (entered && !armsMade) {
      armsMade = true;
      SpawnOpt a; a.x = x - 180; a.y = y + 40; a.noStat = true; a.side = -1;
      SpawnOpt b = a; b.x = x + 180; b.side = 1;
      arms = {spawn("arm", a), spawn("arm", b)};
    }
    if (entered) x = PW / 2 + std::sin(swayT(*this) * 0.45f) * 70;
    arms.erase(std::remove_if(arms.begin(), arms.end(), [](const EP& e) { return e->dead; }), arms.end());
    for (auto& e : arms) { e->x = x + e->side * (180 + std::sin(t * 1.3f) * 20); e->y = y + 40 + std::cos(t * 1.1f + e->side) * 30; }
    vulnMul = arms.empty() ? 1 : 0.3f;
    if (dying || !entered) return;
    bool P2 = hp < maxHp / 2;
    Pt B = brain();
    if (atk < 0) { cool -= dt; if (cool <= 0) startAtk(*this, 4); return; }
    atkT += dt; nt -= dt;
    if (atk == 0) {
      if (nt <= 0) { nt = P2 ? 0.06f : 0.08f; float a = atkT * 3.3f; for (int k = 0; k < 3; k++) eshot(B.x, B.y, a + k * TAU / 3, 210, K("e_violet")); A::sfx("eshot"); }
      if (atkT > 3) endAtk(*this, 1.2f);
    } else if (atk == 1) {
      if (!beam) { beam = Beam{std::atan2(player.y - B.y, player.x - B.x), false}; A::sfx("charge"); }
      if (atkT > 1 && !beam->on) { beam->on = true; A::sfx("beam"); Fx::shake = 10; }
      if (beam->on) { beam->a += U::clamp(U::angDiff(std::atan2(player.y - B.y, player.x - B.x), beam->a), -0.5f * dt, 0.5f * dt); beamHit(B.x, B.y, beam->a); }
      if (atkT > (P2 ? 3 : 2.4f)) { beam.reset(); endAtk(*this, 1.2f); }
    } else if (atk == 2) {
      if (nt <= 0) { nt = 0.35f; n++; SpawnOpt o; o.x = U::rand(80, PW - 80); o.y = -30; o.noStat = true; spawn("darter", o); if (n >= 6) endAtk(*this, 1.0f); }
    } else {
      if (nt <= 0) { nt = 0.45f; n++; ring(B.x, B.y, 22, 200, n * 0.14f, K("e_violet")); A::sfx("eshot2"); if (n >= 3) endAtk(*this, 1.0f); }
    }
  }
  void draw(Canvas& ctx) override {
    Pt B = brain();
    // arm cables of tentacle segments
    for (auto& e : arms) {
      float x0 = x + e->side * 100, y0 = y + 10, cx = x + e->side * 150, cy = y - 40;
      float px = x0, py = y0;
      for (int k = 1; k <= 5; k++) {
        float tt = k / 5.f, nx = (1 - tt) * (1 - tt) * x0 + 2 * tt * (1 - tt) * cx + tt * tt * e->x, ny = (1 - tt) * (1 - tt) * y0 + 2 * tt * (1 - tt) * cy + tt * tt * e->y;
        Gfx::segment(ctx, "tentacle", px, py, nx, ny, 18, 0.06f, 0.94f);
        px = nx; py = ny;
      }
    }
    Gfx::boss(ctx, "bossOvermind", x, y - 8, 0.5f, 0.5f, 1, flash);
    float pul = 1 + 0.04f * std::sin(t * 5);
    Gfx::draw(ctx, "brain", B.x, B.y, 0, B.r * 1.9f / 102 * pul, flash > 0);
    ctx.comp(Comp::Lighter);
    Gfx::glowAt(ctx, Rgb(255, 110, 230), B.x, B.y, 100, 0.25f + 0.1f * std::sin(t * 4));
    if (vulnMul < 1) { ctx.strokeStyle(rgba(150, 220, 255, 0.45f + 0.2f * std::sin(t * 8))); ctx.lineWidth(4); ctx.beginPath(); ctx.arc(B.x, B.y, B.r + 16, 0, TAU); ctx.stroke(); }
    ctx.comp(Comp::SourceOver);
    if (beam) drawBeam(ctx, B.x, B.y, beam->a, beam->on, t);
  }
};

std::map<std::string, std::function<std::unique_ptr<Boss>()>> BOSSES = {
  {"ammonex", [] { return std::unique_ptr<Boss>(new Ammonex()); }},
  {"ossarius", [] { return std::unique_ptr<Boss>(new Ossarius()); }},
  {"venombloom", [] { return std::unique_ptr<Boss>(new Venombloom()); }},
  {"overmind", [] { return std::unique_ptr<Boss>(new Overmind()); }},
};

void bossDamage(float dmg, bool bomb) {
  Boss* b = boss.get();
  if (!b || b->dying || !b->entered) return;
  b->hp -= dmg * (bomb ? 1 : b->vulnMul);
  b->flash = 0.06f;
  if (b->hp <= 0) {
    b->hp = 0; b->dying = true; b->dieT = 0;
    setPhase(Phase::BossDeath);
    A::stopMusic(); A::sfx("roar");
    for (size_t i = 0; i < enemies.size(); i++) { EP e = enemies[i]; killEnemy(*e, false); }
    for (auto& e : eb) Fx::glow(e.x, e.y, 8, 20, Rgb(255, 220, 180), 0.3f);
    eb.clear();
  }
}

/* ---------- update ---------- */
static void blast(float x, float y, float rad, float dmg) {
  Fx::explode(x, y, rad * 0.5f, {true, Rgb(255, 200, 120), true});  // shots exploding: no screen shake
  A::sfx("boom");
  auto copy = enemies;
  for (auto& e : copy) if (!e->hidden && U::dist2(e->x, e->y, x, y) < (rad + e->rx) * (rad + e->rx)) damageEnemy(*e, dmg, e->x, e->y);
  if (boss) { Hit r = boss->test(x, y, rad); if (r == HIT_WEAK) bossDamage(dmg); else if (r) bossDamage(dmg * 0.25f); }
}

static void nearest(Shot& b) {
  EP best;
  float bd = 1e12f;
  for (auto& e : enemies) { if (e->dead || e->hidden || e->y < -10) continue; float d = U::dist2(e->x, e->y, b.x, b.y); if (d < bd) { bd = d; best = e; } }
  b.target.reset(); b.hasTarget = false;
  if (best) { b.target = best; b.hasTarget = true; b.tx = best->x; b.ty = best->y; return; }
  if (boss && boss->entered && !boss->dying) { Pt tg = boss->target(); b.hasTarget = true; b.tx = tg.x; b.ty = tg.y; }
}

static void pbUpdate(float dt) {
  for (int i = (int)pb.size() - 1; i >= 0; i--) {
    if (i >= (int)pb.size()) continue;
    Shot& b = pb[i];
    b.t += dt; b.life -= dt;
    if (b.k == "missile") {
      b.retarget -= dt;
      if (b.retarget <= 0) { nearest(b); b.retarget = 0.2f; }
      if (auto e = b.target.lock()) { b.tx = e->x; b.ty = e->y; }
      float cur = std::atan2(b.vy, b.vx);
      if (b.hasTarget && b.t > 0.12f) cur += U::clamp(U::angDiff(std::atan2(b.ty - b.y, b.tx - b.x), cur), -7 * dt, 7 * dt);
      else cur += U::clamp(U::angDiff(UP, cur), -3 * dt, 3 * dt);
      float sp = std::min(760.f, std::hypot(b.vx, b.vy) + 900 * dt);
      b.vx = std::cos(cur) * sp; b.vy = std::sin(cur) * sp;
      if (U::chance(0.6f)) { Fx::P s; s.k = Fx::SMOKE; s.x = b.x; s.y = b.y; s.vy = 20; s.size = 3; s.size2 = 9; s.life = 0.45f; Fx::add(s); }
    }
    b.x += b.vx * dt; b.y += b.vy * dt;
    bool gone = b.life <= 0 || b.y < -60 || b.y > PH + 60 || b.x < -40 || b.x > PW + 40;
    if (!gone && (b.x < leftAt(b.y) || b.x > rightAt(b.y) || (!obstacles.empty() && obstHit(b.x, b.y, 2)))) {
      gone = true;
      if (b.k == "missile") { Shot c = b; blast(c.x, c.y, 40, c.dmg); }
      else Fx::hitSpark(b.x, b.y, Rgb(220, 230, 255), 2);
    }
    if (!gone) {
      for (size_t j = 0; j < enemies.size(); j++) {
        EP e = enemies[j];
        if (e->dead || e->hidden) continue;
        bool h = hitE(*e, pb[i].x, pb[i].y, pb[i].r) || (pb[i].len > 0 && hitE(*e, pb[i].x, pb[i].y + pb[i].len * 0.6f, pb[i].r));
        if (!h) continue;
        if (pb[i].pierce) {
          if (pb[i].hits.count(e.get())) continue;
          pb[i].hits.insert(e.get());
          Shot c = pb[i];
          damageEnemy(*e, c.dmg, c.x, c.y);
          if (--pb[i].pierce <= 0) { gone = true; break; }
        } else {
          Shot c = pb[i];
          if (c.k == "missile") blast(c.x, c.y, 40, c.dmg); else damageEnemy(*e, c.dmg, c.x, c.y);
          gone = true; break;
        }
      }
    }
    if (!gone && boss && !boss->dying) {
      Shot c = pb[i];
      Hit res = boss->test(c.x, c.y, c.r);
      if (res) {
        if (c.k == "missile") blast(c.x, c.y, 40, c.dmg);
        else if (res == HIT_WEAK) { bossDamage(c.dmg); Fx::hitSpark(c.x, c.y, Rgb(255, 240, 200), 3); A::sfx("hit"); }
        else { Fx::hitSpark(c.x, c.y, Rgb(190, 200, 220), 2); A::sfx("ping"); }
        gone = true;
      }
    }
    if (gone && i < (int)pb.size()) pb.erase(pb.begin() + i);
  }
  // mines
  for (int i = (int)mines.size() - 1; i >= 0; i--) {
    Mine& m = mines[i];
    m.t += dt; m.y += S() * dt;
    bool boom = m.t > 6 || m.y > PH + 20;
    if (!boom && m.t > 0.3f) for (auto& e : enemies) if (!e->dead && !e->hidden && U::dist2(e->x, e->y, m.x, m.y) < (50 + e->rx) * (50 + e->rx)) { boom = true; break; }
    if (!boom && m.t > 0.3f && boss && boss->test(m.x, m.y, 40)) boom = true;
    if (boom) { Mine c = m; mines.erase(mines.begin() + i); if (c.y < PH) blast(c.x, c.y, 64, 45); }
  }
  for (int i = (int)bolts.size() - 1; i >= 0; i--) { bolts[i].life -= dt; if (bolts[i].life <= 0) bolts.erase(bolts.begin() + i); }
}

static void ebUpdate(float dt) {
  Player& p = player;
  for (int i = (int)eb.size() - 1; i >= 0; i--) {
    EShot& b = eb[i];
    b.t += dt;
    if (b.home > 0 && !p.dead) {
      b.home -= dt;
      float sp = std::hypot(b.vx, b.vy), cur = std::atan2(b.vy, b.vx);
      cur += U::clamp(U::angDiff(std::atan2(p.y - b.y, p.x - b.x), cur), -2.2f * dt, 2.2f * dt);
      b.vx = std::cos(cur) * sp; b.vy = std::sin(cur) * sp;
    }
    b.x += b.vx * dt; b.y += b.vy * dt;
    bool gone = b.x < -30 || b.x > PW + 30 || b.y < -40 || b.y > PH + 30 || b.t > 9;
    if (!gone && (b.x < leftAt(b.y) - 6 || b.x > rightAt(b.y) + 6 || (!obstacles.empty() && obstHit(b.x, b.y, 0)))) { gone = true; Fx::glow(b.x, b.y, 6, 16, Rgb(255, 160, 120), 0.2f); }
    if (!gone && !p.dead && U::dist2(b.x, b.y, p.x, p.y) < (b.r + p.r) * (b.r + p.r)) { EShot c = b; eb.erase(eb.begin() + i); hurt(c.dmg); Fx::hitSpark(c.x, c.y, Rgb(255, 120, 120), 4); continue; }
    if (gone) eb.erase(eb.begin() + i);
  }
}

static void enemiesUpdate(float dt) {
  Player& p = player;
  for (size_t i = 0; i < enemies.size(); i++) {
    EP e = enemies[i];
    e->t += dt;
    if (e->flash > 0) e->flash -= dt;
    e->d->update(*e, dt);
    if (!e->dead && !e->hidden && !p.dead && hitE(*e, p.x, p.y, p.r + 4)) { const EDef& d = *e->d; hurt(d.touch ? d.touch : 30); damageEnemy(*e, d.fragile ? 999 : 50, p.x, p.y); }
    if (e->y > PH + 120 || e->y < -400 || e->x < -200 || e->x > PW + 200) e->dead = true;
  }
  enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EP& e) { return e->dead; }), enemies.end());
}

static bool inited = false;
static void initOnce() { if (inited) return; inited = true; initED(); initPAT(); initDeep(); }
void initWorld() { initOnce(); }

void update(float dt) {
  initOnce();
  t += dt; phaseT += dt;
  if (cheat) run.cheated = true;
  dist += speed * dt;
  if (over > 0) over -= dt;
  switch (phase) {
    case Phase::Intro: if (phaseT > 3) setPhase(Phase::Fight); break;
    case Phase::Fight:
      if (seqIndex < seq.size()) {
        if (t >= nextPattern) { Pattern& pat = PAT[seq[seqIndex++]]; pat.run(); nextPattern = t + pat.dur; }
      } else if (queue.empty() && (enemies.empty() || t > nextPattern + 6) &&
                 (std::all_of(obstacles.begin(), obstacles.end(), [](const Obstacle& o) { return obstRect(o).y > PH; }) || t > nextPattern + 16)) {
        if (run.half == 0) { setPhase(Phase::SectionClear); A::jingle("clear"); A::say("Section clear. Trading post ahead."); }
        else { setPhase(Phase::Warning); A::stopMusic(); A::sfx("alarm"); }
      }
      break;
    case Phase::Warning:
      if (phaseT > 3) {
        boss = BOSSES[L->boss]();
        setPhase(Phase::Boss);
        A::playSong(L->bossSong.empty() ? "boss" : L->bossSong);
        std::string nm = boss->name;
        for (auto& c : nm) c = (char)std::tolower((unsigned char)c);
        A::say(boss->call.empty() ? "Warning! " + nm + " approaching!" : boss->call);
      }
      break;
    case Phase::Boss:
      speed = U::lerp(speed, 30, std::min(1.f, dt));
      if (boss && !player.dead && boss->touch(player)) hurt(35);
      break;
    case Phase::BossDeath: {
      Boss& b = *boss;
      b.dieT += dt;
      if (std::floor(b.dieT * 10) != std::floor((b.dieT - dt) * 10)) {
        Ell B = b.bounds();
        Fx::explode(B.x + U::rand(-B.rx, B.rx) * 0.8f, B.y + U::rand(-B.ry, B.ry) * 0.8f, U::rand(24, 54));
        A::sfx(U::random() < 0.5f ? "boomBig" : "boom");
      }
      Fx::shake = std::max(Fx::shake, 10.f);
      if (phaseT > 3.2f) {
        Fx::explode(b.x, b.y, 230, {true, Rgb(255, 220, 180)});
        Fx::flash = 1; Fx::flashRGB = Rgb(255, 250, 240);
        A::sfx("boomHuge");
        addScore(b.bonus, b.x, b.y);
        run.credits += 5000;
        clearBonus = ClearBonus();
        clearBonus.boss = run.cheated ? 0 : b.bonus;
        float bx = b.x, by = b.y;
        for (int i = 0; i < 24; i++) drop(bx + U::rand(-120, 120), by + U::rand(-80, 80), "coin");
        boss.reset();
        setPhase(Phase::Clear);
      }
      break;
    }
    case Phase::Clear:
      if (phaseT > 1.2f && !jingled) {
        jingled = true; A::jingle("clear");
        A::say(run.level >= (int)LEVELS.size() - 1 ? "Mission accomplished! Evolution is safe." : U::pick(std::vector<std::string>{"Stage clear. Well done, pilot!", "Stage clear! Excellent work.", "Stage clear. Next age ahead."}));
      }
      if (phaseT > 3 && !player.dead) player.exiting = true;
      break;
    case Phase::SectionClear:
      if (phaseT > 2.2f && !player.dead) player.exiting = true;
      break;
  }
  if (phase != Phase::Clear) jingled = false;
  for (int i = (int)queue.size() - 1; i >= 0; i--) {
    if (i >= (int)queue.size()) continue;
    if (t >= queue[i].at) { auto f = std::move(queue[i].fn); queue.erase(queue.begin() + i); f(); }
  }
  obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(), [](const Obstacle& o) { return obstRect(o).y >= PH + 40; }), obstacles.end());
  for (auto& w : warns) w.t += dt;
  warns.erase(std::remove_if(warns.begin(), warns.end(), [](const Warn& w) { return w.t >= w.life; }), warns.end());
  playerUpdate(dt);
  dronesUpdate(dt);
  pbUpdate(dt);
  enemiesUpdate(dt);
  if (boss) { boss->update(dt); if (boss->flash > 0) boss->flash -= dt; }
  ebUpdate(dt);
  pickupsUpdate(dt);
  Fx::update(dt);
  if (gameOverT > 0) { gameOverT -= dt; if (gameOverT <= 0 && onGameOver) onGameOver(); }
}

float progress() {
  float base = run.half * 0.5f;
  if (phase == Phase::Fight || phase == Phase::Intro) return base + 0.5f * std::min(1.f, (float)seqIndex / seq.size());
  return base + 0.5f;
}

/* ---------- drawing ---------- */
void drawShip(Canvas& ctx, float x, float y, const std::map<std::string, int>& w, float bank, float alpha, bool white) {
  auto W = [&](const char* k) { auto it = w.find(k); return it == w.end() ? 0 : it->second; };
  float sx = 1 - std::fabs(bank) * 0.18f;
  ctx.save(); ctx.translate(x, y); ctx.scale(sx, 1);
  if (alpha != 1) ctx.globalAlpha(alpha);
  // engine flames
  ctx.comp(Comp::Lighter);
  for (float ex : {-10.f, 10.f}) { float l = 18 + U::random() * 10; ctx.drawImage(Gfx::glow(Rgb(120, 200, 255), true), ex - 7, 34, 14, l); }
  ctx.comp(Comp::SourceOver);
  auto D = [&](const char* k, float xx, float yy) { Gfx::draw(ctx, k, xx, yy, 0, 1, white); };
  if (W("cannon")) D("addCannon", 0, -38);
  if (W("homing")) for (int s : {-1, 1}) D("addRack", s * 17.f, 12);
  if (W("mines")) for (int s : {-1, 1}) D("addMine", s * 11.f, 30);
  if (W("rear")) D("addRear", 0, 36);
  // the ship keeps the alpha of the context (blinking while invulnerable)
  { const Img* c = Gfx::get("ship", white); if (c) ctx.drawImage(*c, -c->w / 2, -c->h / 2, c->w, c->h); }
  if (W("side")) for (int s : {-1, 1}) D("addSide", s * 34.f, 20);
  if (W("laser")) for (int s : {-1, 1}) D("addLaser", s * 26.f, 6);
  if (W("zapper")) Gfx::lamp(ctx, 0, -8, 3.5f, Rgb(160, 200, 255));
  if (W("rapid")) for (int s : {-1, 1}) Gfx::lamp(ctx, s * 10.f, -10, 2.2f, Rgb(255, 180, 74));
  ctx.restore();
}

static void drawPB(Canvas& ctx) {
  ctx.comp(Comp::Lighter);
  for (auto& b : pb) {
    if (b.k == "shot") Gfx::draw(ctx, "b_shot", b.x, b.y, std::atan2(b.vy, b.vx) + PI / 2);
    else if (b.k == "side") Gfx::draw(ctx, "b_side", b.x, b.y);
    else if (b.k == "cannon") Gfx::draw(ctx, "b_cannon", b.x, b.y, 0, 1 + std::sin(b.t * 30) * 0.1f);
    else if (b.k == "laser") {
      ctx.strokeStyle("rgba(90,255,170,0.35)"); ctx.lineWidth(9);
      ctx.beginPath(); ctx.moveTo(b.x, b.y + b.len); ctx.lineTo(b.x, b.y); ctx.stroke();
      ctx.strokeStyle("rgba(230,255,240,0.95)"); ctx.lineWidth(2.5); ctx.stroke();
      Gfx::glowAt(ctx, Rgb(120, 255, 190), b.x, b.y, 12, 0.8f, true);
    } else if (b.k == "missile") {
      float a = std::atan2(b.vy, b.vx);
      ctx.comp(Comp::SourceOver);
      Gfx::draw(ctx, "b_missile", b.x, b.y, a + PI / 2);
      ctx.comp(Comp::Lighter);
      Gfx::glowAt(ctx, Rgb(255, 180, 80), b.x - std::cos(a) * 12, b.y - std::sin(a) * 12, 10, 0.9f, true);
    }
  }
  for (auto& z : bolts) {
    ctx.strokeStyle(rgba(180, 220, 255, z.life / 0.14f)); ctx.lineWidth(2.5);
    ctx.beginPath(); ctx.moveTo(z.x0, z.y0);
    for (int k = 1; k < 8; k++) ctx.lineTo(U::lerp(z.x0, z.x1, k / 8.f) + U::rand(-10, 10), U::lerp(z.y0, z.y1, k / 8.f) + U::rand(-10, 10));
    ctx.lineTo(z.x1, z.y1); ctx.stroke();
    Gfx::glowAt(ctx, Rgb(150, 200, 255), z.x1, z.y1, 24, 0.8f, true);
  }
  ctx.comp(Comp::SourceOver);
}

void draw(Canvas& ctx) {
  { PROF("bg"); Gfx::drawBackground(ctx, theme, dist, t); }
  // ground objects below the walls
  for (auto& e : enemies) if (e->type == "egg") Gfx::draw(ctx, "egg", e->x, e->y, 0, 1, e->flash > 0);
  { PROF("walls"); Gfx::drawWalls(ctx, theme, dist, walls, t); }
  for (auto& o : obstacles) { Rect R = obstRect(o); if (R.y < PH + 10 && R.y + R.h > -10) drawObstacle(ctx, o, R.x, R.y, R.w, R.h, t); }
  for (auto& m : mines) {
    Gfx::draw(ctx, "mine", m.x, m.y, m.t * 2);
    if ((int)std::floor(m.t * 6) % 2) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 200, 60), m.x, m.y, 12, 0.7f); ctx.comp(Comp::SourceOver); }
  }
  for (auto& k : pickups) {
    if (k.t > 15 && (int)std::floor(k.t * 10) % 2) continue;
    Gfx::draw(ctx, PSPR.at(k.kind), k.x, k.y, 0, k.kind == "coin" ? 0.8f + std::fabs(std::sin(k.t * 5)) * 0.2f : 1 + std::sin(k.t * 6) * 0.08f);
  }
  // boss parts (guards, arms, cinders, generators) are drawn in front of their boss
  auto isPart = [](const std::string& ty) { return ty == "guard" || ty == "arm" || ty == "cinder" || ty == "gen"; };
  auto drawE = [&](bool front) {
    for (auto& e : enemies) {
      if (e->hidden || e->type == "egg" || isPart(e->type) != front) continue;
      bool white = e->flash > 0;
      if (e->d->draw) e->d->draw(ctx, *e, white);
      else Gfx::draw(ctx, e->spr, e->x, e->y, e->ang, 1, white);
    }
  };
  PROF("sprites");
  drawE(false);
  if (boss) boss->draw(ctx);
  drawE(true);
  drawPB(ctx);
  Player& p = player;
  for (auto& d : drones) if (!p.dead) Gfx::draw(ctx, "drone", d.x, d.y, std::sin(t * 3) * 0.2f);
  if (!p.dead) {
    bool blink = p.inv > 0 && (int)std::floor(t * 20) % 2 == 0;
    std::map<std::string, int> w;
    for (auto& k : WKEYS) w[k] = lv(k);
    if (over > 0) { ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(255, 230, 90), p.x, p.y, 70 + std::sin(t * 12) * 8, 0.35f); ctx.comp(Comp::SourceOver); }
    drawShip(ctx, p.x, p.y, w, p.bank, blink ? 0.4f : 1, p.hitFl > 0);
    ctx.comp(Comp::Lighter);
    for (auto& b : electro) { Gfx::glowAt(ctx, Rgb(120, 200, 255), b.x, b.y, 18, 0.9f, true); Gfx::glowAt(ctx, Rgb(200, 230, 255), b.x, b.y, 7, 1, true); }
    ctx.comp(Comp::SourceOver);
  }
  ctx.comp(Comp::Lighter);
  for (auto& b : eb) Gfx::draw(ctx, b.k, b.x, b.y, b.spin ? b.t * 10 : b.rot ? std::atan2(b.vy, b.vx) : 0, b.k == "e_bone" ? 1 : b.r / 6.5f);
  ctx.comp(Comp::SourceOver);
  { PROF("fx"); Fx::draw(ctx); }
  for (auto& w : warns) drawWarn(ctx, w);
  { PROF("fore"); Gfx::drawForeground(ctx, theme, dist, t); }
}
}  // namespace G
