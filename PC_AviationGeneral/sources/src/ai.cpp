// AVIATION GENERAL (native): the computer commander (counterpart of js/ai.js). It only knows what its own units have
// spotted, defends or attacks the objectives, and plays one unit at a time so the screen can show it. It never makes
// air assaults or parachute drops, and its FARP stays where it is.
// The browser version writes the turn as a generator that yields after each action; here the same code runs on its
// own thread, which hands control back to the game at every yield and waits until the screen asks for the next step
// (only one of the two threads ever runs at a time).
#include "ai.h"
#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <mutex>
#include <thread>
#include <functional>

namespace AG {
namespace AI {
using namespace G;
bool busy = false;
static std::map<int, int> anchor;

/* ---------- the generator: a thread that runs while the caller waits ---------- */
struct Stop {};
static std::thread worker;
static std::mutex mx;
static std::condition_variable cv;
static bool aiTurn = false, finished = true, quit = false;
// called by the AI code: hand back to the screen and wait for the next step
static void yield(const char*) {
  std::unique_lock<std::mutex> l(mx);
  aiTurn = false; cv.notify_all();
  cv.wait(l, [] { return aiTurn || quit; });
  if (quit) throw Stop();
}

static double prio(const Unit& t) {
  const Type& T = *t.type;
  if (t.landed) return 2;
  if (T.heli) return 1.6;
  if (T.farp) return 1.5;
  if (T.aaRange && T.air) return 1.4;
  if (T.ind || T.drone || T.mineRemote) return 1.25;
  if (T.uav) return 0.8;
  return 1;
}
static double attackScore(const Unit& u, const Unit& t) {
  auto p = predict(u, t);
  double g = p.kill * (t.type->cost / 10) * prio(t);
  if (S->hex[t.idx].obj) g *= 1.3;
  return g - p.loss * (u.type->cost / 10) * 1.1;
}
struct Best { Unit* t = nullptr; double s = 0; };
static Best bestTarget(const Unit& u) {
  Best b;
  for (auto& t : targets(u)) { double s = attackScore(u, *t); if (s > b.s) { b.s = s; b.t = t.get(); } }
  return b;
}
// try a hex for a unit without moving it
template <class F> static void asIf(Unit& u, int i, F f) { int o = u.idx; u.idx = i; f(); u.idx = o; }

static double posScore(const Unit& u, int i, const std::string& side) {
  const Hex& h = S->hex[i];
  double s = 0;
  if (!h.river && TER.at(h.t).close) s += u.type->armor ? 1.5 : 3;
  s += h.e * 1.2;
  if (h.river) s -= 4;
  if (h.obj && h.obj->owner == side) s += u.type->armor || u.type->mob == "foot" ? 2.5 : 0;
  // keep away from enemies that could shoot us without us shooting back
  for (auto& e : enemiesSeen(side)) {
    int d = dist(e->idx, i);
    if (e->type->ind && d <= e->type->ind) s -= 0.4;
    if (d <= std::max(1.0, e->type->range) && !e->type->isAir) s -= 0.6;
  }
  return s;
}
template <class P> static int nearestObj(int i, P pred) {
  int b = -1, bd = (int)1e9;
  for (int o : objectives()) { if (!pred(o)) continue; int d = dist(i, o); if (d < bd) { bd = d; b = o; } }
  return b;
}
static int nearestObj(int i) { return nearestObj(i, [](int) { return true; }); }
static std::vector<UP> myFarp(const std::string& side) { std::vector<UP> v; for (auto& u : unitsOf(side)) if (u->type->farp && farpReady(*u)) v.push_back(u); return v; }
static bool east(const std::string& side) { return !S->scen->dropEdge.empty() ? S->scen->dropEdge.at(side) > 0 : side != S->scen->player; }
// flow field: what it costs a running gear to reach the nearest objective the side does not hold yet
// (rebuilt every turn, so it routes around blown bridges and known minefields to the fords and lanes)
struct Flow { int turn = -1; std::string side; std::map<std::string, std::vector<float>> m; };
static Flow FLOW;
struct Heap {
  std::vector<std::pair<double, int>> a;
  void push(double k, int v) { a.push_back({k, v}); size_t i = a.size() - 1; while (i > 0) { size_t p = (i - 1) >> 1; if (a[p].first <= a[i].first) break; std::swap(a[p], a[i]); i = p; } }
  std::pair<double, int> pop() {
    auto t = a[0]; auto l = a.back(); a.pop_back();
    if (!a.empty()) { a[0] = l; size_t i = 0; for (;;) { size_t x = 2 * i + 1, y = x + 1, m = i; if (x < a.size() && a[x].first < a[m].first) m = x; if (y < a.size() && a[y].first < a[m].first) m = y; if (m == i) break; std::swap(a[m], a[i]); i = m; } }
    return t;
  }
  size_t size() const { return a.size(); }
};
const std::vector<float>& flow(const Unit& u, const std::string& side) {
  const Type& T = *u.type; std::string key = T.mob + (T.amph ? "a" : "");
  if (FLOW.turn != S->turn || FLOW.side != side) { FLOW = Flow(); FLOW.turn = S->turn; FLOW.side = side; }
  auto it = FLOW.m.find(key);
  if (it != FLOW.m.end()) return it->second;
  std::vector<float> d(N, 1e6f); Heap h;
  for (int o : objectives()) if (S->hex[o].obj->owner != side) { d[o] = 0; h.push(0, o); }
  while (h.size()) {
    auto [c, i] = h.pop();
    if (c > d[i]) continue;
    for (int j : nb(i)) {
      double k = stepCost(T, j, i, side);
      if (!std::isfinite(k)) continue;
      if (c + k < d[j]) { d[j] = (float)(c + k); h.push(d[j], j); }
    }
  }
  return FLOW.m[key] = d;
}

static void act(std::function<void()> f) { beginAction(); f(); }
static const Action* find(const std::vector<Action>& A, const char* id) { for (auto& a : A) if (a.id == id) return &a; return nullptr; }

static bool maybeSupply(Unit& u) {
  auto A = actions(u);
  if (find(A, "resupply") && (u.ammo <= u.type->ammo / 3 || u.mines < u.type->mines)) { act([&] { doAction(u, "resupply", -1); }); yield("supply"); return true; }
  if (find(A, "reinforce") && u.str <= 5) { act([&] { doAction(u, "reinforce", -1); }); yield("supply"); return true; }
  return false;
}
static bool airDefence(Unit& u, const std::string&) {
  Best b = bestTarget(u);
  if (b.t) { act([&] { attack(u, *b.t); }); yield("attack"); return true; }
  return maybeSupply(u);
}
static bool artillery(Unit& u, const std::string& side) {
  Best b = bestTarget(u);
  if (b.t && b.s > 0.5) { act([&] { attack(u, *b.t); }); yield("fire"); return true; }
  bool near = false; for (auto& e : enemiesSeen(side)) if (!e->type->isAir && dist(e->idx, u.idx) <= 2) near = true;
  if (near && canMove(u)) {  // pull back from the front
    Reach r = reach(u);
    int best = -1; double bs = -1e9;
    for (int i : r.order) { const Node* n = r.get(i); if (n->pass || i == u.idx) continue; double s = 0; for (auto& e : enemiesSeen(side)) s += std::min(6, dist(e->idx, i)); if (s > bs) { bs = s; best = i; } }
    if (best >= 0) { act([&] { move(u, best); }); yield("move"); return true; }
  }
  return maybeSupply(u);
}
static bool drone(Unit& u, const std::string&) {
  Unit* best = nullptr; double bs = 1;
  for (auto& t : targets(u)) { double s = predict(u, *t).kill * (t->type->cost / 10) * prio(*t); if (s > bs) { bs = s; best = t.get(); } }
  if (best) { act([&] { attack(u, *best); }); yield("drone"); return true; }
  return maybeSupply(u);
}
static bool remoteMines(Unit& u, const std::string& side) {
  auto A = actions(u); const Action* a = find(A, "rmines");
  if (!a) return maybeSupply(u);
  std::vector<UP> foes;
  for (auto& e : enemiesSeen(side)) { if (e->type->isAir) continue; bool nearOwn = false; for (int o : objectives()) if (S->hex[o].obj->owner == side && dist(o, e->idx) <= 4) nearOwn = true; if (nearOwn) foes.push_back(e); }
  int best = -1; double bs = 0;
  for (int i : a->hexes) {
    double s = 0;
    for (auto& e : foes) {
      int d = dist(e->idx, i);
      if (d != 1) continue;
      int o = nearestObj(e->idx, [&](int k) { return S->hex[k].obj->owner == side; });
      if (o >= 0 && dist(i, o) < dist(e->idx, o)) s += 2 + (S->hex[i].road ? 1 : 0);
    }
    if (s > bs) { bs = s; best = i; }
  }
  if (best >= 0) { act([&] { doAction(u, "rmines", best); }); yield("mines"); return true; }
  return false;
}
static bool engineer(Unit& u, const std::string& side, const AiCfg& cfg) {
  auto A = actions(u);
  std::vector<UP> foes; for (auto& e : enemiesSeen(side)) if (!e->type->isAir) foes.push_back(e);
  // blow a bridge when the enemy comes close
  const Action* dem = find(A, "demolish");
  if (dem && cfg.posture == "defend") {
    for (int i : dem->hexes) {
      bool close = false; for (auto& e : foes) if (dist(e->idx, i) <= 4) close = true;
      if (close && S->hex[i].bridge == "fixed") { act([&] { doAction(u, "demolish", i); }); yield("blow"); return true; }
    }
    return false;  // stay by the bridge
  }
  const Action* clr = find(A, "clear");
  if (clr) { int h0 = clr->hexes[0]; act([&] { doAction(u, "clear", h0); }); yield("clear"); return true; }
  const Action* br = find(A, "bridge");
  if (br && cfg.posture == "attack") {
    int o = nearestObj(u.idx, [&](int k) { return S->hex[k].obj->owner != side; });
    std::vector<int> hs = br->hexes; std::stable_sort(hs.begin(), hs.end(), [&](int a, int b) { return dist(a, o) < dist(b, o); });
    int tgt = hs[0];
    act([&] { doAction(u, "bridge", tgt); }); yield("bridge"); return true;
  }
  const Action* mn = find(A, "mines");
  if (mn && cfg.posture == "defend") {
    int best = -1; double bs = 0;
    for (int i : mn->hexes) {
      const Hex& h = S->hex[i];
      bool byRiver = false; for (int j : nb(i)) if (S->hex[j].river) byRiver = true;
      double s = (h.road ? 2 : 0) + (byRiver ? 2 : 0);
      int o = nearestObj(i, [&](int k) { return S->hex[k].obj->owner == side; });
      if (o >= 0 && dist(i, o) <= 2) s += 1.5;
      if (S->hex[i].obj) s = 0;
      if (s > bs) { bs = s; best = i; }
    }
    if (best >= 0) { act([&] { doAction(u, "mines", best); }); yield("mines"); return true; }
  }
  if (!canMove(u)) return false;
  // move: minelayers walk to the crossings, bridge layers and clearers follow the attack
  Reach r = reach(u);
  int goal;
  if (cfg.posture == "attack") goal = nearestObj(u.idx, [&](int k) { return S->hex[k].obj->owner != side; });
  else if (u.type->mineLay && u.mines > 0) {
    // the river bank hex nearest to an own objective that has no mines yet
    int gb = -1, gd = (int)1e9;
    for (int i = 0; i < N; i++) {
      const Hex& h = S->hex[i];
      bool bank = false; for (int j : nb(i)) if (S->hex[j].river) bank = true;
      if (h.river || h.mine || h.t == "water" || !bank) continue;
      int o = nearestObj(i, [&](int k) { return S->hex[k].obj->owner == side; });
      if (o < 0 || dist(i, o) > 4) continue;
      if (east(side) ? col(i) < col(o) - 4 : col(i) > col(o) + 4) continue;
      int d = dist(u.idx, i);
      if (d < gd) { gd = d; gb = i; }
    }
    goal = gb;
  } else return false;
  if (goal < 0) return false;
  const std::vector<float>* F = cfg.posture == "attack" ? &flow(u, side) : nullptr;
  auto dd = [&](int i) { return F && (*F)[i] < 1e6 ? (double)(*F)[i] : dist(i, goal) + (S->hex[i].river ? 3 : 0); };
  int best = -1; double bs = dd(u.idx);
  for (int i : r.order) { const Node* n = r.get(i); if (n->pass || i == u.idx) continue; double d = dd(i); if (d < bs) { bs = d; best = i; } }
  if (best >= 0) { act([&] { move(u, best); }); yield("move"); return true; }
  return false;
}
static double minFarpDist(const std::vector<UP>& farps, int i) { double m = INFINITY; for (auto& f : farps) m = std::min(m, (double)dist(f->idx, i)); return m; }
static bool goRearm(Unit& u, const std::string& side) {
  auto farps = myFarp(side);
  if (farps.empty()) return false;
  if (farpNear(u)) { auto A = actions(u); if (find(A, "rearm")) { act([&] { doAction(u, "rearm", -1); }); yield("rearm"); return true; } return false; }
  if (!canMove(u)) return false;
  Reach r = reach(u);
  int best = -1; double bs = 1e9;
  for (int i : r.order) {
    const Node* n = r.get(i); if (n->pass) continue;
    double s = minFarpDist(farps, i) * 3 + threat(side, i, 1.4) * 4;
    if (s < bs) { bs = s; best = i; }
  }
  if (best >= 0 && best != u.idx) { act([&] { move(u, best); }); yield("move"); }
  if (alive(u) && farpNear(u)) { auto A = actions(u); if (find(A, "rearm")) { act([&] { doAction(u, "rearm", -1); }); yield("rearm"); } }
  return true;
}
static bool uav(Unit& u, const std::string& side) {
  auto farps = myFarp(side);
  double fd = !farps.empty() ? minFarpDist(farps, u.idx) : 99;
  if ((u.fuel <= fd + 3 || u.str <= 4) && !farps.empty()) return goRearm(u, side);
  if (!canMove(u)) return false;
  // look where the enemy is (or should be), but stay out of known air-defence reach
  auto& mem = S->mem[side];
  double tx, ty;
  if (!mem.empty()) { double sx = 0, sy = 0; for (auto& [id, m] : mem) { sx += col(m.idx); sy += row(m.idx); } tx = sx / mem.size(); ty = sy / mem.size(); }
  else { int o = objectives()[0]; tx = east(side) ? 6 : W - 6; ty = row(o); }
  Reach r = reach(u);
  int best = u.idx; double bs = -1e9;
  for (int i : r.order) {
    const Node* n = r.get(i); if (n->pass) continue;
    double left = u.fuel - n->cost;
    double back = !farps.empty() ? minFarpDist(farps, i) : 0;
    if (left < back + 2) continue;
    double s = -std::hypot(col(i) - tx, row(i) - ty) * 0.6 - threat(side, i, 3) * 12;
    if (s > bs) { bs = s; best = i; }
  }
  if (best != u.idx) { act([&] { move(u, best); }); yield("move"); return true; }
  return false;
}
static bool heli(Unit& u, const std::string& side, const AiCfg&) {
  if (u.grounded || u.landed) return false;
  if (u.type->cap) return false;  // transport helicopters are left to the player
  auto farps = myFarp(side);
  auto fdist = [&](int i) { return !farps.empty() ? minFarpDist(farps, i) : 0.0; };
  if (u.ammo <= 0 || u.fuel < fdist(u.idx) + 5 || u.str <= 4) return goRearm(u, side);
  // the best place to pop up and fire from
  Reach r = reach(u);
  int bi = -1; Unit* bt = nullptr; double bs = 1.5;
  for (int i : r.order) {
    const Node* n = r.get(i); if (n->pass) continue;
    if (u.fuel - n->cost < fdist(i) + 3) continue;
    double risk = threat(side, i, 1.4);
    asIf(u, i, [&] {
      for (auto& t : enemiesSeen(side)) {
        if (!canAttack(u, *t)) continue;
        double s = attackScore(u, *t) - risk * (u.type->cost / 10) * 0.9;
        if (s > bs) { bs = s; bi = i; bt = t.get(); }
      }
    });
  }
  if (bt) {
    if (bi != u.idx) { act([&] { move(u, bi); }); yield("move"); }
    if (alive(u) && canAttack(u, *bt)) { act([&] { attack(u, *bt); }); yield("attack"); }
    // duck back into cover with what is left of the move
    if (alive(u) && canMove(u)) {
      Reach r2 = reach(u);
      int back = -1; double bb = threat(side, u.idx, 1.4) * 5 + fdist(u.idx) * 0.3;
      for (int i : r2.order) { const Node* n = r2.get(i); if (n->pass) continue; double s = threat(side, i, 1.4) * 5 + fdist(i) * 0.3; if (s < bb - 0.2) { bb = s; back = i; } }
      if (back >= 0) { act([&] { move(u, back); }); yield("move"); }
    }
    return true;
  }
  // nothing worth the risk: wait near the FARP
  if (u.fuel < (u.type->fuel * 2) / 3) return goRearm(u, side);
  return false;
}
static bool maybeSupplyQuiet(Unit& u) {
  if (u.ammo <= 1 || (u.str <= 4 && S->sides[u.side].prestige > 60)) return maybeSupply(u);
  return false;
}
static bool ground(Unit& u, const std::string& side, const AiCfg& cfg) {
  if (maybeSupplyQuiet(u)) return true;
  // first choice: shoot from where we stand if it pays
  Best here = bestTarget(u);
  bool attackPosture = cfg.posture == "attack";
  // the hex this unit guards (or wants), and how far it may stray
  int anc = anchor[u.id], leash = 3;
  std::vector<int> lost; for (int o : objectives()) if (S->hex[o].obj->owner != side && dist(o, u.idx) <= 5) lost.push_back(o);
  if (attackPosture) { anc = nearestObj(u.idx, [&](int k) { return S->hex[k].obj->owner != side; }); leash = 99; if (anc < 0) anc = u.idx; }
  else if (!lost.empty()) { std::stable_sort(lost.begin(), lost.end(), [&](int a, int b) { return dist(a, u.idx) < dist(b, u.idx); }); anc = lost[0]; leash = 6; }
  if (here.t && here.s > 3 && !attackPosture) { act([&] { attack(u, *here.t); }); yield("attack"); return true; }
  if (!canMove(u)) { if (here.t && here.s > 0) { act([&] { attack(u, *here.t); }); yield("attack"); } return true; }
  Reach r = reach(u);
  const std::vector<float>* F = attackPosture ? &flow(u, side) : nullptr;
  auto far = [&](int i) { return (*F)[i] >= 1e6 ? dist(i, anc) * 3.0 : (double)(*F)[i]; };
  double stay = posScore(u, u.idx, side) + std::min(2, u.entrench + 1) * 0.8 + (here.t ? here.s * 0.5 : 0) - (attackPosture ? far(u.idx) * 1.5 : 0);
  int bi = u.idx; double bsc = stay;
  for (int i : r.order) {
    const Node* n = r.get(i);
    if (n->pass || i == u.idx) continue;
    if (!attackPosture && dist(i, anc) > leash) continue;
    double s = posScore(u, i, side);
    const Hex& h = S->hex[i];
    if (h.obj && h.obj->owner != side) s += 12;
    if (attackPosture) s -= far(i) * 1.5;
    asIf(u, i, [&] {
      double ts = 0;
      for (auto& t : enemiesSeen(side)) { if (!canAttack(u, *t)) continue; double v = attackScore(u, *t); if (v > ts) ts = v; }
      s += ts * 0.5;
    });
    if (s > bsc + 0.5) { bi = i; bsc = s; }
  }
  if (bi != u.idx) { act([&] { move(u, bi); }); yield("move"); }
  if (alive(u)) {
    Best b = bestTarget(u);
    if (b.t && b.s > (attackPosture ? 0 : 0.5)) { act([&] { attack(u, *b.t); }); yield("attack"); }
    else if (!attackPosture && bi == u.idx && find(actions(u), "digin")) { act([&] { doAction(u, "digin", -1); }); yield("dig"); }
  }
  return true;
}

/* ---------- the plan for one turn ---------- */
static int order(const Unit& u) {
  const Type& T = *u.type;
  if (T.aaRange && T.air) return 0;
  if (T.uav) return 1;
  if (T.drone) return 2;
  if (T.ind) return 3;
  if (T.mineRemote) return 4;
  if (T.heli) return 5;
  if (T.engineer || T.mineLay || T.bridge || !T.clear.empty()) return 6;
  if (T.farp) return 9;
  return 7;
}
static void turn(std::string side) {
  AiCfg cfg; cfg.posture = "defend";
  auto it = S->scen->ai.find(side); if (it != S->scen->ai.end()) cfg = it->second;
  auto units = unitsOf(side);
  std::stable_sort(units.begin(), units.end(), [](const UP& a, const UP& b) { return order(*a) < order(*b); });
  for (auto& up : units) {
    Unit& u = *up;
    if (!alive(u) || S->over || S->side != side) continue;
    if (!anchor.count(u.id)) { int o = nearestObj(u.idx); anchor[u.id] = o >= 0 && dist(u.idx, o) <= 4 ? o : u.idx; }
    const Type& T = *u.type;
    if (T.farp) continue;
    if (T.heli) heli(u, side, cfg);
    else if (T.uav) uav(u, side);
    else if (T.drone) drone(u, side);
    else if (T.aaRange && T.air) airDefence(u, side);
    else if (T.ind) artillery(u, side);
    else if (T.mineRemote) remoteMines(u, side);
    else if (T.engineer || T.mineLay || T.bridge || !T.clear.empty()) engineer(u, side, cfg);
    else ground(u, side, cfg);
  }
}

/* ---------- driver used by the screen and by the tests ---------- */
static void stopWorker() {
  if (worker.joinable()) {
    { std::lock_guard<std::mutex> l(mx); quit = true; aiTurn = true; }
    cv.notify_all();
    worker.join();
  }
  quit = false; aiTurn = false; finished = true;
}
void start(const std::string& side) {
  stopWorker();
  finished = false; busy = true; aiTurn = false;
  worker = std::thread([side] {
    { std::unique_lock<std::mutex> l(mx); cv.wait(l, [] { return aiTurn || quit; }); if (quit) return; }
    try { turn(side); } catch (Stop&) {}
    std::lock_guard<std::mutex> l(mx); finished = true; aiTurn = false; cv.notify_all();
  });
}
// advance by one action; returns false when the turn is over
bool step() {
  if (finished) { if (worker.joinable()) worker.join(); busy = false; return false; }
  std::unique_lock<std::mutex> l(mx);
  aiTurn = true; cv.notify_all();
  cv.wait(l, [] { return !aiTurn; });
  if (finished) { l.unlock(); worker.join(); busy = false; return false; }
  return true;
}
void reset() { stopWorker(); busy = false; anchor.clear(); }
}  // namespace AI
}  // namespace AG
