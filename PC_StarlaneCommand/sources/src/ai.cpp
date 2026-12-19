// STARLANE COMMAND (native): the computer commanders (js/ai.js). Each one looks at the map every second or so, sets
// what its shipyards build, buys defences, answers threats and launches attacks.
#include "game.h"
#include "jssort.h"

namespace SL {
namespace AI {
using G::s;
// grace: seconds at the start in which a commander only claims unowned systems
static const G::Level EASY{3.2, 2.0, {0.45, 0.15, 0.4}, 0.7, 0.3, 0.15, 120};
static const G::Level NORMAL{2.0, 1.6, {0.5, 0.2, 0.3}, 0.85, 0.6, 0.35, 60};
static const G::Level HARD{1.1, 1.25, {0.5, 0.2, 0.3}, 1.05, 0.9, 0.6, 25};
static double VALUE(const Str& t) { return t == "ind" ? 4 : t == "res" ? 3 : t == "rep" ? 2 : t == "out" ? 1 : 0.3; }
static double STR(char t) { return t == 'B' ? 1 : t == 'S' ? 0.3 : 0.25; }

void init(G::Sim& sim) {
  for (auto& p : sim.players)
    if (p.ai) {
      p.L = p.level == "easy" ? &EASY : p.level == "hard" ? &HARD : &NORMAL;
      p.mult = p.L->mult; p.aiT = 1 + p.id * 0.3;
    }
}

// distances from one system to all others
static std::vector<double> distAll(int from) {
  int n = (int)s->sys.size();
  std::vector<double> dist(n, INFINITY);
  std::vector<char> done(n, 0);
  dist[from] = 0;
  for (;;) {
    int u = -1;
    double b = INFINITY;
    for (int i = 0; i < n; i++) if (!done[i] && dist[i] < b) { b = dist[i]; u = i; }
    if (u < 0) break;
    done[u] = 1;
    for (auto& e : s->adj[u]) if (dist[u] + e.len < dist[e.to]) dist[e.to] = dist[u] + e.len;
  }
  return dist;
}
static double strength(const Units& u) { return u.B * STR('B') + u.S * STR('S') + u.I * STR('I'); }
static double hostileStrengthAt(int sysId, int o, bool incoming = true) {
  double t = 0;
  for (auto& f : s->fleets) {
    if (f.o == o) continue;
    if (f.at == sysId || (incoming && f.at == -1 && f.dest == sysId)) t += f.n * STR(f.t);
  }
  return t;
}

// idle armies per system, in the order they were first found (a Map in the browser)
struct Armies {
  std::vector<std::pair<int, Units>> list;
  Units* get(int sid) { for (auto& e : list) if (e.first == sid) return &e.second; return nullptr; }
};

static void think(G::Player& p) {
  int o = p.id;
  const G::Level& L = *p.L;
  std::vector<G::Sys*> mine;
  for (auto& x : s->sys) if (x.owner == o) mine.push_back(&x);
  Units total;
  for (auto& f : s->fleets) if (f.o == o) total[f.t] += f.n;
  auto frontier = [&](const G::Sys& x) {
    for (auto& e : s->adj[x.id]) if (s->sys[e.to].owner != o) return true;
    return false;
  };

  /* 1 – production */
  int enemyDef = 0;
  for (auto& x : s->sys) if (x.owner != o && G::defended(x)) enemyDef++;
  double mix[3] = {L.mix[0], L.mix[1], L.mix[2]};
  if (enemyDef > 3) { mix[1] += 0.1; mix[0] -= 0.1; }
  double sum = total.B + total.S + total.I + 3;
  for (G::Sys* x : mine) {
    if (x->type != "ind") continue;
    char best = 'B';
    double bd = -INFINITY;
    const char T[3] = {'B', 'S', 'I'};
    for (int k = 0; k < 3; k++) { double d = mix[k] * sum - total[T[k]]; if (d > bd) { bd = d; best = T[k]; } }
    x->mode = best;
    total[best] += 0.5;  // spread modes over several shipyards
  }

  /* 2 – defences on valuable border systems */
  if (U::chance(L.defend)) {
    const double reserve = 4;
    std::vector<G::Sys*> cands;
    for (G::Sys* x : mine) if (x->type != "ruin" && frontier(*x)) cands.push_back(x);
    AG::jsSort<G::Sys*>(cands, [&](G::Sys* const& a, G::Sys* const& b) {
      return VALUE(b->type) - VALUE(a->type) + (hostileStrengthAt(b->id, o) - hostileStrengthAt(a->id, o)) * 0.5;
    });
    for (G::Sys* x : cands) {
      if (VALUE(x->type) < 2 && !hostileStrengthAt(x->id, o)) continue;
      if (!x->station.on && p.bank >= R::cost("station") + reserve) { G::buy(o, x->id, "station"); break; }
      if (x->station.on && !x->shield.on && p.bank >= R::cost("shield") + reserve) { G::buy(o, x->id, "shield"); break; }
    }
  }

  // idle armies per system
  Armies armies;
  for (auto& f : s->fleets) {
    if (f.o != o || f.at == -1) continue;
    Units* a = armies.get(f.at);
    if (!a) { armies.list.push_back({f.at, Units()}); a = &armies.list.back().second; }
    (*a)[f.t] += f.n;
  }

  /* 3 – answer threats */
  struct Th { G::Sys* x; double t; };
  std::vector<Th> threatened;
  for (G::Sys* x : mine) { double t = hostileStrengthAt(x->id, o); if (t > 0) threatened.push_back({x, t}); }
  AG::jsSort<Th>(threatened, [](const Th& a, const Th& b) { return VALUE(b.x->type) * b.t - VALUE(a.x->type) * a.t; });
  for (auto& [x, t] : threatened) {
    Units* hp = armies.get(x->id);
    Units here = hp ? *hp : Units();
    double def = strength(here) + (x->station.on ? 3 : 0) + (x->shield.on ? 1 : 0);
    if (def >= t * 1.1) continue;
    std::vector<double> dist = distAll(x->id);
    for (auto& [sid, a] : armies.list) {
      if (sid == x->id || !a.B || dist[sid] > 380) continue;
      const G::Sys& own = s->sys[sid];
      if (own.owner == o && hostileStrengthAt(sid, o) > 0) continue;
      const bool onlyB[3] = {true, false, false};
      if (G::order(o, sid, x->id, onlyB, 1)) { a.B = 0; break; }
    }
  }

  /* 4 – attack or gather */
  for (auto& [sid, a] : armies.list) {
    if (!a.B && !a.I && !a.S) continue;
    G::Sys& at = s->sys[sid];
    // fleets in a hostile system are busy fighting there
    if (at.owner != o && (G::hostileFleetsAt(sid, o) || at.troops > 0 || G::defended(at))) {
      // siege fleets without invaders raze enemy mines and yards
      if (a.S && !a.I && at.owner >= 0 && (at.type == "res" || at.type == "ind") && U::chance(L.raze * 0.3)) G::setRaze(o, sid, true);
      if (a.I) G::setRaze(o, sid, false);
      continue;
    }
    if (hostileStrengthAt(sid, o) > 0 && at.owner == o) continue;
    std::vector<double> dist = distAll(sid);
    G::Sys* best = nullptr;
    double bs = 0;
    for (auto& t : s->sys) {
      if (t.owner == o || t.id == sid || dist[t.id] == INFINITY) continue;
      if (t.type == "ruin") continue;
      if (s->t < L.grace && t.owner >= 0) continue;
      double enemyF = hostileStrengthAt(t.id, o);
      double needB = (enemyF * L.margin) + (t.station.on ? 4 : 0);
      double defHp = (t.shield.on ? t.shield.hp : 0) + (t.station.on ? t.station.hp : 0);
      double needS = defHp > 0 ? std::max(1.0, std::ceil(defHp / 45)) : 0;
      double needI = std::max(2.0, std::ceil(t.troops / 3) + 1);
      if (a.B < needB || a.S < needS || a.I < needI) continue;
      double v = VALUE(t.type) * (t.owner >= 0 ? 1.3 : 1);
      double sc = v / (1 + dist[t.id] / 160) / (1 + enemyF * 0.1);
      if (sc > bs) { bs = sc; best = &t; }
    }
    if (best) {
      // leave some battle ships at home when it is threatened or a valuable border system
      double frac = 1;
      if (at.owner == o && at.type == "ind" && frontier(at) && a.B >= 4) frac = 0.5;
      if (frac < 1) {
        const bool tb[3] = {true, false, false}, tsi[3] = {false, true, true};
        G::order(o, sid, best->id, tb, frac);
        G::order(o, sid, best->id, tsi, 1);
      } else {
        const bool all[3] = {true, true, true};
        G::order(o, sid, best->id, all, 1);
      }
      continue;
    }
    // gather: armies in the rear move towards the nearest border system
    if (at.owner == o && !frontier(at)) {
      G::Sys* tgt = nullptr;
      double bd = INFINITY;
      for (G::Sys* x : mine) if (frontier(*x) && dist[x->id] < bd) { bd = dist[x->id]; tgt = x; }
      const bool all[3] = {true, true, true};
      if (tgt && (a.B + a.S + a.I) >= 2) G::order(o, sid, tgt->id, all, 1);
    } else if (at.owner == o) {
      // on the border: join the biggest neighbouring army so forces grow
      int tgt = -1;
      double big = strength(a);
      for (auto& e : s->adj[sid]) {
        int j = e.to;
        Units* b = armies.get(j);
        if (b && s->sys[j].owner == o && strength(*b) > big) { big = strength(*b); tgt = j; }
      }
      const bool all[3] = {true, true, true};
      if (tgt != -1 && U::chance(0.5)) G::order(o, sid, tgt, all, 1);
    }
  }
}

void update(double dt) {
  if (s->over) return;
  for (auto& p : s->players) {
    if (!p.ai || !p.alive) continue;
    p.aiT -= dt;
    if (p.aiT > 0) continue;
    p.aiT = p.L->every * U::rand(0.85, 1.15);
    think(p);
  }
}
}  // namespace AI
}  // namespace SL
