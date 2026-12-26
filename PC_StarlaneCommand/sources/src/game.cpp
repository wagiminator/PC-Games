// STARLANE COMMAND (native): the simulation of one operation – systems, lanes, fleets, supply convoys, production,
// combat, invasion and razing (js/game.js, ported line by line; drawing and input live in play.cpp).
#include <cstdio>
#include "game.h"

namespace SL {
/* ---------- rules ---------- */
namespace RL {
const double UNIT_HP = 10;
// damage per unit and second against fleets, defences (shield first, then station), ground troops and – for siege
// fleets ordered to raze – the system itself
struct Dps { double fleet, def, ground, raze; };
static const Dps& DPS(char t) {
  static const Dps B{3.0, 1.2, 0, 0}, S{0.6, 4.0, 0.5, 3.0}, I{0.5, 0, 1.6, 0};
  return t == 'B' ? B : t == 'S' ? S : I;
}
const double SHIELD_HP = 40, SHIELD_REGEN = 2, STATION_HP = 50, STATION_DPS = 5;
const double BUILD_TIME = 5, RES_TIME = 8, CONVOY_LOAD = 2, BASE_TIME = 10;
const double FLEET_SPEED = 52, CONVOY_SPEED = 78;
const double TROOP_REGEN = 0.15, TROOPS_PER_INVADER = 2;
const double STRUCT = 100, REPAIR = 3;
double troopCap(const Str& t) { return t == "ind" ? 12 : t == "res" ? 8 : t == "rep" ? 8 : t == "out" ? 6 : 0; }
}  // namespace RL
double R::cost(const Str& k) {
  if (k == "B" || k == "I") return 2;
  if (k == "S") return 3;
  if (k == "shield") return 4;
  if (k == "station") return 6;
  return 0;
}
static const char TYPES[3] = {'B', 'S', 'I'};
const char* TYPE_NAME(char t) { return t == 'B' ? "Battle" : t == 'S' ? "Siege" : "Invasion"; }
const char* SYS_NAME(const Str& t) {
  if (t == "ind") return "Shipyard";
  if (t == "res") return "Mining colony";
  if (t == "rep") return "Repair dock";
  if (t == "out") return "Outpost";
  return "Ruins";
}
Str fmtT(double sec) {
  char b[32];
  std::snprintf(b, sizeof b, "%d:%02d", (int)std::floor(sec / 60), (int)std::floor(std::fmod(sec, 60)));
  return b;
}

namespace G {
Sim* s = nullptr;
std::function<void(const Str&, const Ev&)> on;
static void emit(const Str& type, const Ev& d) { if (on) on(type, d); }

/* ---------- setup ---------- */
std::unique_ptr<Sim> start(std::shared_ptr<MapDef> def) {
  auto sp = std::make_unique<Sim>();
  s = sp.get();
  s->def = def;
  std::map<Str, int> keyIdx;
  for (size_t i = 0; i < def->systems.size(); i++) {
    const SysDef& d = def->systems[i];
    keyIdx[d.k] = (int)i;
    Sys sys;
    sys.id = (int)i; sys.k = d.k; sys.name = d.n.empty() ? d.k : d.n; sys.x = d.x; sys.y = d.y; sys.type = d.t; sys.owner = d.o;
    sys.cap = d.hasCap ? d.cap : RL::troopCap(d.t);
    sys.strct = RL::STRUCT;
    if (d.sh) sys.shield = {true, RL::SHIELD_HP};
    if (d.st) sys.station = {true, RL::STATION_HP};
    sys.mode = 'B';
    sys.resT = U::rand(0, 3);
    sys.troops = d.hasTr ? d.tr : sys.cap;
    if (d.hasTr && d.tr > sys.cap) sys.cap = d.tr;
    s->sys.push_back(sys);
    s->adj.emplace_back();
  }
  for (auto& [a, b] : def->lanes) {
    auto ia = keyIdx.find(a), ib = keyIdx.find(b);
    if (ia == keyIdx.end() || ib == keyIdx.end()) { std::fprintf(stderr, "bad lane %s-%s\n", a.c_str(), b.c_str()); continue; }
    double len = U::hypot(s->sys[ia->second].x - s->sys[ib->second].x, s->sys[ia->second].y - s->sys[ib->second].y);
    s->lanes.push_back({ia->second, ib->second, len});
    s->adj[ia->second].push_back({ib->second, len});
    s->adj[ib->second].push_back({ia->second, len});
  }
  int np = def->players;
  for (int i = 0; i < np; i++) {
    Player p;
    p.id = i; p.ai = i > 0;
    p.level = (i > 0 && (int)def->ai.size() > i - 1 && !def->ai[i - 1].empty()) ? def->ai[i - 1] : "normal";
    // def.bank ? (Array.isArray(def.bank) ? def.bank[i] || 0 : def.bank) : 4
    if (!def->bankSet) p.bank = 4;
    else if (def->bankArr) p.bank = i < (int)def->bank.size() ? def->bank[i] : 0;
    else p.bank = def->bank.empty() || def->bank[0] == 0 ? 4 : def->bank[0];
    p.col = def->colors.empty() ? i : def->colors[i];
    s->players.push_back(p);
  }
  // starting fleets
  for (size_t i = 0; i < def->systems.size(); i++) {
    const SysDef& d = def->systems[i];
    if (!d.hasF) continue;
    for (int k = 0; k < 3; k++) if (d.f[k]) addFleet((int)i, s->sys[i].owner, TYPES[k], d.f[k]);
  }
  if (def->keyIdx.empty()) def->keyIdx = keyIdx;
  s->goal = def->goal;
  return sp;
}
Sys& sysByKey(const Str& k) { return s->sys[s->def->keyIdx.at(k)]; }

/* ---------- fleets ---------- */
Fleet& addFleet(int sysId, int owner, char type, int n, double hp) {
  if (hp < 0) hp = n * RL::UNIT_HP;
  for (auto& f : s->fleets) if (f.at == sysId && f.o == owner && f.t == type) { f.n += n; f.hp += hp; return f; }
  Fleet f;
  f.id = s->nextId++; f.o = owner; f.t = type; f.n = n; f.hp = hp; f.at = sysId;
  s->fleets.push_back(f);
  return s->fleets.back();
}
Units unitsAt(int sysId, int owner) {
  Units r;
  for (auto& f : s->fleets) if (f.at == sysId && f.o == owner) r[f.t] += f.n;
  return r;
}

/* ---------- paths (Dijkstra over the lanes) ---------- */
Path path(int from, int to, const std::function<bool(int)>& allow) {
  Path out;
  int n = (int)s->sys.size();
  if (from == to) { out.ok = true; return out; }
  std::vector<double> dist(n, INFINITY);
  std::vector<int> prev(n, -1);
  std::vector<char> done(n, 0);
  dist[from] = 0;
  for (;;) {
    int u = -1;
    double best = INFINITY;
    for (int i = 0; i < n; i++) if (!done[i] && dist[i] < best) { best = dist[i]; u = i; }
    if (u < 0 || u == to) break;
    done[u] = 1;
    for (auto& e : s->adj[u]) {
      if (allow && e.to != to && !allow(e.to)) continue;
      double nd = dist[u] + e.len;
      if (nd < dist[e.to]) { dist[e.to] = nd; prev[e.to] = u; }
    }
  }
  if (dist[to] == INFINITY) return out;
  for (int v = to; v != from; v = prev[v]) out.p.insert(out.p.begin(), v);
  out.dist = dist[to];
  out.ok = true;
  return out;
}

/* ---------- orders ---------- */
static double edgeLen(int a, int b) { for (auto& e : s->adj[a]) if (e.to == b) return e.len; return 0; }
static void depart(Fleet& f, int from, std::vector<int> p) {
  f.at = -1;
  f.from = from;
  f.to = p.front();
  p.erase(p.begin());
  f.path = p;
  f.d = 0;
  f.len = edgeLen(from, f.to);
  f.dest = f.path.empty() ? f.to : f.path.back();
  const Sys &a = s->sys[from], &b = s->sys[f.to];
  f.ang = std::atan2(b.y - a.y, b.x - a.x);
}
// send fleets of the given types from one system to another; frac 0.5 sends half of each fleet
int order(int owner, int from, int to, const bool types[3], double frac) {
  if (from == to || s->over) return 0;
  Path p = path(from, to);
  if (!p.ok) return 0;
  int sent = 0;
  size_t count = s->fleets.size();  // fleets.slice(): the movers split off below are not looked at
  for (size_t i = 0; i < count; i++) {
    Fleet& f = s->fleets[i];
    int ti = f.t == 'B' ? 0 : f.t == 'S' ? 1 : 2;
    if (f.at != from || f.o != owner || !types[ti]) continue;
    int k = frac >= 1 ? f.n : (int)std::floor(f.n * frac);
    if (k <= 0) continue;
    if (k < f.n) {
      double hp = f.hp * ((double)k / f.n);
      f.hp -= hp; f.n -= k;
      Fleet m;
      m.id = s->nextId++; m.o = owner; m.t = f.t; m.n = k; m.hp = hp; m.at = from; m.ang = f.ang;
      s->fleets.push_back(m);
      depart(s->fleets.back(), from, p.p);
    } else depart(s->fleets[i], from, p.p);
    sent += k;
  }
  if (sent) { Ev e; e.owner = owner; e.from = from; e.to = to; e.n = sent; emit("launch", e); }
  return sent;
}
bool setMode(int owner, int sysId, char mode) {
  Sys& sys = s->sys[sysId];
  if (sys.owner != owner || sys.type != "ind") return false;
  sys.mode = mode;
  return true;
}
static Def& defOf(Sys& sys, const Str& kind) { return kind == "shield" ? sys.shield : sys.station; }
bool canBuy(int owner, int sysId, const Str& kind) {
  Sys& sys = s->sys[sysId];
  if (sys.owner != owner || sys.type == "ruin" || s->over) return false;
  if (defOf(sys, kind).on) return false;
  return s->players[owner].bank >= R::cost(kind);
}
bool buy(int owner, int sysId, const Str& kind) {
  if (!canBuy(owner, sysId, kind)) return false;
  Sys& sys = s->sys[sysId];
  s->players[owner].bank -= R::cost(kind);
  defOf(sys, kind) = {true, kind == "shield" ? RL::SHIELD_HP : RL::STATION_HP};
  Ev e; e.owner = owner; e.sys = sysId;
  emit(kind, e);
  return true;
}
void setRaze(int owner, int sysId, bool on) { s->sys[sysId].raze[owner] = on; }

/* ---------- helpers ---------- */
bool defended(const Sys& sys) { return (sys.shield.on && sys.shield.hp > 0) || (sys.station.on && sys.station.hp > 0); }
bool hostileFleetsAt(int sysId, int owner) {
  for (auto& f : s->fleets) if (f.at == sysId && f.o != owner) return true;
  return false;
}
// a system with enemy fleets or an enemy station stops fleets passing through
static bool blocks(const Sys& sys, int owner) {
  if (hostileFleetsAt(sys.id, owner)) return true;
  return sys.owner != owner && sys.station.on && sys.station.hp > 0;
}
static void eraseDead() { s->fleets.erase(std::remove_if(s->fleets.begin(), s->fleets.end(), [](const Fleet& f) { return f.dead; }), s->fleets.end()); }

/* ---------- effects (only for the display) ---------- */
void addFx(const Str& kind, double x, double y, const Str& col) {
  s->fx.push_back({kind, x, y, col, 0, kind == "bigboom" ? 1.2 : kind == "ring" ? 1.0 : 0.5});
}
static void updateFx(double dt) {
  for (auto& f : s->fx) f.t += dt;
  s->fx.erase(std::remove_if(s->fx.begin(), s->fx.end(), [](const Fx& f) { return f.t >= f.life; }), s->fx.end());
}

static void moveFleets(double dt) {
  for (size_t i = 0; i < s->fleets.size(); i++) {
    Fleet& f = s->fleets[i];
    if (f.at != -1) continue;
    f.d += RL::FLEET_SPEED * dt;
    if (f.d < f.len) continue;
    int node = f.to;
    const Sys& sys = s->sys[node];
    if (f.path.empty() || blocks(sys, f.o)) {
      // stop here and join a fleet of the same kind
      f.at = node; f.path.clear(); f.from = f.to = -1; f.d = 0;
      // (the browser version may also pick a fleet that has just joined another one this step, and its ships are
      // lost with it: a fleet that is already gone is skipped here)
      for (auto& g : s->fleets)
        if (&g != &f && !g.dead && g.at == node && g.o == f.o && g.t == f.t) { g.n += f.n; g.hp += f.hp; f.dead = true; break; }
      Ev e; e.owner = f.o; e.sys = node; e.type = f.t; e.blocked = f.dest != node;
      emit("arrive", e);
    } else {
      std::vector<int> rest = f.path;
      depart(f, node, rest);
    }
  }
  eraseDead();
}

/* ---------- supply ---------- */
// nearest own shipyard reachable through own systems
static bool supplyPath(int owner, int from, Path& best) {
  bool found = false;
  for (auto& t : s->sys) {
    if (t.owner != owner || t.type != "ind") continue;
    Path p;
    if (t.id == from) { p.ok = true; }
    else p = path(from, t.id, [owner](int i) { return s->sys[i].owner == owner; });
    if (p.ok && (!found || p.dist < best.dist)) { best = p; found = true; }
  }
  return found;
}
static void moveConvoys(double dt) {
  for (auto& c : s->convoys) {
    c.d += RL::CONVOY_SPEED * dt;
    if (c.d < c.len) continue;
    int node = c.to;
    const Sys& sys = s->sys[node];
    // intercepted: an enemy fleet in the system takes the load, a lost system destroys it
    const Fleet* raider = nullptr;
    for (auto& f : s->fleets) if (f.at == node && f.o != c.o) { raider = &f; break; }
    if (raider || sys.owner != c.o) {
      c.dead = true;
      Ev e; e.owner = c.o; e.sys = node;
      if (raider) { s->players[raider->o].bank += c.load; e.by = raider->o; emit("stolen", e); }
      else emit("convoyLost", e);
      continue;
    }
    if (c.path.empty()) {
      c.dead = true;
      s->players[c.o].bank += c.load * s->players[c.o].mult;
      if (c.o == 0) s->stats.delivered += c.load;
      Ev e; e.owner = c.o; e.sys = node; e.load = c.load;
      emit("delivered", e);
      continue;
    }
    c.from = node; c.to = c.path.front(); c.path.erase(c.path.begin()); c.d = 0;
    c.len = edgeLen(node, c.to);
  }
  s->convoys.erase(std::remove_if(s->convoys.begin(), s->convoys.end(), [](const Convoy& c) { return c.dead; }), s->convoys.end());
}
static bool sendConvoy(Sys& sys) {
  Path p;
  if (!supplyPath(sys.owner, sys.id, p)) return false;
  if (p.p.empty()) {  // the mine is itself a shipyard
    Player& pl = s->players[sys.owner];
    pl.bank += RL::CONVOY_LOAD * pl.mult;
    if (sys.owner == 0) s->stats.delivered += RL::CONVOY_LOAD;
    return true;
  }
  std::vector<int> rest = p.p;
  int to = rest.front();
  rest.erase(rest.begin());
  s->convoys.push_back({sys.owner, RL::CONVOY_LOAD, sys.id, to, rest, 0, edgeLen(sys.id, to)});
  return true;
}

static void economy(double dt) {
  for (auto& sys : s->sys) {
    int o = sys.owner;
    bool besieged;
    if (o >= 0) besieged = hostileFleetsAt(sys.id, o);
    else { besieged = false; for (auto& f : s->fleets) if (f.at == sys.id) { besieged = true; break; } }
    // ground troops recover while no enemy is in orbit
    if (!besieged && sys.troops < sys.cap) sys.troops = std::min(sys.cap, sys.troops + RL::TROOP_REGEN * dt);
    if (!besieged && sys.shield.on && sys.shield.hp < RL::SHIELD_HP) sys.shield.hp = std::min(RL::SHIELD_HP, sys.shield.hp + RL::SHIELD_REGEN * dt);
    if (!besieged && sys.station.on && sys.station.hp < RL::STATION_HP) sys.station.hp = std::min(RL::STATION_HP, sys.station.hp + 0.5 * dt);
    if (sys.strct < RL::STRUCT) {
      bool siege = false;
      for (auto& f : s->fleets) if (f.at == sys.id && f.t == 'S' && (f.o != o || sys.raze[f.o])) { siege = true; break; }
      if (!siege) sys.strct = std::min(RL::STRUCT, sys.strct + 2 * dt);
    }
    if (o < 0) continue;
    Player& pl = s->players[o];
    if (sys.type == "ind") {
      sys.baseT += dt;
      if (sys.baseT >= RL::BASE_TIME) { sys.baseT -= RL::BASE_TIME; pl.bank += 1; }
      if (sys.mode != 'o') {
        sys.buildT = std::min(RL::BUILD_TIME, sys.buildT + dt);
        double cost = R::cost(Str(1, sys.mode));
        if (sys.buildT >= RL::BUILD_TIME && pl.bank >= cost) {
          pl.bank -= cost; sys.buildT = 0;
          addFleet(sys.id, o, sys.mode, 1);
          if (o == 0) s->stats.built++;
          Ev e; e.owner = o; e.sys = sys.id; e.type = sys.mode;
          emit("built", e);
        }
      }
    } else if (sys.type == "res") {
      if (!besieged) {
        sys.resT += dt;
        if (sys.resT >= RL::RES_TIME) { sys.resT -= RL::RES_TIME; sys.stock = std::min(3.0, sys.stock + 1); }
      }
      if (sys.stock > 0 && !besieged && sendConvoy(sys)) sys.stock--;
    }
    // repair docks (and slowly shipyards) mend damaged ships
    double rate = sys.type == "rep" ? RL::REPAIR : sys.type == "ind" ? RL::REPAIR * 0.35 : 0;
    if (rate && !besieged)
      for (auto& f : s->fleets) if (f.at == sys.id && f.o == o) f.hp = std::min(f.n * RL::UNIT_HP, f.hp + rate * f.n * dt * 0.5);
  }
}

/* ---------- combat ---------- */
static void capture(Sys& sys, int invIdx);
static void razeSystem(Sys& sys, int by);
static void combat(double dt) {
  // fleets per system, in the order of the fleet list
  std::vector<std::vector<int>> byS(s->sys.size());
  for (size_t i = 0; i < s->fleets.size(); i++) if (s->fleets[i].at != -1) byS[s->fleets[i].at].push_back(s->fleets[i].id);
  for (auto& sys : s->sys) {
    sys.fight = std::max(0.0, sys.fight - dt);
    // the ids of the fleets here (the list is filtered between systems, so pointers would not last)
    std::vector<Fleet*> here;
    for (int id : byS[sys.id]) for (auto& f : s->fleets) if (f.id == id) { here.push_back(&f); break; }
    bool stationUp = sys.station.on && sys.station.hp > 0;
    if (here.empty()) continue;
    // damage per fleet, in the order the fleets were first hit (a Map in the browser)
    std::vector<std::pair<Fleet*, double>> dmg;
    auto addDmg = [&](Fleet* g, double d) {
      for (auto& e : dmg) if (e.first == g) { e.second = e.second + d; return; }
      dmg.push_back({g, 0 + d});
    };
    double defDmg = 0, groundDmg[4] = {0, 0, 0, 0}, razeDmg[4] = {0, 0, 0, 0};
    bool hasGround[4] = {false, false, false, false}, hasRaze[4] = {false, false, false, false};
    bool any = false;
    for (Fleet* f : here) {
      const RL::Dps& D = RL::DPS(f->t);
      double u = f->n;
      std::vector<Fleet*> foes;
      for (Fleet* g : here) if (g->o != f->o) foes.push_back(g);
      bool sysHostile = sys.owner != f->o;
      // a target of the raze operation that has been captured can still be razed by its new owner
      if (!sysHostile && f->t == 'S' && sys.raze[f->o]) { razeDmg[f->o] += D.raze * u * dt; hasRaze[f->o] = true; any = true; }
      if (!foes.empty() && D.fleet) {
        double tot = 0;
        for (Fleet* g : foes) tot += g->hp;
        for (Fleet* g : foes) addDmg(g, (D.fleet * u * dt * g->hp) / tot);
        any = true;
      }
      if (sysHostile && defended(sys)) {
        if (D.def && (f->t != 'B' || foes.empty())) { defDmg += D.def * u * dt; any = true; }
      } else if (sysHostile && sys.type != "ruin") {
        if (f->t == 'S' && sys.raze[f->o]) {
          razeDmg[f->o] = razeDmg[f->o] + D.raze * u * dt; hasRaze[f->o] = true; any = true;
        } else if (D.ground && sys.troops > 0) {
          groundDmg[f->o] = groundDmg[f->o] + D.ground * u * dt; hasGround[f->o] = true; any = true;
        }
      }
    }
    // the station fires at every hostile fleet in orbit
    if (stationUp) {
      std::vector<Fleet*> foes;
      for (Fleet* g : here) if (g->o != sys.owner) foes.push_back(g);
      double tot = 0;
      for (Fleet* g : foes) tot += g->hp;
      for (Fleet* g : foes) addDmg(g, (RL::STATION_DPS * dt * g->hp) / tot);
      if (!foes.empty()) any = true;
    }
    if (!any) continue;
    sys.fight = 0.4;
    // apply
    for (auto& [f, d] : dmg) {
      f->hp -= d;
      int n = std::max(0, (int)std::ceil(f->hp / RL::UNIT_HP - 1e-6));
      if (n < f->n) {
        int lost = f->n - n;
        if (f->o == 0) s->stats.lost += lost; else s->stats.killed += lost;
        f->n = n;
        Ev e; e.owner = f->o; e.sys = sys.id; e.n = lost; e.type = f->t;
        emit("unitLost", e);
        double fx = sys.x + U::rand(-30, 30), fy = sys.y + U::rand(-30, 30);
        addFx("boom", fx, fy, D::col(f->o));
      }
      if (f->n <= 0) { f->dead = true; Ev e; e.owner = f->o; e.sys = sys.id; e.type = f->t; emit("fleetLost", e); }
    }
    if (defDmg > 0) {
      if (sys.shield.on && sys.shield.hp > 0) {
        sys.shield.hp -= defDmg;
        if (sys.shield.hp <= 0) {
          double rest = -sys.shield.hp;
          sys.shield = {};
          Ev e; e.sys = sys.id; e.owner = sys.owner; emit("shieldDown", e);
          if (sys.station.on) sys.station.hp -= rest;
        }
      } else if (sys.station.on) sys.station.hp -= defDmg;
      if (sys.station.on && sys.station.hp <= 0) {
        sys.station = {};
        addFx("bigboom", sys.x, sys.y, D::col(sys.owner));
        Ev e; e.sys = sys.id; e.owner = sys.owner; emit("stationDown", e);
      }
    }
    double gsum = 0;
    for (int o = 0; o < 4; o++) if (hasGround[o]) gsum += groundDmg[o];
    if (gsum > 0) sys.troops = std::max(0.0, sys.troops - gsum);
    int firstRazer = -1;
    for (int o = 0; o < 4; o++) if (hasRaze[o]) { sys.strct -= razeDmg[o]; if (firstRazer < 0) firstRazer = o; }
    eraseDead();
    if (sys.strct <= 0) { razeSystem(sys, firstRazer); continue; }
    // invasion: no troops, no defences and no other fleets left
    if (sys.troops <= 0.001 && !defended(sys) && sys.type != "ruin") {
      int inv = -1;
      bool one = true, razing = false;
      int owner0 = -2;
      for (size_t i = 0; i < s->fleets.size(); i++) {
        const Fleet& f = s->fleets[i];
        if (f.at != sys.id) continue;
        if (owner0 == -2) owner0 = f.o; else if (f.o != owner0) one = false;
        if (inv < 0 && f.t == 'I' && f.o != sys.owner) inv = (int)i;
        if (f.t == 'S' && sys.raze[f.o] && !s->players[f.o].ai) razing = true;
      }
      // the player's invaders wait in orbit while his siege fleets raze the system
      if (inv >= 0 && one && !razing) capture(sys, inv);
    }
  }
}
int colIdx(int o) { return o < 0 ? -1 : s && o < (int)s->players.size() ? s->players[o].col : o; }

static void capture(Sys& sys, int invIdx) {
  int old = sys.owner;
  Fleet& inv = s->fleets[invIdx];
  int io = inv.o;
  sys.owner = io;
  sys.troops = std::min(sys.cap, inv.n * RL::TROOPS_PER_INVADER);
  for (bool& r : sys.raze) r = false;
  sys.buildT = 0; sys.stock = 0; sys.resT = 0; sys.strct = RL::STRUCT;
  if (sys.type == "ind") sys.mode = 'B';
  // the invasion force lands and becomes the garrison
  inv.dead = true;
  eraseDead();
  if (io == 0) s->stats.captured++;
  addFx("ring", sys.x, sys.y, D::col(io));
  Ev e; e.sys = sys.id; e.owner = io; e.from = old;
  emit("captured", e);
}
static void razeSystem(Sys& sys, int by) {
  int old = sys.owner;
  sys.type = "ruin"; sys.owner = -1; sys.cap = 0; sys.troops = 0; sys.shield = {}; sys.station = {};
  sys.strct = RL::STRUCT; for (bool& r : sys.raze) r = false; sys.stock = 0;
  if (by == 0) s->stats.razed++;
  addFx("bigboom", sys.x, sys.y, "#ffb060");
  addFx("ring", sys.x, sys.y, "#ffb060");
  Ev e; e.sys = sys.id; e.owner = old; e.by = by;
  emit("razed", e);
}

/* ---------- victory and defeat ---------- */
bool alive(int o) {
  for (auto& x : s->sys) if (x.owner == o) return true;
  for (auto& f : s->fleets) if (f.o == o) return true;
  return false;
}
// a target of a capture operation: taken, or gone for good because somebody razed it
static bool taken(const Sys& x) { return x.owner == 0 || x.type == "ruin"; }
Progress progress() {
  const Goal& g = s->goal;
  auto own = [](const Str& k) { return taken(sysByKey(k)); };
  char b[160];
  if (g.type == "ownAll") {
    int all = 0, n = 0;
    for (auto& x : s->sys) if (x.type != "ruin") { all++; if (x.owner == 0) n++; }
    std::snprintf(b, sizeof b, "Systems held %d / %d", n, all);
    return {b, (double)n / all};
  }
  if (g.type == "collect") { std::snprintf(b, sizeof b, "Supply delivered %g / %d", s->stats.delivered, g.n); return {b, s->stats.delivered / g.n}; }
  if (g.type == "capture") { int n = 0; for (auto& k : g.sys) n += own(k); std::snprintf(b, sizeof b, "Targets taken %d / %d", n, (int)g.sys.size()); return {b, (double)n / g.sys.size()}; }
  if (g.type == "raze") { int n = 0; for (auto& k : g.sys) n += sysByKey(k).type == "ruin"; std::snprintf(b, sizeof b, "Targets razed %d / %d", n, (int)g.sys.size()); return {b, (double)n / g.sys.size()}; }
  if (g.type == "hold") return {"Hold " + sysByKey(g.sys[0]).name + ": " + fmtT(std::max(0.0, g.time - s->holdT)), s->holdT / g.time};
  int foes = 0, n = 0;
  for (auto& p : s->players) if (p.id > 0) { foes++; if (!p.alive) n++; }
  std::snprintf(b, sizeof b, "Enemies defeated %d / %d", n, foes);
  return {b, (double)n / foes};
}
static void finish(bool win, const Str& why) {
  s->over = Over{win, why, s->t};
  Ev e; e.why = why;
  emit(win ? "win" : "lose", e);
}
static void checkEnd(double dt) {
  const Goal& g = s->goal;
  for (auto& p : s->players) if (p.alive && !alive(p.id)) { p.alive = false; Ev e; e.owner = p.id; emit("eliminated", e); }
  if (!s->players[0].alive) return finish(false, "Your forces have been wiped out.");
  if (!g.keep.empty() && sysByKey(g.keep).owner != 0) return finish(false, sysByKey(g.keep).name + " has fallen.");
  if (g.limit && s->t > g.limit) return finish(false, "Time ran out.");
  bool won = false;
  if (g.type == "ownAll") { won = true; for (auto& x : s->sys) if (!(x.type == "ruin" || x.owner == 0)) won = false; }
  else if (g.type == "collect") won = s->stats.delivered >= g.n;
  else if (g.type == "capture") { won = true; for (auto& k : g.sys) if (!taken(sysByKey(k))) won = false; }
  else if (g.type == "raze") { won = true; for (auto& k : g.sys) if (sysByKey(k).type != "ruin") won = false; }
  else if (g.type == "hold") { if (sysByKey(g.sys[0]).owner == 0) s->holdT += dt; won = s->holdT >= g.time; }
  else { won = true; for (auto& p : s->players) if (p.id != 0 && p.alive) won = false; }
  if (g.type != "elim" && g.type != "ownAll" && !won && s->players.size() > 1) {
    bool all = true;
    for (auto& p : s->players) if (p.id != 0 && p.alive) all = false;
    if (all) won = true;
  }
  if (won) finish(true, "All objectives complete.");
}

/* ---------- simulation step ---------- */
void update(double dt) {
  if (s->over) { updateFx(dt); return; }
  s->t += dt;
  moveFleets(dt);
  moveConvoys(dt);
  combat(dt);
  economy(dt);
  updateFx(dt);
  checkEnd(dt);
}
}  // namespace G
}  // namespace SL
