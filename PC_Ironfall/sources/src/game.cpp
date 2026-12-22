#include "game.h"
#include "prof.h"
#include <cstring>
#include "input.h"
#include "store.h"

namespace I = Input;
namespace IR { namespace G {
using U::clamp;
using U::dist2;
using U::rand;
using U::sign;
using U::TAU;
static inline int fl(double v) { return (int)std::floor(v); }
static inline BLRgba32 col(uint32_t rgb) { return BLRgba32(0xFF000000u | rgb); }

bool cheat = false, showMap = false, bossDone = false, mouseMode = false, hasArena = false;
Run run;
std::shared_ptr<Level> lv;
double t = 0, phaseT = 0, zoom = 1.25, vw = 1024, vh = 576, time = 0, jetX = 0, gameOverT = 0;
Tag phase = "play";
Pt cam, cp;
Player player;
std::vector<EP> enemies;
std::vector<PBullet> pb;
std::vector<EBullet> eb;
std::vector<Line> lines;
std::vector<Mine> mines;
std::vector<Mote> ambient;
std::vector<Item> items;
std::vector<Mover> movers;
std::vector<CrusherS> crushers;
std::vector<Check> checkpoints;
std::vector<Spawn> spawns;
std::unique_ptr<Boss> boss;
Arena arena;
Msg msg;
Bonus clearBonus;
Stats stats;
std::function<Intent()> bot;
std::function<void()> onGameOver;
static std::vector<Crumble> crumble;
static double waveT = 0, supplyT = 0;
static int supplyN = 0;
static uint32_t nextId = 0;

static constexpr double ZOOM = 1.25, ZOOM_ARENA = 1, GRAV = K::GRAV, JET_SCROLL = 230;
static const ThemeDef& th() { return Theme::THEMES[lv->theme]; }

const std::vector<std::pair<std::string, std::string>>& weapons() {
  static const std::vector<std::pair<std::string, std::string>> W = {{"spread", "Spread Shot"}, {"laser", "Laser"}, {"bounce", "Rebound"}, {"flame", "Flamer"}, {"homing", "Homing"}};
  return W;
}
std::string weaponName(const std::string& key) { for (auto& w : weapons()) if (w.first == key) return w.second; return key; }

/* ---------- run (one game) ---------- */
void newRun(int stage) { run = Run(); run.stage = stage; run.cheated = cheat; run.power = stage > 3 ? 2 : 1; }
int reached() { return (int)Store::getNum("reached", 0); }
static void extraLife() { run.lives++; A::sfx("extra"); A::say("v_extra"); }
static void score(double n, bool shown, double x, double y) {
  if (cheat) run.cheated = true;
  if (run.cheated) { if (shown) Fx::text(x, y, "0", 0xaaaaaa, 13); return; }
  run.score += n;
  if (shown) Fx::text(x, y, std::to_string((long long)n), 0xfff0a0, 14);
  while (run.score >= run.nextLife) { run.nextLife += 100000; extraLife(); }
}
void addScore(double n) { score(n, false, 0, 0); }
void addScore(double n, double x, double y) { score(n, true, x, y); }

/* ---------- tile queries ---------- */
static int tile(int tx, int ty) { return P::tile(*lv, tx, ty); }
static int tileAtPx(double px, double py) { return tile(fl(px / T), fl(py / T)); }
bool solidAt(double px, double py) { return P::solid(tileAtPx(px, py)); }
bool boxSolid(double x0, double y0, double x1, double y1) { return P::boxSolid(*lv, x0, y0, x1, y1); }
MoveRes moveBody(Body& b, double dt, bool useArena, bool oneway) { return P::moveBody(*lv, b, dt, {useArena && hasArena ? &arena : nullptr, oneway ? &movers : nullptr, oneway}); }
bool onSolidGround(double x, double y, double hw) { return solidAt(x - hw, y + 2) || solidAt(x + hw, y + 2) || P::oneway(tileAtPx(x, y + 2)); }
// free line of sight between two points
bool sees(double x0, double y0, double x1, double y1) {
  const double d = U::hypot(x1 - x0, y1 - y0);
  for (double q = 16; q < d; q += 16) if (solidAt(x0 + ((x1 - x0) * q) / d, y0 + ((y1 - y0) * q) / d)) return false;
  return true;
}

/* ---------- camera ---------- */
bool locked() { return hasArena && arena.locked; }
static Pt camTarget() {
  const Player& p = player;
  if (lv->jet) return {clamp(jetX, 0, lv->w * T - vw), clamp((lv->h * T - vh) * clamp(p.y / (lv->h * T), 0, 1), 0, std::max(0.0, lv->h * T - vh))};
  double tx = p.x - vw / 2 + p.face * 90, ty = p.y - vh * 0.6 + p.look * 170;
  if (lv->swim) { tx = p.x - vw / 2 + clamp(p.vx, -260, 260) * 0.45; ty = p.y - 30 - vh / 2 + clamp(p.vy, -260, 260) * 0.35; }
  if (locked()) { tx = (arena.x0 + arena.x1) / 2 - vw / 2; ty = arena.floor - vh * 0.88; }
  return {clamp(tx, 0, lv->w * T - vw), clamp(ty, lv->roof ? 0 : -400, lv->h * T - vh)};
}
static void snapCamera() { cam = camTarget(); }
static void updateCamera(double dt) {
  // the view widens during boss fights so that the whole arena can be seen
  const double z = locked() ? ZOOM_ARENA : ZOOM;
  if (std::fabs(z - zoom) > 0.001) {
    const double cx = cam.x + vw / 2, cy = cam.y + vh / 2;
    zoom += (z - zoom) * std::min(1.0, dt * 2.2); if (std::fabs(z - zoom) < 0.004) zoom = z;
    vw = U::W / zoom; vh = U::H / zoom; cam.x = cx - vw / 2; cam.y = cy - vh / 2;
  }
  const Pt q = camTarget();
  if (lv->jet) { cam.x = q.x; cam.y += (q.y - cam.y) * std::min(1.0, dt * 4); return; }
  const double k = locked() ? 3 : 6, dy = q.y - cam.y;
  cam.x += (q.x - cam.x) * std::min(1.0, dt * k);
  cam.y += dy * std::min(1.0, dt * (std::fabs(dy) > 160 ? 7 : 4));
}

/* ---------- stage ---------- */
static void spawnPlayer(double x, double y) { player = Player(); player.x = x; player.y = y; run.energy = MAX_E; }
void startStage(int index) {
  run.stage = index;
  if (!run.cheated && index > reached()) Store::set("reached", index);
  lv = Levels::build(index);
  Theme::reset();
  t = 0; phase = "intro"; phaseT = 0;
  time = lv->time;
  enemies.clear(); pb.clear(); eb.clear(); lines.clear(); mines.clear(); ambient.clear(); crumble.clear(); jetX = 0;
  boss.reset(); hasArena = false; arena = Arena(); bossDone = false; showMap = false; msg.t = 0;
  spawns.clear(); for (auto& s : lv->spawns) spawns.push_back({s.type, s.x, s.y, 0});
  items.clear(); for (auto& s : lv->items) { Item it; it.type = s.type; it.x = s.x; it.y = s.y; it.p = rand(TAU); items.push_back(it); }
  movers = lv->movers; for (auto& m : movers) { m.t = rand(TAU); m.x = m.x0; m.yy = m.y0; m.dx = m.dy = 0; }
  crushers.clear(); for (auto& c : lv->crushers) crushers.push_back({c.x, c.top, c.floor, c.w, 0, c.phase, 0});
  checkpoints.clear(); for (auto& c : lv->checkpoints) checkpoints.push_back({c.x, c.y, false, 0});
  cp = lv->start;
  waveT = rand(8.0, 12.0);
  stats = Stats();
  zoom = ZOOM; vw = U::W / ZOOM; vh = U::H / ZOOM;
  Fx::clear();
  spawnPlayer(cp.x, cp.y);
  cam = {0, 0};
  snapCamera();
  A::playSong(lv->stage->music ? lv->stage->music : WORLDS[lv->stage->world].music);
  if (lv->hasArena) A::prepare(lv->arena.boss == "overmind" ? "final" : "boss");
  A::prepare("j_clear");
  A::say(lv->stage->voice, 0, true);
}

/* ---------- input to player intent ---------- */
static double gunY(const Player& p) { return p.y - (lv->swim ? 45 : p.crouch ? 33.5 : 51); }
static Intent readIntent() {
  if (bot) return bot();
  const auto& pad = I::pad; const auto& m = I::mouse;
  const double ax = pad.axes[0], ay = pad.axes[1];
  Intent it;
  it.left = I::held("left") || ax < -0.4; it.right = I::held("right") || ax > 0.4;
  it.up = I::held("up") || ay < -0.5; it.down = I::held("down") || ay > 0.5;
  it.jump = I::held("jump"); it.jumpHit = I::stepHit("jump");
  it.fire = I::held("fire"); it.beam = I::held("beam");
  it.line = I::stepHit("line"); it.gyro = I::stepHit("gyro");
  if (I::lastDevice == I::Device::mouse && m.inside) mouseMode = true;
  else if (I::lastDevice != I::Device::mouse) mouseMode = false;
  if (pad.raxes[0] || pad.raxes[1]) { it.aimed = true; it.aim = std::atan2(pad.raxes[1], pad.raxes[0]); }
  else if (mouseMode) { it.aimed = true; it.aim = std::atan2(m.y / zoom + cam.y - gunY(player), m.x / zoom + cam.x - player.x); }
  return it;
}

/* ---------- damage ---------- */
Box playerBox() {
  const Player& p = player;
  const bool ball = p.gyro > 0;
  if (lv->swim) return {p.x - K::SWIM_W / 2, p.y - K::SWIM_H, p.x + K::SWIM_W / 2, p.y};
  const double w = ball ? K::GYRO_W : K::PW, h = ball ? K::GYRO_H : p.crouch ? K::PH_CROUCH : K::PH;
  return {p.x - w / 2, p.y - h, p.x + w / 2, p.y};
}
static void killPlayer(bool pit) {
  Player& p = player;
  if (p.dead > 0) return;
  if (cheat) { p.x = cp.x; p.y = cp.y; p.vx = p.vy = 0; p.inv = 1.5; snapCamera(); return; }
  run.energy = 0;
  p.dead = 2.4; p.beam.on = false; p.gyro = 0;
  A::sfx("playerDie"); A::loop("jet", false);
  if (!pit) { Fx::Ex e; e.rgb = 0x78dcff; Fx::explode(p.x, p.y - 35, 50, e); Fx::chain(p.x, p.y - 35, 60, 60, 5, 0.6, 26); }
  run.lives--;
  run.power = std::max(1, run.power - 1);
  if (run.lives < 0) { run.lives = 0; gameOverT = 3; p.dead = 99; A::say("v_over", 0, true); }
}
static void hurt(double dmg, double fromX, bool hazard = false, bool liquid = false) {
  Player& p = player;
  if (p.dead > 0 || phase == "clear") return;
  if (!liquid && (p.inv > 0 || p.shield > 0 || p.gyro > 0)) return;
  if (cheat) { if (!liquid) { p.inv = 0.6; Fx::hitSpark(p.x, p.y - 35, 0xffdc78, 6); } return; }
  run.energy -= dmg;
  p.inv = 1.2; p.hurtT = 0.3;
  A::sfx("playerHit");
  Fx::hitSpark(p.x, p.y - 35, 0xff7850, 10);
  Fx::addShake(6);
  if (!lv->jet && !(lv->swim && hazard)) {
    if (fromX != 0) { p.vx = sign(p.x - fromX) * 260; p.vy = std::min(p.vy, -380.0); }
    else if (hazard && !liquid) p.vy = -560;
  }
  if (run.energy <= 0) killPlayer(false);
}
void hurtPlayer(double dmg) { hurt(dmg, 0); }
void hurtPlayer(double dmg, double fromX) { hurt(dmg, fromX); }
static bool openSpan(double x, double y, double& out);
static void respawn() {
  const double face = player.face, py = player.y;
  if (locked() && lv->jet) spawnPlayer(jetX + 160, arena.floor - 340);
  else if (locked()) spawnPlayer(arena.x0 + 2 * T, arena.floor);
  else if (lv->jet) { const double x = jetX + 200; double y = py; openSpan(x, py, y); spawnPlayer(x, y); }
  else spawnPlayer(cp.x, cp.y);
  player.face = lv->jet ? 1 : face;
  run.lines = std::max(run.lines, 2);
  run.gyros = std::max(run.gyros, 2);
  if (time < 120) time = 120;
  eb.clear();
  if (!lv->jet) snapCamera();
}

/* ---------- weapons ---------- */
static bool idle() { return phase == "clear" || phase == "intro"; }
static void muzzlePos(const Player& p, double& x, double& y) { x = p.x + std::cos(p.aim) * 38; y = gunY(p) + std::sin(p.aim) * 38; }
static bool hitTileAt(double x, double y, double dmg = 1);
static bool hitSwitch(double x, double y, double r = 8);
static void fireWeapon(Player& p) {
  const int lvl = run.power;
  const double a = p.aim;
  double mx, my;
  muzzlePos(p, mx, my);
  double cd = 0.15;
  uint32_t rgb = 0xffdc8c;
  auto shot = [&](PK k, double vx, double vy, double life, double dmg, int lv_, double r) -> PBullet& { PBullet b; b.kind = k; b.x = mx; b.y = my; b.vx = vx; b.vy = vy; b.life = b.max = life; b.dmg = dmg; b.lvl = lv_; b.r = r; pb.push_back(b); return pb.back(); };
  if (run.weapon == "spread") {
    const int n = 1 + 2 * lvl; const double step = 0.11 - lvl * 0.008;
    for (int i = 0; i < n; i++) { const double aa = a + (i - (n - 1) / 2.0) * step; shot(PK::spread, std::cos(aa) * 950, std::sin(aa) * 950, 0.85, 1, lvl, 6); }
    cd = 0.14; rgb = 0xff8c5a; A::sfx("spread");
  } else if (run.weapon == "laser") {
    { PBullet& b = shot(PK::laser, std::cos(a) * 1500, std::sin(a) * 1500, 0.6, 2.5 + lvl, lvl, 7 + lvl * 2); b.pierce = lvl; b.hasHits = true; }
    if (lvl >= 4) for (int s : {-1, 1}) { PBullet& b = shot(PK::laser, std::cos(a + s * 0.07) * 1500, std::sin(a + s * 0.07) * 1500, 0.5, 2.5, 2, 8); b.pierce = 1; b.hasHits = true; }
    cd = 0.16; rgb = 0x78c8ff; A::sfx("laser");
  } else if (run.weapon == "bounce") {
    const int n = lvl + 1;
    for (int i = 0; i < n; i++) { const double aa = a + (i - (n - 1) / 2.0) * 0.16; shot(PK::bounce, std::cos(aa) * 820, std::sin(aa) * 820, 1.3, 2, lvl, 7).bounces = 4; }
    cd = 0.19; rgb = 0x78ff8c; A::sfx("bounce");
  } else if (run.weapon == "flame") {
    for (int i = 0; i < 2; i++) { const double aa = a + rand(-0.13, 0.13), sp = rand(480.0, 600.0) + lvl * 30; PBullet& b = shot(PK::flame, std::cos(aa) * sp + p.vx * 0.5, std::sin(aa) * sp, 0.3 + lvl * 0.06, 0.55 + lvl * 0.12, lvl, 12 + lvl * 2); b.pierce = 99; b.hasHits = true; }
    cd = 0.045; rgb = 0xffaa3c; A::sfx("flame");
  } else if (run.weapon == "homing") {
    static const int N[4] = {1, 2, 2, 3};
    const int n = N[lvl - 1];
    for (int i = 0; i < n; i++) { const double aa = a + (i - (n - 1) / 2.0) * 0.5; shot(PK::homing, std::cos(aa) * 420, std::sin(aa) * 420, 2.2, 3 + lvl * 0.4, lvl, 8); }
    cd = 0.36 - lvl * 0.03; rgb = 0xdca0ff; A::sfx("homing");
  }
  p.fireCd = cd; p.muzzle = 1; p.muzzleRGB = rgb;
  if (run.weapon == "spread" || run.weapon == "bounce") if (U::random() < 0.5) Fx::shellOut(p.x, p.y - 48, p.face);
}
bool segCircle(double x0, double y0, double x1, double y1, double cx, double cy, double r) {
  const double dx = x1 - x0, dy = y1 - y0; double l2 = dx * dx + dy * dy; if (!l2) l2 = 1;
  const double q = clamp(((cx - x0) * dx + (cy - y0) * dy) / l2, 0, 1);
  return dist2(x0 + dx * q, y0 + dy * q, cx, cy) < r * r;
}
static void updateBeam(Player& p, const Intent& it, double dt) {
  Player::Beam& bm = p.beam;
  if (!bm.on) { bm = Player::Beam(); bm.on = true; bm.a = p.face > 0 ? 0 : U::PI; }
  bm.t += dt;
  if (it.aimed) {
    const double d = U::angDiff(it.aim, bm.a);
    bm.a += clamp(d, -8 * dt, 8 * dt);
    p.face = std::cos(bm.a) >= 0 ? 1 : -1;
  } else {
    // up and down turn the beam; left and right turn the suit around
    if (it.left && p.face > 0) { p.face = -1; bm.a = U::PI - bm.a; }
    if (it.right && p.face < 0) { p.face = 1; bm.a = U::PI - bm.a; }
    bm.a += 3.2 * dt * (it.up ? -1 : it.down ? 1 : 0) * p.face;
    // keep the beam in the front half
    double local = p.face > 0 ? bm.a : U::PI - bm.a;
    local = clamp(std::atan2(std::sin(local), std::cos(local)), -U::PI / 2, U::PI / 2);
    bm.a = p.face > 0 ? local : U::PI - local;
  }
  p.aim = bm.a;
  double mx, my;
  muzzlePos(p, mx, my);
  // ray cast to the first wall
  const int len = 560;
  const double dx = std::cos(bm.a), dy = std::sin(bm.a);
  double L = len;
  for (int d = 0; d < len; d += 8) {
    const double x = mx + dx * d, y = my + dy * d;
    if (solidAt(x, y)) { L = d; hitTileAt(x, y, 0.5 * dt * 60 * 0.16); break; }
    if (d % 24 == 0) { hitSwitch(x, y); if (tileAtPx(x, y) == TL::HIDDEN) { hitTileAt(x, y); L = d; break; } }
  }
  bm.x0 = mx; bm.y0 = my; bm.x1 = mx + dx * L; bm.y1 = my + dy * L; bm.L = L; bm.cast = true;
  bm.tick -= dt;
  const double dps = 50;
  if (bm.tick <= 0) {
    bm.tick = 0.07;
    A::sfx("beam");
    bm.seed = U::random();
    const double x0 = bm.x0, y0 = bm.y0, x1 = bm.x1, y1 = bm.y1;
    for (size_t i = 0; i < enemies.size(); i++) {
      EP e = enemies[i];
      if (e->dead) continue;
      if (segCircle(x0, y0, x1, y1, e->x, e->y - e->h / 2, e->r + 10)) damageEnemy(*e, dps * 0.07, x1, y1, "beam");
    }
    if (boss) boss->damageSeg(x0, y0, x1, y1, dps * 0.07 * 0.8);
    if (L < len) Fx::hitSpark(x1, y1, 0xa0dcff, 3);
  }
  p.muzzle = 0.6; p.muzzleRGB = 0xa0dcff;
}
static void powerLine(Player& p) {
  run.lines--;
  A::sfx("line"); A::say("v_line", 300);
  for (int d : {-1, 1}) lines.push_back({p.x, (double)d, 0, {}, false});
  Fx::flash = std::max(Fx::flash, 0.35); Fx::flashRGB = 0xa0ffff;
  Fx::addShake(10);
}
static void updateLines(double dt) {
  for (int i = (int)lines.size() - 1; i >= 0; i--) {
    Line& l = lines[(size_t)i];
    l.t += dt; l.x += l.d * 1100 * dt;
    if (l.t > 1.4) { lines.erase(lines.begin() + i); continue; }
    for (size_t q = 0; q < enemies.size(); q++) {
      EP e = enemies[q];
      if (!e->dead && std::find(l.hit.begin(), l.hit.end(), e->id) == l.hit.end() && std::fabs(e->x - l.x) < 40 && e->y > cam.y - 100 && e->y - e->h < cam.y + vh + 100) { l.hit.push_back(e->id); damageEnemy(*e, 45, l.x, e->y - e->h / 2, "line"); }
    }
    for (int k = (int)eb.size() - 1; k >= 0; k--) { const EBullet& b = eb[(size_t)k]; if (std::fabs(b.x - l.x) < 40) { Fx::hitSpark(b.x, b.y, 0xa0ffff, 3); eb.erase(eb.begin() + k); } }
    if (boss && !l.bossHit && std::fabs(boss->x - l.x) < 120) { l.bossHit = true; boss->lineHit(30); }
  }
}

// damage to tiles (cracked rock, bonus blocks, hidden blocks)
static bool hitTileAt(double x, double y, double dmg) {
  const int tx = fl(x / T), ty = fl(y / T), id = tile(tx, ty), key = ty * lv->w + tx;
  const double cx = tx * T + T / 2, cy = ty * T + T / 2;
  if (id == TL::HIDDEN) { Levels::setTile(*lv, tx, ty, TL::PRIZE); A::sfx("secret"); Fx::glow(cx, cy, 14, 60, 0xffdc78, 0.35, true); return true; }
  if (id == TL::PRIZE) {
    Prize& pr = lv->prizes[key];
    pr.hp -= dmg;
    A::sfx("block");
    Fx::hitSpark(x, y, 0xffdc78, 3);
    if (pr.hp <= 0) {
      Levels::setTile(*lv, tx, ty, TL::USED);
      A::sfx("blockOpen");
      { Fx::Ex e; e.rgb = 0xffdc78; Fx::explode(cx, cy, 16, e); }
      if (pr.item == "diamonds") for (int i = 0; i < 6; i++) { const double vx = rand(-160.0, 160.0), vy = rand(-520.0, -300.0); dropItem("diamond", cx, cy - 24, vx, vy); }
      else dropItem(pr.item, cx, cy - 24, rand(-40.0, 40.0), -420);
      addScore(100, cx, cy - 40);
    }
    return true;
  }
  if (id == TL::CRACK) {
    auto it = lv->blockHp.find(key);
    const double hp = (it == lv->blockHp.end() ? 4 : it->second) - dmg;
    lv->blockHp[key] = hp;
    Fx::hitSpark(x, y, 0xc8b496, 2);
    if (hp <= 0) {
      Levels::setTile(*lv, tx, ty, TL::EMPTY);
      A::sfx("crumble");
      Fx::Ex e; e.rgb = 0xc8aa82; e.debris = th().rock;
      Fx::explode(cx, cy, 14, e);
      addScore(20);
    }
    return true;
  }
  if (P::solid(id)) { if (U::random() < 0.3) A::sfx("clang"); }
  return false;
}
// red switches open the gate with the same number
static void openGate(Switch& s) {
  s.on = true;
  A::sfx("switch"); A::sfx("gate"); A::say("v_gate", 200);
  Fx::glow(s.x, s.y, 20, 110, 0x78ff96, 0.6, true);
  msg = {"GATE " + std::to_string(s.id) + " IS OPEN", 2.6};
  auto it = lv->gates.find(s.id);
  if (it != lv->gates.end()) for (auto& q : it->second) for (int j = 0; j < q[3]; j++) for (int i = 0; i < q[2]; i++) {
    Levels::setTile(*lv, q[0] + i, q[1] + j, TL::EMPTY);
    Fx::Ex e; e.rgb = 0xffc878; e.debris = 0x7a828e; e.delay = 0.05 * (j * q[2] + i);
    Fx::explode((q[0] + i) * T + 20, (q[1] + j) * T + 20, 18, e);
  }
  addScore(1000, s.x, s.y - 30);
}
static bool hitSwitch(double x, double y, double r) {
  for (auto& s : lv->switches) if (!s.on && dist2(x, y, s.x, s.y) < (24 + r) * (24 + r)) { openGate(s); return true; }
  return false;
}
// crumbling ledges: they break shortly after somebody stood on them and grow back later
static void stepOnCrumble(const Player& p) {
  const int ty = fl((p.y + 2) / T);
  for (int tx = fl((p.x - 12) / T); tx <= fl((p.x + 12) / T); tx++) if (tile(tx, ty) == TL::CRUMBLE) {
    const int k = ty * lv->w + tx;
    if (std::none_of(crumble.begin(), crumble.end(), [&](const Crumble& c) { return c.k == k; })) { crumble.push_back({k, tx, ty, 0.5, false}); A::sfx("crack"); }
  }
}
static void updateCrumble(double dt) {
  for (size_t i = 0; i < crumble.size();) {
    Crumble& c = crumble[i];
    c.t -= dt;
    if (!c.gone) {
      if (U::random() < dt * 20) Fx::dustAt((c.tx + U::random()) * T, c.ty * T + 12, 1);
      if (c.t <= 0) {
        c.gone = true; c.t = 3.2; Levels::setTile(*lv, c.tx, c.ty, TL::EMPTY); A::sfx("crumble");
        for (int q = 0; q < 5; q++) { Fx::P p; p.k = Fx::debris; p.x = (c.tx + U::random()) * T; p.y = c.ty * T + 6; p.vx = rand(-60.0, 60.0); p.vy = rand(-60.0, 40.0); p.life = 1; p.g = 900; p.vr = 9; p.s = 4; p.st = 9; p.col = th().rock; Fx::add(p); }
      }
    } else if (c.t <= 0) { Levels::setTile(*lv, c.tx, c.ty, TL::CRUMBLE); crumble.erase(crumble.begin() + (long)i); continue; }
    i++;
  }
}

/* ---------- player update ---------- */
static void aimPlayer(Player& p, const Intent& it, bool beaming) {
  if (it.aimed) { p.aim = it.aim; return; }
  double ax = it.left ? -1 : it.right ? 1 : 0, ay = 0;
  if (it.up) ay = -1;
  if (it.down && !p.onGround) ay = 1;
  if (beaming) ax = 0;
  if (ay != 0 && ax == 0 && !beaming) p.aim = ay < 0 ? -U::PI / 2 : U::PI / 2;
  else if (ay != 0) p.aim = std::atan2(ay, p.face);
  else if (!beaming) p.aim = p.face > 0 ? 0 : U::PI;
}
static void shootPlayer(Player& p, const Intent& it, bool beaming, double dt) {
  if (beaming) updateBeam(p, it, dt);
  else {
    p.beam.on = false;
    if (it.fire && p.fireCd <= 0 && !idle()) fireWeapon(p);
  }
  if (it.line && run.lines > 0 && phase != "clear") powerLine(p);
  if (cheat && !bot && I::stepHit("cycle")) {
    auto& W = weapons();
    size_t k = 0; while (k < W.size() && W[k].first != run.weapon) k++;
    run.weapon = W[(k + 1) % W.size()].first;
    A::sfx("pickup");
    std::string n = weaponName(run.weapon); for (char& c : n) c = (char)std::toupper((unsigned char)c);
    Fx::text(p.x, p.y - 80, n, 0xffdc78, 15);
  }
}
static void hitFields(const Box& hb) {
  for (auto& f : lv->fields) if (hb.x1 > f.x - 9 && hb.x0 < f.x + 9 && hb.y1 > f.y0 && hb.y0 < f.y1 && Theme::fieldOn(f, t) == 2) { if (player.inv <= 0) A::sfx("zap"); hurt(18, f.x); }
}
// flight stage: the middle of the free height at this place that is nearest to y
static bool openSpan(double x, double y, double& out) {
  const int tx = fl(x / T);
  int a = -1; double bd = 0; bool any = false;
  for (int ty = 0; ty <= lv->h; ty++) {
    const bool s = ty == lv->h || P::solid(tile(tx, ty));
    if (!s && a < 0) a = ty;
    if (s && a >= 0) { if (ty - a >= 3) { const double c = ((a + ty) / 2.0) * T + 35, d = std::fabs(c - y); if (!any || d < bd) { any = true; bd = d; out = c; } } a = -1; }
  }
  return any;
}
static void updateJet(Player& p, const Intent& it, double dt) {
  const double end = lv->w * T - vw;
  const bool fly = !idle();
  if (phase != "clear") jetX = std::min(end, jetX + (fly ? JET_SCROLL : 60) * dt);
  const bool at = jetX >= end;
  double dx = (it.right ? 1 : 0) - (it.left ? 1 : 0), dy = (it.down ? 1 : 0) - ((it.up || it.jump) ? 1 : 0);
  if (dx && dy) { dx *= 0.75; dy *= 0.75; }
  const double base = at || !fly ? (at ? 0 : 60) : JET_SCROLL;
  p.vx += (dx * 330 - (p.vx - base)) * std::min(1.0, dt * 9); p.vy += (dy * 330 - p.vy) * std::min(1.0, dt * 9);
  if (phase == "clear") p.vx = p.vy = 0;
  p.onGround = false; p.crouch = false; p.gyro = 0;
  Body b; b.x = p.x; b.y = p.y; b.w = K::PW; b.h = K::PH; b.vx = p.vx; b.vy = p.vy;
  P::moveBody(*lv, b, dt, {nullptr, nullptr, false});
  p.x = b.x; p.y = b.y; p.vy = b.vy;
  const double lo = jetX + 40, hi = jetX + vw - 60;
  if (p.x > hi) p.x = hi;
  if (p.x < lo) {
    // pushed on by the edge of the screen; walls hurt
    p.x = lo;
    if (boxSolid(p.x - K::PW / 2, p.y - K::PH, p.x + K::PW / 2, p.y - 1)) { hurt(25, 0, true); double y; if (openSpan(p.x + 30, p.y, y)) { p.x += 30; p.y = y; } p.vy = 0; }
  }
  p.y = clamp(p.y, K::PH + 4, lv->h * T - 4);
  p.face = 1; if (it.aimed) p.face = std::cos(it.aim) >= 0 ? 1 : -1;
  Intent q = it; q.left = q.right = false; aimPlayer(p, q, false);
  if (!it.aimed) p.aim = it.up && !it.down ? -U::PI / 4 : it.down && !it.up ? U::PI / 4 : 0;
  A::loop("jet", fly || at);
  if (U::random() < dt * 50) Fx::smokeAt(p.x - 24, p.y - 24, -120, 90, 4, 14, 0.5, 1);
  shootPlayer(p, it, it.beam && fly, dt);
  hitFields(playerBox());
}
// under water: the suit swims freely in all directions, jump gives a boost
static void updateSwim(Player& p, const Intent& it, double dt) {
  const bool fly = !idle(), beaming = it.beam && fly;
  double dx = (it.right ? 1 : 0) - (it.left ? 1 : 0), dy = (it.down ? 1 : 0) - (it.up ? 1 : 0);
  if (beaming || !fly) dx = dy = 0;
  if (dx && dy) { dx *= 0.75; dy *= 0.75; }
  p.dash = std::max(0.0, p.dash - dt); p.crouch = false; p.gyro = 0; p.onGround = false;
  if (it.jumpHit && fly && p.dash <= 0) { p.dash = 0.75; const double a = dx || dy ? std::atan2(dy, dx) : p.face > 0 ? 0 : U::PI; p.vx = std::cos(a) * 560; p.vy = std::sin(a) * 560; A::sfx("bubble"); Fx::bubble(p.x, p.y - 20, 12); }
  double cx = 0, cy = 0;
  for (auto& c : lv->currents) if (p.x > c.x0 && p.x < c.x1 && p.y - 28 > c.y0 && p.y - 28 < c.y1) { cx += c.vx; cy += c.vy; }
  const double k = std::min(1.0, dt * (p.dash > 0.45 ? 1.2 : 4.5));
  p.vx += (dx * 275 + cx - p.vx) * k; p.vy += (dy * 275 + cy + (dy ? 0 : 16) - p.vy) * k;
  Body b; b.x = p.x; b.y = p.y; b.w = K::SWIM_W; b.h = K::SWIM_H; b.vx = p.vx; b.vy = p.vy;
  const MoveRes r = P::moveBody(*lv, b, dt, {nullptr, nullptr, false});
  p.x = b.x; p.y = b.y; p.vx = r.wall ? 0 : b.vx; p.vy = b.vy;
  if (dx && !it.aimed) p.face = dx > 0 ? 1 : -1;
  if (it.aimed) p.face = std::cos(it.aim) >= 0 ? 1 : -1;
  p.runPh = std::fmod(p.runPh + dt * (0.45 + U::hypot(p.vx, p.vy) / 330), 1);
  aimPlayer(p, it, beaming);
  if (U::random() < dt * 1.6) Fx::bubble(p.x + p.face * 8, p.y - 58, 1);
  if (it.gyro) A::sfx("deny");
  shootPlayer(p, it, beaming, dt);
  const Box hb = playerBox();
  if (!(p.inv > 0) && P::touch(*lv, hb.x0, hb.y0, hb.x1, hb.y1, TL::SPIKE, TL::SPIKE)) hurt(16, 0, true);
  hitFields(hb);
}
static void updatePlayer(double dt) {
  Player& p = player;
  if (p.dead > 0) { p.dead -= dt; if (p.dead <= 0) respawn(); return; }
  const Intent it = phase == "play" || phase == "warning" || phase == "boss" ? readIntent() : Intent();
  p.inv = std::max(0.0, p.inv - dt);
  p.shield = std::max(0.0, p.shield - dt);
  p.fireCd -= dt; p.muzzle = std::max(0.0, p.muzzle - dt * 8);
  p.mineCd -= dt; p.hurtT = std::max(0.0, p.hurtT - dt);
  if (lv->jet) { updateJet(p, it, dt); return; }
  if (lv->swim) { updateSwim(p, it, dt); return; }

  // gyroscope
  if (p.gyro > 0) {
    p.gyro -= dt;
    const bool headroom = !boxSolid(p.x - K::PW / 2, p.y - K::PH, p.x + K::PW / 2, p.y - 1);
    if ((p.gyro <= 0 || (it.gyro && p.gyro < 7.6)) && headroom) { p.gyro = 0; A::sfx("gyroOff"); }
    else if (p.gyro <= 0) p.gyro = 0.05;  // stay a wheel until there is room to stand up
  } else if (it.gyro && run.gyros > 0 && phase != "clear") {
    run.gyros--; p.gyro = 8; A::sfx("gyro"); A::say("v_gyro", 300);
  }
  const bool ball = p.gyro > 0, beaming = !ball && it.beam && !idle();
  p.crouch = (!ball && it.down && p.onGround && !beaming && !p.fan) || (p.crouch && p.onGround && boxSolid(p.x - K::PW / 2, p.y - K::PH, p.x + K::PW / 2, p.y - K::PH_CROUCH));
  // looking up or down for a moment moves the view
  const double want = p.onGround && !it.left && !it.right && !it.fire && !beaming ? (it.down ? 1 : it.up ? -1 : 0) : 0;
  p.lookT = want ? p.lookT + dt : 0;
  p.look += ((p.lookT > 0.45 ? want : 0) - p.look) * std::min(1.0, dt * 5);
  double dir = (it.right ? 1 : 0) - (it.left ? 1 : 0);
  if (beaming || p.crouch || idle()) dir = 0;
  if (dir && !it.aimed) p.face = dir;
  if (it.aimed && !ball) p.face = std::cos(it.aim) >= 0 ? 1 : -1;
  P::Want w; w.left = it.left; w.right = it.right; w.down = it.down; w.jump = it.jump; w.jumpHit = it.jumpHit; w.lock = beaming || idle();
  const P::Step r = P::stepPlayer(*lv, p, w, dt, ball, hasArena ? &arena : nullptr, &movers, idle());
  if (phase == "clear") p.vx *= 0.9;
  if (r.jumped) { A::sfx("jump"); Fx::dustAt(p.x, p.y, 4); }
  if (r.landV > 500) { A::sfx("land"); Fx::dustAt(p.x, p.y, 7); if (r.landV > 1000) Fx::addShake(4); }
  if (ball) {
    p.roll += (p.vx / 20) * dt;
    if (std::fabs(p.vx) > 50 && p.onGround && U::random() < dt * 20) { Fx::P q; q.k = Fx::spark; q.x = p.x; q.y = p.y - 2; q.vx = -p.vx * 0.3 + rand(-40.0, 40.0); q.vy = rand(-140.0, -40.0); q.life = 0.2; q.drag = 3; q.g = 600; q.rgb = 0xc8e6ff; q.w = 1.5; Fx::add(q); }
  }
  // animation
  if (p.onGround && std::fabs(p.vx) > 20) p.runPh = std::fmod(p.runPh + std::fabs(p.vx) * dt / 135, 1); else if (p.onGround) p.runPh = 0;
  aimPlayer(p, it, beaming);
  if (p.onGround && !ball) stepOnCrumble(p);

  // weapons
  if (ball) {
    p.beam.on = false;
    if (it.fire && p.mineCd <= 0 && mines.size() < 4) { p.mineCd = 0.45; mines.push_back({p.x, p.y - 8, 0, 0, 0}); A::sfx("mine"); }
  } else shootPlayer(p, it, beaming, dt);

  // hazards: spikes, liquid, force fields
  const Box hb = playerBox();
  if (!(p.inv > 0) && !ball && P::touch(*lv, hb.x0, hb.y0, hb.x1, hb.y1, TL::SPIKE, TL::SPIKE)) hurt(20, 0, true);
  if (P::touch(*lv, hb.x0, hb.y0, hb.x1, hb.y1, TL::LIQTOP, TL::LIQ) && p.liquidT <= 0) {
    A::sfx("splash");
    Fx::splash(p.x, p.y - 10, th().liquid.rgb);
    p.liquidT = 0.4;
    if (!ball && !(p.shield > 0)) hurt(25, 0, true, true);
    if (player.dead <= 0) p.vy = -1080;
  }
  p.liquidT -= dt;
  hitFields(hb);
  if (p.y > lv->h * T + 60) killPlayer(true);
}

/* ---------- the player's shots and mines ---------- */
static Body bodyOf(double x, double y, double w, double h, double vx, double vy) { Body b; b.x = x; b.y = y; b.w = w; b.h = h; b.vx = vx; b.vy = vy; return b; }
static void boomAt(double x, double y, double size, int64_t rgb) { Fx::Ex e; e.rgb = rgb; Fx::explode(x, y, size, e); }
static void updatePBullets(double dt) {
  for (int i = (int)pb.size() - 1; i >= 0; i--) {
    PBullet& b = pb[(size_t)i];
    auto drop = [&] { pb.erase(pb.begin() + i); };
    b.t += dt; b.life -= dt;
    if (b.kind == PK::homing) {
      Enemy* best = nullptr; double bd = 700 * 700;
      for (auto& e : enemies) { if (e->dead || e->noHome) continue; const double d = dist2(b.x, b.y, e->x, e->y - e->h / 2); if (d < bd) { bd = d; best = e.get(); } }
      double tx = 0, ty = 0; bool has = false;
      for (auto& w : lv->switches) if (!w.on && dist2(b.x, b.y, w.x, w.y) < 340 * 340 && sees(b.x, b.y, w.x, w.y)) { tx = w.x; ty = w.y; has = true; }
      // a closed switch comes first, then the nearest enemy, then the boss
      if (!has && best) { tx = best->x; ty = best->y - best->h / 2; has = true; }
      else if (!has && boss) has = boss->target(tx, ty);
      const double sp = std::min(760.0, U::hypot(b.vx, b.vy) + 900 * dt);
      double a = std::atan2(b.vy, b.vx);
      if (has && b.t > 0.08) a += clamp(U::angDiff(std::atan2(ty - b.y, tx - b.x), a), -6.5 * dt, 6.5 * dt);
      b.vx = std::cos(a) * sp; b.vy = std::sin(a) * sp;
      if (U::random() < dt * 40) Fx::smokeAt(b.x, b.y, 0, 0, 3, 9, 0.4, 1);
    }
    if (b.kind == PK::bounce) b.vy += 300 * dt;
    if (b.kind == PK::flame) { b.vy -= 200 * dt; const double d = std::max(0.0, 1 - 2.5 * dt); b.vx *= d; b.vy *= d; }
    const double nx = b.x + b.vx * dt, ny = b.y + b.vy * dt;
    if (hitSwitch(nx, ny, b.r) && b.pierce < 9) { drop(); continue; }
    if (tileAtPx(nx, ny) == TL::HIDDEN) { hitTileAt(nx, ny); drop(); continue; }
    if (solidAt(nx, ny)) {
      if (b.kind == PK::bounce && b.bounces > 0) {
        b.bounces--;
        if (solidAt(nx, b.y)) b.vx = -b.vx; else b.vy = -b.vy * 0.95;
        if (solidAt(b.x + b.vx * dt, b.y + b.vy * dt)) { b.vx = -b.vx; b.vy = -b.vy; }
        hitTileAt(nx, ny, 1);
        A::sfx("hit");
      } else {
        hitTileAt(nx, ny, b.kind == PK::flame ? 0.15 : b.kind == PK::laser ? 2 : b.kind == PK::homing ? 3 : 1);
        if (b.kind == PK::homing) { boomAt(b.x, b.y, 12, 0xdca0ff); A::sfx("boom"); }
        else Fx::hitSpark(b.x, b.y, b.kind == PK::laser ? 0x8cd2ff : 0xffdc96, 3);
        drop(); continue;
      }
    } else { b.x = nx; b.y = ny; }
    if (b.life <= 0 || b.x < cam.x - 200 || b.x > cam.x + vw + 200 || b.y < cam.y - 300 || b.y > cam.y + vh + 200) { drop(); continue; }
    // against enemies
    bool gone = false;
    for (size_t q = 0; q < enemies.size(); q++) {
      EP e = enemies[q];
      if (e->dead || (b.hasHits && std::find(b.hits.begin(), b.hits.end(), e->id) != b.hits.end())) continue;
      const double ey = e->y - e->h / 2, rr = e->r + b.r;
      if (dist2(b.x, b.y, e->x, ey) < rr * rr) {
        damageEnemy(*e, b.dmg, b.x, b.y, b.kind == PK::flame ? "flame" : "shot");
        if (b.hasHits) b.hits.push_back(e->id);
        if (b.pierce > 0) { b.pierce--; continue; }
        if (b.kind == PK::homing) { boomAt(b.x, b.y, 14, 0xdca0ff); A::sfx("boom"); }
        gone = true; break;
      }
    }
    if (!gone && boss) {
      const int hr = boss->hitTest(b.x, b.y, b.r);
      if (hr) {
        if (hr == 2) boss->damage(b.dmg * (b.kind == PK::flame ? 0.8 : 1), b.x, b.y);
        else { Fx::hitSpark(b.x, b.y, 0xc8c8dc, 2); A::sfx("clang"); }
        if (b.kind == PK::homing) { boomAt(b.x, b.y, 14, 0xdca0ff); A::sfx("boom"); }
        if (b.kind != PK::flame) gone = true;
        if (b.kind == PK::flame) b.life = std::min(b.life, 0.05);
      }
    }
    if (gone) drop();
  }
  // mines
  for (int i = (int)mines.size() - 1; i >= 0; i--) {
    Mine& m = mines[(size_t)i];
    m.t += dt;
    Body body = bodyOf(m.x, m.y + 7, 14, 14, m.vx, m.vy + GRAV * dt);
    moveBody(body, dt);
    m.x = body.x; m.y = body.y - 7; m.vx = body.vx * 0.9; m.vy = body.vy;
    bool boom = m.t > 1.3;
    for (auto& e : enemies) if (!e->dead && dist2(m.x, m.y, e->x, e->y - e->h / 2) < (e->r + 14) * (e->r + 14)) boom = true;
    if (boss && boss->hitTest(m.x, m.y, 20)) boom = true;
    if (boom) {
      const double x = m.x, y = m.y;
      mines.erase(mines.begin() + i); hitSwitch(x, y, 60);
      boomAt(x, y, 30, 0xff9650); A::sfx("boom");
      for (size_t q = 0; q < enemies.size(); q++) { EP e = enemies[q]; if (!e->dead && dist2(x, y, e->x, e->y - e->h / 2) < (e->r + 70) * (e->r + 70)) damageEnemy(*e, 12, x, y, "mine"); }
      if (boss && boss->hitTest(x, y, 70) == 2) boss->damage(10, x, y);
      for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) hitTileAt(x + dx * T, y + dy * T, 3);
    }
  }
}

/* ---------- enemies ---------- */
EP spawnEnemy(const std::string& type, double x, double y, const SpawnOpt& o) {
  const Def* def = Enemies::find(type);
  if (!def) return nullptr;
  const double diff = lv->stage->diff;
  auto e = std::make_shared<Enemy>();
  e->def = def; e->id = ++nextId; e->x = x; e->y = y;
  e->cd = rand(0.5, 2.0);
  e->vx = o.vx; e->vy = o.vy; e->dir = o.dir; e->idx = o.idx; e->spawn = o.spawn;
  def->init(*e);
  e->hp *= 1 + diff * 0.16;
  e->maxHp = e->hp;
  enemies.push_back(e);
  stats.spawned++;
  return e;
}
void damageEnemy(Enemy& e, double dmg, double x, double y, const char* kind) {
  if (e.dead || e.invuln) { if (e.invuln) { Fx::hitSpark(x, y, 0xc8c8dc, 2); A::sfx("clang"); } return; }
  if (e.armor && e.def->armorHit && e.def->armorHit(e, x, y)) { Fx::hitSpark(x, y, 0xdcdcff, 3); A::sfx("clang"); dmg *= 0.15; }
  e.hp -= dmg;
  e.flash = 0.08;
  if (std::strcmp(kind, "beam") && std::strcmp(kind, "flame")) A::sfx("hit");
  if (e.def->onHit) e.def->onHit(e, x, y);
  if (e.hp <= 0) killEnemy(e);
}
void killEnemy(Enemy& e) {
  if (e.dead) return;
  e.dead = true;
  stats.killed++;
  run.kills++;
  const double cy = e.y - e.h / 2;
  // small ones pop, only the heavy ones go up in a chain of explosions
  const bool big = e.r >= 36 || e.maxHp / (1 + lv->stage->diff * 0.16) >= 22;
  Fx::Ex x; x.rgb = e.boomRGB; x.debris = e.debris; x.sc = big ? 2 : e.r > 26 ? 1.5 : e.r > 18 ? 1.25 : 1;
  Fx::explode(e.x, cy, big ? 34 : e.r > 26 ? 18 : 15, x);
  if (lv->swim) Fx::bubble(e.x, cy, big ? 26 : 9);
  if (big) { Fx::Ex c; c.rgb = e.boomRGB; Fx::chain(e.x, cy, e.w, e.h, 4, 0.45, 18, c); }
  if (big) Fx::addShake(5);
  A::sfx(big ? "boomBig" : "kill");
  addScore(e.score, e.x, cy - 20);
  if (e.def->onDeath) e.def->onDeath(e);
  if (e.spawn) e.spawn->state = 2;
  // drops
  const double roll = U::random();
  if (e.drop) dropItem(e.drop, e.x, cy, 0, -380);
  else if (roll < 0.12) dropItem("diamond", e.x, cy, rand(-60.0, 60.0), -380);
  else if (roll < 0.17) dropItem("health", e.x, cy, 0, -380);
}
void eshoot(double x, double y, double vx, double vy, const Sh& o) {
  EBullet b; b.x = x; b.y = y; b.vx = vx; b.vy = vy; b.life = o.life; b.r = o.r; b.dmg = o.dmg >= 0 ? o.dmg : 9 + lv->stage->diff * 1.5; b.kind = o.kind; b.g = o.g; b.homing = o.homing; b.rgb = o.rgb;
  eb.push_back(b);
}
double aimAt(double x, double y, double speed, double spread, double& vx, double& vy) {
  const double a = std::atan2(player.y - 38 - y, player.x - x) + rand(-spread, spread);
  vx = std::cos(a) * speed; vy = std::sin(a) * speed;
  return a;
}
// many enemies do not come alone
static void companion(Spawn& s) {
  static const std::map<std::string, int> PACK = {{"walker", 1}, {"hopper", 1}, {"crawler", 1}, {"bug", 1}, {"soldier", 1}, {"spider", 1}, {"hound", 1}, {"trooper", 1}, {"tick", 1}, {"wasp", 2}, {"orb", 2}, {"jetpack", 2}, {"bat", 2}, {"puff", 2}, {"ray", 2}, {"piranha", 2}, {"jelly", 2}};
  auto it = PACK.find(s.type);
  if (it == PACK.end() || U::random() > 0.4 + lv->index * 0.02) return;
  const int k = it->second, first = U::random() < 0.5 ? 70 : -70;
  for (int d : {first, -first}) {
    const double x = s.x + d, y = s.y - (k == 2 ? 30 : 0);
    if (boxSolid(x - 24, y - 60, x + 24, y - 2) || (k == 1 && !onSolidGround(x, y, 12))) continue;
    if (spawnEnemy(s.type, x, y)) stats.spawned--;  // a bonus, does not count for the statistics
    return;
  }
}
static void updateEnemies(double dt) {
  const double W = vw, H = vh;
  // wake up what comes near the camera
  for (auto& s : spawns) {
    if (s.state) continue;
    if (s.x > cam.x - 120 && s.x < cam.x + W + 160 && s.y > cam.y - 200 && s.y < cam.y + H + 200) {
      if (s.x > cam.x - 40 && s.x < cam.x + W + 40 && s.y > cam.y && s.y < cam.y + H) continue;  // never pop in on screen
      SpawnOpt o; o.spawn = &s;
      if (spawnEnemy(s.type, s.x, s.y, o)) { s.state = 1; companion(s); }
    }
  }
  Player& p = player;
  const Box q = playerBox();
  for (int i = (int)enemies.size() - 1; i >= 0; i--) {
    EP e = enemies[(size_t)i];
    if (e->dead) { enemies.erase(enemies.begin() + i); continue; }
    e->t += dt; e->flash = std::max(0.0, e->flash - dt);
    e->def->update(*e, dt);
    if (e->dead) continue;
    // forget it when it is far away
    if (e->x < cam.x - 900 || e->x > cam.x + W + 900 || e->y > lv->h * T + 200 || e->y < cam.y - 1100 || e->y > cam.y + H + 1100) {
      if (e->spawn) e->spawn->state = 0;
      enemies.erase(enemies.begin() + i); continue;
    }
    // contact damage
    if (p.dead <= 0 && !e->harmless) {
      const double ey = e->y - e->h / 2, cy = clamp(ey, q.y0, q.y1), cx = clamp(e->x, q.x0, q.x1);
      if (dist2(cx, cy, e->x, ey) < (e->r * 0.85) * (e->r * 0.85)) {
        if (p.gyro > 0) { if (!(e->gyroCd > 0)) { e->gyroCd = 0.25; damageEnemy(*e, 6, e->x, ey, "gyro"); p.vx = -sign(e->x - p.x) * 200; } }
        else hurt(e->dmg, e->x);
      }
    }
    if (e->gyroCd > 0) e->gyroCd -= dt;
  }
  // flying waves from the edges of the screen
  if (phase == "play" && !hasArena && (lv->jet ? progress() < 0.92 : !lv->roof)) {
    waveT -= dt;
    if (waveT <= 0) {
      const double diff = lv->stage->diff;
      waveT = (lv->jet ? 5 : rand(9.0, 14.0)) - diff * 0.4;
      const double side = lv->jet || U::random() < 0.75 ? 1 : -1;
      const auto& pool = WORLDS[lv->stage->world].air;
      const std::string pick = pool[(size_t)std::floor(U::random() * pool.size())];
      // (the browser version turns everything but bombers into a swarm, so that the lancers of the Reactor Run never come)
      const std::string type = pick == "bomber" || pick == "lancer" ? pick : "swarm";
      const int n = type != "swarm" ? 1 : 3 + fl(diff / 2);
      const double y0 = lv->jet ? player.y : cam.y + rand(80.0, H * 0.45);
      for (int k = 0; k < n; k++) { SpawnOpt o; o.dir = -side; o.idx = k; spawnEnemy(type, side > 0 ? cam.x + W + 40 + k * 60 : cam.x - 40 - k * 60, y0 + k * 18, o); }
    }
  }
}
static void updateEBullets(double dt) {
  Player& p = player;
  const Box q = playerBox();
  for (int i = (int)eb.size() - 1; i >= 0; i--) {
    EBullet& b = eb[(size_t)i];
    auto drop = [&] { eb.erase(eb.begin() + i); };
    b.t += dt; b.life -= dt;
    if (b.g) b.vy += b.g * dt;
    if (b.homing && b.t < b.homing) {
      const double a0 = std::atan2(b.vy, b.vx), sp = U::hypot(b.vx, b.vy), a = a0 + clamp(U::angDiff(std::atan2(p.y - 38 - b.y, p.x - b.x), a0), -2.2 * dt, 2.2 * dt);
      b.vx = std::cos(a) * sp; b.vy = std::sin(a) * sp;
      if (U::random() < dt * 30) Fx::smokeAt(b.x, b.y, 0, 0, 3, 10, 0.5, 1);
    }
    b.x += b.vx * dt; b.y += b.vy * dt;
    if (b.life <= 0) { drop(); continue; }
    if (solidAt(b.x, b.y)) {
      if (b.kind == EK::bomb || b.kind == EK::missile || b.kind == EK::fire) { Fx::explode(b.x, b.y, 18); A::sfx("boom"); }
      else Fx::hitSpark(b.x, b.y, b.rgb >= 0 ? (uint32_t)b.rgb : 0xff78c8, 2);
      drop(); continue;
    }
    if (p.dead <= 0) {
      const double cx = clamp(b.x, q.x0, q.x1), cy = clamp(b.y, q.y0, q.y1);
      if (dist2(cx, cy, b.x, b.y) < b.r * b.r) {
        if (p.gyro > 0 || p.shield > 0) { Fx::hitSpark(b.x, b.y, 0xa0dcff, 4); drop(); continue; }
        if (p.inv <= 0 || cheat) {
          if (b.kind == EK::bomb || b.kind == EK::missile) Fx::explode(b.x, b.y, 22);
          hurt(b.dmg, b.x);
          drop(); continue;
        }
      }
    }
  }
}

/* ---------- items ---------- */
void dropItem(const std::string& type, double x, double y, double vx, double vy) {
  Item it; it.type = type; it.x = x; it.y = y; it.vx = vx; it.vy = vy; it.p = rand(TAU); it.fixed = false; it.life = type == "diamond" ? 12 : 18; it.delay = 0.3;
  items.push_back(it);
}
static void collect(const Item& it) {
  Player& p = player;
  auto say = [](const char* k) { A::say(k, 350); };
  const std::string& ty = it.type;
  if (ty == "diamond") { run.diamonds++; addScore(100); A::sfx("diamond"); Fx::glow(it.x, it.y, 6, 26, 0x8cf0ff, 0.3, true); if (run.diamonds % 100 == 0) extraLife(); }
  else if (ty == "bigdiamond") { run.diamonds += 10; addScore(1000, it.x, it.y); A::sfx("power"); say("v_bonus"); if ((run.diamonds - 10) / 100 < run.diamonds / 100) extraLife(); }
  else if (ty.rfind("w_", 0) == 0) {
    const std::string w = ty.substr(2);
    if (run.weapon == w) {
      if (run.power < 4) { run.power++; A::sfx("power"); say(run.power == 4 ? "v_maxpower" : "v_power"); }
      else { addScore(2000, it.x, it.y); A::sfx("power"); say("v_maxpower"); }
    } else { run.weapon = w; A::sfx("pickup"); say(("v_" + w).c_str()); }
    addScore(500, it.x, it.y - 10);
  }
  else if (ty == "power") { if (run.power < 4) { run.power++; say(run.power == 4 ? "v_maxpower" : "v_power"); } else { addScore(2000, it.x, it.y); say("v_maxpower"); } A::sfx("power"); }
  else if (ty == "health") { run.energy = std::min(MAX_E, run.energy + 50); A::sfx("energy"); say("v_energy"); }
  else if (ty == "life") extraLife();
  else if (ty == "shield") { p.shield = 12; A::sfx("shield"); say("v_shield"); }
  else if (ty == "line") { run.lines = std::min(9, run.lines + 1); A::sfx("pickup"); say("v_line"); }
  else if (ty == "gyro") { run.gyros = std::min(9, run.gyros + 1); A::sfx("pickup"); say("v_gyro"); }
  else if (ty == "time") { time += 60; A::sfx("pickup"); say("v_time"); }
  if (ty != "diamond") boomAt(it.x, it.y, 10, 0xffffc8);
}
static void updateItems(double dt) {
  Player& p = player;
  const Box q = playerBox();
  for (int i = (int)items.size() - 1; i >= 0; i--) {
    Item& it = items[(size_t)i];
    if (!it.fixed) {
      it.delay -= dt;
      it.life -= dt;
      if (it.life <= 0) { items.erase(items.begin() + i); continue; }
      Body b = bodyOf(it.x, it.y + 14, 22, 26, it.vx, lv->swim ? it.vy + (45 - it.vy) * std::min(1.0, dt * 3) : it.vy + 1500 * dt);
      const MoveRes r = moveBody(b, dt);
      it.x = b.x; it.y = b.y - 14; it.vy = b.vy; it.vx = b.vx * (r.ground ? 0.8 : 0.99);
      if (r.ground) it.vx *= 0.9;
      if (it.y > lv->h * T) { items.erase(items.begin() + i); continue; }
    }
    if (p.dead > 0 || it.delay > 0) continue;
    if (it.x > q.x0 - 18 && it.x < q.x1 + 18 && it.y > q.y0 - 18 && it.y < q.y1 + 14) { const Item c = it; collect(c); items.erase(items.begin() + i); }
  }
}

/* ---------- lifts, presses, checkpoints ---------- */
static void updateWorld(double dt) {
  for (auto& m : movers) P::stepMover(m, dt);
  Player& p = player;
  const Box q = playerBox();
  for (auto& c : crushers) {
    c.st -= dt;
    const double dist = c.floor - c.top;
    if (c.state == 0 && c.st <= 0) { c.state = 1; c.st = 0.6; }
    else if (c.state == 1 && c.st <= 0) c.state = 2;
    else if (c.state == 2) { c.h = std::min(dist, c.h + 1800 * dt); if (c.h >= dist) { c.state = 3; c.st = 0.35; if (std::fabs(c.x - p.x) < 700 && std::fabs(c.floor - p.y) < 420) { A::sfx("crusher"); Fx::addShake(5); Fx::dustAt(c.x + c.w / 2, c.floor, 10); } } }
    else if (c.state == 3 && c.st <= 0) c.state = 4;
    else if (c.state == 4) { c.h = std::max(0.0, c.h - 300 * dt); if (c.h <= 0) { c.state = 0; c.st = 1.4; } }
    // hurts when it comes down onto the player
    if (p.dead <= 0 && c.h > 10 && q.x1 > c.x + 4 && q.x0 < c.x + c.w - 4 && q.y0 < c.top + c.h && q.y1 > c.top) {
      if (c.state == 2 || c.state == 3) { hurt(35, 0, true); const double nx = p.x + (p.x < c.x + c.w / 2 ? -1 : 1) * 30; if (!boxSolid(nx - 14, p.y - 70, nx + 14, p.y - 1)) p.x = nx; }
    }
  }
  for (auto& c : checkpoints) {
    c.t += dt;
    if (!c.on && p.dead <= 0 && std::fabs(p.x - c.x) < 46 && std::fabs(p.y - c.y) < 90) {
      c.on = true; cp = {c.x, c.y};
      A::sfx("checkpoint"); A::say("v_check", 400);
      Fx::glow(c.x, c.y - 94, 30, 90, 0x78ffa0, 0.6, false, 0.6);
    }
  }
  updateCrumble(dt);
  if (msg.t > 0) msg.t -= dt;
  // the map remembers what has been in view
  const int mw = (lv->w + 3) / 4;
  const double s = 4 * T;
  for (int y = std::max(0, fl((cam.y + 60) / s)); y <= (cam.y + vh - 60) / s; y++) for (int x = std::max(0, fl((cam.x + 40) / s)); x <= (cam.x + vw - 40) / s; x++) if (x < mw && (size_t)(y * mw + x) < lv->seen.size()) lv->seen[(size_t)(y * mw + x)] = 1;
}

// cheat: straight to the boss of the stage, if there is one
bool toBoss() {
  Player& p = player;
  if (!lv->hasArena) { Fx::text(p.x, p.y - 90, "NO BOSS IN THIS STAGE", 0xff8c78, 15); return false; }
  if (hasArena || p.dead > 0 || !(phase == "play" || phase == "intro")) return false;
  const ArenaDef& a = lv->arena;
  phase = "play"; phaseT = 0; t = std::max(t, 4.0); msg.t = 0; eb.clear(); showMap = false;
  if (lv->jet) { jetX = lv->w * T - vw - 40; p.x = jetX + 200; p.y = a.floor - 300; } else { p.x = a.x0 + 5 * T; p.y = a.floor; }
  p.vx = p.vy = 0; p.gyro = 0; p.inv = std::max(p.inv, 1.5); cp = {p.x, p.y}; snapCamera();
  return true;
}

/* ---------- stage flow ---------- */
double progress() { return lv->jet ? clamp(jetX / (lv->w * T - vw), 0, 1) : 0; }
static void stageBonus() {
  clearBonus.time = std::floor(std::max(0.0, time)) * 20;
  clearBonus.boss = boss ? boss->score : 0;
  clearBonus.ratio = stats.spawned ? std::min(1.0, (double)stats.killed / stats.spawned) : 0;
  addScore(clearBonus.time);
  if (clearBonus.boss) addScore(clearBonus.boss);
  eb.clear();
}
static void updateFlow(double dt) {
  Player& p = player;
  phaseT += dt;
  if (phase == "intro" && phaseT > 1.6) { phase = "play"; phaseT = 0; }
  if (phase == "play" || phase == "boss") {
    if (p.dead <= 0 && !bossDone) {
      const double before = time;
      time -= dt;
      if (time < 30 && std::floor(before) != std::floor(time)) A::sfx("timeWarn");
      if (time <= 0) {
        if (cheat) time = 60;
        else { time = 0; A::say("v_timeout", 0, true); killPlayer(false); }
      }
    }
    // exit teleporter
    if (lv->hasExit && p.dead <= 0 && std::fabs(p.x - lv->exit.x) < 62 && p.y > lv->exit.y - 150 && p.y <= lv->exit.y + 4) {
      phase = "clear"; phaseT = 0; A::sfx("portal"); A::jingle("j_clear"); A::say("v_clear", 0, true); A::loop("jet", false);
      stageBonus();
    }
    // boss arena
    const ArenaDef& a = lv->arena;
    if (lv->hasArena && !hasArena && p.dead <= 0 && (lv->jet ? jetX >= lv->w * T - vw : p.x > a.x0 + 4 * T && p.x < a.x1 - 2 * T && p.y > a.floor - 14 * T && p.y < a.floor + 10)) {
      hasArena = true; arena = {a.x0, a.x1, a.floor, true, a.boss};
      phase = "warning"; phaseT = 0;
      A::stopMusic(); A::sfx("alarm");
      for (auto& e : enemies) { e->dead = true; if (e->spawn) e->spawn->state = 2; }
      boss = Bosses::create(a.boss, arena);
      A::say(("v_w_" + a.boss).c_str(), 0, true);
    }
  }
  // supplies fall into the arena during a long fight
  if (phase == "boss" && !bossDone) {
    supplyT -= dt;
    if (supplyT <= 0) {
      supplyT = 16; const int k = supplyN++; const bool low = run.energy < 55;
      static const char* S[4] = {"w_laser", "power", "w_spread", "line"};
      dropItem(low || k % 2 == 0 ? "health" : S[(k >> 1) % 4], rand(arena.x0 + 160, arena.x1 - 460), arena.floor - 420, 0, 0);
    }
  }
  if (phase == "warning" && phaseT > 3) { supplyT = 12; supplyN = 0; phase = "boss"; phaseT = 0; A::playSong(lv->arena.boss == "overmind" ? "final" : "boss"); }
  if (boss && boss->dead && !bossDone) { bossDone = true; phase = "bossdown"; phaseT = 0; A::stopMusic(); }
  if (phase == "bossdown" && phaseT > 4.5) { phase = "clear"; phaseT = 0; A::jingle("j_clear"); A::say("v_clear", 0, true); eb.clear(); stageBonus(); }
}

/* ---------- update ---------- */
void update(double dt) {
  t += dt;
  if (gameOverT > 0) { gameOverT -= dt; if (gameOverT <= 0 && onGameOver) onGameOver(); }
  updateFlow(dt);
  updateWorld(dt);
  updatePlayer(dt);
  updatePBullets(dt);
  updateLines(dt);
  updateEnemies(dt);
  if (boss) boss->update(dt);
  updateEBullets(dt);
  updateItems(dt);
  updateCamera(dt);
  Theme::ambient(ambient, *lv, cam.x, cam.y, vw, vh, dt);
  Fx::update(dt);
}
// what the browser version does once per drawn picture: here once per step, so that it does not depend on the frame rate
bool decor = true;
void drawnStep() { if (boss && decor) boss->smokeStep(); }

/* ---------- draw ---------- */
static void drawPlayer(Canvas& g) {
  const Player& p = player;
  if (p.dead > 0) return;
  if (p.inv > 0 && p.shield <= 0 && (int)std::floor(t * 18) % 2 && phase != "intro") return;
  double beamOut = 1;
  if (phase == "clear" && lv->hasExit) {
    // the suit is beamed away by the exit teleporter
    beamOut = std::max(0.0, 1 - phaseT / 1.2);
    Gfx::glowAt(g, 0xa0faff, p.x, p.y - 44, 80 * (1.4 - beamOut), 0.8);
    if (beamOut <= 0) return;
  }
  if (lv->swim) Gfx::glowAt(g, 0x96e6ff, p.x + p.face * 14, p.y - 34, 96, 0.3);
  g.save(); g.globalAlpha(beamOut);
  Spr::PlayerOpt o;
  o.state = p.gyro > 0 ? "gyro" : lv->swim ? "swim" : lv->jet || !p.onGround ? "jump" : p.crouch ? "crouch" : std::fabs(p.vx) > 30 ? "run" : "idle";
  o.face = p.face; o.t = t; o.aim = p.aim; o.run = p.runPh; o.back = p.vx * p.face < 0; o.vy = lv->jet ? 0 : p.vy; o.jet = lv->jet; o.muzzle = p.muzzle; o.muzzleRGB = p.muzzleRGB; o.roll = p.roll; o.flash = p.hurtT > 0.15;
  Spr::player(g, p.x, p.y, o);
  if (p.shield > 0) {
    const double a = p.shield < 2 ? ((int)std::floor(t * 10) % 2 ? 0.3 : 0.8) : 0.8;
    for (int i = 0; i < 14; i++) { const double q = i / 14.0 * TAU + t * 2.4, x = p.x + std::cos(q) * 42, y = p.y - 38 + std::sin(q) * 50; g.fillStyle(i % 2 ? rgba(255, 255, 255, (float)a) : rgba(120, 170, 255, (float)a)); g.fillRect(x - 2.4, y - 2.4, 4.8, 4.8); }
    Gfx::glowAt(g, 0x78aaff, p.x, p.y - 38, 64, 0.4 * a);
  }
  g.restore();
}
static void drawCheckpoint(Canvas& g, const Check& c) {
  static const Tint on{0x20ff60, 1, "on", true};
  Gfx::spr(g, "beacon", c.x, c.y + 1, Gfx::Op().Ti(c.on ? &on : nullptr));
  Gfx::glowAt(g, c.on ? 0x64ff96 : 0xff7846, c.x, c.y - 90, (c.on ? 38 : 22) + 4 * std::sin(t * 6), 0.8, c.on);
}
static void drawExit(Canvas& g, const Pt& ex) {
  const double x = ex.x, y = ex.y;
  for (int i = 0; i < 9; i++) { const double h = 8 + (i * 37) % 30, yy = y - 14 - std::fmod(t * (60 + i * 13) + i * 31, 104); g.fillStyle(i % 2 ? rgba(120, 240, 255, 0.55f) : rgba(220, 255, 255, 0.7f)); const double hh = std::min(h, y - 8 - yy); if (hh > 0) g.fillRect(x - 32 + i * 7.2, yy, 3.2, hh); }
  g.fillStyle(rgba(60, 200, 255, (float)(0.22 + 0.1 * std::sin(t * 6)))); g.fillRect(x - 38, y - 118, 76, 112);
  Gfx::spr(g, "portal", x, y + 1);
  Gfx::glowAt(g, 0x6eebff, x, y - 66, 110, 0.4 + 0.1 * std::sin(t * 4));
}
static void drawSwitch(Canvas& g, const Switch& s) {
  static const Tint on{0x20e060, 1, "on", false};
  Gfx::spr(g, "switch", s.x, s.y, Gfx::Op().Ti(s.on ? &on : nullptr));
  if (!s.on) Gfx::glowAt(g, 0xff3c28, s.x, s.y, 34 + 6 * std::sin(t * 7), 0.7, true);
}
static void drawMover(Canvas& g, const Mover& m) {
  Gfx::spr(g, "lift", m.x + m.w / 2, m.yy - 1, Gfx::Op().S(m.w / 120));
  for (double q : {0.24, 0.76}) Gfx::glowAt(g, 0xffaa46, m.x + m.w * q, m.yy + 34, 14 + 4 * std::sin(t * 20 + q * 9), 0.7, true);
}
static void drawCrusher(Canvas& g, const CrusherS& c) {
  const double x = c.x + c.w / 2, y = c.top + c.h, h = std::max(0.0, c.h - 60);
  g.fillStyle(col(0x0c0e12)); g.fillRect(x - 11.2, c.top - 2, 22.4, h); g.fillStyle(col(0x6a7280)); g.fillRect(x - 8, c.top - 2, 16, h); g.fillStyle(col(0xaab2be)); g.fillRect(x - 6.4, c.top - 2, 3.2, h);
  g.save(); g.clipRect(c.x - 20, c.top - 2, c.w + 40, c.floor - c.top + 6);
  Gfx::spr(g, "crusher", x, std::max(y, c.top + 26) + 2); g.restore();
  if (c.state == 1) Gfx::glowAt(g, 0xff3c28, x, c.top + 20, 36, (int)std::floor(t * 12) % 2 ? 0.9 : 0.3, true);
}
static void drawLine(Canvas& g, const Line& l) {
  static BLImage grad;  // a strip of light from nothing to full strength, without alpha of its own
  if (grad.is_empty()) {
    grad.create(64, 1, BL_FORMAT_PRGB32);
    BLContext c(grad); c.clear_all();
    BLGradient q(BLLinearGradientValues(20, 0, 60, 0)); q.add_stop(0, BLRgba32(80, 255, 255, 0)); q.add_stop(1, BLRgba32(160, 255, 255, 255));
    c.fill_all(q); c.end();
    Gfx::noAlpha(grad);
  }
  const double f = std::min(1.0, l.t * 3) * std::max(0.0, 1 - (l.t - 1) / 0.4), y0 = cam.y - 20, y1 = cam.y + vh + 20;
  g.save(); g.comp(Comp::Lighter); g.globalAlpha(clamp(0.8 * f, 0, 1));
  g.save(); g.translate(l.x, y0); g.scale(l.d, 1); g.smoothing(true); g.c.blit_image(BLRect(-60, 0, 60, y1 - y0), grad, BLRectI(0, 0, 60, 1)); g.restore();
  g.globalAlpha(clamp(f, 0, 1)); g.lightFill(0xffffff); g.fillRect(l.x - 3, y0, 6, y1 - y0);
  g.restore();
  for (int k = 0; k < 3; k++) { const double a = y0 + U::wild(0, vh), b = l.x - l.d * U::wild(20, 60), c = y0 + U::wild(0, vh); Gfx::bolt(g, l.x, a, b, c, 0x78ffff, 1.2, 10, U::wild()); }
}
void draw(Canvas& g) {
  const double z = zoom;
  // the camera stops at whole device pixels, so the sprite pixels never shimmer
  const double k = z * g.scale(), cx = U::round(cam.x * k) / k, cy = U::round(cam.y * k) / k;
  Gfx::snap = {k, cx, cy};
  const double L = cx - 40, R = cx + vw + 40, O = cy - 40, B = cy + vh + 40;
  auto vis = [&](double x, double y, double m = 0) { return x > L - m && x < R + m && y > O - m && y < B + m; };
  { PROF("backdrop"); Theme::drawBackground(g, *lv, cx, cy, vw, vh); }
  g.save();
  g.scale(z, z); g.translate(-cx, -cy);
  { PROF("tiles");
    Theme::drawFalls(g, *lv, cx, cy, vw, vh, t);
    if (lv->swim) Theme::drawCurrents(g, *lv, cx, cy, vw, vh, t);
    Theme::drawTiles(g, *lv, cx, cy, vw, vh);
  }
  { PROF("things");
    Theme::drawAmbient(g, ambient, *lv);
    Theme::drawFans(g, *lv, cx, cy, vw, vh, t);
    if (boss) boss->drawBack(g);
    for (auto& c : checkpoints) if (vis(c.x, c.y, 80)) drawCheckpoint(g, c);
    if (lv->hasExit && vis(lv->exit.x, lv->exit.y, 160)) drawExit(g, lv->exit);
    for (auto& s : lv->switches) if (vis(s.x, s.y)) drawSwitch(g, s);
    for (auto& c : crushers) if (vis(c.x, c.top, 400)) drawCrusher(g, c);
    Theme::drawLive(g, *lv, cx, cy, vw, vh, t, false, player);
    for (auto& m : movers) if (vis(m.x + m.w / 2, m.yy, 140)) drawMover(g, m);
    for (auto& it : items) if (vis(it.x, it.y)) Spr::item(g, it, t);
    for (auto& e : enemies) if (vis(e->x, e->y, 120)) e->def->draw(g, *e);
    if (boss) boss->draw(g);
    Theme::drawFields(g, *lv, cx, cy, vw, vh, t);
    drawPlayer(g);
    for (auto& m : mines) Spr::mine(g, m);
    for (auto& b : pb) if (vis(b.x, b.y, 40)) Spr::pbullet(g, b);
    for (auto& b : eb) if (vis(b.x, b.y, 40)) Spr::ebullet(g, b);
    Theme::drawLive(g, *lv, cx, cy, vw, vh, t, true, player);
  }
  { PROF("effects");
    Fx::draw(g);
    const Player::Beam& b = player.beam;
    if (b.on && b.cast) {
      const double s = b.seed ? b.seed : 0.5;
      Gfx::bolt(g, b.x0, b.y0, b.x1, b.y1, 0x5abeff, 5, 18, s);
      Gfx::bolt(g, b.x0, b.y0, b.x1, b.y1, 0xc8a0ff, 2, 30, s * 0.7 + 0.1);
      Gfx::bolt(g, b.x0, b.y0, b.x1, b.y1, 0xa0f0ff, 1.4, 40, s * 0.37 + 0.2);
      Gfx::glowAt(g, 0x8cd2ff, b.x1, b.y1, 46, 0.9, true); Gfx::glowAt(g, 0x8cd2ff, b.x0, b.y0, 30, 0.9, true);
    }
    for (auto& l : lines) drawLine(g, l);
  }
  g.restore();
  if (lv->swim) { PROF("water"); Theme::drawWater(g, t); }
}
} }  // namespace IR::G
