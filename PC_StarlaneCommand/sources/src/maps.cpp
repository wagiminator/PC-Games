// STARLANE COMMAND (native): the campaign operations and the skirmish map generator (js/maps.js). The generator draws
// from the seeded xorshift generator of the browser version, so a seed gives the same sector there and here.
#include <set>
#include "game.h"
#include "jssort.h"
#include "store.h"

namespace SL {
std::vector<MissionPtr> MISSIONS;

// compact system notation: "key x y type owner troops extras…"
// type: ind res rep out · owner: - (neutral) or 0..3 · extras: sh st B3 S1 I4 cap8
static SysDef sys(const char* line) {
  std::vector<Str> tok;
  Str cur;
  for (const char* p = line;; p++) {
    if (*p == ' ' || !*p) { if (!cur.empty()) tok.push_back(cur); cur.clear(); if (!*p) break; }
    else cur += *p;
  }
  SysDef d;
  d.k = tok[0]; d.n = tok[0]; d.x = std::stod(tok[1]); d.y = std::stod(tok[2]); d.t = tok[3];
  d.o = tok[4] == "-" ? -1 : std::stoi(tok[4]);
  if (tok.size() > 5 && tok[5] != "-") { d.hasTr = true; d.tr = std::stod(tok[5]); }
  for (size_t i = 6; i < tok.size(); i++) {
    const Str& e = tok[i];
    if (e == "sh") d.sh = true;
    else if (e == "st") d.st = true;
    else if (e.rfind("cap", 0) == 0) { d.hasCap = true; d.cap = std::stod(e.substr(3)); }
    else if (e[0] == 'B' || e[0] == 'S' || e[0] == 'I') { d.hasF = true; d.f[e[0] == 'B' ? 0 : e[0] == 'S' ? 1 : 2] = std::stoi(e.substr(1)); }
  }
  return d;
}
static std::vector<std::pair<Str, Str>> lanes(const char* s) {
  std::vector<std::pair<Str, Str>> out;
  Str cur;
  for (const char* p = s;; p++) {
    if (*p == ' ' || !*p) {
      if (!cur.empty()) { size_t m = cur.find('-'); out.push_back({cur.substr(0, m), cur.substr(m + 1)}); }
      cur.clear();
      if (!*p) break;
    } else cur += *p;
  }
  return out;
}
static void names(MapDef& m, std::initializer_list<std::pair<const char*, const char*>> nm) {
  for (auto& s : m.systems) for (auto& [k, v] : nm) if (s.k == k) s.n = v;
}
static const char* STARS[] = {"Achernar", "Adhara", "Alcor", "Aldhibah", "Alhena", "Alkaid", "Alnair", "Alphard", "Alrami", "Altair", "Ankaa", "Arneb", "Ascella", "Atria", "Avior",
  "Bellatrix", "Caph", "Castor", "Chara", "Cursa", "Dabih", "Deneb", "Diphda", "Elnath", "Eltanin", "Enif", "Fomalhaut", "Gacrux", "Gienah", "Hadar", "Hamal",
  "Izar", "Kochab", "Lesath", "Maia", "Markab", "Menkar", "Merak", "Miaplac", "Mintaka", "Mira", "Mirach", "Muphrid", "Naos", "Nashira", "Nunki", "Peacock",
  "Phact", "Polaris", "Pollux", "Rasalas", "Regor", "Rigel", "Ruchbah", "Sabik", "Sadr", "Saiph", "Scheat", "Shaula", "Sirius", "Spica", "Suhail", "Talitha",
  "Tarazed", "Thuban", "Unuk", "Vega", "Wezen", "Zaniah", "Zosma", "Acrux", "Albireo", "Algol", "Arcturus", "Capella", "Denebola", "Electra", "Mizar"};

/* ================= campaign ================= */
void initMissions() {
  MISSIONS.clear();
#include "missions.inc"
}

/* ================= map generator ================= */
// Math.round
static double jsRound(double x) { double r = std::floor(x); return x - r >= 0.5 ? r + 1 : r; }
// spreads systems with a minimum distance, links them by short lanes that never cross, and places the players far apart
// with a shipyard, a mine and an outpost each
std::shared_ptr<MapDef> generate(const GenOpt& opt) {
  double seed = opt.seed;
  if (!seed) seed = (double)(int)(U::random() * 1e9);
  U::Rng rnd((uint32_t)(int64_t)seed);
  const int np = opt.players, n = opt.n;
  const double X0 = 70, X1 = 890, Y0 = 90, Y1 = 660, cx = (X0 + X1) / 2, cy = (Y0 + Y1) / 2;
  struct P { double x, y; };
  for (int attempt = 0; attempt < 40; attempt++) {
    std::vector<P> pts;
    double a0 = rnd() * U::TAU;
    for (int i = 0; i < np; i++) {
      double a = a0 + (i * U::TAU) / np;
      pts.push_back({cx + std::cos(a) * (X1 - X0) * 0.43, cy + std::sin(a) * (Y1 - Y0) * 0.42});
    }
    int tries = 0;
    double minD = std::sqrt(((X1 - X0) * (Y1 - Y0)) / n) * 0.78;
    while ((int)pts.size() < n && tries++ < 6000) {
      double px = X0 + rnd() * (X1 - X0);
      double py = Y0 + rnd() * (Y1 - Y0);
      bool okp = true;
      for (auto& q : pts) if (!(U::hypot(px - q.x, py - q.y) > minD)) { okp = false; break; }
      if (okp) pts.push_back({px, py});
    }
    if (pts.size() < n * 0.85) continue;
    const int N = (int)pts.size();
    // lanes: shortest first, no crossings, at most four per system
    struct Cand { int i, j; double l; };
    std::vector<Cand> cand;
    for (int i = 0; i < N; i++) for (int j = i + 1; j < N; j++) cand.push_back({i, j, U::hypot(pts[i].x - pts[j].x, pts[i].y - pts[j].y)});
    AG::jsSort<Cand>(cand, [](const Cand& a, const Cand& b) { return a.l - b.l; });
    std::vector<std::pair<int, int>> E;
    std::vector<int> deg(N, 0);
    auto sgn = [](double v) { return v > 0 ? 1 : v < 0 ? -1 : 0; };
    auto o = [&](const P& p, const P& q, const P& r) { return sgn((q.x - p.x) * (r.y - p.y) - (q.y - p.y) * (r.x - p.x)); };
    auto cross = [&](int a, int b, int c, int d) {
      if (a == c || a == d || b == c || b == d) return false;
      return o(pts[a], pts[b], pts[c]) != o(pts[a], pts[b], pts[d]) && o(pts[c], pts[d], pts[a]) != o(pts[c], pts[d], pts[b]);
    };
    auto crossesAny = [&](int i, int j) { for (auto& [a, b] : E) if (cross(i, j, a, b)) return true; return false; };
    // keep lanes away from systems they pass by
    auto nearPt = [&](int a, int b) {
      for (int k = 0; k < N; k++) {
        if (k == a || k == b) continue;
        const P &A = pts[a], &B = pts[b], &p = pts[k];
        double dx = B.x - A.x, dy = B.y - A.y, l2 = dx * dx + dy * dy;
        double t = U::clamp(((p.x - A.x) * dx + (p.y - A.y) * dy) / l2, 0, 1);
        if (U::hypot(A.x + dx * t - p.x, A.y + dy * t - p.y) < 34) return true;
      }
      return false;
    };
    double maxLen = minD * 2.1;
    for (auto& c : cand) {
      if (c.l > maxLen || deg[c.i] >= 4 || deg[c.j] >= 4) continue;
      if (crossesAny(c.i, c.j) || nearPt(c.i, c.j)) continue;
      E.push_back({c.i, c.j}); deg[c.i]++; deg[c.j]++;
    }
    // connect all components
    auto comp = [&](std::vector<int>& id) {
      id.assign(N, -1);
      int cnt = 0;
      for (int i = 0; i < N; i++) {
        if (id[i] >= 0) continue;
        std::vector<int> st{i};
        id[i] = cnt;
        while (!st.empty()) {
          int u = st.back(); st.pop_back();
          for (auto& [a, b] : E) { int v = a == u ? b : b == u ? a : -1; if (v >= 0 && id[v] < 0) { id[v] = cnt; st.push_back(v); } }
        }
        cnt++;
      }
      return cnt;
    };
    std::vector<int> cid;
    int cc = comp(cid), guard = 0;
    while (cc > 1 && guard++ < 50) {
      const Cand* e = nullptr;
      for (auto& c : cand) if (cid[c.i] != cid[c.j] && !crossesAny(c.i, c.j)) { e = &c; break; }
      if (!e) break;
      E.push_back({e->i, e->j}); deg[e->i]++; deg[e->j]++;
      cc = comp(cid);
    }
    if (cc > 1) continue;
    bool lonely = false;
    for (int i = 0; i < N; i++) if (deg[i] == 0) lonely = true;
    if (lonely) continue;
    // types and owners
    std::vector<const char*> nm(std::begin(STARS), std::end(STARS));
    for (int i = (int)nm.size() - 1; i > 0; i--) { int j = (int)std::floor(rnd() * (i + 1)); std::swap(nm[i], nm[j]); }
    auto def = std::make_shared<MapDef>();
    std::vector<SysDef>& systems = def->systems;
    for (int i = 0; i < N; i++) {
      SysDef d;
      d.k = "S" + std::to_string(i); d.n = nm[i % nm.size()]; d.x = jsRound(pts[i].x); d.y = jsRound(pts[i].y); d.t = "out"; d.o = -1;
      systems.push_back(d);
    }
    std::set<int> taken;
    auto nb = [&](int i) { std::vector<int> r; for (auto& [a, b] : E) if (a == i || b == i) r.push_back(a == i ? b : a); return r; };
    for (int i = 0; i < np; i++) {
      SysDef& sd = systems[i];
      sd.t = "ind"; sd.o = i; sd.hasTr = true; sd.tr = 12; sd.hasF = true; sd.f[0] = 3; sd.f[1] = 1; sd.f[2] = 3;
      taken.insert(i);
      std::vector<int> near;
      for (int j : nb(i)) if (!taken.count(j)) near.push_back(j);
      AG::jsSort<int>(near, [&](const int& a, const int& b) {
        return U::hypot(pts[a].x - pts[i].x, pts[a].y - pts[i].y) - U::hypot(pts[b].x - pts[i].x, pts[b].y - pts[i].y);
      });
      if (near.size() > 0) { systems[near[0]].t = "res"; systems[near[0]].hasTr = true; systems[near[0]].tr = 3; taken.insert(near[0]); }
      if (near.size() > 1) { systems[near[1]].t = "out"; systems[near[1]].hasTr = true; systems[near[1]].tr = 3; taken.insert(near[1]); }
    }
    std::vector<int> rest;
    for (int i = 0; i < N; i++) if (!taken.count(i)) rest.push_back(i);
    // shuffle with the seeded generator
    for (int i = (int)rest.size() - 1; i > 0; i--) { int j = (int)std::floor(rnd() * (i + 1)); std::swap(rest[i], rest[j]); }
    for (size_t k = 0; k < rest.size(); k++) {
      double f = (double)k / rest.size();
      SysDef& sd = systems[rest[k]];
      sd.t = f < 0.32 ? "res" : f < 0.42 ? "ind" : f < 0.52 ? "rep" : "out";
      double dmin = INFINITY;
      for (int q = 0; q < np; q++) dmin = std::min(dmin, U::hypot(systems[q].x - sd.x, systems[q].y - sd.y));
      sd.hasTr = true;
      sd.tr = jsRound(U::clamp(3 + dmin / 70, 3, 9));
      if (sd.t == "ind") sd.tr = std::min(10.0, sd.tr + 2);
      if (opt.stations && dmin > 300 && rnd() < 0.3) sd.st = true;
    }
    def->players = np;
    def->ai = opt.ai;
    if (opt.bankSet) { def->bank = opt.bank; def->bankArr = opt.bankArr; def->bankSet = true; }
    else { def->bank = {6}; def->bankArr = false; def->bankSet = true; }
    for (auto& [a, b] : E) def->lanes.push_back({"S" + std::to_string(a), "S" + std::to_string(b)});
    return def;
  }
  std::fprintf(stderr, "map generation failed\n");
  return nullptr;
}

// expand a mission into a playable definition
std::shared_ptr<MapDef> buildMission(const MapDef& m) {
  auto def = std::make_shared<MapDef>(m);
  def->keyIdx.clear();
  if (m.gen.on) {
    auto g = generate(m.gen);
    def->players = g->players; def->ai = g->ai; def->bank = g->bank; def->bankArr = g->bankArr; def->bankSet = g->bankSet;
    def->systems = g->systems; def->lanes = g->lanes;
  }
  return def;
}
SkirmishOpt lastSkirmish;
void saveSkirmish() {
  Store::set("skirmish.players", (double)lastSkirmish.players);
  Store::set("skirmish.size", lastSkirmish.size);
  Store::set("skirmish.level", lastSkirmish.level);
  Store::set("skirmish.seed", lastSkirmish.seed);
}
std::shared_ptr<MapDef> skirmish(const SkirmishOpt& opt) {
  GenOpt g;
  g.seed = opt.seed;
  g.n = opt.size == "small" ? 16 : opt.size == "large" ? 32 : 24;
  g.players = opt.players;
  g.ai.assign(opt.players - 1, opt.level);
  g.bank = {10};
  for (int i = 1; i < opt.players; i++) g.bank.push_back(6);
  g.bankArr = g.bankSet = true;
  auto def = generate(g);
  def->id = "skirmish"; def->name = "Skirmish";
  static const std::vector<Str> SONGS = {"ops1", "ops2", "ops3"};
  def->song = U::pick(SONGS);
  def->goal = Goal();
  def->goal.type = "elim";
  def->brief = "Defeat every rival command.";
  return def;
}
std::shared_ptr<MapDef> freshDef(const MissionPtr& m) { return m ? buildMission(*m) : skirmish(lastSkirmish); }
}  // namespace SL
