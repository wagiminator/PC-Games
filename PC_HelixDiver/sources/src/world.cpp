#include "world.h"
#include <algorithm>
#include "audio.h"
#include "input.h"
#include "states.h"

namespace A = Audio;
namespace I = Input;

namespace G {
std::vector<Level> LEVELS;
const Level* L = nullptr;
Run run;
Player player;
bool cheat = false, god = false, mouseMode = false;
std::vector<EP> enemies;
std::vector<EShot> eb;
std::map<std::string, EDef> ED;
std::map<std::string, Pat> PAT;
std::unique_ptr<Boss> boss;
std::map<std::string, std::function<std::unique_ptr<Boss>()>> BOSSES;
Phase phase = INTRO;
float phaseT = 0, camX = 0, scroll = 0, flow = 0, dil = 0, breath = 0, t = 0, gameOverT = 0, nextPattern = 0;
int seqIndex = 0;
Terr terr;
const Gfx::Theme* theme = nullptr;
Stats stats;
ClearBonus clearBonus;
std::function<void()> onGameOver;
std::vector<Obstacle> obstacles;
static bool clearJingle = false;

/* ---------- player shots, pickups, nanobots, the attack queue ---------- */
enum PK : uint8_t { PULSE, SPREAD, LASER, WAVE, MISSILE, DEPTH, PODSHOT };
struct PShot {
  float x = 0, y = 0, vx = 1000, vy = 0, r = 6, dmg = 10, t = 0, life = 2.5f, len = 0, y0 = 0, amp = 0, ph = 0, g = 0, retarget = 0;
  int pierce = 0;
  PK k = PULSE;
  std::vector<const Enemy*> hits;
  EP target;
  bool tgtPt = false;
  float tx = 0, ty = 0;
};
static std::vector<PShot> pb;
struct Pickup { std::string kind; float x, y, vx, vy, t = 0; bool magnet = false; };
static std::vector<Pickup> pickups;
struct Pod { float x, y, fireT, dir = 0; };
static std::vector<Pod> pods;
struct QItem { float at; std::function<void()> fn; };
static std::vector<QItem> queue;
struct Group { int n, killed; };
static std::map<int, Group> groups;

const std::vector<Hull> HULLS = {
  {"sprat", "Lancet", 0, 90, 40, 1, 8, 1, "Slim, nimble scout sub. Hard to hit, but thin plating and room for only one nanobot."},
  {"marlin", "Probe", 8000, 115, 10, 2, 9, 1.08f, "Balanced research sub with a nose cannon: more plating, two nanobots, +8 % damage."},
  {"manta", "Bastion", 16000, 145, -20, 2, 10, 1.2f, "Heavy gunboat with two weapon pods: +20 % damage and strong plating, but slower."},
  {"orca", "Caduceus", 28000, 180, -35, 3, 11, 1.32f, "The lab's flagship: three nanobots, +32 % damage and the thickest hull. Big and slow."},
};
const std::vector<std::string> FORMATIONS = {"Escort", "Front", "Orbit", "Trail", "Rear guard", "Custom"};
const std::map<std::string, std::string> WEAPONS = {{"pulse", "Plasma Cannon"}, {"spread", "Spread Cannon"}, {"laser", "Pulse Laser"}, {"wave", "Helix Gun"}};

bool* Run::flag(const std::string& id) {
  if (id == "homing") return &homing;
  if (id == "torpedo") return &torpedo;
  if (id == "rear") return &rear;
  if (id == "side") return &side;
  if (id == "shield") return &shield;
  return nullptr;
}

/* ---------- terrain ---------- */
Terr makeTerrain(const Level& lv, bool live) {
  auto nf = std::make_shared<U::Noise1>((uint32_t)lv.seed), nc = std::make_shared<U::Noise1>((uint32_t)(lv.seed * 7 + 3));
  Shape f = lv.floor, c = lv.ceil;
  float pulse = live ? lv.pulse : 0, br = live ? lv.breath : 0;
  bool nar = live;
  // a vessel that beats: with each heartbeat its walls widen a little; breathing (the lungs) moves them further and slower
  auto dl = [pulse, br]() { return (pulse != 0 ? dil * 9 * pulse : 0) + (br != 0 ? breath * br : 0); };
  Terr T;
  if (lv.hasCeil) T.ceil = [nc, c, dl, nar](float x) { return c.base + (U::fbm(*nc, x / c.scale, 3) - 0.5f) * 2 * c.amp - dl() + (nar ? narrow(x) : 0); };
  auto ceilF = T.ceil;
  T.floor = [nf, f, dl, nar, ceilF](float x) {
    float y = f.base + (U::fbm(*nf, x / f.scale, 3) - 0.5f) * 2 * f.amp + dl() - (nar ? narrow(x) : 0);
    if (ceilF) { float cy = ceilF(x); if (y - cy < 310) y = cy + 310; }
    return std::min(H - 16, y);
  };
  return T;
}
float floorAt(float x) { return terr.floor(camX + x); }
float ceilAt(float x) { return terr.ceil ? terr.ceil(camX + x) : -10000; }
float safeY(float y, float m, float x) {
  float top = std::max(30.f, ceilAt(x)) + m, bot = std::min(H - 30, floorAt(x)) - m;
  return top > bot ? (top + bot) / 2 : U::clamp(y, top, bot);
}
// enemies get tougher from stage to stage – from stage 4 on much more so, because by then the sub is well armed
float hpMul() { int l = run.level; return l < 3 ? 1 + 0.22f * l : 2 + 0.45f * (l - 3); }
float bmul() { return 1 + 0.1f * run.level; }

/* ---------- hulls ---------- */
const Hull& hull() { return HULLS[std::max(0, std::min(3, run.hull))]; }
float maxEnergy() { return hull().energy + 25 * run.armor; }
int podMax() { return hull().sats; }
void setHull(int i) {
  run.hull = i; run.hulls[i] = true;
  run.pods = std::min(run.pods, podMax());
  run.energy = maxEnergy();
  Gfx::setHull(i);
}
float shipHalf() { const Img* s = Gfx::get("ship"); return s ? s->w / 2 : 48; }

/* ---------- run and stage setup ---------- */
void newRun() {
  run = Run();
  run.cheated = cheat;
  run.owned["pulse"] = true;
  Gfx::setHull(0);
}

static Player newPlayer() { Player p; p.r = hull().r; return p; }

void setPhase(Phase p) { phase = p; phaseT = 0; }

void startLevel(int i) {
  // what the organs reset (valves, nerve impulses, swelling)
  valvesReset();
  axonsReset();
  L = &LEVELS[i];
  run.level = i;
  theme = &Gfx::THEMES[L->theme];
  Gfx::bpm = L->bpm > 0 ? L->bpm : 70;
  Fx::speck = theme->speck;
  terr = makeTerrain(*L);
  camX = 0; scroll = L->scroll; t = 0;
  enemies.clear(); pb.clear(); eb.clear(); pickups.clear(); queue.clear(); groups.clear(); pods.clear(); obstacles.clear();
  boss.reset(); seqIndex = 0; nextPattern = 2.5f; gameOverT = 0;
  stats = Stats();
  player = newPlayer();
  Gfx::setHull(run.hull);
  run.energy = std::max(run.energy, 1.f);
  setPhase(INTRO);
  Fx::clear();
  A::playSong(L->song);
}

// score and credits: enemies pay half their score as credits, crystals pay in full
void addScore(double n, float x, float y, float creditShare) {
  run.credits += (long)std::lround(n * creditShare);
  if (cheat) { run.cheated = true; return; }
  int before = (int)std::floor(run.score / 50000);
  run.score += n;
  if (!std::isnan(x) && n >= 300) Fx::text(x, y, "+" + U::fmt(n));
  if ((int)std::floor(run.score / 50000) > before && run.lives < 9) {
    run.lives++; A::sfx("extra"); A::say("Extra life!");
    Fx::text(player.x, player.y - 40, "EXTRA SUB", Rgb(120, 255, 180), 20);
  }
}

/* ---------- the sub ---------- */
static void firePlayer(float dt);
static void obstaclePush(Player& p);
static void terrainHit(float x, float y) { Fx::hitSpark(x, y, Rgb(255, 220, 160), 3); hurt(18); }

static void playerUpdate(float dt) {
  Player& p = player;
  if (p.dead) {
    p.respawn -= dt;
    if (p.respawn <= 0 && run.lives >= 0 && gameOverT <= 0 && phase != CLEAR) {
      float glue = p.glue;
      p = newPlayer();
      p.glue = glue;
      p.y = safeY(H / 2, 60, 180);
      run.energy = maxEnergy();
    }
    return;
  }
  p.inv = std::max(0.f, p.inv - dt);
  p.hitFl = std::max(0.f, p.hitFl - dt);
  p.shieldFl = std::max(0.f, p.shieldFl - dt);
  if (run.shield) {
    p.shieldT -= dt;
    if (p.shieldT <= 0) p.shield = std::min(60.f, p.shield + 12 * dt);
  }
  // anything sticking to the hull (clot, antibodies) slows the sub down
  float spd = (330 + 55 * run.engine + hull().speed) * p.slowK;
  float tvx = 0, tvy = 0;
  if (p.entering) {
    tvx = 420; p.inv = std::max(p.inv, 1.5f);
    if (p.x > 170) { p.entering = false; tvx = 0; }
  } else if (p.exiting) {
    tvx = p.vx + 900 * dt;
  } else {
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
      float dx = I::mouse.x - p.x, dy = I::mouse.y - p.y, d = std::hypot(dx, dy);
      float s = std::min(spd, d * 9);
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
  p.tilt = U::lerp(p.tilt, U::clamp(p.vy / spd, -1, 1) * 0.22f, std::min(1.f, dt * 10));
  p.thrust = U::lerp(p.thrust, U::clamp(p.vx / spd, -1, 1), std::min(1.f, dt * 8));
  if (!p.entering && !p.exiting) p.x = U::clamp(p.x, 40, W - 50);
  p.y = U::clamp(p.y, 22, H - 22);
  // terrain contact
  float fy = floorAt(p.x), cy = ceilAt(p.x);
  if (p.y > fy - 16) { p.y = fy - 16; p.vy = -120; terrainHit(p.x, fy); }
  if (p.y < cy + 16) { p.y = cy + 16; p.vy = 120; terrainHit(p.x, cy); }
  obstaclePush(p);
  p.hist.insert(p.hist.begin(), {p.x, p.y});
  size_t hmax = 2 * (size_t)std::lround(60 / U::stepK);
  if (p.hist.size() > hmax) p.hist.resize(hmax);
  if (!p.entering && !p.exiting && phase != CLEAR) firePlayer(dt);
}

/* ---------- obstacles ---------- */
Obstacle& addObstacle(const std::string& from, float len, float w, float gap) {
  float wx = camX + W + 40;
  float lo = 1e9f, hi = -1e9f, clo = 1e9f, chi = -1e9f;
  for (float x = wx; x <= wx + w; x += 8) {
    float f = terr.floor(x), c = terr.ceil ? terr.ceil(x) : -20;
    lo = std::min(lo, f); hi = std::max(hi, f); clo = std::min(clo, c); chi = std::max(chi, c);
  }
  Obstacle ob{wx, w, 0, 0};
  float l = std::min(len, lo - std::max(chi, 0.f) - gap);
  if (from == "floor") { ob.y1 = hi + 30; ob.y0 = lo - std::max(30.f, l); }
  else { ob.y0 = std::min(clo, 0.f) - 30; ob.y1 = std::max(chi, 0.f) + std::max(30.f, l); }
  obstacles.push_back(ob);
  return obstacles.back();
}
bool obstHit(float x, float y, float r) {
  if (valveHit(x, y, r)) return true;
  for (auto& o : obstacles) {
    float ox = o.wx - camX;
    if (x + r > ox && x - r < ox + o.w && y + r > o.y0 && y - r < o.y1) return true;
  }
  return false;
}
static void obstaclePush(Player& p) {
  const float R = 15;
  for (auto& o : obstacles) {
    float ox = o.wx - camX;
    if (!(p.x + R > ox && p.x - R < ox + o.w && p.y + R > o.y0 && p.y - R < o.y1)) continue;
    // push out along the shortest free direction (never against the left screen edge)
    std::vector<Pt> opts;
    for (Pt d : {Pt{ox - R - p.x, 0}, Pt{ox + o.w + R - p.x, 0}, Pt{0, o.y0 - R - p.y}, Pt{0, o.y1 + R - p.y}})
      if (p.x + d.x >= 40 && p.y + d.y >= 22 && p.y + d.y <= H - 22) opts.push_back(d);
    if (opts.empty()) continue;
    std::stable_sort(opts.begin(), opts.end(), [](const Pt& a, const Pt& b) { return std::fabs(a.x) + std::fabs(a.y) < std::fabs(b.x) + std::fabs(b.y); });
    Pt d = opts[0];
    p.x += d.x; p.y += d.y;
    if (d.x != 0) p.vx = U::sign(d.x) * 140; else p.vy = U::sign(d.y) * 140;
    Fx::hitSpark(p.x - U::sign(d.x) * R, p.y - U::sign(d.y) * R, Rgb(255, 220, 160), 3);
    hurt(22);
  }
}

static void killPlayer() {
  Player& p = player;
  run.energy = 0;
  p.dead = true; p.respawn = 2.4f;
  Fx::explode(p.x, p.y, 70, Fx::tinted(Rgb(120, 220, 255)));
  A::sfx("playerDie");
  Fx::shake = 26;
  run.power = std::max(1, run.power - 1);
  if (run.pods > 0) run.pods--;
  for (auto& pd : pods) Fx::explode(pd.x, pd.y, 18);
  if (run.lives > 0) run.lives--;
  else gameOverT = 3;
}

void hurt(float dmg) {
  Player& p = player;
  if (p.dead || p.inv > 0 || p.entering) return;
  if (cheat || god) { if (cheat) run.cheated = true; Fx::hitSpark(p.x, p.y, Rgb(150, 220, 255), 3); p.inv = 0.3f; return; }
  if (run.shield && p.shield > 0) {
    float a = std::min(p.shield, dmg);
    p.shield -= a; dmg -= a; p.shieldFl = 0.35f;
    A::sfx("shield");
  }
  if (run.shield) p.shieldT = 3;
  if (dmg > 0) {
    run.energy -= dmg; p.hitFl = 0.18f;
    A::sfx("playerHit");
    Fx::shake = std::max(Fx::shake, 9.f);
    Fx::hitSpark(p.x, p.y, Rgb(255, 120, 80), 8);
  }
  p.inv = 0.55f;
  if (run.energy <= 0) killPlayer();
}

/* ---------- weapons ---------- */
static void pshot(PShot s) { s.dmg *= hull().dmg; pb.push_back(std::move(s)); }
static PShot shot(float x, float y, float vx, float vy, PK k, float r, float dmg) { PShot s; s.x = x; s.y = y; s.vx = vx; s.vy = vy; s.k = k; s.r = r; s.dmg = dmg; return s; }

static void firePlayer(float dt) {
  Player& p = player;
  int pw = run.power;
  p.fireT -= dt; p.homT -= dt; p.torT -= dt; p.rearT -= dt; p.sideT -= dt;
  if (!I::held("fire")) return;
  float x = p.x + shipHalf() - 8, y = p.y + 4;
  if (p.fireT <= 0) {
    if (run.weapon == "pulse") {
      p.fireT = 0.1f;
      static const std::vector<std::vector<float>> OFFS = {{0}, {-6, 6}, {-10, 0, 10}, {-12, 0, 12}};
      for (float o : OFFS[pw - 1]) pshot(shot(x, y + o, 1100, 0, PULSE, 6, pw == 4 ? 12 : 10));
      if (pw == 4) { pshot(shot(x, y, 1080, -110, PULSE, 6, 10)); pshot(shot(x, y, 1080, 110, PULSE, 6, 10)); }
      A::sfx("pulse");
    } else if (run.weapon == "spread") {
      p.fireT = 0.15f;
      int n = std::vector<int>{3, 5, 5, 7}[pw - 1];
      float sp = std::vector<float>{0.32f, 0.55f, 0.7f, 0.9f}[pw - 1];
      for (int i = 0; i < n; i++) {
        float a = -sp / 2 + sp * i / (n - 1);
        pshot(shot(x, y, std::cos(a) * 900, std::sin(a) * 900, SPREAD, 7, pw >= 3 ? 9 : 8));
      }
      A::sfx("spread");
    } else if (run.weapon == "laser") {
      p.fireT = 0.19f;
      std::vector<float> ys = pw >= 3 ? std::vector<float>{-7, 7} : std::vector<float>{0};
      for (float o : ys) { PShot s = shot(x + 30, y + o, 1600, 0, LASER, 7, 15 + pw * 2.f); s.pierce = 2 + pw; s.len = 70 + pw * 20.f; pshot(s); }
      A::sfx("laser");
    } else if (run.weapon == "wave") {
      p.fireT = 0.12f;
      float amp = std::vector<float>{20, 28, 34, 42}[pw - 1];
      PShot s = shot(x, y, 820, 0, WAVE, 11.f + pw, 11); s.y0 = y; s.amp = amp; s.ph = 0;
      pshot(s);
      if (pw >= 2) { s.ph = U::PI; pshot(s); }
      if (pw >= 4) { PShot c = shot(x, y, 860, 0, WAVE, 14, 12); c.y0 = y; c.amp = 0; pshot(c); }
      A::sfx("wave");
    }
  }
  if (run.homing && p.homT <= 0) {
    p.homT = 0.8f;
    for (float s : {-1.f, 1.f}) { PShot m = shot(p.x, p.y + s * 14, 150, s * 260, MISSILE, 7, 24); m.life = 3; m.retarget = 0; pshot(m); }
    A::sfx("missile");
  }
  if (run.torpedo && p.torT <= 0) {
    p.torT = 1.1f;
    PShot d = shot(p.x + 10, p.y + 18, 240, 40, DEPTH, 7, 0); d.life = 4; d.g = 520;
    pshot(d);
    A::sfx("torpedo");
  }
  if (run.rear && p.rearT <= 0) { p.rearT = 0.2f; pshot(shot(p.x - shipHalf() + 4, p.y, -950, 0, PULSE, 6, 9)); }
  if (run.side && p.sideT <= 0) {
    p.sideT = 0.3f;
    pshot(shot(p.x, p.y - 14, 0, -800, SPREAD, 7, 8));
    pshot(shot(p.x, p.y + 14, 0, 800, SPREAD, 7, 8));
  }
}

void cycleFormation() {
  if (!run.pods) return;
  run.formation = (run.formation + 1) % (int)FORMATIONS.size();
  A::sfx("formation");
  std::string f = FORMATIONS[run.formation];
  std::transform(f.begin(), f.end(), f.begin(), ::toupper);
  Fx::text(player.x, player.y - 44, f, Rgb(150, 230, 255), 14);
}

void useNova() {
  Player& p = player;
  if (run.novas <= 0 || p.dead || phase == CLEAR) return;
  run.novas--;
  A::sfx("nova");
  Fx::flash = 0.9f; Fx::flashRGB = Rgb(220, 240, 255); Fx::shake = 22;
  Fx::ring(p.x, p.y, 20, W * 1.3f, 1.0f, Rgb(200, 240, 255), 40);
  Fx::ring(p.x, p.y, 10, W, 1.3f, Rgb(120, 200, 255), 20);
  for (auto& b : eb) Fx::glow(b.x, b.y, 10, 26, Rgb(180, 230, 255), 0.4f);
  eb.clear();
  auto list = enemies;
  for (auto& e : list) if (!e->hidden && e->x < W + 20) damageEnemy(*e, 140, e->x, e->y);
  if (boss && !boss->dying) bossDamage(150, true);
  p.inv = std::max(p.inv, 0.6f);
}

/* ---------- nanobots ---------- */
static void podsUpdate(float dt) {
  Player& p = player;
  int np = std::min(run.pods, podMax());
  while ((int)pods.size() < np) pods.push_back({p.x, p.y, U::random() * 0.2f});
  while ((int)pods.size() > np) pods.pop_back();
  int n = (int)pods.size();
  for (int i = 0; i < n; i++) {
    Pod& pd = pods[i];
    float tx, ty, dir = 0, s = i == 0 ? -1.f : 1.f;
    bool third = i == 2;
    switch (run.formation) {
      case 0: tx = third ? p.x + shipHalf() + 24 : p.x - 4; ty = third ? p.y : p.y + s * 50; break;
      case 1: tx = p.x + shipHalf() + 10 + (third ? 30 : 0); ty = third ? p.y : p.y + s * 28; break;
      case 2: { float a = t * 3.4f + i * U::TAU / n; tx = p.x + std::cos(a) * 60; ty = p.y + std::sin(a) * 60; dir = a; break; }
      case 3: {
        int k = std::min((int)p.hist.size() - 2, 2 * (int)std::lround((i + 1) * 14 / U::stepK));
        tx = k >= 0 && k < (int)p.hist.size() ? p.hist[k] : p.x;
        ty = k + 1 >= 0 && k + 1 < (int)p.hist.size() ? p.hist[k + 1] : p.y;
        break;
      }
      case 4: tx = p.x - shipHalf() - 12 - (third ? 30 : 0); ty = third ? p.y : p.y + s * 32; dir = U::PI; break;
      default: { Pt q = run.podPos[i]; tx = p.x + q.x; ty = p.y + q.y; dir = q.x < -30 ? U::PI : 0; break; }
    }
    float k = run.formation == 2 ? 1 : std::min(1.f, dt * 14);
    pd.x += (tx - pd.x) * k; pd.y += (ty - pd.y) * k;
    pd.dir = dir;
    if (p.dead) continue;
    pd.fireT -= dt;
    if (pd.fireT <= 0 && I::held("fire") && !p.entering && !p.exiting) {
      pd.fireT = 0.22f;
      float a = run.formation == 2 || run.formation >= 4 ? dir : 0;
      pshot(shot(pd.x + std::cos(a) * 14, pd.y + std::sin(a) * 14, std::cos(a) * 950, std::sin(a) * 950, PODSHOT, 5, 7));
      A::sfx("pod");
    }
    // nanobots block enemy shots
    for (int j = (int)eb.size() - 1; j >= 0; j--) {
      EShot& b = eb[j];
      if (U::dist2(b.x, b.y, pd.x, pd.y) < (14 + b.o.r) * (14 + b.o.r)) { Fx::hitSpark(b.x, b.y, Rgb(160, 220, 255), 3); eb.erase(eb.begin() + j); A::sfx("ping"); }
    }
  }
}

/* ---------- creatures ---------- */
bool hitE(const Enemy& e, float x, float y, float r) { float dx = (x - e.x) / (e.rx + r), dy = (y - e.y) / (e.ry + r); return dx * dx + dy * dy < 1; }
float aim(const Enemy& e) { return std::atan2(player.y - e.y, player.x - e.x); }
float aimFrom(float x, float y) { return std::atan2(player.y - y, player.x - x); }
bool canShoot(float x) { return !player.dead && x < W - 10 && x > 30 && phase != CLEAR; }
void eshot(float x, float y, float a, float spd, const EO& o) { eb.push_back({x, y, std::cos(a) * spd, std::sin(a) * spd, 0, o}); }
void eshotV(float x, float y, float vx, float vy, const EO& o) { eb.push_back({x, y, vx, vy, 0, o}); }
void ring(float x, float y, int n, float spd, float off, const EO& o) { for (int i = 0; i < n; i++) eshot(x, y, off + i * U::TAU / n, spd, o); }
void place(Enemy& e, float off) {
  if (e.side == CEIL && terr.ceil) { e.y = ceilAt(e.x) + off; e.flip = true; }
  else { e.side = FLOOR; e.y = floorAt(e.x) - off; e.flip = false; }
}
void q(float delay, std::function<void()> fn) { queue.push_back({t + delay, std::move(fn)}); }
float segDist(float px, float py, float x1, float y1, float x2, float y2) {
  float dx = x2 - x1, dy = y2 - y1, l2 = dx * dx + dy * dy;
  if (l2 == 0) l2 = 1;
  float u = U::clamp(((px - x1) * dx + (py - y1) * dy) / l2, 0, 1);
  return std::hypot(px - (x1 + dx * u), py - (y1 + dy * u));
}
void splat(float x, float y, float size, Rgb rgb, Rgb ringCol, bool quiet) {
  if (!quiet) A::sfx(size < 13 ? "pop" : size < 30 ? "splat" : "burst");
  Fx::glow(x, y, size * 1.6f, size * 2.4f, rgb, 0.3f, false, 0.5f);
  for (int i = 0; i < 10; i++) {
    float a = U::rand(U::TAU), sp = U::rand(60, 220) * std::min(2.f, size / 20);
    Fx::bubble(x, y, std::cos(a) * sp, std::sin(a) * sp, U::rand(1.5f, 4), U::rand(0.6f, 1.4f), 2.5f, U::rand(U::TAU));
  }
  Fx::ring(x, y, size * 0.3f, size * 2.4f, 0.35f, ringCol, 2);
}

EDef& def(const std::string& name, float hp, float rx, float ry, float score, const std::string& spr) {
  EDef& d = ED[name];
  d.hp = hp; d.rx = rx; d.ry = ry; d.score = score; d.spr = spr;
  return d;
}

EP spawn(const std::string& type, const SO& o) {
  auto it = ED.find(type);
  if (it == ED.end()) { std::fprintf(stderr, "unknown creature %s\n", type.c_str()); return nullptr; }
  const EDef& d = it->second;
  auto e = std::make_shared<Enemy>();
  e->d = &d; e->type = type; e->spr = d.spr;
  if (!std::isnan(o.x)) e->x = o.x;
  if (!std::isnan(o.y)) e->y = o.y;
  e->noStat = o.noStat;
  if (o.f) o.f(*e);
  e->rx = d.rx; e->ry = d.ry;
  e->hp = d.hp * (d.noScale ? 1 : hpMul());
  e->score = d.score;
  if (!std::isnan(o.y) && !d.anchored && !d.free) e->y = safeY(o.y, e->ry + 20, e->x);
  if (d.init) d.init(*e);
  enemies.push_back(e);
  if (!d.hazard && !o.noStat && !d.noDrop) stats.spawned++;
  return e;
}

void damageEnemy(Enemy& e, float dmg, float x, float y) {
  if (e.dead || e.d->hazard || e.hidden) return;
  e.hp -= dmg;
  e.flash = 0.07f;
  if (e.hp <= 0) killEnemy(e, true);
  else { Fx::hitSpark(x, y, Rgb(255, 230, 160), 2); A::sfx("hit"); }
}

void killEnemy(Enemy& e, bool byPlayer) {
  if (e.dead) return;
  e.dead = true; e.byPlayer = byPlayer;
  const EDef& d = *e.d;
  float size = std::max(e.rx, e.ry);
  // the screen only shakes when an enemy is blown up
  if (d.burst) d.burst(e);
  else { Fx::ExplodeOpt eo; eo.shake = byPlayer; Fx::explode(e.x, e.y, size * 1.25f, eo); A::sfx(size > 35 ? "boomBig" : "boom"); }
  if (byPlayer) {
    addScore(e.score, e.x, e.y);
    if (!d.noDrop) { stats.killed++; run.kills++; }
    if (d.drop == 1) drop(e.x, e.y, U::random() < 0.6f ? "power" : "energy");
    else if (d.drop == 2) drop(e.x, e.y, U::pick(std::vector<std::string>{"power", "energy", "nova", "pod", "power", "energy"}));
    else if (!d.noDrop && U::random() < 0.1f) drop(e.x, e.y, "gem");
    if (size > 40) for (int i = 0; i < 3; i++) drop(e.x + U::rand(-20, 20), e.y + U::rand(-20, 20), "gem");
    if (e.group) {
      Group& g = groups[e.group];
      g.killed++;
      if (g.killed == g.n) {
        addScore(1000);
        Fx::text(e.x, e.y - 20, "CHAIN BONUS", Rgb(120, 255, 200), 18);
        drop(e.x, e.y, "gem"); drop(e.x + 10, e.y - 10, "gem");
        A::sfx("pickup");
      }
    }
  }
  if (d.onDeath) d.onDeath(e);
}

/* ---------- pickups ---------- */
void drop(float x, float y, const std::string& kind) { pickups.push_back({kind, x, y, U::rand(-40, 40), U::rand(-80, -20)}); }
static const std::map<std::string, std::string> PICK_SPR = {{"gem", "p_gem"}, {"energy", "p_energy"}, {"power", "p_power"}, {"nova", "p_nova"}, {"pod", "p_pod"}};

static void pickupsUpdate(float dt) {
  Player& p = player;
  for (int i = (int)pickups.size() - 1; i >= 0; i--) {
    Pickup& k = pickups[i];
    k.t += dt;
    float d2 = p.dead ? 1e9f : U::dist2(k.x, k.y, p.x, p.y);
    if (k.magnet || d2 < 160 * 160) {
      k.magnet = !p.dead;
      float a = std::atan2(p.y - k.y, p.x - k.x);
      k.vx += std::cos(a) * 1600 * dt; k.vy += std::sin(a) * 1600 * dt;
      k.vx *= 0.92f; k.vy *= 0.92f;
    } else { k.vx += (-60 - k.vx) * dt; k.vy *= 0.98f; k.vy += std::sin(k.t * 3) * 10 * dt; }
    k.x += k.vx * dt; k.y += k.vy * dt;
    if (d2 < 30 * 30) {
      Pickup c = k;
      pickups.erase(pickups.begin() + i);
      if (c.kind == "gem") { addScore(250, NAN, NAN, 1); A::sfx("gem"); }
      else if (c.kind == "energy") { run.energy = std::min(maxEnergy(), run.energy + 35); A::sfx("pickup"); Fx::text(c.x, c.y - 20, "HEALTH", Rgb(120, 255, 160), 14); A::say("Health!"); }
      else if (c.kind == "power") {
        if (run.power < 4) { run.power++; A::sfx("power"); Fx::text(c.x, c.y - 20, "POWER UP", Rgb(255, 190, 90), 16); A::say(run.power == 4 ? "Maximum power!" : "Power up!"); }
        else { addScore(2000, c.x, c.y); A::sfx("pickup"); A::say("Bonus"); }
      } else if (c.kind == "nova") {
        if (run.novas < 5) { run.novas++; Fx::text(c.x, c.y - 20, "SMART BOMB", Rgb(220, 220, 255), 14); A::say("Smart bomb!"); }
        else { addScore(1000, c.x, c.y); A::say("Bonus"); }
        A::sfx("pickup");
      } else if (c.kind == "pod") {
        if (run.pods < podMax()) { run.pods++; A::sfx("power"); Fx::text(c.x, c.y - 20, "NANOBOT", Rgb(120, 220, 255), 14); A::say("Nanobot!"); }
        else { addScore(2000, c.x, c.y); A::sfx("pickup"); A::say("Bonus"); }
      }
      continue;
    }
    if (k.x < -40 || k.t > 16) pickups.erase(pickups.begin() + i);
  }
}

/* ---------- bosses ---------- */
void endAtk(Boss& b, float cool) { b.atk = -1; b.cool = cool; }

void bossDamage(float dmg, bool nova) {
  Boss* b = boss.get();
  if (!b || b->dying || !b->entered) return;
  b->hp -= dmg * (nova ? 1 : b->vulnMul);
  b->flash = 0.06f;
  if (b->hp <= 0) {
    b->hp = 0; b->dying = true; b->dieT = 0;
    setPhase(BOSSDEATH);
    A::stopMusic();
    A::sfx("roar");
    auto list = enemies;
    for (auto& e : list) if (!e->d->hazard) killEnemy(*e, false);
    for (auto& s : eb) Fx::glow(s.x, s.y, 8, 20, Rgb(255, 220, 180), 0.3f);
    eb.clear();
  }
}

/* ---------- the main update ---------- */
static void blast(float x, float y, float rad, float dmg) {
  Fx::explode(x, y, rad * 0.5f, Fx::tinted(Rgb(255, 200, 120), false));
  A::sfx("boom");
  auto list = enemies;
  for (auto& e : list) if (!e->hidden && U::dist2(e->x, e->y, x, y) < (rad + e->rx) * (rad + e->rx)) damageEnemy(*e, dmg, e->x, e->y);
  if (!boss) return;
  Hit res = boss->test(x, y, rad);
  if (res.k == 3) boss->hitPart(res.part, dmg, x, y);
  else if (res.k == 1) bossDamage(dmg);
  else if (res.k == 2) bossDamage(dmg * 0.25f);
}

static EP nearestEnemy(float x, float y, bool& pt, float& px, float& py) {
  EP best;
  float bd = 1e12f;
  pt = false;
  for (auto& e : enemies) {
    if (e->dead || e->hidden || e->d->hazard || e->x > W + 10 || e->x < 0) continue;
    float d = U::dist2(e->x, e->y, x, y);
    if (d < bd) { bd = d; best = e; }
  }
  if (!best && boss && boss->entered && !boss->dying) { Circ c = boss->core(); pt = true; px = c.x; py = c.y; }
  return best;
}

static void pbUpdate(float dt) {
  for (int i = (int)pb.size() - 1; i >= 0; i--) {
    PShot& b = pb[i];
    b.t += dt; b.life -= dt;
    if (b.k == WAVE) { b.x += b.vx * dt; b.y = b.y0 + std::sin(b.t * 14 + b.ph) * b.amp; }
    else if (b.k == MISSILE) {
      b.retarget -= dt;
      if (b.retarget <= 0) { b.target = nearestEnemy(b.x, b.y, b.tgtPt, b.tx, b.ty); b.retarget = 0.2f; }
      float cur = std::atan2(b.vy, b.vx);
      bool has = b.target || b.tgtPt;
      float tx = b.target ? b.target->x : b.tx, ty = b.target ? b.target->y : b.ty;
      if (has && b.t > 0.15f) cur += U::clamp(U::angDiff(std::atan2(ty - b.y, tx - b.x), cur), -7 * dt, 7 * dt);
      float sp = std::min(760.f, std::hypot(b.vx, b.vy) + 900 * dt);
      b.vx = std::cos(cur) * sp; b.vy = std::sin(cur) * sp;
      b.x += b.vx * dt; b.y += b.vy * dt;
      if (U::chance(0.7f)) Fx::smokePuff(b.x - b.vx * 0.02f, b.y - b.vy * 0.02f, 0, -10, 3, 9, 0.5f);
    } else {
      if (b.g != 0) b.vy += b.g * dt;
      b.x += b.vx * dt; b.y += b.vy * dt;
    }
    bool gone = b.life <= 0 || b.x > W + 100 || b.x < -100 || b.y < -60 || b.y > H + 60;
    bool boom = b.k == DEPTH || b.k == MISSILE;
    float brad = b.k == DEPTH ? 70.f : 40.f, bdmg = b.k == DEPTH ? 40 : b.dmg;
    if (!gone && (b.y > floorAt(b.x) || b.y < ceilAt(b.x) || obstHit(b.x, b.y, 2))) {
      gone = true;
      if (boom) blast(b.x, b.y, brad, bdmg);
      else Fx::hitSpark(b.x, b.y, Rgb(200, 230, 255), 2);
    }
    if (!gone) {
      for (size_t j = 0; j < enemies.size(); j++) {
        EP e = enemies[j];
        if (e->dead || e->hidden || e->d->hazard) continue;
        bool hit = hitE(*e, b.x, b.y, b.r) || (b.len != 0 && hitE(*e, b.x - b.len * 0.6f, b.y, b.r));
        if (!hit) continue;
        if (b.pierce) {
          if (std::find(b.hits.begin(), b.hits.end(), e.get()) != b.hits.end()) continue;
          b.hits.push_back(e.get());
          damageEnemy(*e, b.dmg, b.x, b.y);
          if (--b.pierce <= 0) { gone = true; break; }
        } else {
          // a shield turned towards the shot swallows it
          if (e->d->blocks && e->d->blocks(*e, b.x - b.vx * 0.03f, b.y - b.vy * 0.03f)) { Fx::hitSpark(b.x, b.y, Rgb(255, 200, 200), 3); A::sfx("ping"); gone = true; break; }
          if (boom) blast(b.x, b.y, brad, bdmg);
          else damageEnemy(*e, b.dmg, b.x, b.y);
          gone = true;
          break;
        }
      }
    }
    if (!gone && boss && !boss->dying) {
      Hit res = boss->test(b.x, b.y, b.r);
      if (res.k) {
        if (boom) blast(b.x, b.y, brad, bdmg);
        else if (res.k == 3) boss->hitPart(res.part, b.dmg, b.x, b.y);
        else if (res.k == 1) { bossDamage(b.dmg); Fx::hitSpark(b.x, b.y, Rgb(255, 240, 200), 3); A::sfx("hit"); }
        else { Fx::hitSpark(b.x, b.y, Rgb(180, 200, 220), 2); A::sfx("ping"); }
        gone = true;
      }
    }
    if (gone && i < (int)pb.size()) pb.erase(pb.begin() + i);
  }
}

static void ebUpdate(float dt) {
  Player& p = player;
  for (int i = (int)eb.size() - 1; i >= 0; i--) {
    if (i >= (int)eb.size()) continue;
    EShot& b = eb[i];
    b.t += dt;
    if (b.o.home > 0 && !p.dead) {
      b.o.home -= dt;
      float cur = std::atan2(b.vy, b.vx), sp = std::hypot(b.vx, b.vy);
      cur += U::clamp(U::angDiff(std::atan2(p.y - b.y, p.x - b.x), cur), -2.2f * dt, 2.2f * dt);
      b.vx = std::cos(cur) * sp; b.vy = std::sin(cur) * sp;
    }
    if (b.o.g != 0) b.vy += b.o.g * dt;
    b.x += b.vx * dt; b.y += b.vy * dt;
    bool gone = b.x < -40 || b.x > W + 40 || b.y < -40 || b.y > H + 40 || b.t > 9;
    if (!gone && (b.y > floorAt(b.x) + 4 || b.y < ceilAt(b.x) - 4 || obstHit(b.x, b.y, 0))) { gone = true; Fx::glow(b.x, b.y, 6, 16, Rgb(255, 140, 100), 0.2f); }
    if (!gone && !p.dead && U::dist2(b.x, b.y, p.x, p.y) < (b.o.r + p.r) * (b.o.r + p.r)) {
      float bx = b.x, by = b.y;
      auto hitFn = b.o.onHit;
      hurt(b.o.dmg);
      if (hitFn) hitFn();
      gone = true;
      Fx::hitSpark(bx, by, Rgb(255, 120, 120), 4);
    }
    if (i >= (int)eb.size()) continue;
    EShot& c = eb[i];
    if (!gone && c.o.drift != 0) c.vx += (-flow - c.o.drift - c.vx) * std::min(1.f, dt * 0.8f);
    if (gone) eb.erase(eb.begin() + i);
  }
}

static void enemiesUpdate(float dt) {
  Player& p = player;
  for (size_t i = 0; i < enemies.size(); i++) {
    EP e = enemies[i];
    e->t += dt;
    if (e->flash > 0) e->flash -= dt;
    const EDef& d = *e->d;
    if (d.update) d.update(*e, dt);
    if (!e->dead && !e->hidden && !d.hazard && !d.noTouch && !p.dead && hitE(*e, p.x, p.y, p.r + 2)) {
      hurt(d.touch != 0 ? d.touch : 30);
      damageEnemy(*e, d.fragile ? 999 : 50, p.x, p.y);
    }
    if (e->x < -220 || e->x > W + 500 || e->y < -250 || e->y > H + 250) e->dead = true;
  }
  // the dead go; links to other creatures are cut so that nothing keeps them alive
  for (auto& e : enemies) if (e->dead) { e->lead.reset(); e->mate.reset(); e->headE.reset(); e->segs.clear(); }
  enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const EP& e) { return e->dead; }), enemies.end());
}

// what the organs do before and after the core update (the wrappers of body.js, organs.js and organs2.js)
static void organsPre(float dt) {
  // organs2: peristalsis, swelling, glitch
  if (L && L->peri != 0) {
    periX -= 150 * dt;
    if (periX - camX < -400) periX = camX + W + U::rand(500, 900);
  }
  swell = std::max(0.f, swell - dt / 4.5f);
  glitch = std::max(0.f, glitch - dt);
  // organs: the valves count the heartbeats
  beatPh += dt * Gfx::bpm / 60;
  // body: things that stick to the sub slow it down
  Player& p = player;
  p.glue = std::max(0.f, p.glue - dt);
  p.slowK = std::max(0.35f, 1 - 0.12f * p.anti - 0.15f * p.latched - (p.glue > 0 ? 0.5f : 0));
  if (p.dead) { p.anti = 0; p.latched = 0; p.glue = 0; }
}
static void organsPost(float dt) {
  Player& p = player;
  if (p.glue > 0 && !p.dead && U::random() < dt * 20) Fx::bubble(p.x + U::rand(-20, 20), p.y + U::rand(-8, 8), -40, 30, U::rand(1.5f, 3), 0.6f, 1, 0);
  if (L && phase != CLEAR) valvesUpdate(dt);
  // the breath pushes the sub with the air (lungs)
  if (L && L->breath != 0 && !p.dead && !p.entering && !boss) p.x += breath * 22 * dt;
  // the Pacemaker is gone: the heart finds its rhythm again
  if (!boss && L && L->bpm > 0 && std::fabs(Gfx::bpm - L->bpm) > 0.5f) Gfx::bpm += (L->bpm - Gfx::bpm) * std::min(1.f, dt);
  if (L && phase != CLEAR) axonsUpdate(dt);
}

void update(float dt) {
  organsPre(dt);
  t += dt; phaseT += dt;
  if (cheat) run.cheated = true;
  // the heartbeat drives the flow: each beat pushes the sub's surroundings on a little faster
  dil = L && L->pulse != 0 ? Gfx::beat(t) : 0;
  breath = L && L->breath != 0 ? std::sin(t * U::TAU / L->breathT) : 0;
  flow = scroll * (1 + 0.45f * dil);
  camX += flow * dt;
  switch (phase) {
    case INTRO:
      if (phaseT > 3) setPhase(FIGHT);
      break;
    case FIGHT:
      if (seqIndex < (int)L->seq.size()) {
        if (t >= nextPattern) {
          const Pat& pat = PAT[L->seq[seqIndex++]];
          pat.run();
          nextPattern = t + pat.dur;
        }
      } else {
        int alive = 0;
        for (auto& e : enemies) if (!e->d->hazard) alive++;
        bool past = true;
        for (auto& o : obstacles) if (o.wx + o.w - camX >= 0) past = false;
        if (queue.empty() && (alive == 0 || t > nextPattern + 6) && (past || t > nextPattern + 16)) { setPhase(WARNING); A::stopMusic(); A::sfx("alarm"); }
      }
      break;
    case WARNING:
      if (phaseT > 3) {
        boss = BOSSES[L->boss]();
        setPhase(BOSS);
        A::playSong(L->bossSong);
        A::say(boss->call);
      }
      break;
    case BOSS:
      scroll = U::lerp(scroll, 24, std::min(1.f, dt));
      if (boss && !player.dead && boss->touch(player)) hurt(35);
      break;
    case BOSSDEATH: {
      Boss& b = *boss;
      b.dieT += dt;
      if (std::floor(b.dieT * 10) != std::floor((b.dieT - dt) * 10)) {
        Bounds B = b.bounds();
        Fx::explode(B.x + U::rand(-B.rx, B.rx) * 0.8f, B.y + U::rand(-B.ry, B.ry) * 0.8f, U::rand(22, 50));
        A::sfx(U::random() < 0.5f ? "boomBig" : "boom");
      }
      Fx::shake = std::max(Fx::shake, 10.f);
      if (phaseT > 3.2f) {
        Fx::explode(b.x, b.y, 220, Fx::tinted(Rgb(255, 220, 180)));
        Fx::flash = 1; Fx::flashRGB = Rgb(255, 250, 240);
        A::sfx("boomHuge");
        addScore(b.bonus, b.x, b.y);
        clearBonus = ClearBonus();
        clearBonus.boss = run.cheated ? 0 : b.bonus;
        for (int i = 0; i < 12; i++) drop(b.x + U::rand(-80, 80), b.y + U::rand(-80, 80), "gem");
        boss.reset();
        setPhase(CLEAR);
      }
      break;
    }
    case CLEAR:
      if (phaseT > 1.2f && !clearJingle) {
        clearJingle = true; A::jingle("clear");
        A::say(run.level >= (int)LEVELS.size() - 1 ? "Mission accomplished! The transmitter is silent." : U::random() < 0.5f ? "Stage clear. Well done, pilot!" : "Stage clear! Excellent work.");
      }
      if (phaseT > 2.4f && !player.dead) player.exiting = true;
      break;
  }
  if (phase != CLEAR) clearJingle = false;
  for (int i = (int)queue.size() - 1; i >= 0; i--) {
    if (i >= (int)queue.size()) continue;
    if (t >= queue[i].at) { auto f = std::move(queue[i].fn); queue.erase(queue.begin() + i); f(); }
  }
  if (!obstacles.empty()) obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(), [](const Obstacle& o) { return o.wx + o.w - camX <= -60; }), obstacles.end());
  playerUpdate(dt);
  podsUpdate(dt);
  pbUpdate(dt);
  enemiesUpdate(dt);
  if (boss) { boss->update(dt); if (boss->flash > 0) boss->flash -= dt; }
  ebUpdate(dt);
  pickupsUpdate(dt);
  Fx::update(dt);
  if (gameOverT > 0) { gameOverT -= dt; if (gameOverT <= 0 && onGameOver) onGameOver(); }
  organsPost(dt);
}

float progress() { return phase == FIGHT || phase == INTRO ? std::min(1.f, (float)seqIndex / L->seq.size()) : 1; }

/* ---------- drawing ---------- */
static void drawPlayer(Canvas& ctx) {
  Player& p = player;
  if (p.dead) return;
  bool blink = p.inv > 0 && (int)std::floor(t * 20) % 2 == 0;
  float alpha = blink ? 0.4f : 1;
  // engine flame
  float len = 16 + std::max(0.f, p.thrust) * 30 + U::random() * 8;
  ctx.comp(Comp::Lighter);
  ctx.globalAlpha(alpha);
  float ex = p.x - shipHalf() + 4;
  ctx.drawImage(Gfx::glow(Rgb(90, 200, 255), true), ex - len, p.y - 8, len + 10, 16);
  Gfx::glowAt(ctx, Rgb(80, 190, 255), ex, p.y, 22, 0.6f * alpha);
  Gfx::glowAt(ctx, Rgb(160, 220, 255), p.x + 30, p.y, 70, 0.08f);
  ctx.comp(Comp::SourceOver);
  Gfx::draw(ctx, "ship", p.x, p.y, p.tilt, 1, p.hitFl > 0, alpha);
  if (U::chance((float)(24 * Main::drawTime))) Fx::bubbles(ex - 4, p.y, 1, 3);
  if (run.shield && (p.shield > 0 || p.shieldFl > 0)) {
    float a = 0.12f + p.shieldFl * 1.6f;
    ctx.comp(Comp::Lighter);
    ctx.strokeStyle(rgba(120, 220, 255, a)); ctx.lineWidth(2.5);
    ctx.beginPath(); ctx.ellipse(p.x, p.y, 56, 34, p.tilt, 0, U::TAU); ctx.stroke();
    Gfx::glowAt(ctx, Rgb(100, 200, 255), p.x, p.y, 62, a * 0.5f);
    ctx.comp(Comp::SourceOver);
  }
}

static void drawPB(Canvas& ctx) {
  ctx.comp(Comp::Lighter);
  for (auto& b : pb) {
    switch (b.k) {
      case PULSE: Gfx::draw(ctx, "b_pulse", b.x, b.y, std::atan2(b.vy, b.vx)); break;
      case PODSHOT: Gfx::draw(ctx, "b_pulse", b.x, b.y, std::atan2(b.vy, b.vx), 0.65f); break;
      case SPREAD: Gfx::draw(ctx, "b_spread", b.x, b.y); break;
      case WAVE: Gfx::draw(ctx, "b_wave", b.x, b.y, 0, b.r / 12); break;
      case LASER:
        ctx.strokeStyle("rgba(90,255,190,0.35)"); ctx.lineWidth(9);
        ctx.beginPath(); ctx.moveTo(b.x - b.len, b.y); ctx.lineTo(b.x, b.y); ctx.stroke();
        ctx.strokeStyle("rgba(220,255,240,0.95)"); ctx.lineWidth(2.5); ctx.stroke();
        Gfx::glowAt(ctx, Rgb(120, 255, 200), b.x, b.y, 14, 0.8f, true);
        break;
      case MISSILE: {
        float a = std::atan2(b.vy, b.vx);
        ctx.comp(Comp::SourceOver);
        Gfx::draw(ctx, "b_missile", b.x, b.y, a);
        ctx.comp(Comp::Lighter);
        Gfx::glowAt(ctx, Rgb(255, 180, 80), b.x - std::cos(a) * 12, b.y - std::sin(a) * 12, 10, 0.9f, true);
        break;
      }
      case DEPTH:
        ctx.comp(Comp::SourceOver);
        Gfx::draw(ctx, "b_depth", b.x, b.y, b.t * 4);
        ctx.comp(Comp::Lighter);
        break;
    }
  }
  ctx.comp(Comp::SourceOver);
}

void drawEnemy(Canvas& ctx, Enemy& e) {
  bool white = e.flash > 0;
  if (e.d->draw) e.d->draw(ctx, e, white);
  else Gfx::draw(ctx, e.spr, e.x, e.y, e.ang, 1, white);
}

void draw(Canvas& ctx) {
  const Gfx::Theme& th = *theme;
  Gfx::drawBackground(ctx, th, camX, t);
  // things that grow out of the vessel wall are drawn before it, so the wall covers their roots
  Gfx::drawTerrain(ctx, th, camX, terr, t, [&](Canvas& c) {
    drawRooted(c);
    if (boss && boss->rooted) boss->draw(c);
    for (auto& e : enemies) if (!e->hidden && e->d->rooted) drawEnemy(c, *e);
  });
  for (auto& o : obstacles) { float x = o.wx - camX; if (x < W + 20 && x + o.w > -20) drawObstacle(ctx, o, x); }
  for (auto& k : pickups) {
    float s = 1 + std::sin(k.t * 6) * 0.08f;
    if (k.t > 13 && (int)std::floor(k.t * 10) % 2) continue;
    Gfx::draw(ctx, PICK_SPR.at(k.kind), k.x, k.y, k.kind == "gem" ? std::sin(k.t * 3) * 0.3f : 0, s);
  }
  for (auto& e : enemies) if (!e->hidden && !e->over && !(th.embed && e->d->rooted)) drawEnemy(ctx, *e);
  if (boss && !(th.embed && boss->rooted)) boss->draw(ctx);
  if (boss) boss->drawFront(ctx);
  drawPB(ctx);
  for (auto& pd : pods) {
    if (player.dead) continue;
    ctx.comp(Comp::Lighter); Gfx::glowAt(ctx, Rgb(80, 220, 255), pd.x, pd.y, 22, 0.35f); ctx.comp(Comp::SourceOver);
    Gfx::draw(ctx, "pod", pd.x, pd.y, pd.dir);
  }
  drawPlayer(ctx);
  // what clings to the hull or has swallowed it is drawn over the sub
  for (auto& e : enemies) if (!e->hidden && e->over) drawEnemy(ctx, *e);
  for (auto& b : eb) if (b.o.solid) Gfx::draw(ctx, b.o.k, b.x, b.y, b.o.spin != 0 ? b.t * b.o.spin : 0, b.o.sc);
  ctx.comp(Comp::Lighter);
  for (auto& b : eb) if (!b.o.solid) Gfx::draw(ctx, b.o.k, b.x, b.y, b.o.rot ? std::atan2(b.vy, b.vx) : 0, b.o.r / 6.5f);
  ctx.comp(Comp::SourceOver);
  Fx::draw(ctx);
  Gfx::drawOverlay(ctx, th, camX, t);
  // nerve impulses over the playfield, and the glitch of Patch Zero over everything
  drawAxons(ctx);
  drawGlitch(ctx);
}

/* ---------- the one creature of the original's ocean world that the body keeps: the dart ---------- */
static void initCore() {
  auto& d = def("dart", 8, 24, 8, 150, "dart");
  d.init = [](Enemy& e) { e.vx = -140; e.phase = 0; };
  d.update = [](Enemy& e, float dt) {
    if (e.phase == 0) {
      e.x += e.vx * dt;
      if (!player.dead) e.y += (player.y - e.y) * std::min(1.f, dt * 2.5f);
      if (e.t > 0.8f) { e.phase = 1; e.vx = -760 * bmul(); A::sfx("dart"); }
    } else { e.x += e.vx * dt; if (U::random() < 0.6f) Fx::bubbles(e.x + 26, e.y, 1, 2); }
  };
  PAT["darts"] = {4, [] { for (int i = 0; i < 4 + lvl(); i++) q(i * 0.5f, [] { spawn("dart", SO().Y(U::rand(100, H - 140))); }); }};
}

void initWorld() {
  if (!LEVELS.empty()) return;
  initCore();
  initBody();
  initOrgans();
  initOrgans2();
}
}  // namespace G
