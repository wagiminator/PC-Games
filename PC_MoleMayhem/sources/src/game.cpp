// MOLE MAYHEM (native): the simulation of one match (js/game.js) – teams and turns, mole movement and physics,
// weapons, projectiles, explosions, barrels, mines, crates, water and sudden death.
#include "game.h"

namespace MM {
namespace G {
Sim* s = nullptr;
static void emit(const Str& type, const Ev& d = {}) { if (s && s->on) s->on(type, d); }
static Ev evM(const MoleP& m) { Ev e; e.m = m; return e; }
static Ev evO(const ObjP& o) { Ev e; e.o = o; return e; }

static const double WALK = 46;
static const int STEP_UP = 6;

/* ---------- weapons ---------- */
static Weapon wp(const char* name, int count, std::initializer_list<const char*> flags) {
  Weapon w; w.name = name; w.count = count;
  for (Str f : flags) {
    if (f == "aim") w.aim = true; else if (f == "charge") w.charge = true; else if (f == "target") w.target = true;
    else if (f == "fuse") w.fuse = true; else if (f == "wind") w.wind = true; else if (f == "free") w.free = true;
  }
  return w;
}
const std::map<Str, Weapon> WEAPONS = {
  {"bazooka", wp("Bazooka", INF, {"aim", "charge", "wind"})},
  {"homing", wp("Homing Missile", 1, {"aim", "charge", "target"})},
  {"grenade", wp("Grenade", INF, {"aim", "charge", "fuse"})},
  {"cluster", wp("Cluster Bomb", 3, {"aim", "charge", "fuse"})},
  {"shotgun", wp("Shotgun", INF, {"aim"})},
  {"bat", wp("Baseball Bat", 2, {"aim"})},
  {"dynamite", wp("Dynamite", 1, {})},
  {"mine", wp("Mine", 2, {})},
  {"airstrike", wp("Air Strike", 1, {"target"})},
  {"drill", wp("Drill", 2, {})},
  {"torch", wp("Blowtorch", 2, {"aim"})},
  {"girder", wp("Girder", 2, {"target"})},
  {"teleport", wp("Teleport", 2, {"target"})},
  {"jetpack", wp("Jetpack", 1, {"free"})},
  {"rope", wp("Grappling Hook", 5, {"aim", "free"})},
  {"skip", wp("Skip Turn", INF, {})},
  {"surrender", wp("Surrender", INF, {})},
};
const Strs WEAPON_ORDER = {"bazooka", "homing", "grenade", "cluster", "shotgun", "bat", "dynamite", "mine", "airstrike", "drill", "torch", "girder", "teleport", "jetpack", "rope", "skip", "surrender"};
static const Strs CRATE_LOOT = {"homing", "cluster", "cluster", "dynamite", "mine", "airstrike", "girder", "teleport", "jetpack", "drill", "torch", "bat"};
const Strs MOLE_NAMES = {"Digby", "Mo", "Clod", "Burrows", "Nibs", "Tunnel", "Molly", "Pip", "Rufus", "Soot", "Velvet", "Grub", "Bramble", "Truffle", "Loam", "Clay",
  "Pebble", "Dusty", "Spade", "Root", "Mossy", "Basil", "Hazel", "Flint", "Gravel", "Cocoa", "Patch", "Wiggles", "Snout", "Biscuit", "Mudge", "Tater"};
static const Weapon& W(const Str& k) { return WEAPONS.at(k); }

static int randWind(const std::function<float()>& rnd) { return (int)std::round(std::pow(rnd() * 2 - 1, 3) * 100); }
double windAccel() { return s->wind * 1.4; }

// places to stand: ground with free space above, above the water, away from the edges
static std::vector<Pt> surfaceSpots(const T::Terrain& t, Sim& sm, U::Rng& rnd, double gap) {
  std::vector<Pt> out;
  for (int k = 0; k < 1400 && out.size() < 120; k++) {
    int x = 80 + (int)std::floor(rnd() * (t.w - 160));
    // pick a random free point and drop down
    int y = 40 + (int)std::floor(rnd() * (sm.water - 120));
    if (T::solid(t, x, y)) continue;
    while (y < sm.water - 30 && !T::solid(t, x, y + 1)) y++;
    if (y >= sm.water - 40) continue;
    if (!T::free(t, x, y - 12, 9) || T::solid(t, x, y - 26)) continue;
    bool near = false;
    for (auto& p : out) if (std::hypot(p.x - x, p.y - y) < gap) { near = true; break; }
    if (near) continue;
    out.push_back({(double)x, (double)y});
  }
  return out;
}

static void nextTurn(Sim& sm, bool first);

/* ---------- match setup ---------- */
std::unique_ptr<Sim> start(const Cfg& cfg) {
  auto up = std::make_unique<Sim>();
  Sim& sm = *up;
  sm.cfg = cfg;
  T::GenOpt go; go.seed = cfg.seed; go.theme = cfg.theme; go.style = cfg.style;
  sm.t = T::generate(go);
  Sim* prev = s;
  s = &sm;
  U::Rng rnd((uint32_t)(int64_t)std::fmod(cfg.seed * 7 + 1, 4294967296.0));
  auto spots = surfaceSpots(*sm.t, sm, rnd, 70);
  int nM = cfg.moles ? cfg.moles : 4;
  Strs names = MOLE_NAMES;
  U::shuffle(names);
  int ni = 0;
  for (size_t ti = 0; ti < cfg.teams.size(); ti++) {
    auto team = std::make_unique<Team>();
    team->id = (int)ti; team->col = cfg.teams[ti].col; team->name = cfg.teams[ti].name; team->ctrl = cfg.teams[ti].ctrl; team->level = cfg.teams[ti].level;
    for (auto& k : WEAPON_ORDER) team->inv[k] = W(k).count;
    sm.teams.push_back(std::move(team));
  }
  int hp = cfg.hp ? cfg.hp : 100;
  // spread the moles: teams take turns picking spots
  for (int k = 0; k < nM; k++) for (auto& team : sm.teams) {
    Pt sp;
    if (!spots.empty()) { size_t i = (size_t)std::floor(rnd() * spots.size()); sp = spots[i]; spots.erase(spots.begin() + i); }
    else sp = {200 + rnd() * 2000.0, 100};
    auto m = std::make_shared<Mole>();
    m->id = sm.nextId++; m->team = team->id; m->col = team->col; m->name = names[ni++ % names.size()];
    m->x = sp.x; m->y = sp.y; m->hp = hp; m->dir = rnd() < 0.5 ? 1 : -1; m->st = "air"; m->shown = hp;
    team->moles.push_back(m); sm.moles.push_back(m);
    // keep other spots away from this one
    for (int i = (int)spots.size() - 1; i >= 0; i--) if (std::hypot(spots[i].x - sp.x, spots[i].y - sp.y) < 70) spots.erase(spots.begin() + i);
  }
  // barrels and mines
  int nB = cfg.barrels, nMi = cfg.mines ? 7 : 0;
  for (int k = 0; k < nB + nMi && !spots.empty(); k++) {
    size_t i = (size_t)std::floor(rnd() * spots.size());
    Pt sp = spots[i]; spots.erase(spots.begin() + i);
    bool near = false;
    for (auto& m : sm.moles) if (std::hypot(m->x - sp.x, m->y - sp.y) < 50) { near = true; break; }
    if (near) continue;
    auto o = std::make_shared<Obj>();
    o->id = sm.nextId++; o->x = sp.x; o->y = sp.y;
    if (k < nB) { o->type = "barrel"; o->hp = 30; }
    else { o->type = "mine"; o->armed = true; o->fuseT = -1; }
    sm.objs.push_back(o);
  }
  sm.wind = randWind([&] { return rnd(); });
  nextTurn(sm, true);
  s = prev ? prev : &sm;
  return up;
}

/* ---------- turns ---------- */
static void dropCrate(Sim& sm);
static void nextTurn(Sim& sm, bool first) {
  sm.turnN++;
  if (!first) sm.wind = randWind([] { return U::random(); });
  // sudden death: the sea rises
  if (sm.cfg.sudden && sm.turnN > sm.cfg.sudden * (int)sm.teams.size() + 1) {
    if (!sm.sudden) { sm.sudden = true; emit("sudden"); }
    sm.water -= 14;
  }
  // next team with living moles
  for (size_t k = 0; k < sm.teams.size(); k++) {
    sm.team = (sm.team + 1) % (int)sm.teams.size();
    auto& tm = *sm.teams[sm.team];
    if (std::any_of(tm.moles.begin(), tm.moles.end(), [](const MoleP& m) { return !m->dead; })) break;
  }
  Team& team = *sm.teams[sm.team];
  for (size_t k = 0; k < team.moles.size(); k++) {
    team.idx = (team.idx + 1) % (int)team.moles.size();
    if (!team.moles[team.idx]->dead) break;
  }
  sm.cur = team.moles[team.idx];
  sm.phase = "start"; sm.phaseT = 0; sm.turnT = sm.cfg.turnTime ? sm.cfg.turnTime : 45; sm.used = false; sm.charging = false; sm.power = 0;
  sm.shotsLeft = 0; sm.tool.reset(); sm.target.reset();
  if (!(team.inv[sm.weapon] > 0) || sm.weapon == "skip" || sm.weapon == "surrender") sm.weapon = "bazooka";
  sm.focus = Focus::of(sm.cur);
  for (auto& m : sm.moles) m->dmg = 0;
  // a crate drops now and then
  if (!first && U::random() < 0.45f) dropCrate(sm);
  Ev e; e.team = &team; e.m = sm.cur;
  emit("turn", e);
}
static void dropCrate(Sim& sm) {
  for (int k = 0; k < 30; k++) {
    double x = 100 + U::random() * (sm.t->w - 200.0);
    double y = 10;
    while (y < sm.water - 20 && !T::solid(*sm.t, x, y + 1)) y++;
    if (y >= sm.water - 30) continue;
    auto o = std::make_shared<Obj>();
    o->id = sm.nextId++; o->type = "crate"; o->kind = U::random() < 0.4f ? "health" : "weapon"; o->x = x; o->y = -30; o->chute = true;
    sm.objs.push_back(o);
    emit("crate");
    return;
  }
}

static void physics(double dt);
static void updateTool(double dt);
static void updateFx(double dt);
static void release();
static void settle();
static bool quiet();

/* ---------- the main step ---------- */
void update(double dt) {
  s->time += dt;
  s->shake = std::max(0.0, s->shake - dt * 3);
  for (auto& tx : s->texts) { tx.t += dt; tx.y -= 22 * dt; }
  s->texts.erase(std::remove_if(s->texts.begin(), s->texts.end(), [](const Text& x) { return !(x.t < 2.2); }), s->texts.end());
  updateFx(dt);
  if (s->over) { physics(dt); return; }
  s->phaseT += dt;
  if (s->phase == "start") {
    physics(dt);
    if (s->phaseT > 1.0 && quiet()) s->phase = "play";
    return;
  }
  if (s->phase == "play" || s->phase == "retreat") {
    s->turnT -= dt;
    if (s->turnT <= 5 && s->turnT + dt > 5 && s->phase == "play") emit("hurry");
    if (s->turnT <= 0) {
      if (s->charging) release();
      endTurn();
    }
  }
  if (s->tool) updateTool(dt);
  physics(dt);
  // the active mole fell into the sea or was hurt enough: the turn ends
  if ((s->phase == "play" || s->phase == "retreat") && (s->cur->dead || s->cur->st == "drown")) endTurn();
  if (s->phase == "settle") {
    if (s->phaseT > 0.6 && quiet()) settle();
  }
}
static void stopToolNow();
void endTurn() {
  if (s->phase == "settle") return;
  s->charging = false;
  if (s->tool) stopToolNow();
  s->phase = "settle"; s->phaseT = 0;
}
// nothing moving any more
static bool quiet() {
  for (auto& o : s->objs)
    if ((!o->rest && o->type != "crate") || (o->type == "mine" && o->fuseT >= 0) || o->type == "dynamite" || (o->type == "barrel" && o->burn >= 0)) return false;
  for (auto& m : s->moles)
    if (!m->dead && (m->st == "air" || m->st == "drown" || m->st == "rope" || m->st == "jet")) return false;
  return true;
}
static void explodeAt(double x, double y, double r, double dmg, const ObjP& src, bool quietly = false, bool big = false);
static void settle() {
  // losers explode one after another
  for (auto& dying : s->moles) {
    if (dying->dead || dying->hp > 0) continue;
    dying->dead = true; dying->hp = 0;
    emit("die", evM(dying));
    explodeAt(dying->x, dying->y - 10, 22, 12, nullptr, true);
    s->focus = Focus::of(dying);
    s->phaseT = 0;
    return;
  }
  for (auto& m : s->moles) m->shown = m->hp;
  for (auto& team : s->teams) team->alive = std::any_of(team->moles.begin(), team->moles.end(), [](const MoleP& m) { return !m->dead; });
  std::vector<Team*> alive;
  for (auto& tm : s->teams) if (tm->alive) alive.push_back(tm.get());
  if (alive.size() <= 1) {
    s->over = true;
    s->winner = alive.empty() ? nullptr : alive[0];
    s->phase = "over";
    Ev e; e.team = s->winner;
    emit("over", e);
    return;
  }
  nextTurn(*s, false);
}

/* ---------- player actions ---------- */
static bool canAct() { return s->phase == "play" || s->phase == "retreat"; }
bool canFire() { return s->phase == "play" && !s->used && s->cur->st == "stand"; }
static bool feetHit(double x, double y);
static void pickCrates(const MoleP& m);
static bool stepWalk(const MoleP& m) {
  double nx = m->x + m->dir;
  if (!blocked(nx, m->y)) {
    m->x = nx;
    int d = 0;
    while (d < 5 && !feetHit(m->x, m->y + 1 + d)) d++;
    if (d >= 5) { m->st = "air"; m->vx = m->dir * 20; m->vy = 0; m->fallY = m->y; }
    else m->y += d;
    pickCrates(m);
    return true;
  }
  for (int up = 1; up <= STEP_UP; up++) if (!blocked(nx, m->y - up)) { m->x = nx; m->y -= up; pickCrates(m); return true; }
  return false;
}
void walk(int dir, double dt) {
  const MoleP& m = s->cur;
  if (!canAct() || s->charging) return;
  if (m->st == "rope") { m->ropeSwing = dir; return; }
  if (m->st == "jet") { m->jetX = dir; return; }
  if (m->st != "stand" && m->st != "walk") return;
  if (dir != m->dir) { m->dir = dir; m->walkAcc = 0; return; }
  m->st = "walk"; m->walking = true;
  m->walkAcc += WALK * dt;
  while (m->walkAcc >= 1) { m->walkAcc -= 1; if (!stepWalk(m)) { m->walkAcc = 0; break; } }
}
void jump(bool back) {
  const MoleP& m = s->cur;
  if (!canAct() || s->charging) return;
  if (m->st == "rope") { m->st = "air"; m->fallY = m->y; s->rope.reset(); emit("rope"); return; }
  if (m->st != "stand" && m->st != "walk") return;
  m->st = "air"; m->fallY = m->y;
  if (back) { m->vx = -m->dir * 55; m->vy = -330; } else { m->vx = m->dir * 115; m->vy = -215; }
  m->y -= 2;
  emit("jump", evM(m));
}
void aimBy(double d) { if (!canAct()) return; s->aim = std::max(-M_PI / 2 + 0.02, std::min(M_PI / 2 - 0.02, s->aim + d)); }
bool setWeapon(const Str& k) {
  Team& team = *s->teams[s->team];
  if (!canAct() || s->used || s->charging || !(team.inv[k] > 0)) return false;
  if (s->cur->st == "rope" || s->cur->st == "jet") return false;
  s->weapon = k; s->target.reset();
  return true;
}
static double distSeg(double px, double py, double x0, double y0, double x1, double y1) {
  double dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy;
  double t = std::max(0.0, std::min(1.0, ((px - x0) * dx + (py - y0) * dy) / l2));
  return std::hypot(x0 + dx * t - px, y0 + dy * t - py);
}
static void use() {
  Team& team = *s->teams[s->team];
  if (team.inv[s->weapon] != INF) team.inv[s->weapon]--;
  s->used = true;
}
static void retreat() { s->phase = "retreat"; s->turnT = std::min(s->turnT, (double)(s->cfg.retreat ? s->cfg.retreat : 4)); }
bool setTarget(double x, double y) {
  if (!canFire()) return false;
  const Str& w = s->weapon;
  if (w == "teleport") {
    if (!T::free(*s->t, x, y - 12, 11) || y > s->water - 10) return false;
    use();
    Ev e; e.from = {s->cur->x, s->cur->y}; e.to = {x, y};
    emit("teleport", e);
    s->cur->x = std::round(x); s->cur->y = std::round(y); s->cur->st = "air"; s->cur->vx = 0; s->cur->vy = 0; s->cur->fallY = s->cur->y;
    endTurn();
    return true;
  }
  if (w == "girder") {
    const MoleP& m = s->cur;
    double a = s->girderAng, L = 46;
    if (std::hypot(x - m->x, y - m->y) > 260) return false;
    double x0 = x - std::cos(a) * L, y0 = y - std::sin(a) * L, x1 = x + std::cos(a) * L, y1 = y + std::sin(a) * L;
    for (auto& q : s->moles) if (!q->dead && distSeg(q->x, q->y - 11, x0, y0, x1, y1) < 16) return false;
    use();
    T::girder(*s->t, x0, y0, x1, y1, 9);
    emit("girder");
    retreat();
    return true;
  }
  if (w == "airstrike") {
    use();
    int dir = x < s->cur->x ? -1 : 1;
    for (int k = 0; k < 5; k++) {
      auto o = std::make_shared<Obj>();
      o->id = s->nextId++; o->type = "airbomb"; o->x = x - dir * 300 + (k - 2) * 26 - dir * 40; o->y = -40 - k * 6; o->vx = dir * 190; o->vy = 60;
      s->objs.push_back(o);
    }
    emit("airstrike");
    s->focus = Focus::point(x, std::min(y, 300.0));
    retreat();
    return true;
  }
  if (w == "homing") { s->target = Pt{x, y}; emit("target"); return true; }
  return false;
}

static void fireNow();
// fire button: press starts charging (or fires at once), release fires
void firePress() {
  const Weapon& w = W(s->weapon);
  const MoleP& m = s->cur;
  if (m->st == "jet") { m->st = "air"; m->fallY = m->y; return; }
  if (m->st == "rope") return;
  if (!canFire()) return;
  if (w.target && s->weapon != "homing") return;  // those need a click on the map
  if (s->weapon == "homing" && !s->target) { emit("needTarget"); return; }
  if (w.charge) { s->charging = true; s->power = 0; return; }
  fireNow();
}
void fireRelease() { if (s->charging) release(); }
void chargeTick(double dt) {
  if (!s->charging) return;
  s->power = std::min(1.0, s->power + dt / 1.25);
  if (s->power >= 1) release();
}
Pt aimVec() { return {std::cos(s->aim) * s->cur->dir, std::sin(s->aim)}; }
static void release() {
  s->charging = false;
  MoleP m = s->cur;
  Pt v = aimVec();
  double p = std::max(0.08, s->power), sp = 60 + 640 * p;
  double ox = m->x + v.x * 16, oy = m->y - 12 + v.y * 16;
  Str k = s->weapon;
  use();
  auto o = std::make_shared<Obj>();
  o->id = s->nextId++; o->x = ox; o->y = oy; o->owner = m->id;
  if (k == "bazooka" || k == "homing") {
    o->type = k == "homing" ? "missile" : "rocket"; o->vx = v.x * sp; o->vy = v.y * sp; o->target = s->target;
    s->objs.push_back(o);
    emit("launch");
  } else {
    o->type = k; o->vx = v.x * sp * 0.85; o->vy = v.y * sp * 0.85; o->fuseT = s->fuse;
    s->objs.push_back(o);
    emit("throw");
  }
  s->focus = Focus::of(s->objs.back());
  retreat();
}
static void hurt(const MoleP& m, int dmg);
static void shoot(const MoleP& m, Pt v);
static void fireNow() {
  Str k = s->weapon;
  MoleP m = s->cur;
  Pt v = aimVec();
  if (k == "skip") { endTurn(); return; }
  if (k == "surrender") {
    for (auto& q : s->teams[s->team]->moles) if (!q->dead) q->hp = 0;
    emit("surrender");
    endTurn();
    return;
  }
  if (k == "shotgun") {
    if (!s->shotsLeft) s->shotsLeft = 2;
    shoot(m, v);
    s->shotsLeft--;
    if (s->shotsLeft <= 0) { use(); retreat(); }
    return;
  }
  if (k == "bat") {
    use();
    emit("whack");
    bool hit = false;
    for (auto& q : s->moles) {
      if (q == m || q->dead) continue;
      double dx = q->x - m->x, dy = (q->y - 10) - (m->y - 10);
      if (std::fabs(dy) < 22 && dx * m->dir > -4 && std::fabs(dx) < 30) {
        hurt(q, 30);
        double sp = 560;
        q->st = "air"; q->vx = v.x * sp; q->vy = v.y * sp - 40; q->fallY = q->y; q->y -= 2;
        hit = true;
        s->focus = Focus::of(q);
      }
    }
    if (hit) s->shake = 0.5;
    retreat();
    return;
  }
  if (k == "dynamite" || k == "mine") {
    use();
    auto o = std::make_shared<Obj>();
    o->id = s->nextId++; o->type = k; o->x = m->x + m->dir * 10; o->y = m->y - 6; o->vx = m->dir * 30; o->vy = -40;
    o->fuseT = k == "dynamite" ? 5 : -1; o->armT = k == "mine" ? 2.5 : 0; o->armed = k != "mine";
    s->objs.push_back(o);
    emit("throw");
    retreat();
    return;
  }
  if (k == "drill" || k == "torch") {
    use();
    Tool tl; tl.kind = k; tl.dir = m->dir; tl.ang = k == "torch" ? std::max(-0.8, std::min(0.8, s->aim)) : M_PI / 2;
    s->tool = tl;
    emit(k);
    return;
  }
  if (k == "jetpack") {
    use();
    m->st = "jet"; m->fuel = 6; m->vx = 0; m->vy = -60; m->y -= 3; m->fallY = m->y;
    emit("jet");
    return;
  }
  if (k == "rope") {
    // shoot a hook along the aim and hang on where it bites
    double x = m->x, y = m->y - 14;
    for (int d = 0; d < 340; d += 2) {
      x += v.x * 2; y += v.y * 2;
      if (T::solid(*s->t, x, y)) {
        use(); s->used = false;  // the hook does not end the turn
        s->rope = Rope{x, y, std::max(24.0, std::hypot(x - m->x, y - (m->y - 12)))};
        m->st = "rope"; m->vx *= 0.5; m->vy *= 0.5; m->fallY = m->y;
        emit("rope");
        return;
      }
    }
    emit("deny");
  }
}
static void addBoom(double x, double y, double r);
static void damageObj(const ObjP& o, double dmg);
static void shoot(const MoleP& m, Pt v) {
  emit("shot");
  double x = m->x + v.x * 14, y = m->y - 12 + v.y * 14;
  for (int d = 0; d < 900; d += 2) {
    x += v.x * 2; y += v.y * 2;
    for (auto& q : s->moles) {
      if (q == m || q->dead || !(std::hypot(q->x - x, q->y - 11 - y) < 11)) continue;
      hurt(q, 25);
      q->st = "air"; q->vx += v.x * 220; q->vy += v.y * 220 - 90; q->fallY = q->y; q->y -= 1;
      T::carve(*s->t, x, y, 8);
      addBoom(x, y, 10);
      s->focus = Focus::of(q);
      return;
    }
    for (auto& o : s->objs) {
      if ((o->type == "barrel" || o->type == "mine" || o->type == "crate") && std::hypot(o->x - x, o->y - 10 - y) < 11) { damageObj(o, 30); addBoom(x, y, 8); return; }
    }
    if (T::solid(*s->t, x, y) || y > s->water) {
      explodeAt(x, y, 14, 10, nullptr);
      return;
    }
  }
}

/* ---------- drill, blowtorch ---------- */
static void updateTool(double dt) {
  Tool& tl = *s->tool;
  const MoleP& m = s->cur;
  tl.t += dt; tl.acc += dt;
  if (m->st != "stand" && m->st != "walk") { stopToolNow(); return; }
  while (tl.acc >= 0.06) {
    tl.acc -= 0.06;
    if (tl.kind == "drill") {
      T::carve(*s->t, m->x, m->y - 4, 11);
      if (!blocked(m->x, m->y + 2)) m->y += 2;
      if (U::random() < 0.5f) emit("drillTick");
    } else {
      double vx = std::cos(tl.ang) * tl.dir, vy = std::sin(tl.ang);
      T::carve(*s->t, m->x + vx * 10, m->y - 11 + vy * 10, 12);
      double nx = m->x + vx * 2.2, ny = m->y + vy * 2.2;
      if (!blocked(std::round(nx), std::round(ny))) { m->x = nx; m->y = ny; }
      if (U::random() < 0.4f) emit("torchTick");
    }
  }
  m->x = std::round(m->x * 10) / 10;
  if (tl.t > (tl.kind == "drill" ? 3.2 : 4)) { stopToolNow(); retreat(); }
}
static void stopToolNow() { s->tool.reset(); s->cur->x = std::round(s->cur->x); s->cur->y = std::round(s->cur->y); }
void stopTool() { if (s->tool) { stopToolNow(); retreat(); } }

/* ---------- physics ---------- */
bool blocked(double x, double y) {
  const T::Terrain& t = *s->t;
  return T::solid(t, x, y) || T::solid(t, x, y - 20) || T::solid(t, x - 6, y - 10) || T::solid(t, x + 6, y - 10) || T::solid(t, x - 4, y - 3) || T::solid(t, x + 4, y - 3);
}
// collision of a flying mole: the sides and the head for sideways moves, the feet for falling
static bool sideHit(double x, double y) {
  const T::Terrain& t = *s->t;
  return T::solid(t, x - 6, y - 10) || T::solid(t, x + 6, y - 10) || T::solid(t, x - 5, y - 4) || T::solid(t, x + 5, y - 4) || T::solid(t, x, y - 20);
}
static bool feetHit(double x, double y) { const T::Terrain& t = *s->t; return T::solid(t, x, y) || T::solid(t, x - 4, y - 1) || T::solid(t, x + 4, y - 1); }
static void land(const MoleP& m) {
  double v = m->vy;
  m->vy = 0; m->vx = 0; m->st = "stand"; m->x = std::round(m->x); m->y = std::round(m->y);
  int up = 0;
  while (T::solid(*s->t, m->x, m->y) && up++ < 20) m->y--;
  if (v > 330) {
    int dmg = (int)std::round((v - 330) / 9);
    if (dmg > 0) { hurt(m, dmg); emit("ouch", evM(m)); }
  } else if (v > 120) emit("land", evM(m));
  pickCrates(m);
}
static void airPhysics(const MoleP& m, double dt) {
  m->vy += GRAV * dt;
  int steps = std::max(1, (int)std::ceil((std::fabs(m->vx) + std::fabs(m->vy)) * dt / 1.5));
  double sx = (m->vx * dt) / steps, sy = (m->vy * dt) / steps;
  for (int i = 0; i < steps; i++) {
    if (sx) {
      double nx = m->x + sx;
      if (sideHit(std::round(nx), std::round(m->y))) m->vx *= -0.35;
      else m->x = nx;
    }
    double ny = m->y + sy;
    if (sy > 0 && feetHit(std::round(m->x), std::round(ny))) { land(m); return; }
    if (sy < 0 && T::solid(*s->t, std::round(m->x), std::round(ny) - 20)) { m->vy = 0; break; }
    m->y = ny;
  }
}
static void ropePhysics(const MoleP& m, double dt) {
  if (!s->rope) { m->st = "air"; return; }
  Rope& r = *s->rope;
  // a pendulum: gravity plus swing, then the rope length is enforced
  m->vy += GRAV * dt;
  m->vx += m->ropeSwing * 260 * dt;
  m->ropeSwing = 0;
  const int steps = 4;
  for (int i = 0; i < steps; i++) {
    double nx = m->x + (m->vx * dt) / steps, ny = m->y + (m->vy * dt) / steps;
    double hx = nx, hy = ny - 12;
    double dx = hx - r.x, dy = hy - r.y, d = std::hypot(dx, dy);
    double tx = nx, ty = ny;
    if (d > r.len) { tx = r.x + (dx / d) * r.len; ty = r.y + (dy / d) * r.len + 12; }
    if (blocked(std::round(tx), std::round(ty))) { m->vx *= -0.3; m->vy *= -0.3; break; }
    // velocity along the tangent only
    if (d > r.len) { double nxv = dx / d, nyv = dy / d, vr = m->vx * nxv + m->vy * nyv; if (vr > 0) { m->vx -= vr * nxv; m->vy -= vr * nyv; } }
    m->x = tx; m->y = ty;
  }
  m->vx *= 0.999;
}
void ropeLen(double d) { if (s->rope && s->cur->st == "rope") s->rope->len = std::max(20.0, std::min(380.0, s->rope->len + d)); }
static void jetPhysics(const MoleP& m, double dt) {
  m->vy += GRAV * 0.45 * dt;
  if (m->jetUp) { m->vy -= 520 * dt; m->fuel -= dt; }
  if (m->jetX) { m->vx += m->jetX * 300 * dt; m->dir = m->jetX; m->fuel -= dt * 0.5; }
  m->jetUp = false; m->jetX = 0;
  m->vx *= 1 - 0.8 * dt; m->vy = std::max(-220.0, std::min(260.0, m->vy)); m->vx = std::max(-180.0, std::min(180.0, m->vx));
  if (m->fuel <= 0) { m->st = "air"; m->fallY = m->y; return; }
  const int steps = 3;
  for (int i = 0; i < steps; i++) {
    double nx = m->x + (m->vx * dt) / steps, ny = m->y + (m->vy * dt) / steps;
    if (blocked(std::round(nx), std::round(m->y))) m->vx = 0; else m->x = nx;
    if (blocked(std::round(m->x), std::round(ny))) {
      if (m->vy > 0) {
        m->st = "stand"; m->vy = 0; m->vx = 0; m->x = std::round(m->x); m->y = std::round(m->y);
        while (blocked(m->x, m->y)) m->y--;
        return;
      }
      m->vy = 0;
    } else m->y = ny;
  }
}
void jetUp() { if (s->cur->st == "jet") s->cur->jetUp = true; }

static void stepObj(const ObjP& o, double dt);
static void physics(double dt) {
  for (auto& m : s->moles) {
    if (m->dead) continue;
    m->t += dt;
    if (m->st == "drown") {
      m->y += 30 * dt; m->sink += dt;
      if (m->sink > 1.6) { m->dead = true; m->hp = 0; m->shown = 0; }
      continue;
    }
    if (m->st == "rope") { ropePhysics(m, dt); continue; }
    if (m->st == "jet") { jetPhysics(m, dt); continue; }
    if (m->st == "air") airPhysics(m, dt);
    else {
      if (!m->walking && m->st == "walk") m->st = "stand";
      m->walking = false;
      // ground gone? start to fall
      int d = 0;
      while (d < 3 && !feetHit(m->x, m->y + 1 + d)) d++;
      if (d >= 3) { m->st = "air"; m->vx = 0; m->vy = 0; m->fallY = m->y; }
      else if (d > 0) m->y += d;
      // buried by a girder or the like: push up
      int k = 0;
      while (k < 30 && (T::solid(*s->t, m->x, m->y) || T::solid(*s->t, m->x, m->y - 12))) { m->y--; k++; }
    }
    if (m->y > s->water && m->st != "drown") { m->st = "drown"; m->sink = 0; emit("splash", evM(m)); if (m == s->cur) s->focus = Focus::of(m); }
    if (m->x < -60 || m->x > s->t->w + 60) { m->st = "drown"; m->y = std::max(m->y, s->water); emit("splash", evM(m)); }
  }
  // fragments added while stepping are stepped in the same frame, as the browser's for-of goes on over a growing array
  for (size_t i = 0; i < s->objs.size(); i++) { ObjP o = s->objs[i]; stepObj(o, dt); }
  s->objs.erase(std::remove_if(s->objs.begin(), s->objs.end(), [](const ObjP& o) { return o->gone; }), s->objs.end());
}

static void pickCrates(const MoleP& m) {
  for (auto& o : s->objs) {
    if (o->type != "crate" || o->gone) continue;
    if (std::hypot(o->x - m->x, o->y - m->y) < 22) {
      o->gone = true;
      if (o->kind == "health") {
        m->hp += 25; m->shown = m->hp;
        s->texts.push_back({m->x, m->y - 40, "+25", "#7dff7a", ""});
        emit("heal", evM(m));
      } else {
        const Str& k = U::pick(CRATE_LOOT);
        auto& inv = s->teams[m->team]->inv;
        if (inv[k] != INF) inv[k]++;
        s->texts.push_back({m->x, m->y - 40, W(k).name, "#ffd13a", ""});
        emit("pickup", evM(m));
      }
    }
  }
}

/* ---------- projectiles and objects ---------- */
static void detonate(const ObjP& o);
static void stepObj(const ObjP& o, double dt) {
  o->age += dt;
  const Str& ty = o->type;
  // fuses
  if (o->fuseT >= 0 && (ty == "grenade" || ty == "cluster" || ty == "dynamite" || ty == "mine")) {
    o->fuseT -= dt;
    if (ty == "dynamite" || ty == "mine") { if (U::random() < dt * 8) emit("fuse"); }
    if (o->fuseT <= 0) { detonate(o); return; }
  }
  if (ty == "mine") {
    if (!o->armed) { o->armT -= dt; if (o->armT <= 0) { o->armed = true; emit("armed"); } }
    else if (o->fuseT < 0) {
      for (auto& m : s->moles) if (!m->dead && std::hypot(m->x - o->x, m->y - o->y) < 34) { o->fuseT = 1.2; emit("beep"); break; }
    }
  }
  if (ty == "barrel" && o->burn >= 0) { o->burn -= dt; if (o->burn <= 0) { detonate(o); return; } }
  if (o->rest) {
    // something removed the ground beneath it?
    if (!T::solid(*s->t, o->x, o->y + 1) && !T::solid(*s->t, o->x - 3, o->y + 1) && !T::solid(*s->t, o->x + 3, o->y + 1)) o->rest = false;
    else return;
  }
  if (ty == "crate" && o->chute) {
    o->vy = 70; o->vx = s->wind * 0.3;
  } else if (ty == "missile" && o->age > 0.45 && o->age < 3.5 && o->target) {
    // steer to the target
    double want = std::atan2(o->target->y - o->y, o->target->x - o->x), cur = std::atan2(o->vy, o->vx);
    double d = want - cur;
    while (d > M_PI) d -= 2 * M_PI;
    while (d < -M_PI) d += 2 * M_PI;
    double na = cur + std::max(-3.2 * dt, std::min(3.2 * dt, d)), sp = 360;
    o->vx = std::cos(na) * sp; o->vy = std::sin(na) * sp;
  } else {
    o->vy += GRAV * dt;
    if (ty == "rocket" || ty == "airbomb" || ty == "frag" || (ty == "missile" && o->age <= 0.45)) o->vx += windAccel() * dt;
  }
  int steps = std::max(1, (int)std::ceil((std::fabs(o->vx) + std::fabs(o->vy)) * dt / 1.5));
  bool impact = ty == "rocket" || ty == "missile" || ty == "airbomb" || ty == "frag";
  for (int i = 0; i < steps; i++) {
    double nx = o->x + (o->vx * dt) / steps, ny = o->y + (o->vy * dt) / steps;
    if (impact) {
      // hit a mole?
      if (o->age > 0.06) for (auto& m : s->moles) {
        if (m->dead || m->st == "drown") continue;
        if (std::hypot(m->x - nx, m->y - 11 - ny) < 12) { o->x = nx; o->y = ny; detonate(o); return; }
      }
      if (T::solid(*s->t, nx, ny)) { o->x = nx; o->y = ny; detonate(o); return; }
    } else {
      if (T::solid(*s->t, nx, ny)) {
        if (ty == "crate" || ty == "barrel" || ty == "mine" || ty == "dynamite") {
          if (o->vy > 0 && T::solid(*s->t, o->x, ny)) { o->rest = true; o->vx = 0; o->vy = 0; o->chute = false; if (ty == "crate") emit("crateLand"); return; }
          o->vx *= -0.3; o->vy *= 0.3; break;
        }
        // bounce off the surface
        T::Vec n = T::normal(*s->t, nx, ny);
        double vn = o->vx * n.x + o->vy * n.y;
        if (vn < 0) {
          const double e = 0.48;
          o->vx -= (1 + e) * vn * n.x; o->vy -= (1 + e) * vn * n.y;
          o->vx *= 0.82; o->vy *= 0.82;
          if (std::fabs(vn) > 60) emit("bounce");
        }
        if (std::hypot(o->vx, o->vy) < 18 && n.y < -0.5) { o->vx = 0; o->vy = 0; o->rest = true; }
        break;
      }
    }
    o->x = nx; o->y = ny;
  }
  if (ty == "rocket" || ty == "missile") { if (U::random() < 0.7f) { Fx f; f.k = "smoke"; f.x = o->x; f.y = o->y; f.vx = 0; f.vy = -10; f.vel = true; f.life = 0.8; f.r = 3; s->fx.push_back(f); } }
  if (o->y > s->water) {
    o->gone = true;
    if (!(ty == "crate" || ty == "barrel" || ty == "mine")) emit("splash", evO(o));
    if (s->focus.o == o) s->focus = Focus();
  }
  if (o->x < -300 || o->x > s->t->w + 300) o->gone = true;
}

static ObjP frag(double x, double y, double vx, double vy) {
  auto f = std::make_shared<Obj>();
  f->id = s->nextId++; f->type = "frag"; f->x = x; f->y = y; f->vx = vx; f->vy = vy;
  return f;
}
static void detonate(const ObjP& o) {
  o->gone = true;
  const Str& ty = o->type;
  if (ty == "rocket" || ty == "missile") explodeAt(o->x, o->y, 46, 50, o);
  else if (ty == "grenade") explodeAt(o->x, o->y, 46, 50, o);
  else if (ty == "cluster") {
    explodeAt(o->x, o->y, 30, 25, o);
    for (int k = 0; k < 5; k++) s->objs.push_back(frag(o->x, o->y - 4, (k - 2) * 60 + U::rand(-20, 20), -220 - U::rand(0, 80)));
  } else if (ty == "frag") explodeAt(o->x, o->y, 22, 20, o);
  else if (ty == "dynamite") explodeAt(o->x, o->y, 78, 75, o, false, true);
  else if (ty == "mine") explodeAt(o->x, o->y, 40, 45, o);
  else if (ty == "airbomb") explodeAt(o->x, o->y, 32, 30, o);
  else if (ty == "barrel") {
    explodeAt(o->x, o->y - 10, 50, 40, o);
    for (int k = 0; k < 8; k++) {
      Fx f; f.k = "fire"; f.x = o->x + U::rand(-20, 20); f.y = o->y - U::rand(0, 20); f.vx = U::rand(-60, 60); f.vy = U::rand(-160, -60); f.vel = true; f.life = U::rand(0.8f, 1.6f); f.r = 4;
      s->fx.push_back(f);
    }
  }
  if (s->focus.o == o) s->focus = Focus::point(o->x, o->y, 1.2);
}
static void damageObj(const ObjP& o, double) {
  if (o->type == "barrel") { if (!(o->burn >= 0)) o->burn = 0.25; }
  else if (o->type == "mine") { if (o->fuseT < 0) o->fuseT = 0.2; }
  else if (o->type == "crate") { o->gone = true; if (o->kind == "weapon") explodeAt(o->x, o->y - 8, 30, 25, o); }
}
static void hurt(const MoleP& m, int dmg) {
  if (m->dead || dmg <= 0) return;
  m->hp -= dmg; m->dmg += dmg;
  s->texts.push_back({m->x, m->y - 44, "-" + std::to_string(dmg), "#ffffff", D::TEAM[m->col]});
  Ev e; e.m = m; e.dmg = dmg;
  emit("hurt", e);
}

static void explodeAt(double x, double y, double r, double dmg, const ObjP& src, bool, bool big) {
  T::carve(*s->t, x, y, r);
  s->shake = std::max(s->shake, std::min(1.0, r / 50));
  addBoom(x, y, r);
  emit(big || r > 60 ? "bigboom" : r < 26 ? "smallboom" : "boom");
  double reach = r * 1.6;
  for (auto& m : s->moles) {
    if (m->dead) continue;
    double dx = m->x - x, dy = m->y - 11 - y, d = std::hypot(dx, dy);
    if (d > reach) continue;
    double f = 1 - d / reach;
    hurt(m, (int)std::round(dmg * f));
    double sp = (110 + 420 * f) * (dmg / 50 + 0.4);
    double ax = d > 0.1 ? dx / d : 0, ay = d > 0.1 ? dy / d : -1;
    m->st = "air"; m->vx = ax * sp; m->vy = ay * sp - 120 * f; m->fallY = m->y; m->y -= 1;
    if (s->rope && m == s->cur) s->rope.reset();
  }
  for (size_t i = 0; i < s->objs.size(); i++) {
    ObjP o = s->objs[i];
    if (o->gone || o == src) continue;
    double d = std::hypot(o->x - x, o->y - 8 - y);
    if (d < r * 1.3) {
      const Str& t = o->type;
      if (t == "barrel" || t == "mine" || t == "crate") damageObj(o, dmg);
      if (!o->gone && (t == "grenade" || t == "cluster" || t == "dynamite" || t == "mine" || t == "barrel" || t == "crate")) {
        double f = 1 - d / (r * 1.3);
        o->rest = false; o->vx += ((o->x - x) / (d ? d : 1)) * 300 * f; o->vy += -200 * f;
        if (t == "crate") o->chute = false;
      }
    }
  }
}
void explode(double x, double y, double r, double dmg) { explodeAt(x, y, r, dmg, nullptr); }
static void addBoom(double x, double y, double r) {
  { Fx f; f.k = "flash"; f.x = x; f.y = y; f.life = 0.35; f.r = r; s->fx.push_back(f); }
  double n = std::min(26.0, 6 + r / 3);
  for (int i = 0; i < n; i++) {
    double a = U::rand(U::TAU), v = U::rand(0.3f, 1) * (80 + r * 5);
    Fx f; f.k = "spark"; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 60; f.vel = true; f.life = U::rand(0.4f, 0.9f); f.r = U::rand(2, 4);
    s->fx.push_back(f);
  }
  for (int i = 0; i < n / 2; i++) {
    Fx f; f.k = "smoke"; f.x = x + U::rand(-r / 2, r / 2); f.y = y + U::rand(-r / 2, r / 2); f.vx = U::rand(-20, 20); f.vy = U::rand(-40, -10); f.vel = true; f.life = U::rand(0.8f, 1.6f); f.r = U::rand(6, 12);
    s->fx.push_back(f);
  }
  for (int i = 0; i < n / 2; i++) {
    double a = U::rand(U::TAU), v = U::rand(80, 260);
    Fx f; f.k = "dirt"; f.x = x; f.y = y; f.vx = std::cos(a) * v; f.vy = std::sin(a) * v - 120; f.vel = true; f.life = 1.2; f.r = 2;
    s->fx.push_back(f);
  }
}
static void updateFx(double dt) {
  for (auto& p : s->fx) {
    p.t += dt;
    if (p.vel) { p.x += p.vx * dt; p.y += p.vy * dt; }
    if (p.k == "spark" || p.k == "dirt" || p.k == "fire") p.vy += GRAV * 0.8 * dt;
    if (p.k == "smoke") { p.vx *= 0.98; p.r += dt * 6; }
  }
  s->fx.erase(std::remove_if(s->fx.begin(), s->fx.end(), [](const Fx& p) { return !(p.t < p.life); }), s->fx.end());
  if (s->fx.size() > 500) s->fx.erase(s->fx.begin(), s->fx.end() - 500);
}

/* ---------- prediction for the computer players ---------- */
// flies a projectile without side effects; returns where and when it explodes
Hit predict(const Str& type, double x, double y, double vx, double vy, double fuse, std::optional<Pt> target) {
  const double dt = 1.0 / 60;
  bool rocket = type == "rocket" || type == "missile";
  double age = 0;
  for (int n = 0; n < 60 * 8; n++) {
    age += dt;
    if (type == "missile" && age > 0.45 && age < 3.5 && target) {
      double want = std::atan2(target->y - y, target->x - x), cur = std::atan2(vy, vx);
      double d = want - cur;
      while (d > M_PI) d -= 2 * M_PI;
      while (d < -M_PI) d += 2 * M_PI;
      double na = cur + std::max(-3.2 * dt, std::min(3.2 * dt, d));
      vx = std::cos(na) * 360; vy = std::sin(na) * 360;
    } else {
      vy += GRAV * dt;
      if (type == "rocket" || (type == "missile" && age <= 0.45)) vx += windAccel() * dt;
    }
    if (fuse >= 0 && !rocket) { fuse -= dt; if (fuse <= 0) return {x, y, age}; }
    int steps = std::max(1, (int)std::ceil((std::fabs(vx) + std::fabs(vy)) * dt / 2));
    for (int i = 0; i < steps; i++) {
      double nx = x + (vx * dt) / steps, ny = y + (vy * dt) / steps;
      if (rocket) {
        if (age > 0.06) for (auto& m : s->moles) if (!m->dead && std::hypot(m->x - nx, m->y - 11 - ny) < 12) { Hit h{nx, ny, age}; h.mole = m; return h; }
        if (T::solid(*s->t, nx, ny)) return {nx, ny, age};
      } else if (T::solid(*s->t, nx, ny)) {
        T::Vec nn = T::normal(*s->t, nx, ny);
        double vn = vx * nn.x + vy * nn.y;
        if (vn < 0) { vx -= 1.48 * vn * nn.x; vy -= 1.48 * vn * nn.y; vx *= 0.82; vy *= 0.82; }
        if (std::hypot(vx, vy) < 18 && nn.y < -0.5) { vx = 0; vy = 0; }
        break;
      }
      x = nx; y = ny;
    }
    if (y > s->water) { Hit h{x, y, age}; h.water = true; return h; }
    if (x < -300 || x > s->t->w + 300) { Hit h{x, y, age}; h.water = true; return h; }
  }
  return {x, y, 8};
}
int blastDamage(const Mole& m, double x, double y, double r, double dmg) {
  double d = std::hypot(m.x - x, m.y - 11 - y), reach = r * 1.6;
  return d > reach ? 0 : (int)std::round(dmg * (1 - d / reach));
}
}  // namespace G
}  // namespace MM
