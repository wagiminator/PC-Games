// AVIATION GENERAL (native): the rules (counterpart of js/rules.js; the comments are the browser version's)
#include "rules.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <sstream>
#include <unordered_map>

namespace AG {
/* ---------- random numbers ---------- */
namespace Rnd {
static std::mt19937 free(std::random_device{}());
static std::optional<Rng> seeded;
double random() { if (seeded) return (*seeded)(); return std::uniform_real_distribution<double>(0, 1)(free); }
void seed(std::optional<uint32_t> n) { if (n) seeded = Rng(*n); else seeded.reset(); }
int binom(int n, double p) { int k = 0; for (int i = 0; i < n; i++) if (random() < p) k++; return k; }
}  // namespace Rnd
using Rnd::random;
static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static double lerp(double a, double b, double t) { return a + (b - a) * t; }
template <class V, class T> static bool has(const V& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

namespace G {
State* S = nullptr;
int W = 0, H = 0, N = 0;
std::array<std::string, 2> SIDES = {"DE", "RU"};
static State state;

/* ======================= hex grid (flat-top, odd columns shifted down) ======================= */
static const int DIRS[6][3] = {{1, -1, 0}, {1, 0, -1}, {0, 1, -1}, {-1, 1, 0}, {-1, 0, 1}, {0, -1, 1}};
static std::vector<std::array<int, 3>> CUBE;
static std::vector<std::vector<int>> NB;
static std::array<int, 3> toCube(int c, int r) { int x = c, z = r - ((c - (c & 1)) >> 1); return {x, -x - z, z}; }
static int fromCube(int x, int z) { int c = x, r = z + ((x - (x & 1)) >> 1); return idx(c, r); }
static std::unordered_map<int, std::vector<int>> withinCache;
static void initGrid(int w, int h) {
  W = w; H = h; N = w * h; CUBE.clear(); NB.clear(); withinCache.clear();
  for (int i = 0; i < N; i++) CUBE.push_back(toCube(i % W, i / W));
  for (int i = 0; i < N; i++) {
    std::vector<int> v;
    for (auto& d : DIRS) { int j = fromCube(CUBE[i][0] + d[0], CUBE[i][2] + d[2]); if (j >= 0) v.push_back(j); }
    NB.push_back(v);
  }
}
const std::vector<int>& nb(int i) { return NB[i]; }
int dist(int a, int b) {
  auto& p = CUBE[a]; auto& q = CUBE[b];
  return std::max({std::abs(p[0] - q[0]), std::abs(p[1] - q[1]), std::abs(p[2] - q[2])});
}
static double jsRound(double v) { return std::floor(v + 0.5); }
static int cubeRound(double x, double y, double z) {
  double rx = jsRound(x), ry = jsRound(y), rz = jsRound(z);
  double dx = std::fabs(rx - x), dy = std::fabs(ry - y), dz = std::fabs(rz - z);
  if (dx > dy && dx > dz) rx = -ry - rz; else if (dy > dz) ry = -rx - rz; else rz = -rx - ry;
  return fromCube((int)rx, (int)rz);
}
// the hexes on a straight line; eps nudges the line to one side of exact hex corners
std::vector<int> line(int a, int b, double eps) {
  int n = dist(a, b); auto& p = CUBE[a]; auto& q = CUBE[b]; std::vector<int> out;
  for (int k = 0; k <= n; k++) {
    double t = n ? (double)k / n : 0;
    out.push_back(cubeRound(lerp(p[0] + eps, q[0] + eps, t), lerp(p[1] + eps * 2, q[1] + eps * 2, t), lerp(p[2] - eps * 3, q[2] - eps * 3, t)));
  }
  return out;
}
const std::vector<int>& within(int i, int r) {
  int key = i * 32 + r;
  auto it = withinCache.find(key);
  if (it != withinCache.end()) return it->second;
  std::vector<int> v;
  int x = CUBE[i][0], z = CUBE[i][2];
  for (int dx = -r; dx <= r; dx++)
    for (int dz = std::max(-r, -dx - r); dz <= std::min(r, -dx + r); dz++) { int j = fromCube(x + dx, z + dz); if (j >= 0) v.push_back(j); }
  return withinCache[key] = v;
}

/* ======================= terrain ======================= */
std::map<std::string, Ter> TER = {
  {"clear", {"Open ground", 0, false}}, {"forest", {"Forest", 1, true}}, {"town", {"Town", 1, true}}, {"city", {"City", 2, true}},
  {"swamp", {"Swamp", 0, false}}, {"mountain", {"Rocky heights", 0, false}}, {"water", {"Lake", 0, false}},
};
// mobility class per terrain and running gear
static std::string MOB(const std::string& t, const std::string& mob) {
  static const std::map<std::string, std::array<const char*, 3>> M = {
    {"clear", {"go", "go", "go"}}, {"forest", {"nogo", "slow", "go"}}, {"town", {"slow", "go", "go"}}, {"city", {"slow", "slow", "go"}},
    {"swamp", {"slow", "nogo", "slow"}}, {"mountain", {"nogo", "nogo", "slow"}}, {"water", {"nogo", "nogo", "nogo"}},
  };
  auto& r = M.at(t); return mob == "track" ? r[0] : mob == "wheel" ? r[1] : r[2];
}
static int RANK(const std::string& c) { return c == "go" ? 0 : c == "slow" ? 1 : c == "swim" ? 2 : 3; }
static std::string worse(const std::string& a, const std::string& b) { return RANK(a) >= RANK(b) ? a : b; }
bool isClose(int i) { const Hex& h = S->hex[i]; return !h.river && TER.at(h.t).close; }
std::string terName(int i) {
  const Hex& h = S->hex[i];
  if (!h.bridge.empty()) return h.bridge == "assault" ? "Assault bridge" : "Bridge";
  if (h.ford) return "Ford";
  if (h.river) return "River";
  return TER.at(h.t).name;
}
bool roadLink(int a, int b) { return S->links.count(a < b ? std::make_pair(a, b) : std::make_pair(b, a)) > 0; }
std::string enemyOf(const std::string& side) { return side == SIDES[0] ? SIDES[1] : SIDES[0]; }
static bool knownMine(const Hex& h, const std::string& side) { return h.mine && h.mine->side != side && h.mine->known.count(side); }

// the mobility class of a hex for a running gear, without road or slope (for the overlay)
std::string baseClass(const Type& T, int i, const std::string& side) {
  if (T.isAir) return "go";
  const Hex& h = S->hex[i]; const std::string& mob = T.mob;
  std::string c;
  if (!h.bridge.empty()) c = "go";
  else if (h.river) c = h.ford ? "slow" : T.amph ? "slow" : mob == "foot" ? "swim" : "nogo";
  else if (h.t == "water") c = T.amph ? "slow" : "nogo";
  else c = MOB(h.t, mob);
  if (h.t == "forest" && mob == "track" && h.road && !h.river) c = "slow";  // a forest road
  if (knownMine(h, side)) c = worse(c, h.mine->lane ? "slow" : mob == "foot" ? "slow" : "nogo");
  return c;
}
// the cost of one step; Infinity for No Go
double stepCost(const Type& T, int from, int to, const std::string& side) {
  if (T.isAir) return 1;
  std::string c = baseClass(T, to, side);
  if (c == "nogo") return INFINITY;
  bool road = from >= 0 && roadLink(from, to) && T.mob != "foot";
  const Hex& h = S->hex[to];
  if (T.mob == "track" && h.t == "forest" && !h.river && !road) return INFINITY;
  bool mined = knownMine(h, side);
  if (road && !mined && c != "swim") return 0.75;
  if (T.mob == "wheel" && from >= 0 && elev(to) > elev(from)) c = worse(c, "slow");
  return c == "go" ? 1 : c == "slow" ? 2 : c == "swim" ? T.move : INFINITY;
}

/* ======================= units ======================= */
bool alive(const Unit& u) { return u.alive && !u.reserve && u.idx >= 0 && !u.cargoOf; }
std::vector<UP> unitsOf(const std::string& side) { std::vector<UP> v; for (auto& u : S->units) if (u->side == side && alive(*u)) v.push_back(u); return v; }
Unit* at(int i, bool air) { for (auto& u : S->units) if (alive(*u) && u->idx == i && u->type->isAir == air) return u.get(); return nullptr; }
Unit* byId(int id) { for (auto& u : S->units) if (u->id == id) return u.get(); return nullptr; }
UP sharedOf(const Unit* p) { for (auto& u : S->units) if (u.get() == p) return u; return nullptr; }
int stars(const Unit& u) { return std::min(3, u.exp / 100); }
bool isFlying(const Unit& u) { return u.type->isAir && !u.landed; }
double value(const Unit& u) { return u.type->cost * u.str / 10; }
// H_POP: a helicopter popping up over the trees to fire
const double H_EYE = 0.6, H_HELO = 1.4, H_POP = 2.2, H_UAV = 3.0, H_PLANE = 6;
double eyeH(const Unit& u) { return isFlying(u) ? (u.type->uav ? H_UAV : H_HELO) : H_EYE; }
double airH(const Unit& u) { return u.type->uav ? H_UAV : u.type->heli ? H_HELO : H_PLANE; }

Unit* newUnit(const std::string& type, const std::string& side, int i, int str, int exp, int entrench, bool reserve, const std::string& name) {
  const Type& T = TYPES.at(type);
  auto u = std::make_shared<Unit>();
  u->id = S->nextId++; u->type = &T; u->tid = type; u->side = side; u->idx = i; u->str = str ? str : 10;
  u->ammo = T.ammo; u->aam = (int)T.aam; u->fuel = T.fuel; u->mines = T.mines; u->carry = T.bridge; u->exp = exp;
  u->entrench = entrench; u->reserve = reserve; u->name = name;
  S->units.push_back(u);
  return u.get();
}

/* ======================= events (read by the screens) ======================= */
// priv: a private action (laying mines, landing at a FARP …) that the player only learns about if he sees the unit
void log(const std::string& s, const std::string& col, bool priv) {
  Unit* a = S->actor; const std::string& me = S->scen->player;
  bool hidden = priv && a && a->side != me && !(S->spot.count(me) && S->spot[me].count(a->id));
  S->log.push_back({s, col.empty() ? "#d8dee6" : col, S->half, hidden});
  if (S->log.size() > 200) S->log.erase(S->log.begin());
}
void beginAction() { S->ev.clear(); S->clk = 0; S->actor = nullptr; }
static void ev(Ev e, bool atSet = false) { if (!atSet) e.at = S->clk; S->ev.push_back(std::move(e)); }
// sounds are events too, so the screen can keep hidden enemies quiet
static void sfx(const std::string& name) { Ev e; e.type = "sfx"; e.name = name; e.u = S->actor ? S->actor->id : 0; ev(e); }
static void tick(double s) { S->clk += s; }
static Ev E(const char* type) { Ev e; e.type = type; return e; }

/* ======================= setup ======================= */
State* setup(const Scenario& scen) {
  state = State(); S = &state;
  S->scen = &scen; S->maxTurn = scen.maxTurn; S->side = scen.first; S->first = scen.first;
  SIDES = scen.sides;
  initGrid(scen.W, scen.H);
  scen.build(*S);
  for (auto& sd : SIDES) {
    SideState st; auto it = scen.prestige.find(sd); st.prestige = it != scen.prestige.end() ? it->second : 0; st.ai = sd != scen.player;
    S->sides[sd] = st; S->mem[sd].clear();
  }
  updateVis();
  log(scen.title + " – turn 1 of " + std::to_string(S->maxTurn), "#ffffff");
  return S;
}

/* ======================= line of sight and spotting ======================= */
static bool blocked(const std::vector<int>& path, double ha, double hb, int a, int b) {
  size_t n = path.size() - 1;
  double e0 = elev(a) + ha, e1 = elev(b) + hb;
  for (size_t k = 1; k < n; k++) {
    int x = path[k]; if (x < 0) continue;  // a nudged line may graze the map edge
    const Hex& h = S->hex[x];
    double hx = h.e + (h.river ? 0 : TER.at(h.t).obst);
    if (hx >= e0 + (e1 - e0) * ((double)k / n) - 1e-9) return true;
  }
  return false;
}
bool los(int a, int b, double ha, double hb) {
  if (a == b || dist(a, b) <= 1) return true;
  return !blocked(line(a, b, 1e-6), ha, hb, a, b) || !blocked(line(a, b, -1e-6), ha, hb, a, b);
}
static bool adjacentTo(int i, const std::string& side) { for (int j : NB[i]) { Unit* g = at(j, false); if (g && g->side == side) return true; } return false; }

const int RECON_STEALTH = 2;      // how close an enemy on the ground must be to spot a reconnaissance vehicle
const int RECON_STEALTH_AIR = 3;  // UAVs and helicopters spot it from a little further
void updateVis() {
  for (auto& side : SIDES) {
    std::vector<uint8_t> vis(N, 0); auto own = unitsOf(side);
    for (auto& o : own) {
      double eye = eyeH(*o); int r = (int)o->type->sight + (!isFlying(*o) && elev(o->idx) >= 2 ? 1 : 0);
      for (int j : within(o->idx, r)) if (!vis[j] && los(o->idx, j, eye, H_EYE)) vis[j] = 1;
    }
    S->vis[side] = vis;
    std::set<int> spot;
    for (auto& e : S->units) {
      if (e->side == side || !alive(*e)) continue;
      bool seen = false;
      if (isFlying(*e)) {
        for (auto& o : own) {
          double r = isFlying(*o) ? o->type->sight : o->type->airSight;
          if (dist(o->idx, e->idx) <= r && los(o->idx, e->idx, eyeH(*o), airH(*e))) { seen = true; break; }
        }
      } else if (vis[e->idx]) seen = !isClose(e->idx) || adjacentTo(e->idx, side) || e->revealed >= S->half;
      if (e->revealed >= S->half && !seen && !e->type->isAir) seen = vis[e->idx] == 1;
      // reconnaissance vehicles move under cover: spotted only from close by, unless they have just fired
      if (seen && e->type->recon && !e->type->isAir && !(e->revealed >= S->half)) {
        seen = false;
        for (auto& o : own) if (dist(o->idx, e->idx) <= (isFlying(*o) ? RECON_STEALTH_AIR : RECON_STEALTH) && los(o->idx, e->idx, eyeH(*o), H_EYE)) { seen = true; break; }
      }
      if (seen) { spot.insert(e->id); S->mem[side][e->id] = {e->idx, e->tid, S->half}; }
    }
    auto& mem = S->mem[side];
    for (auto it = mem.begin(); it != mem.end();) { Unit* u = byId(it->first); if (!u || !u->alive || S->half - it->second.half > 6) it = mem.erase(it); else ++it; }
    S->spot[side] = spot;
    // mines: engineers and reconnaissance find them next door, UAVs from above
    for (auto& o : own) {
      bool finder = o->type->engineer || o->type->recon || !o->type->clear.empty();
      if (!finder) continue;
      int r = o->type->uav ? (int)std::min(3.0, o->type->sight) : 1;
      for (int j : within(o->idx, r)) {
        auto& m = S->hex[j].mine;
        if (m && m->side != side && !m->known.count(side) && los(o->idx, j, eyeH(*o), 0.2)) { m->known.insert(side); if (side == S->scen->player) log("Minefield detected.", "#ffd36a"); }
      }
    }
  }
}
bool spotted(const std::string& side, const Unit& u) { return S->spot[side].count(u.id) > 0; }
std::vector<UP> enemiesSeen(const std::string& side) { std::vector<UP> v; for (auto& e : S->units) if (e->side != side && alive(*e) && S->spot[side].count(e->id)) v.push_back(e); return v; }

/* ======================= movement ======================= */
bool canMove(const Unit& u) {
  if (!alive(u) || u.grounded || u.landed) return false;
  if (u.type->isAir) return !u.attackedNoMove && mpLeft(u) > 0;
  return !u.moved && !u.attacked && mpLeft(u) > 0;
}
// reconnaissance vehicles move in steps, like helicopters and UAVs, until their move is used up
bool stepwise(const Type& T) { return T.recon && !T.isAir; }
double mpLeft(const Unit& u) {
  if (u.type->isAir) return std::max(0.0, std::min(u.type->move - u.mpUsed, u.fuel));
  if (u.moved) return 0;
  return stepwise(*u.type) ? std::max(0.0, u.type->move - u.mpUsed) : u.type->move;
}
static void airRoutes(Unit& u, Reach& best, double budget);
// Dijkstra over the hexes this unit can reach; ZOC stops ground units next to known enemies
Reach reach(Unit& u) {
  const std::string& side = u.side; const Type& T = *u.type; double budget = mpLeft(u);
  Reach best; best.set(u.idx, {0, -1, false});
  if (budget <= 0) return best;
  std::set<int> enemyG, zoc, enemyA;
  for (auto& e : enemiesSeen(side)) {
    if (!e->type->isAir) { enemyG.insert(e->idx); for (int j : NB[e->idx]) zoc.insert(j); }
    else enemyA.insert(e->idx);
  }
  std::vector<int> open{u.idx};
  while (!open.empty()) {
    size_t bi = 0;
    for (size_t k = 1; k < open.size(); k++) if (best.get(open[k])->cost < best.get(open[bi])->cost) bi = k;
    int cur = open[bi]; open.erase(open.begin() + bi);
    Node cn = *best.get(cur);
    if (!T.isAir && cur != u.idx && zoc.count(cur)) continue;
    for (int nx : NB[cur]) {
      if (T.isAir ? enemyA.count(nx) : enemyG.count(nx)) continue;
      double c = stepCost(T, cur, nx, side);
      if (!std::isfinite(c)) continue;
      double tot = cn.cost + c;
      if (tot > budget + 1e-9) continue;
      if (T.mob == "foot" && c >= T.move && cur != u.idx) continue;  // swimming takes the whole move
      Node* old = best.get(nx);
      bool slow = cn.slow || (c == 2 && !T.isAir);
      if (!old || tot < old->cost - 1e-9) { best.set(nx, {tot, cur, slow}); open.push_back(nx); }
    }
  }
  // helicopters and drones fly around known air defence where their move allows it
  if (T.isAir) airRoutes(u, best, budget);
  // only hexes with a free slot are destinations; a hex with an enemy the side has not seen counts as free –
  // the unit sets off towards it and is stopped in front of it (otherwise the map would give the enemy away)
  for (int i : best.order) {
    if (i == u.idx) continue;
    Unit* o = at(i, T.isAir);
    if (o && (o->side == side || S->spot[side].count(o->id))) best.get(i)->pass = true;
  }
  return best;
}
// the route to every hex in reach that passes least known air defence (then the shortest of those):
// a search over (hex, hexes flown), as every hex costs one point of the move
static void airRoutes(Unit& u, Reach& best, double budget) {
  const std::string& side = u.side; double Hh = airH(u); std::map<int, double> thr;
  bool any = false;
  for (int i : best.order) { double t = threat(side, i, Hh); thr[i] = t; if (t > 0) any = true; }
  if (!any) return;  // nothing known to avoid: the shortest routes stand
  using SP = std::shared_ptr<RouteStep>;
  std::vector<int> fOrder; std::map<int, SP> final;
  std::vector<std::pair<int, SP>> layer{{u.idx, std::make_shared<RouteStep>(RouteStep{0, u.idx, nullptr, 0})}};
  for (int k = 1; k <= budget; k++) {
    std::vector<std::pair<int, SP>> next; std::map<int, size_t> pos;
    for (auto& [li, st] : layer) for (int nx : NB[st->i]) {
      if (!best.has(nx) || nx == u.idx) continue;
      double c = st->c + thr[nx] * 100 + 1;
      auto it = pos.find(nx);
      if (it == pos.end()) { pos[nx] = next.size(); next.push_back({nx, std::make_shared<RouteStep>(RouteStep{c, nx, st, k})}); }
      else if (c < next[it->second].second->c) next[it->second].second = std::make_shared<RouteStep>(RouteStep{c, nx, st, k});
    }
    for (auto& [i, st] : next) { auto it = final.find(i); if (it == final.end()) { fOrder.push_back(i); final[i] = st; } else if (st->c < it->second->c) it->second = st; }
    layer = next;
  }
  for (int i : fOrder) { Node* n = best.get(i); n->route = final[i]; n->cost = final[i]->k; }
}
std::vector<int> pathTo(const Reach& r, int i) {
  const Node* n = r.get(i);
  std::vector<int> p;
  if (n && n->route) { for (auto st = n->route; st; st = st->from) p.insert(p.begin(), st->i); return p; }
  for (int k = i; k >= 0; k = r.get(k)->prev) p.insert(p.begin(), k);
  return p;
}

static void capture(Unit& u) {
  Hex& h = S->hex[u.idx];
  if (!h.obj || u.type->isAir || h.obj->owner == u.side) return;
  h.obj->owner = u.side;
  auto& sd = S->sides[u.side];
  if (!sd.captured.count(u.idx)) { sd.captured.insert(u.idx); sd.prestige += 60; }
  log(NATIONS.at(u.side).name + " takes " + h.obj->name + ".", NATIONS.at(u.side).col);
  Ev e = E("flag"); e.at = 0; e.i = u.idx; ev(e, true);
}
static void mineStrike(Unit& u, int i) {
  S->hex[i].mine->known.insert(u.side);
  int d = u.type->armor ? Rnd::randi(2, 4) : Rnd::randi(1, 2);
  { Ev e = E("boom"); e.i = i; e.size = 0.8; ev(e); }
  log(u.type->name + " runs into a minefield: −" + std::to_string(d) + ".", "#ff8a6a");
  sfx("mine");
  damage(u, d);
}

bool move(Unit& u, int dest) {
  S->actor = &u;
  Reach r = reach(u);
  const Node* node = r.get(dest);
  if (!node || node->pass || dest == u.idx) return false;
  auto path = pathTo(r, dest);
  std::set<int> known = S->spot[u.side];
  std::vector<int> done{path[0]};
  bool stopped = false;
  u.entrench = 0; u.dug = false;
  for (size_t k = 1; k < path.size() && u.alive; k++) {
    int nx = path[k];
    if (!u.type->isAir) {
      Unit* hid = at(nx, false);
      if (hid && hid->side != u.side) {  // ambush: a hidden enemy is in the way
        hid->revealed = std::max(hid->revealed, S->half);
        log(u.type->name + " is stopped by a hidden " + hid->type->name + "!", "#ffb36a");
        stopped = true; break;
      }
    }
    double c = stepCost(*u.type, path[k - 1], nx, u.side);
    u.idx = nx; done.push_back(nx);
    if (u.type->isAir) { u.mpUsed += 1; u.fuel -= 1; } else u.mpUsed += c;
    tick(0.13);
    if (u.type->isAir) {
      adReact(u, nx);
      if (!u.alive) break;
    } else {
      auto& m = S->hex[nx].mine;
      if (m && m->side != u.side && !m->lane) {
        if (!m->known.count(u.side)) { mineStrike(u, nx); stopped = true; }
        else if (u.type->mob == "foot") { damage(u, 1); log(u.type->name + " crosses a minefield on foot: −1.", "#ff8a6a"); }
        if (!u.alive) break;
      }
      capture(u);
      if (!stopped && k < path.size() - 1) {
        updateVis();
        for (int j : NB[nx]) {
          Unit* e = at(j, false);
          if (e && e->side != u.side && !known.count(e->id) && S->spot[u.side].count(e->id)) { stopped = true; log(u.type->name + " makes contact and halts.", "#ffb36a"); break; }
        }
      }
    }
    if (stopped) break;
  }
  // a stop before the planned hex may leave the unit on an occupied hex: step back
  if (u.alive && at(u.idx, u.type->isAir) != &u) {
    auto occupied = [&] { for (auto& o : S->units) if (o.get() != &u && alive(*o) && o->idx == u.idx && o->type->isAir == u.type->isAir) return true; return false; };
    while (done.size() > 1 && occupied()) { done.pop_back(); u.idx = done.back(); }
  }
  // a stop (ambush, contact, mines) ends the move; a recon vehicle may otherwise go on with what is left,
  // unless it now stands in a firefight: a known enemy ground unit right next to it
  if (!u.type->isAir && u.alive && stepwise(*u.type) && !stopped && mpLeft(u) > 0) {
    bool contact = false;
    for (int j : NB[u.idx]) for (auto& e : S->units) if (alive(*e) && e->idx == j && e->side != u.side && !e->type->isAir && S->spot[u.side].count(e->id)) contact = true;
    if (contact) { stopped = true; log(u.type->name + " is in contact with the enemy and stops.", "#ffb36a"); }
  }
  if (!u.type->isAir && (stopped || !stepwise(*u.type) || mpLeft(u) <= 0)) u.moved = true;
  u.still = false;
  { Ev e = E("move"); e.u = u.id; e.path = done; e.at = 0; e.dur = (done.size() - 1) * 0.13; ev(e, true); }
  updateVis();
  checkOver();
  return true;
}

/* ======================= combat ======================= */
double hitProb(double d) { return clampd(0.3 + 0.045 * d, 0.04, 0.9); }
static bool airTarget(const Unit& t) { return isFlying(t); }
double atkValue(const Type& T, const Unit& t) { return airTarget(t) ? T.air : t.type->armor ? T.hard : T.soft; }
static double defValue(const Unit& t, const Unit* att, bool indirect) {
  double d = airTarget(t) ? t.type->airDef : t.type->isAir ? t.type->airDef - 6 : t.type->def;
  d += stars(t);
  if (!t.type->isAir) {
    d += t.entrench;
    const Hex& h = S->hex[t.idx];
    // in close terrain infantry finds the most cover; a vehicle with its squad dismounted around it finds more than a tank
    if (!h.river && TER.at(h.t).close) {
      int f = h.t == "forest" ? 0 : h.t == "town" ? 1 : 2;
      static const int INF[3] = {2, 3, 4}, SQ[3] = {2, 2, 3}, VEH[3] = {1, 1, 2};
      d += !t.type->armor ? INF[f] : t.type->squad ? SQ[f] : VEH[f];
    }
    if (att && !att->type->isAir && !indirect && elev(t.idx) > elev(att->idx)) d += 1;
  }
  return d;
}
static double atkMods(const Unit& u, const Unit& t, bool indirect) {
  double a = atkValue(*u.type, t) + stars(u);
  if (!indirect && !u.type->isAir && !airTarget(t)) {
    if (elev(u.idx) > elev(t.idx)) a += 2;
    // close terrain favours infantry; a vehicle whose squad dismounts to clear it does not lose out there
    if (isClose(u.idx) || isClose(t.idx)) { if (u.type->mob == "foot") a += 2; else if (!t.type->armor && !u.type->squad) a -= 2; }
    else if (u.type->squad && t.type->mob == "foot") a += 1;  // in the open the squad joins the fight against infantry
    if (S->hex[u.idx].river) a -= 3;
  }
  return a;
}
// the fire geometry: "ind" (indirect), "aa" (at aircraft), "dir" (direct) or ""
std::string fireMode(const Unit& u, const Unit& t) {
  int d = dist(u.idx, t.idx);
  if (airTarget(t)) return u.type->air > 0 && u.type->aaRange >= d && los(u.idx, t.idx, eyeH(u), airH(t)) ? "aa" : "";
  if (u.type->ind && d >= 2 && d <= u.type->ind) return "ind";
  if (atkValue(*u.type, t) <= 0 || !u.type->range) return "";
  double r = u.type->range;
  // in forests and towns direct fire from the ground reaches one hex; helicopters look in from above
  if (!u.type->nlos && !u.type->isAir && (isClose(t.idx) || isClose(u.idx))) r = 1;
  if (d > r) return "";
  if (u.type->nlos) return "dir";
  return los(u.idx, t.idx, isFlying(u) ? H_POP : eyeH(u), t.type->isAir ? (t.landed ? 0.3 : airH(t)) : H_EYE) ? "dir" : "";
}
bool canAttack(const Unit& u, const Unit& t) {
  if (!alive(u) || !alive(t) || u.side == t.side) return false;
  if (u.attacked || u.noAttack || u.landed) return false;
  if ((u.type->aam && airTarget(t) ? u.aam : u.ammo) <= 0) return false;
  if (u.type->drone) return S->spot[u.side].count(t.id) && !t.type->isAir && dist(u.idx, t.idx) <= u.type->drone;
  if (!S->spot[u.side].count(t.id)) return false;
  return !fireMode(u, t).empty();
}
std::vector<UP> targets(const Unit& u) { std::vector<UP> v; for (auto& t : S->units) if (canAttack(u, *t)) v.push_back(t); return v; }
// which sound a unit makes when it fires (see audio)
std::string weaponSound(const Unit& u, const Unit* t, const std::string& mode) {
  const Type& T = *u.type;
  if (mode == "ind") return T.icon == "mlrs" ? "mlrs" : "howitzer";
  if (mode == "aa") {
    if (T.missile) return "sam";
    if (T.aam || T.mob == "foot" || T.isAir) return "manpads";
    return T.icon == "spaag" ? "revolver" : T.icon == "ifv" ? "autocannon" : "mg";
  }
  bool armour = t && t->type->armor;
  if (T.isAir) return u.tid == "lkh_rkt" ? "rockets" : T.atgm ? "heliatgm" : "chaingun";
  if (T.icon == "tank") return "tankgun";
  if (T.icon == "spaag") return "revolver";
  if (T.atgm && armour && (T.mob == "foot" || T.icon == "ifv")) return "atgm";
  if (T.icon == "ifv") return "autocannon";
  if (T.icon == "apc" || T.icon == "recon" || !T.clear.empty() || T.bridge || T.mineLay) return "mg";
  if (T.mob == "foot") return "rifle";
  return "autocannon";
}
static std::string num(double v) { char b[32]; std::snprintf(b, sizeof b, "%g", v); return b; }
std::string whyNot(const Unit& u, const Unit& t) {
  if (u.landed) return "on the ground";
  if (u.attacked) return "has already fired this turn";
  if (u.noAttack) return "cannot fire this turn";
  bool air = airTarget(t); int d = dist(u.idx, t.idx);
  if ((u.type->aam && air ? u.aam : u.ammo) <= 0) return air && u.type->aam ? "no Stinger left" : "out of ammunition";
  if (air) {
    if (!u.type->air) return "no weapon against aircraft";
    if (d > u.type->aaRange) return "out of range (air " + num(u.type->aaRange) + ")";
    return "no line of sight";
  }
  if (atkValue(*u.type, t) <= 0 && !u.type->ind) return "no weapon against this target";
  double r = !u.type->nlos && !u.type->isAir && (isClose(t.idx) || isClose(u.idx)) ? 1 : u.type->range;
  if (d > std::max(r, u.type->ind)) return "out of range (" + num(r) + (r < u.type->range ? " in close terrain" : "") + ")";
  if (u.type->ind && d < 2 && !u.type->range) return "too close for indirect fire";
  return "no line of sight";
}
static std::string retalMode(const Unit& t, const Unit& u) {
  if (!alive(t) || t.landed || t.cargoOf) return "";
  if ((t.type->aam && airTarget(u) ? t.aam : t.ammo) <= 0) return "";
  std::string m = fireMode(t, u);
  return m == "ind" ? "" : m;
}
Prediction predict(const Unit& u, const Unit& t) {
  if (u.type->drone) {
    double a = t.type->armor ? u.type->hard : u.type->soft, p = hitProb(a - defValue(t, nullptr, true)) * (t.type->aps && t.type->armor ? 0.5 : 1);
    return {std::min((double)t.str, (5 + std::floor(u.str / 4.0)) * p), 0, ""};
  }
  std::string mode = fireMode(u, t); bool ind = mode == "ind";
  double shots = ind ? std::ceil(u.str * 0.6) : u.str;
  double p = hitProb(atkMods(u, t, ind) - defValue(t, &u, ind));
  if (t.type->aps && t.type->armor && u.type->atgm) p *= 0.5;
  double kill = std::min((double)t.str, shots * p), loss = 0;
  if (!ind && !retalMode(t, u).empty()) {
    double rs = std::max(0.0, t.str - kill);
    double q = hitProb(atkMods(t, u, false) - defValue(u, &t, false));
    if (u.type->aps && u.type->armor && t.type->atgm) q *= 0.5;
    loss = std::min((double)u.str, rs * q);
  }
  return {kill, loss, mode};
}
void damage(Unit& u, int k) {
  if (k <= 0 || !u.alive) return;
  { Ev e = E("str"); e.u = u.id; e.v = u.str; ev(e); }
  u.str -= k;
  if (u.cargo) { Unit* c = byId(u.cargo); if (c) { c->str -= k; if (c->str <= 0) { c->alive = false; log(c->type->name + " is lost with its helicopter.", "#ff6a6a"); } } }
  if (u.str <= 0) {
    u.str = 0; u.alive = false;
    { Ev e = E("boom"); e.i = u.idx; e.size = 1.3; e.air = isFlying(u); ev(e); }
    { Ev e = E("dead"); e.u = u.id; ev(e); }
    log(NATIONS.at(u.side).name + " " + u.type->name + " destroyed.", u.side == S->scen->player ? "#ff6a6a" : "#9fe08a");
    if (u.cargo) { Unit* c = byId(u.cargo); if (c && c->alive) { c->alive = false; log(c->type->name + " is lost with its helicopter.", "#ff6a6a"); } }
    sfx("explode");
  }
}
bool attack(Unit& u, Unit& t) {
  if (u.type->drone) return droneStrike(u, t);
  S->actor = &u;
  if (!canAttack(u, t)) return false;
  std::string mode = fireMode(u, t); bool ind = mode == "ind";
  if (isFlying(u)) { AdOpt o; o.height = H_POP; adReact(u, u.idx, o); if (!u.alive) { updateVis(); checkOver(); return true; } }
  u.attacked = true;
  if (u.type->aam && mode == "aa") u.aam -= 1; else u.ammo -= 1;
  if (u.type->isAir) u.attackedNoMove = false;
  u.revealed = S->half + 1;
  int shots = ind ? (int)std::ceil(u.str * 0.6) : u.str;
  double p = hitProb(atkMods(u, t, ind) - defValue(t, &u, ind));
  if (t.type->aps && t.type->armor && u.type->atgm) p *= 0.5;
  int kills = std::min(t.str, Rnd::binom(shots, p));
  { Ev e = E("fire"); e.from = u.idx; e.to = t.idx; e.kind = ind ? "shell" : mode == "aa" ? "aa" : u.type->atgm || u.type->isAir ? "missile" : "shot"; e.side = u.side; e.fromAir = isFlying(u); e.toAir = airTarget(t); ev(e); }
  sfx(weaponSound(u, &t, mode));
  tick(ind ? 0.6 : 0.35);
  if (ind) sfx("impact");
  int losses = 0;
  if (!ind && !retalMode(t, u).empty() && t.str - kills > 0) {
    int rs = t.str - kills;
    double q = hitProb(atkMods(t, u, false) - defValue(u, &t, false));
    if (u.type->aps && u.type->armor && t.type->atgm) q *= 0.5;
    losses = std::min(u.str, Rnd::binom(rs, q));
    tick(0.15);
    { Unit* a0 = S->actor; S->actor = &t; sfx(weaponSound(t, &u, fireMode(t, u))); S->actor = a0; }
    Ev e = E("fire"); e.from = t.idx; e.to = u.idx; e.kind = fireMode(t, u) == "aa" ? "aa" : "shot"; e.side = t.side; e.toAir = airTarget(u); ev(e);
  }
  if (kills) { Ev e = E("hit"); e.i = t.idx; e.txt = "−" + std::to_string(kills); e.air = airTarget(t); ev(e); }
  if (losses) { Ev e = E("hit"); e.i = u.idx; e.txt = "−" + std::to_string(losses); e.air = airTarget(u); ev(e); }
  log(u.type->name + " → " + t.type->name + ": " + (kills ? "−" + std::to_string(kills) : "no effect") + (losses ? ", return fire −" + std::to_string(losses) : ""), u.side == S->scen->player ? "#cfe3ff" : "#ffd0c8");
  u.exp += kills * 8 + 4; t.exp += losses * 8 + 2;
  S->sides[u.side].prestige += kills * 4; S->sides[t.side].prestige += losses * 4;
  if (t.entrench > 0 && kills >= 2) t.entrench -= 1;
  damage(t, kills); damage(u, losses);
  tick(0.3);
  updateVis();
  checkOver();
  return true;
}

/* ======================= air defence ======================= */
// every air-defence unit (and MANPADS team) that sees an aircraft in its reach fires once per turn at it
void adReact(Unit& target, int i, const AdOpt& opt) {
  double h = opt.height ? opt.height : airH(target), adef = opt.airDef ? opt.airDef : target.type->airDef;
  for (auto& ap : std::vector<UP>(S->units)) {
    Unit& a = *ap;
    if (!alive(a) || a.side == target.side || !a.type->aaRange || a.type->air <= 0 || a.landed) continue;
    if ((a.type->aam ? a.aam : a.ammo) <= 0) continue;
    if (a.firedAt.count(target.id)) continue;
    if (dist(a.idx, i) > a.type->aaRange) continue;
    if (!los(a.idx, i, eyeH(a), h)) continue;
    a.firedAt.insert(target.id);
    if (a.type->aam) a.aam -= 1; else a.ammo -= a.type->missile || a.type->mob == "foot" ? 1 : 0.5;
    a.revealed = S->half + 1;
    int shots = std::max(1, (int)jsRound(a.str * 0.5));
    int k = std::min(target.str, Rnd::binom(shots, hitProb(a.type->air + stars(a) - adef)));
    { Ev e = E("fire"); e.from = a.idx; e.to = i; e.kind = "aa"; e.side = a.side; e.toAir = true; ev(e); }
    sfx(weaponSound(a, &target, "aa"));
    tick(0.25);
    log((opt.label.empty() ? target.type->name : opt.label) + " under fire from " + a.type->name + (k ? ": −" + std::to_string(k) : ": missed"), a.side == S->scen->player ? "#cfe3ff" : "#ffb0a0");
    if (k) { Ev e = E("hit"); e.i = i; e.txt = "−" + std::to_string(k); e.air = true; ev(e); }
    a.exp += k * 6;
    S->sides[a.side].prestige += k * 4;
    damage(target, k);
    if (!target.alive) return;
  }
}
// where a side's known air defence can reach (for the overlay and the computer players)
double threat(const std::string& side, int i, double height) {
  double t = 0;
  for (auto& [id, m] : S->mem[side]) {
    Unit* a = byId(id);
    if (!a || !a->alive || !a->type->aaRange || a->type->air <= 0) continue;
    if (dist(m.idx, i) <= a->type->aaRange && los(m.idx, i, H_EYE, height)) t += (a->type->air / 16) * (a->str / 10.0) * (a->type->mob == "foot" ? 0.5 : 1);
  }
  return t;
}

/* ======================= loitering munitions ======================= */
bool droneStrike(Unit& u, Unit& t) {
  S->actor = &u;
  if (!canAttack(u, t)) return false;
  u.attacked = true; u.ammo -= 1;
  auto path = line(u.idx, t.idx);
  sfx("drone");
  std::set<int> fired;
  bool downed = false;
  Ev dev = E("fire"); dev.from = u.idx; dev.to = t.idx; dev.kind = "drone"; dev.side = u.side; dev.dur = (path.size() - 1) * 0.12;
  ev(dev); size_t devIdx = S->ev.size() - 1;
  for (size_t k = 1; k < path.size() && !downed; k++) {
    tick(0.12);
    for (auto& ap : S->units) {
      Unit& a = *ap;
      if (downed || !alive(a) || a.side == u.side || !a.type->aaRange || a.type->air <= 0 || a.landed || (a.type->aam ? a.aam : a.ammo) <= 0 || fired.count(a.id)) continue;
      if (dist(a.idx, path[k]) > a.type->aaRange || !los(a.idx, path[k], eyeH(a), 2.5)) continue;
      fired.insert(a.id);
      if (a.type->aam) a.aam -= 1; else a.ammo -= a.type->missile ? 1 : 0.5;
      a.revealed = S->half + 1;
      { Ev e = E("fire"); e.from = a.idx; e.to = path[k]; e.kind = "aa"; e.side = a.side; e.toAir = true; ev(e); }
      if (random() < clampd(hitProb(a.type->air - 6) * (a.str / 10.0), 0, 0.85)) {
        downed = true;
        S->ev[devIdx].to = path[k]; S->ev[devIdx].dur = k * 0.12;
        { Ev e = E("boom"); e.i = path[k]; e.size = 0.5; e.air = true; ev(e); }
        log(u.type->name + ": munition shot down by " + a.type->name + ".", u.side == S->scen->player ? "#ffb0a0" : "#cfe3ff");
      }
    }
  }
  if (!downed) {
    tick(0.2);
    int shots = 5 + u.str / 4;
    double p = hitProb((t.type->armor ? u.type->hard : u.type->soft) - defValue(t, nullptr, true));
    if (t.type->aps && t.type->armor) p *= 0.5;
    int k = std::min(t.str, Rnd::binom(shots, p));
    { Ev e = E("boom"); e.i = t.idx; e.size = 0.9; ev(e); }
    if (k) { Ev e = E("hit"); e.i = t.idx; e.txt = "−" + std::to_string(k); ev(e); }
    log(u.type->name + " strikes " + t.type->name + (k ? ": −" + std::to_string(k) : ": no effect"), u.side == S->scen->player ? "#cfe3ff" : "#ffd0c8");
    u.exp += k * 8 + 4; S->sides[u.side].prestige += k * 4;
    damage(t, k);
  }
  updateVis();
  checkOver();
  return true;
}

/* ======================= actions besides moving and fighting ======================= */
static bool nearEnemy(const Unit& u) { for (int j : NB[u.idx]) { Unit* e = at(j, false); if (e && e->side != u.side && S->spot[u.side].count(e->id)) return true; } return false; }
// a FARP that has moved this turn is still being set up and serves no helicopter until its side's next turn
bool farpReady(const Unit& f) { return !f.moved; }
Unit* farpNear(const Unit& u) {
  std::vector<int> js{u.idx}; for (int j : NB[u.idx]) js.push_back(j);
  for (int j : js) { Unit* f = at(j, false); if (f && f->side == u.side && f->type->farp && farpReady(*f)) return f; }
  return nullptr;
}
Unit* farpSettingUp(const Unit& u) {
  std::vector<int> js{u.idx}; for (int j : NB[u.idx]) js.push_back(j);
  for (int j : js) { Unit* f = at(j, false); if (f && f->side == u.side && f->type->farp && !farpReady(*f)) return f; }
  return nullptr;
}
bool lzOK(int i) {
  const Hex& h = S->hex[i];
  bool road = false; for (int j : NB[i]) if (roadLink(i, j)) road = true;
  return !h.river && (h.t == "clear" || road) && h.t != "water" && h.t != "swamp" && h.t != "mountain";
}
static bool mineOK(int i, const std::string& side) {
  const Hex& h = S->hex[i]; if (h.mine || h.river || h.t == "water") return false;
  Unit* g = at(i, false); return !g || (g->side != side && !S->spot[side].count(g->id));
}
static int reinfCost(const Unit& u) { return (int)jsRound(u.type->cost / 10) * 2; }

// how deep a unit can dig in where it stands; infantry that digs in on purpose goes two levels deeper
int entrenchCap(const Unit& u, bool dug) {
  const Hex& h = S->hex[u.idx];
  int cap = h.t == "city" ? 3 : h.t == "forest" || h.t == "town" ? 2 : 1;
  if (h.e >= 2) cap++;
  return std::min(4, cap + (dug ? 2 : 0));
}

// the actions a unit can take now, with their targets (hex indices or unit ids)
std::vector<Action> actions(Unit& u) {
  std::vector<Action> A;
  if (!alive(u) || S->over || u.side != S->side) return A;
  const Type& T = *u.type; bool fresh = !u.moved && !u.attacked && (T.isAir || !u.mpUsed);
  auto act = [&](const char* id, const std::string& label) { Action a; a.id = id; a.label = label; return a; };
  if (!T.isAir) {
    if (T.mob == "foot" && fresh && u.idx >= 0 && !S->hex[u.idx].river && u.entrench < entrenchCap(u, true)) A.push_back(act("digin", "Dig in (+2, no move/fire)"));
    if (fresh && !nearEnemy(u) && (u.ammo < T.ammo || u.mines < T.mines)) A.push_back(act("resupply", "Resupply"));
    if (fresh && !nearEnemy(u) && u.str < 10 && S->sides[u.side].prestige >= reinfCost(u)) A.push_back(act("reinforce", "Reinforce +2 (" + std::to_string(reinfCost(u)) + ")"));
    if (T.mineLay && u.mines > 0 && !u.attacked) {
      std::vector<int> tg; for (int j : NB[u.idx]) if (mineOK(j, u.side)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("mines", "Lay mines (" + std::to_string(u.mines) + ")"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
    if (T.mineRemote && u.mines > 0 && !u.attacked) {
      std::vector<int> tg; for (int j : within(u.idx, T.mineRemote)) if (dist(u.idx, j) >= 2 && mineOK(j, u.side)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("rmines", "Scatter mines (" + std::to_string(u.mines) + ")"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
    if (!T.clear.empty() && !u.attacked) {
      std::vector<int> tg; for (int j : NB[u.idx]) if (knownMine(S->hex[j], u.side)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("clear", T.clear == "full" ? "Clear mines" : "Breach lane"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
    if (T.bridge && u.carry && !u.attacked) {
      std::vector<int> tg; for (int j : NB[u.idx]) if (S->hex[j].river && S->hex[j].bridge.empty() && !at(j, false)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("bridge", "Lay bridge"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
    if (T.bridge && !u.carry && !u.attacked) {
      std::vector<int> tg; for (int j : NB[u.idx]) if (S->hex[j].bridge == "assault" && !at(j, false)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("retrieve", "Recover bridge"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
    if (T.engineer && !u.attacked) {
      std::vector<int> tg; for (int j : NB[u.idx]) if (!S->hex[j].bridge.empty() && !at(j, false)) tg.push_back(j);
      if (!tg.empty()) { Action a = act("demolish", "Blow bridge"); a.hexes = tg; a.hasHexes = true; A.push_back(a); }
    }
  } else {
    Unit* f = farpNear(u);
    if (f && (!u.landed || u.grounded) && (u.fuel < T.fuel || u.ammo < T.ammo || u.aam < T.aam || u.grounded || u.str < 10)) A.push_back(act("rearm", u.str < 10 ? "Land: refuel, rearm, repair" : "Land: refuel and rearm"));
    if (f && !T.loadout.empty() && !u.landed) A.push_back(act("loadout", "Land: re-arm " + T.loadoutName));
    if (T.cap && !u.cargo && !u.landed) {
      std::vector<int> js{u.idx}; for (int j : NB[u.idx]) js.push_back(j);
      Action a = act("embark", "Pick up infantry");
      for (int j : js) { Unit* g = at(j, false); if (g && g->side == u.side && g->type->airmobile && !g->attacked) { a.units.push_back(g->id); a.hexes.push_back(g->idx); } }
      a.hasHexes = true;
      if (!a.units.empty()) A.push_back(a);
    }
    if (T.cap && u.cargo && !u.landed && !at(u.idx, false)) { Action a = act("disembark", lzOK(u.idx) ? "Land troops here" : "No landing zone here"); a.disabled = !lzOK(u.idx); A.push_back(a); }
  }
  return A;
}

bool doAction(Unit& u, const std::string& id, int target) {
  const Type& T = *u.type;
  S->actor = &u;
  auto all = actions(u);
  const Action* act = nullptr; for (auto& a : all) if (a.id == id) { act = &a; break; }
  if (!act || act->disabled) return false;
  if (act->hasHexes && !has(act->hexes, target) && id != "embark") return false;
  if (id == "digin") {
    u.dug = true; u.entrench = std::min(entrenchCap(u, true), u.entrench + 2);
    u.attacked = true; u.noAttack = true;  // it stays put: no move and no fire this turn, but it keeps its entrenchment
    log(T.name + " digs in (" + std::to_string(u.entrench) + ").", "#cfe3ff", true); sfx("dig");
  } else if (id == "resupply") {
    u.ammo = T.ammo; u.mines = T.mines; u.moved = u.attacked = true;
    log(T.name + " resupplied.", "#cfe3ff", true); sfx("supply");
  } else if (id == "reinforce") {
    int c = reinfCost(u); S->sides[u.side].prestige -= c;
    u.str = std::min(10, u.str + 2); u.moved = u.attacked = true;
    log(T.name + " reinforced to " + std::to_string(u.str) + ".", "#cfe3ff", true); sfx("supply");
  } else if (id == "mines") {
    Mine m; m.side = u.side; m.known = {u.side}; S->hex[target].mine = m;
    u.mines--; u.attacked = true; u.moved = true;
    log(T.name + " lays a minefield.", "#cfe3ff", true); sfx("dig");
  } else if (id == "rmines") {
    Mine m; m.side = u.side; m.remote = true; m.expires = S->turn + 4; m.known = {SIDES[0], SIDES[1]}; S->hex[target].mine = m;  // browser: always {DE, RU}, so in the US/CN campaigns nobody saw them
    u.mines--; u.attacked = true; u.revealed = S->half + 1;
    { Ev e = E("fire"); e.from = u.idx; e.to = target; e.kind = "shell"; e.side = u.side; ev(e); }
    tick(0.5);
    { Ev e = E("boom"); e.i = target; e.size = 0.5; ev(e); }
    log(T.name + " scatters mines (active for 4 turns).", u.side == S->scen->player ? "#cfe3ff" : "#ffd0c8"); sfx("artillery");
  } else if (id == "clear") {
    auto& m = S->hex[target].mine;
    if (T.clear == "full" && m->lane) { m.reset(); log("Minefield cleared.", "#cfe3ff", true); }
    else if (!m->lane) { m->lane = true; log("Lane breached through the minefield.", "#cfe3ff", true); }
    else { m.reset(); log("Minefield cleared.", "#cfe3ff", true); }
    u.attacked = true; u.moved = true;
    { Ev e = E("boom"); e.i = target; e.size = 0.6; ev(e); } sfx("explode");
  } else if (id == "bridge") {
    S->hex[target].bridge = "assault"; S->hex[target].bridgeSide = u.side; u.carry = false; u.attacked = true; u.moved = true;
    log(T.name + " lays an assault bridge.", "#cfe3ff", true); sfx("dig");
  } else if (id == "retrieve") {
    S->hex[target].bridge.clear(); u.carry = true; u.attacked = true; u.moved = true;
    log(T.name + " recovers its bridge.", "#cfe3ff", true);
  } else if (id == "demolish") {
    S->hex[target].bridge.clear(); u.attacked = true; u.moved = true;
    { Ev e = E("boom"); e.i = target; e.size = 1.4; ev(e); }
    log(S->spot[S->scen->player].count(u.id) || u.side == S->scen->player ? "Bridge blown by " + T.name + "!" : "A bridge has been blown!", "#ffb36a"); sfx("explode");
  } else if (id == "rearm") {
    Unit* f = farpNear(u);
    u.fuel = T.fuel; u.ammo = T.ammo; u.aam = (int)T.aam; u.grounded = false; u.landed = true;
    if (u.str < 10) u.str += std::min(2, 10 - u.str);
    u.attacked = true; u.attackedNoMove = true;
    if (f && f->idx != u.idx) { Ev e = E("move"); e.u = u.id; e.path = {u.idx, f->idx, u.idx}; e.at = 0; e.dur = 0.01; ev(e, true); }
    log(T.name + " lands at the FARP: refuelled and rearmed.", "#cfe3ff", true); sfx("supply");
  } else if (id == "loadout") {
    std::string name = T.name, ln = T.loadoutName;
    u.type = &TYPES.at(T.loadout); u.tid = T.loadout; u.ammo = u.type->ammo; u.fuel = u.type->fuel; u.landed = true; u.attacked = true; u.attackedNoMove = true;
    log(name + " re-armed with " + ln + ".", "#cfe3ff", true); sfx("supply");
  } else if (id == "embark") {
    Unit* g = byId(target);
    if (!g || !has(act->units, g->id)) return false;
    u.cargo = g->id; g->cargoOf = u.id; g->moved = g->attacked = true; g->entrench = 0; g->dug = false;
    { Ev e = E("move"); e.u = g->id; e.path = {g->idx, u.idx}; e.at = 0; e.dur = 0.2; ev(e, true); }
    log(g->type->name + " boards the " + T.name + ".", "#cfe3ff", true); sfx("steps");
  } else if (id == "disembark") {
    Unit* g = byId(u.cargo);
    u.cargo = 0; g->cargoOf = 0; g->idx = u.idx; g->moved = g->attacked = true; g->noAttack = true; g->still = false;
    u.attackedNoMove = true; u.attacked = true;
    { Ev e = E("move"); e.u = g->id; e.path = {u.idx, u.idx}; e.at = 0; e.dur = 0.2; ev(e, true); }
    log(g->type->name + " lands from the " + T.name + ".", "#cfe3ff"); sfx("steps");
    auto& m = S->hex[u.idx].mine;
    if (m && m->side != g->side && !m->lane) mineStrike(*g, u.idx);
    if (g->alive && nearEnemy(*g)) { damage(*g, 1); log("Hot landing zone: " + g->type->name + " takes fire −1.", "#ffb36a"); }
    if (g->alive) capture(*g);
  } else return false;
  updateVis();
  checkOver();
  return true;
}

/* ======================= parachute drop from an A400M / Il-76 ======================= */
std::vector<int> dropTargets(const Unit& u) {
  std::vector<int> out;
  for (int i = 0; i < N; i++) {
    const Hex& h = S->hex[i]; Unit* g = at(i, false);
    if (!h.river && h.t != "water" && !(g && S->spot[u.side].count(g->id)) && !(g && g->side == u.side)) out.push_back(i);
  }
  return out;
}
bool paradrop(Unit& u, int target) {
  if (!u.reserve || !u.alive || S->side != u.side) return false;
  S->actor = &u;
  auto de = S->scen->dropEdge.find(u.side);
  int entry = idx(de != S->scen->dropEdge.end() ? de->second : 0, row(target));
  auto path = line(entry, target);
  // the aircraft flies on past the drop zone and leaves the map
  int dir = col(target) >= col(entry) ? 1 : -1;
  int beyond = idx(std::max(0, std::min(W - 1, col(target) + dir * 6)), row(target));
  auto flight = path; { auto l2 = line(target, beyond); flight.insert(flight.end(), l2.begin() + 1, l2.end()); }
  { Ev e = E("plane"); e.kind = "transport"; e.path = flight; e.side = u.side; e.dur = flight.size() * 0.1; e.drop = (double)path.size() / flight.size(); ev(e); }
  // air defence along the flight path fires at the aircraft; the losses fall on the paratroopers
  std::set<int> fired;
  for (int i : path) {
    tick(0.1);
    for (auto& ap : S->units) {
      Unit& a = *ap;
      if (u.str <= 0) break;
      if (!alive(a) || a.side == u.side || !a.type->aaRange || a.type->air <= 0 || a.ammo <= 0 || a.type->mob == "foot" || fired.count(a.id)) continue;
      if (dist(a.idx, i) > a.type->aaRange || !los(a.idx, i, eyeH(a), H_PLANE)) continue;
      fired.insert(a.id);
      a.ammo -= a.type->missile ? 1 : 0.5;
      a.revealed = S->half + 1;
      { Ev e = E("fire"); e.from = a.idx; e.to = i; e.kind = "aa"; e.side = a.side; e.toAir = true; ev(e); }
      int k = std::min(u.str, Rnd::binom(std::max(1, (int)jsRound(a.str * 0.4)), hitProb(a.type->air - 6)));
      if (k) { u.str -= k; Ev e = E("hit"); e.i = i; e.txt = "−" + std::to_string(k); e.air = true; ev(e); }
      log("Transport aircraft under fire from " + a.type->name + (k ? ": −" + std::to_string(k) + " paratroopers" : ": missed"), "#ffb0a0");
    }
  }
  if (u.str <= 0) { u.alive = false; u.reserve = false; log(u.type->name + " lost before the drop!", "#ff6a6a"); checkOver(); return true; }
  // scatter
  int land = target;
  auto freeHex = [&](int i) { return !S->hex[i].river && S->hex[i].t != "water" && !at(i, false); };
  if (random() < 0.45 || !freeHex(target)) {
    std::vector<int> opts; for (int j : NB[target]) if (freeHex(j)) opts.push_back(j);
    if (!opts.empty()) land = opts[(size_t)std::floor(random() * opts.size())];
    else if (!freeHex(target)) { log("No free drop zone – the jump is called off.", "#ffb36a"); return false; }
  }
  u.reserve = false; u.idx = land; u.moved = u.attacked = true; u.noAttack = true; u.still = false;
  tick(0.2);
  { Ev e = E("chute"); e.i = land; ev(e); }
  { Ev e = E("appear"); e.u = u.id; ev(e); }  // on the map only once the aircraft is over the drop zone
  const Hex& h = S->hex[land];
  if (TER.at(h.t).close || h.t == "swamp" || h.t == "mountain") { damage(u, 1); log("Rough drop zone: −1.", "#ffb36a"); }
  if (u.alive && nearEnemy(u)) { damage(u, 1); log("Hot drop zone: −1.", "#ffb36a"); }
  if (u.alive) { auto& m = S->hex[land].mine; if (m && m->side != u.side && !m->lane) mineStrike(u, land); }
  if (u.alive) { capture(u); log(u.type->name + " jump" + (land == target ? "" : ", scattered by the wind") + ".", "#cfe3ff"); }
  updateVis();
  checkOver();
  return true;
}

/* ======================= long range attack UAV (a special, like the paratroopers) ======================= */
static const double H_LRUAV = 1.6;  // the drones fly low, under the radar
std::vector<int> strikeTargets(const Unit& u) {
  std::vector<int> out;
  for (auto& t : S->units) if (alive(*t) && t->side != u.side && S->spot[u.side].count(t->id) && !isFlying(*t) && !has(out, t->idx)) out.push_back(t->idx);
  return out;
}
bool canStrike(const Unit& u) { return u.reserve && u.alive && u.type->strike && S->side == u.side && u.strikeTurn != S->turn; }
// a binary min-heap of [key, value], as U.heap
struct Heap {
  std::vector<std::pair<double, int>> a;
  void push(double k, int v) { a.push_back({k, v}); size_t i = a.size() - 1; while (i > 0) { size_t p = (i - 1) >> 1; if (a[p].first <= a[i].first) break; std::swap(a[p], a[i]); i = p; } }
  std::pair<double, int> pop() {
    auto t = a[0]; auto l = a.back(); a.pop_back();
    if (!a.empty()) {
      a[0] = l; size_t i = 0;
      for (;;) { size_t x = 2 * i + 1, y = x + 1, m = i; if (x < a.size() && a[x].first < a[m].first) m = x; if (y < a.size() && a[y].first < a[m].first) m = y; if (m == i) break; std::swap(a[m], a[i]); i = m; }
    }
    return t;
  }
  size_t size() const { return a.size(); }
};
// the route: from the own map edge to the target, around the known air defence where possible
std::vector<int> strikeRoute(const Unit& u, int target) {
  std::vector<double> cost(N, INFINITY), pen(N); std::vector<int> prev(N, -1); Heap h;
  for (int i = 0; i < N; i++) pen[i] = threat(u.side, i, H_LRUAV) * 40;
  auto de = S->scen->dropEdge.find(u.side); int c0 = de != S->scen->dropEdge.end() ? de->second : 0;
  for (int r = 0; r < H; r++) { int i = idx(c0, r); cost[i] = 1 + pen[i]; h.push(cost[i], i); }
  while (h.size()) {
    auto [c, i] = h.pop();
    if (c > cost[i]) continue;
    if (i == target) break;
    for (int j : NB[i]) { double nc = c + 1 + (j == target ? 0 : pen[j]); if (nc < cost[j]) { cost[j] = nc; prev[j] = i; h.push(nc, j); } }
  }
  std::vector<int> path; for (int i = target; i >= 0; i = prev[i]) path.insert(path.begin(), i);
  return path;
}
bool uavStrike(Unit& u, int target) {
  if (!canStrike(u) || !has(strikeTargets(u), target)) return false;
  Unit* t = nullptr;
  { Unit* g = at(target, false); if (g && g->side != u.side) t = g; else { Unit* a = at(target, true); t = a && a->side != u.side ? a : nullptr; } }
  if (!t) return false;
  S->actor = &u;
  u.strikeTurn = S->turn;
  // a fresh flight of 10 drones every turn – losses on the way do not carry over
  u.str = 10;
  int n = 10;
  auto path = strikeRoute(u, target); double step = 0.08;
  { Ev e = E("plane"); e.kind = "uav"; e.path = path; e.side = u.side; e.dur = path.size() * step; e.n = 4; ev(e); }
  // every air defence system engages the swarm once, where it first sees it in reach;
  // a salvo holds at most 5 interceptors, so one system never downs more than 5 drones (saturation)
  const int MAXKILL = 5; std::map<int, int> kills; std::vector<int> shotOrder; std::set<int> shots;
  for (int i : path) {
    tick(step);
    for (auto& ap : S->units) {
      Unit& a = *ap;
      if (n <= 0) break;
      if (!alive(a) || a.side == u.side || !a.type->aaRange || a.type->air <= 0 || a.landed || (a.type->aam ? a.aam : a.ammo) <= 0) continue;
      if (shots.count(a.id)) continue;
      if (dist(a.idx, i) > a.type->aaRange || !los(a.idx, i, eyeH(a), H_LRUAV)) continue;
      if (a.type->aam) a.aam -= 1; else a.ammo -= a.type->missile ? 1 : 0.5;
      a.revealed = S->half + 1;
      { Unit* a0 = S->actor; S->actor = &a; sfx(weaponSound(a, &u, "aa")); S->actor = a0; }
      { Ev e = E("fire"); e.from = a.idx; e.to = i; e.kind = "aa"; e.side = a.side; e.toAir = true; ev(e); }
      int left = MAXKILL - kills[a.id];
      int k = std::min({n, left, Rnd::binom(std::max(1, (int)jsRound(a.str * 0.5)), clampd(hitProb(a.type->air - 9), 0.05, 0.7))});
      kills[a.id] += k; shots.insert(a.id); shotOrder.push_back(a.id);
      if (k) { n -= k; Ev e = E("hit"); e.i = i; e.txt = "−" + std::to_string(k); e.air = true; ev(e); Ev b = E("boom"); b.i = i; b.size = 0.35; b.air = true; ev(b); }
    }
  }
  for (int id : shotOrder) {
    Unit* a = byId(id); int k = kills[id];
    log(u.type->name + " under fire from " + a->type->name + ": " + (k ? "−" + std::to_string(k) + " drones" + (k >= MAXKILL ? " – saturated" : "") : "missed"), "#ffb0a0");
  }
  if (n <= 0) { log("All attack drones shot down before reaching the target!", "#ff6a6a"); updateVis(); return true; }
  tick(0.15);
  double p = hitProb((t->type->armor ? u.type->hard : u.type->soft) - defValue(*t, nullptr, true));
  if (t->type->aps && t->type->armor) p *= 0.6;
  int k = std::min(t->str, Rnd::binom(n, p));
  sfx("explode");
  { Ev e = E("boom"); e.i = target; e.size = 1.1; ev(e); }
  if (k) { Ev e = E("hit"); e.i = target; e.txt = "−" + std::to_string(k); ev(e); }
  t->revealed = S->half + 1;
  log(u.type->name + " (" + std::to_string(n) + ") strikes " + t->type->name + (k ? ": −" + std::to_string(k) : ": no effect"), "#cfe3ff");
  S->sides[u.side].prestige += k * 4;
  damage(*t, k);
  updateVis();
  checkOver();
  return true;
}

/* ======================= turns and the end of the battle ======================= */
const int UAV_EVERY = 5;
// every 5 turns each side receives a new reconnaissance UAV; it enters at the side's own map edge
static void reinforceUAV(const std::string& side) {
  auto rit = ROLES.find(side); if (rit == ROLES.end()) return;
  auto t = rit->second.find("uav"); if (t == rit->second.end() || !TYPES.count(t->second)) return;
  std::string tid = t->second;
  auto de = S->scen->dropEdge.find(side); int c0 = de != S->scen->dropEdge.end() ? de->second : 0, mid = H / 2;
  std::vector<int> rows; for (int r = 0; r < H; r++) rows.push_back(r);
  std::stable_sort(rows.begin(), rows.end(), [&](int a, int b) { return std::abs(a - mid) < std::abs(b - mid); });
  for (int r : rows) {
    int i = idx(c0, r);
    if (at(i, true)) continue;
    newUnit(tid, side, i);
    if (side == S->scen->player) log("Reinforcement: a new " + TYPES.at(tid).name + " has arrived at your map edge.", "#9fe08a");
    else log("The enemy has launched a new reconnaissance UAV.", "#ffb36a");
    return;
  }
}
static void startSide(const std::string& side) {
  for (auto& up : S->units) {
    Unit& u = *up;
    u.firedAt.clear();
    if (u.side != side || !u.alive) continue;
    if (!u.type->isAir && !u.reserve && u.idx >= 0) {
      if (u.still) u.entrench = std::min(entrenchCap(u, u.dug), u.entrench + 1);
      else { u.entrench = 0; u.dug = false; }
    }
    u.moved = u.attacked = u.noAttack = false; u.attackedNoMove = false; u.mpUsed = 0; u.still = true;
    if (u.landed && !u.grounded) u.landed = false;
  }
  if (S->turn > 1 && (S->turn - 1) % UAV_EVERY == 0) reinforceUAV(side);
  for (int i = 0; i < N; i++) {
    auto& m = S->hex[i].mine;
    if (m && m->remote && m->side == side && m->expires <= S->turn) { m.reset(); if (side == S->scen->player) log("Scattered mines have self-neutralised.", "#aab4c0"); }
  }
}
void endTurn() {
  if (S->over) return;
  beginAction();
  std::string side = S->side;
  for (auto& up : S->units) {
    Unit& u = *up;
    if (u.side != side || !alive(u)) continue;
    if (u.type->isAir && !u.landed) {
      if (u.mpUsed == 0) u.fuel -= 2;
      if (u.fuel <= 0) { u.fuel = 0; u.landed = true; u.grounded = true; if (side == S->scen->player) log(u.type->name + " is out of fuel and makes an emergency landing!", "#ffb36a"); }
    }
    if (u.moved || u.mpUsed > 0) u.still = false;
  }
  if (side == S->scen->attacker && objectivesHeld(side)) { finish(side, "All objectives taken."); return; }
  S->side = enemyOf(side);
  S->half++;
  if (S->side == S->first) {
    S->turn++;
    if (S->turn > S->maxTurn) { finish(enemyOf(S->scen->attacker), "Time is up – the defence held."); return; }
    log("— Turn " + std::to_string(S->turn) + " of " + std::to_string(S->maxTurn) + " —", "#ffffff");
  }
  startSide(S->side);
  updateVis();
}
std::vector<int> objectives() { std::vector<int> v; for (int i = 0; i < (int)S->hex.size(); i++) if (S->hex[i].obj) v.push_back(i); return v; }
bool objectivesHeld(const std::string& side) { for (int i : objectives()) if (S->hex[i].obj->owner != side) return false; return true; }
void finish(const std::string& winner, const std::string& why) {
  S->over = Over{winner, why, S->turn};
  log((winner == S->scen->player ? "VICTORY: " : "DEFEAT: ") + why, winner == S->scen->player ? "#9fe08a" : "#ff6a6a");
}
void checkOver() {
  if (S->over) return;
  for (auto& sd : SIDES) {
    bool ground = false;
    for (auto& u : S->units) if (u->side == sd && u->alive && !u->type->farp && !u->type->isAir && (u->reserve || u->idx >= 0 || u->cargoOf)) ground = true;
    if (!ground) { finish(enemyOf(sd), NATIONS.at(sd).name + " has no ground forces left."); return; }
  }
  // a defence also ends when the computer's attack has nothing left on the ground that could take an objective
  const std::string& att = S->scen->attacker;
  if (att != S->scen->player) {
    static const std::vector<std::string> MANOEUVRE = {"tank", "ifv", "apc", "inf", "para", "eng", "recon"};
    bool can = false;
    for (auto& u : S->units) if (u->side == att && u->alive && !u->reserve && !u->type->isAir && has(MANOEUVRE, u->type->icon) && (u->idx >= 0 || u->cargoOf)) can = true;
    if (!can) finish(S->scen->player, NATIONS.at(att).name + " has no ground forces left to attack with.");
  }
}

/* ======================= saving and loading (a text file; the browser version writes JSON) ======================= */
static std::string esc(const std::string& s) { std::string o; for (char c : s) { if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n"; else if (c == '|') o += "\\p"; else if (c == ' ') o += "\\s"; else o += c; } return o.empty() ? "\\0" : o; }
static std::string unesc(const std::string& s) {
  if (s == "\\0") return "";
  std::string o;
  for (size_t i = 0; i < s.size(); i++) { if (s[i] == '\\' && i + 1 < s.size()) { char c = s[++i]; o += c == 'n' ? '\n' : c == 'p' ? '|' : c == 's' ? ' ' : c; } else o += s[i]; }
  return o;
}
static std::string setStr(const std::set<std::string>& s) { std::string o; for (auto& x : s) o += (o.empty() ? "" : ",") + x; return o.empty() ? "-" : o; }
static std::set<std::string> strSet(const std::string& s) { std::set<std::string> o; if (s == "-") return o; std::stringstream in(s); std::string x; while (std::getline(in, x, ',')) if (!x.empty()) o.insert(x); return o; }
std::string save() {
  std::ostringstream o;
  o << "v 1\nscen " << S->scen->id << "\n";
  o << "state " << S->nextId << ' ' << S->turn << ' ' << S->side << ' ' << S->half << "\n";
  for (auto& h : S->hex) {
    o << "hex " << h.t << ' ' << h.e << ' ' << h.road << ' ' << h.river << ' ' << h.ford << ' ' << (h.bridge.empty() ? "-" : h.bridge) << ' ' << h.bridge0 << ' ' << (h.bridgeSide.empty() ? "-" : h.bridgeSide) << ' ' << h.v << ' ' << esc(h.name) << ' ';
    if (h.mine) o << "1 " << h.mine->side << ' ' << h.mine->remote << ' ' << h.mine->lane << ' ' << h.mine->expires << ' ' << setStr(h.mine->known) << ' '; else o << "0 ";
    if (h.obj) o << "1 " << esc(h.obj->name) << ' ' << h.obj->owner; else o << "0";
    o << "\n";
  }
  o << "links";
  for (auto& [a, b] : S->links) o << ' ' << a << ',' << b;
  o << "\n";
  for (auto& up : S->units) {
    Unit& u = *up;
    char b[64];
    o << "unit " << u.id << ' ' << u.tid << ' ' << u.side << ' ' << u.idx << ' ' << u.alive << ' ' << u.str << ' ';
    std::snprintf(b, sizeof b, "%.17g %d %.17g ", u.ammo, u.aam, u.fuel); o << b;
    o << u.mines << ' ' << u.carry << ' ' << u.exp << ' ' << u.entrench << ' ' << u.moved << ' ' << u.attacked << ' ' << u.noAttack << ' ';
    std::snprintf(b, sizeof b, "%.17g ", u.mpUsed); o << b;
    o << u.landed << ' ' << u.grounded << ' ' << u.cargo << ' ' << u.cargoOf << ' ' << u.revealed << ' ' << u.reserve << ' ' << u.still << ' ' << esc(u.name) << ' ' << u.dug << ' ' << u.attackedNoMove << ' ' << u.strikeTurn << "\n";
  }
  for (auto& [k, sd] : S->sides) { o << "side " << k << ' ' << sd.prestige << ' ' << sd.ai; for (int c : sd.captured) o << ' ' << c; o << "\n"; }
  for (auto& [k, m] : S->mem) for (auto& [id, me] : m) o << "mem " << k << ' ' << id << ' ' << me.idx << ' ' << me.tid << ' ' << me.half << "\n";
  size_t from = S->log.size() > 30 ? S->log.size() - 30 : 0;
  for (size_t i = from; i < S->log.size(); i++) o << "log " << esc(S->log[i].col) << ' ' << S->log[i].half << ' ' << S->log[i].hidden << ' ' << esc(S->log[i].s) << "\n";
  return o.str();
}
bool load(const std::string& text) {
  std::istringstream in(text); std::string line;
  State st; const Scenario* scen = nullptr; bool v1 = false;
  std::vector<std::string> lines;
  while (std::getline(in, line)) lines.push_back(line);
  for (auto& l : lines) if (l.rfind("scen ", 0) == 0) scen = findScenario(l.substr(5)); else if (l == "v 1") v1 = true;
  if (!scen || !v1) return false;
  SIDES = scen->sides;
  initGrid(scen->W, scen->H);
  st.scen = scen; st.maxTurn = scen->maxTurn; st.first = scen->first;
  for (auto& l : lines) {
    std::istringstream s(l); std::string k; s >> k;
    if (k == "state") s >> st.nextId >> st.turn >> st.side >> st.half;
    else if (k == "hex") {
      Hex h; int road, river, ford, b0, hm, ho; std::string br, bs, name;
      s >> h.t >> h.e >> road >> river >> ford >> br >> b0 >> bs >> h.v >> name >> hm;
      h.road = road; h.river = river; h.ford = ford; h.bridge = br == "-" ? "" : br; h.bridge0 = b0; h.bridgeSide = bs == "-" ? "" : bs; h.name = unesc(name);
      if (hm) { Mine m; int rem, lane; std::string kn; s >> m.side >> rem >> lane >> m.expires >> kn; m.remote = rem; m.lane = lane; m.known = strSet(kn); h.mine = m; }
      s >> ho;
      if (ho) { Objective ob; std::string nm; s >> nm >> ob.owner; ob.name = unesc(nm); h.obj = ob; }
      if (!G::TER.count(h.t)) return false;
      st.hex.push_back(h);
    } else if (k == "links") { std::string x; while (s >> x) { int a, b; if (std::sscanf(x.c_str(), "%d,%d", &a, &b) == 2) st.links.insert({a, b}); } }
    else if (k == "unit") {
      auto u = std::make_shared<Unit>(); int al, carry, mv, at_, na, la, gr, rs, sl, dug, anm; std::string name;
      s >> u->id >> u->tid >> u->side >> u->idx >> al >> u->str >> u->ammo >> u->aam >> u->fuel >> u->mines >> carry >> u->exp >> u->entrench >> mv >> at_ >> na >> u->mpUsed >> la >> gr >> u->cargo >> u->cargoOf >> u->revealed >> rs >> sl >> name >> dug >> anm >> u->strikeTurn;
      if (!TYPES.count(u->tid)) return false;
      u->type = &TYPES.at(u->tid); u->alive = al; u->carry = carry; u->moved = mv; u->attacked = at_; u->noAttack = na; u->landed = la; u->grounded = gr; u->reserve = rs; u->still = sl; u->name = unesc(name); u->dug = dug; u->attackedNoMove = anm;
      st.units.push_back(u);
    } else if (k == "side") { std::string sd; SideState ss; int ai; s >> sd >> ss.prestige >> ai; ss.ai = ai; int c; while (s >> c) ss.captured.insert(c); st.sides[sd] = ss; }
    else if (k == "mem") { std::string sd; int id; Memory m; s >> sd >> id >> m.idx >> m.tid >> m.half; st.mem[sd][id] = m; }
    else if (k == "log") { LogLine lg; std::string col, txt; int hid; s >> col >> lg.half >> hid >> txt; lg.col = unesc(col); lg.hidden = hid; lg.s = unesc(txt); st.log.push_back(lg); }
  }
  if ((int)st.hex.size() != scen->W * scen->H) return false;
  for (auto& sd : SIDES) if (!st.sides.count(sd)) return false;
  state = std::move(st); S = &state;
  updateVis();
  log("Battle resumed – turn " + std::to_string(S->turn) + ".", "#ffffff");
  return true;
}
}  // namespace G
}  // namespace AG
