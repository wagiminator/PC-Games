// MOLE MAYHEM (native): the computer players (js/ai.js). They fly every shot in their head (the same physics as the
// real thing), score the damage to rivals and friends, then aim – with a level-dependent wobble.
#include "game.h"

namespace MM {
namespace AI {
using namespace G;
struct Level { double aimErr, powErr, think; Strs weapons; double greed; };
static const std::map<Str, Level> LEVEL = {
  {"easy", {0.11, 0.1, 1.4, {"bazooka", "grenade", "shotgun"}, 0.6}},
  {"normal", {0.045, 0.045, 1.0, {"bazooka", "grenade", "cluster", "shotgun", "bat", "dynamite", "homing"}, 0.85}},
  {"hard", {0.015, 0.015, 0.7, {"bazooka", "grenade", "cluster", "shotgun", "bat", "dynamite", "homing", "airstrike"}, 1}},
};
static const std::map<Str, std::pair<double, double>> BLAST = {{"bazooka", {46, 50}}, {"homing", {46, 50}}, {"grenade", {46, 50}}, {"cluster", {42, 40}}, {"dynamite", {78, 75}}, {"airstrike", {60, 70}}};
static double gauss() { return (U::random() + U::random() + U::random() - 1.5) * 1.15; }
// the browser thinks for 6 ms per frame; here a fixed number of steps per frame, so that test runs repeat exactly
int jobsPerFrame = 8;

struct Plan { double score = 4; Str weapon = "skip"; int dir = 1; double aim = 0, power = 0, fuse = 3, aimGoal = 0, powGoal = 0; std::optional<Pt> target; bool flee = false; };

static double scoreBlast(const Mole& me, double x, double y, double r, double dmg) {
  double sc = 0;
  for (auto& m : s->moles) {
    if (m->dead) continue;
    int d = blastDamage(*m, x, y, r, dmg);
    if (!d) continue;
    if (m->team != me.team) {
      sc += std::min(d, std::max(0, m->hp)) + (d >= m->hp ? 30 : 0);
      if (m->y > s->water - 90) sc += 12;  // might be blown into the sea
    } else sc -= d * (&*m == &me ? 2.2 : 1.5) + (d >= m->hp ? 40 : 0);
  }
  return sc;
}

// the plan generator of ai.js: one step per angle of the thrown and fired things, then the rest at once
struct Planner {
  MoleP me;
  const Level* L;
  std::vector<MoleP> enemies;
  Plan best;
  struct Job { Str k; int dir; double a; };
  std::vector<Job> jobs;
  size_t next = 0;
  bool started = false, done = false;
  bool has(const Str& k) const { return U::has(L->weapons, k) && s->teams[me->team]->inv[k] > 0; }
  void consider(const Plan& p) { if (p.score > best.score) best = p; }
  Planner(const MoleP& m, const Level* lv) : me(m), L(lv) {
    for (auto& q : s->moles) if (!q->dead && q->team != me->team) enemies.push_back(q);
    for (Str k : {"bazooka", "grenade", "cluster", "homing"}) {
      if (!has(k)) continue;
      for (int dir : {-1, 1})
        for (double a = -1.45; a <= 1.45; a += 0.09) jobs.push_back({k, dir, a});
    }
  }
  void angle(const Job& j) {
    const Str& k = j.k;
    auto [r, dmg] = BLAST.at(k);
    double vx0 = std::cos(j.a) * j.dir, vy0 = std::sin(j.a);
    for (double p = 0.22; p <= 1.001; p += 0.085) {
      double sp = (60 + 640 * p) * (k == "bazooka" || k == "homing" ? 1 : 0.85);
      double ox = me->x + vx0 * 16, oy = me->y - 12 + vy0 * 16;
      if (T::solid(*s->t, ox, oy)) continue;
      std::optional<Pt> target;
      if (k == "homing") { if (enemies.empty()) continue; const MoleP& e = U::pick(enemies); target = Pt{e->x, e->y - 10}; }
      Str type = k == "bazooka" ? "rocket" : k == "homing" ? "missile" : k;
      Hit hit = predict(type, ox, oy, vx0 * sp, vy0 * sp, k == "grenade" || k == "cluster" ? 3 : -1, target);
      if (hit.water) continue;
      double sc = scoreBlast(*me, hit.x, hit.y, r, dmg);
      if (k == "homing") sc -= 6;  // keep it for good chances
      if (k == "cluster") sc *= 1.1;
      Plan pl; pl.score = sc; pl.weapon = k; pl.dir = j.dir; pl.aim = j.a; pl.power = p; pl.target = target; pl.fuse = 3;
      consider(pl);
    }
  }
  void rest() {
    // shotgun: straight lines to rivals in sight
    if (has("shotgun")) for (auto& e : enemies) {
      double dx = e->x - me->x, dy = (e->y - 11) - (me->y - 12), d = std::hypot(dx, dy);
      if (d > 600) continue;
      bool clear = true;
      for (double k = 14; k < d - 8; k += 4) if (T::solid(*s->t, me->x + (dx / d) * k, me->y - 12 + (dy / d) * k)) { clear = false; break; }
      if (!clear) continue;
      int dir = dx < 0 ? -1 : 1;
      double a = std::atan2(dy, std::fabs(dx));
      if (std::fabs(a) > 1.5) continue;
      Plan pl; pl.score = std::min(50, e->hp) * 0.9 + (e->y > s->water - 80 ? 10 : 0) + (50 >= e->hp ? 30 : 0); pl.weapon = "shotgun"; pl.dir = dir; pl.aim = a; pl.power = 0;
      consider(pl);
    }
    // close combat
    for (auto& e : enemies) {
      double dx = e->x - me->x, dy = e->y - me->y;
      if (std::fabs(dx) < 26 && std::fabs(dy) < 18 && has("bat")) { Plan pl; pl.score = 30 + (e->hp <= 30 ? 30 : 10); pl.weapon = "bat"; pl.dir = dx < 0 ? -1 : 1; pl.aim = -0.5; consider(pl); }
      if (std::fabs(dx) < 50 && std::fabs(dy) < 30 && has("dynamite")) {
        double sc = scoreBlast(*me, me->x + (dx < 0 ? -10 : 10), me->y - 6, 78, 75) + 40;  // we will walk away
        Plan pl; pl.score = sc; pl.weapon = "dynamite"; pl.dir = dx < 0 ? -1 : 1; pl.flee = true;
        consider(pl);
      }
    }
    // air strike on rivals out in the open
    if (has("airstrike")) for (auto& e : enemies) {
      bool open = true;
      for (double y = e->y - 30; y > 0; y -= 6) if (T::solid(*s->t, e->x, y)) { open = false; break; }
      if (open) { Plan pl; pl.score = scoreBlast(*me, e->x, e->y - 6, 32, 30) * 1.6; pl.weapon = "airstrike"; pl.target = Pt{e->x, e->y}; pl.dir = me->dir; consider(pl); }
    }
  }
  // gen.next(): runs to the next yield; true when finished
  bool step() {
    if (!started) { started = true; if (!jobs.empty()) return false; }
    if (next < jobs.size()) { angle(jobs[next++]); if (next < jobs.size()) return false; }
    rest();
    done = true;
    return true;
  }
};
}  // namespace AI

namespace G {
struct AIState {
  MoleP mole;
  int turn = -1;
  Str stage = "wait";
  double t = 0, walked = 0;
  int walkDir = 1;
  std::unique_ptr<AI::Planner> gen;
  std::optional<AI::Plan> plan;
};
}  // namespace G

namespace AI {
void reset() { if (s) s->ai.reset(); }

// runs every frame during a computer turn
void update(double dt) {
  Team& team = *s->teams[s->team];
  MoleP me = s->cur;
  if (team.ctrl != "cpu" || s->over) return;
  if (s->phase != "play" && s->phase != "retreat") { s->ai.reset(); return; }
  auto lit = LEVEL.find(team.level);
  const Level& L = lit == LEVEL.end() ? LEVEL.at("normal") : lit->second;
  if (!s->ai || s->ai->mole != me || s->ai->turn != s->turnN) { s->ai = std::make_shared<AIState>(); s->ai->mole = me; s->ai->turn = s->turnN; }
  AIState& st = *s->ai;
  st.t += dt;
  if (s->phase == "retreat") {
    // walk away from our own dynamite
    if (st.plan && st.plan->flee && me->st != "air") walk(-st.plan->dir, dt);
    return;
  }
  if (me->st != "stand" && me->st != "walk") return;
  if (st.stage == "wait") {
    if (st.t > L.think * 0.4 && !st.gen) st.gen = std::make_unique<Planner>(me, &L);
    if (st.gen) {
      // think a little per frame so the game keeps running smoothly
      bool done = false;
      for (int i = 0; i < jobsPerFrame && !done; i++) done = st.gen->step();
      if (done) { st.plan = st.gen->best; st.gen.reset(); st.stage = "ready"; }
    }
  } else if (st.stage == "ready") {
    if (st.t > L.think) { st.stage = "decide"; st.t = 0; }
  } else if (st.stage == "decide") {
    Plan& p = *st.plan;
    if (p.score < 8 * L.greed && st.walked < 2.2 && s->turnT > 12) {
      // nothing good from here: walk towards the nearest rival and think again
      MoleP e;
      for (auto& m : s->moles)
        if (!m->dead && m->team != me->team && (!e || std::fabs(m->x - me->x) < std::fabs(e->x - me->x))) e = m;
      st.walkDir = e ? (e->x < me->x ? -1 : 1) : me->dir;
      st.stage = "walk"; st.t = 0;
      return;
    }
    if (p.weapon == "skip") { setWeapon("skip"); firePress(); return; }
    setWeapon(p.weapon);
    // the human touch: a little error in aim and strength
    p.aimGoal = std::max(-1.55, std::min(1.55, p.aim + gauss() * L.aimErr));
    p.powGoal = std::max(0.1, std::min(1.0, p.power + gauss() * L.powErr));
    st.stage = "turn"; st.t = 0;
  } else if (st.stage == "walk") {
    double x0 = me->x;
    walk(st.walkDir, dt);
    st.walked += dt;
    if (st.t > 1.1 || (me->x == x0 && st.t > 0.3)) {
      if (me->x == x0) jump(false);
      st.stage = "wait"; st.t = 0; st.gen.reset();
    }
  } else if (st.stage == "turn") {
    if (me->dir != st.plan->dir) { walk(st.plan->dir, dt); return; }
    if (st.t > 0.25) { st.stage = "aim"; st.t = 0; }
  } else if (st.stage == "aim") {
    double d = st.plan->aimGoal - s->aim;
    if (std::fabs(d) > 0.02) { aimBy((d > 0 ? 1 : -1) * std::min(std::fabs(d), 1.6 * dt)); return; }
    if (st.t < 0.3) return;
    Plan& p = *st.plan;
    if (p.target && (p.weapon == "airstrike" || p.weapon == "homing")) setTarget(p.target->x, p.target->y);
    if (p.weapon == "airstrike") { st.stage = "done"; return; }
    s->fuse = (int)(p.fuse ? p.fuse : 3);
    firePress();
    st.stage = WEAPONS.at(p.weapon).charge ? "charge" : p.weapon == "shotgun" ? "shot2" : "done";
    st.t = 0;
  } else if (st.stage == "charge") {
    if (s->power >= st.plan->powGoal) { fireRelease(); st.stage = "done"; }
  } else if (st.stage == "shot2") {
    if (st.t > 1.2 && s->phase == "play") { firePress(); st.stage = "done"; }
  }
}
}  // namespace AI
}  // namespace MM
