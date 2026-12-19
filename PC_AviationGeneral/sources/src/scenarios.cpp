// AVIATION GENERAL (native): the scenarios (js/maps.js: the tutorial, built from features) and the campaigns
// (js/campaign.js: a map generator – rivers, ridges, forests, towns, roads and bridges from a seed – the four armies'
// ten battles each, the orders of battle and the player's progress). Every battle is built from a fixed seed, so it is
// the same every time, and the same as in the browser version: the photo maps were drawn from these maps.
#include <cmath>
#include <deque>
#include <memory>
#include <regex>
#include "jssort.h"
#include "rules.h"
#include "store.h"

namespace AG {
using namespace G;
std::vector<const Scenario*> SCENARIOS;
static std::deque<std::unique_ptr<Scenario>> keep;  // scenarios live as long as the program (states point to them)
static double jsRound(double v) { return std::floor(v + 0.5); }
template <class V, class T> static bool has(const V& v, const T& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
// Math.hypot as V8 computes it (scaled, with Kahan summation) – not always the same last bit as std::hypot
static double jsHypot(double a, double b) {
  a = std::fabs(a); b = std::fabs(b);
  double mx = std::max(a, b);
  if (mx == 0) return 0;
  double sum = 0, comp = 0;
  for (double v : {a, b}) { double n = v / mx, summand = n * n - comp, pre = sum + summand; comp = (pre - sum) - summand; sum = pre; }
  return std::sqrt(sum) * mx;
}

/* ======================= the tutorial: Operation Brückenkopf ======================= */
static void buildBridgehead(State& S) {
  for (int i = 0; i < S.scen->W * S.scen->H; i++) { Hex h; h.v = (i * 7919) % 13; S.hex.push_back(h); }
  auto at = [&](int c, int r) -> Hex* { int i = idx(c, r); return i < 0 ? nullptr : &S.hex[i]; };
  using L = std::vector<std::pair<int, int>>;
  auto set = [&](const L& list, const std::function<void(Hex&)>& f) { for (auto& [c, r] : list) if (Hex* h = at(c, r)) f(*h); };
  auto rect = [](int c0, int r0, int c1, int r1) { L o; for (int c = c0; c <= c1; c++) for (int r = r0; r <= r1; r++) o.push_back({c, r}); return o; };
  auto cat = [](L a, const L& b) { a.insert(a.end(), b.begin(), b.end()); return a; };
  auto road = [&](const L& list) {
    for (size_t k = 0; k < list.size(); k++) {
      int i = idx(list[k].first, list[k].second);
      S.hex[i].road = true;
      if (k) { int j = idx(list[k - 1].first, list[k - 1].second); S.links.insert(i < j ? std::make_pair(i, j) : std::make_pair(j, i)); }
    }
  };
  auto rowRoad = [](int r, int c0, int c1) { L o; for (int c = c0; c <= c1; c++) o.push_back({c, r}); return o; };
  auto T = [](const char* t) { return [t](Hex& h) { h.t = t; }; };
  auto E = [](int e) { return [e](Hex& h) { h.e = std::max(h.e, e); }; };

  // ridges and heights
  set(rect(9, 6, 11, 11), E(1)); set({{10, 8}, {11, 8}, {10, 9}, {9, 8}}, E(2));
  set(rect(19, 4, 23, 12), E(1)); set(rect(20, 6, 22, 11), E(2)); set({{21, 8}, {21, 9}, {22, 9}, {20, 9}}, E(3));
  set(rect(24, 0, 27, 6), E(1)); set({{23, 1}, {24, 1}, {22, 2}, {23, 2}}, E(3));
  set(rect(0, 14, 3, 17), E(1));
  // terrain
  set({{23, 1}, {24, 1}, {22, 2}, {23, 2}}, T("mountain"));
  set(cat(rect(5, 1, 7, 3), {{8, 2}, {11, 0}, {12, 0}, {12, 1}}), T("forest"));
  set(cat(rect(8, 13, 10, 15), {{7, 14}, {11, 13}}), T("forest"));
  set(cat(rect(2, 14, 3, 16), {{1, 15}}), T("forest"));
  set(cat(rect(19, 13, 20, 16), {{21, 14}}), T("forest"));
  set(cat(rect(25, 2, 26, 4), {{27, 3}, {24, 3}}), T("forest"));
  set({{22, 6}, {22, 7}, {23, 7}, {20, 11}, {21, 11}}, T("forest"));
  set({{10, 6}, {9, 6}, {11, 10}}, T("forest"));
  set({{16, 9}, {17, 9}, {17, 10}}, T("forest"));
  set({{11, 15}, {12, 15}, {12, 16}, {13, 16}, {11, 16}}, T("swamp"));
  set(rect(26, 15, 27, 17), T("water")); set({{25, 16}}, T("water"));
  set({{3, 8}, {4, 8}, {3, 9}}, T("town"));  // Westheim
  set({{8, 10}}, T("town"));  // Hof
  set({{17, 4}, {18, 4}, {17, 5}, {18, 5}}, T("town"));  // Ostwalde
  set({{17, 15}, {18, 15}}, T("town"));  // Furtbach
  set({{22, 15}}, T("town"));
  set({{24, 11}, {25, 11}, {24, 12}, {25, 12}, {26, 12}}, T("city"));  // Kreuzfeld
  set({{5, 5}}, T("town"));

  // the river Lauter, a chain of neighbouring hexes from north to south
  L river = {{13, 0}, {13, 1}, {13, 2}, {14, 2}, {14, 3}, {14, 4}, {15, 4}, {15, 5}, {15, 6}, {16, 6}, {16, 7}, {16, 8}, {15, 8},
             {15, 9}, {15, 10}, {14, 10}, {14, 11}, {14, 12}, {14, 13}, {15, 13}, {15, 14}, {15, 15}, {15, 16}, {15, 17}};
  for (auto& [c, r] : river) { Hex* h = at(c, r); h->river = true; h->t = "clear"; h->e = 0; }
  at(15, 15)->ford = true;

  // roads: the northern highway over the Lauter bridge, the southern road to Kreuzfeld, and links
  road(rowRoad(5, 0, 27));
  road(rowRoad(12, 0, 24));
  road({{24, 12}, {25, 12}, {26, 12}, {27, 12}});
  road({{4, 5}, {4, 6}, {4, 7}, {4, 8}, {4, 9}, {4, 10}, {4, 11}, {4, 12}});
  road({{18, 5}, {18, 6}, {18, 7}, {18, 8}, {18, 9}, {18, 10}, {18, 11}, {18, 12}});
  road({{18, 12}, {18, 13}, {18, 14}, {18, 15}});
  road({{13, 12}, {13, 13}, {13, 14}, {14, 15}, {15, 15}, {16, 15}, {17, 15}});
  at(15, 5)->bridge = "fixed"; at(14, 12)->bridge = "fixed";
  at(15, 5)->bridge0 = true; at(14, 12)->bridge0 = true;

  // objectives
  auto obj = [&](int c, int r, const char* name) { at(c, r)->obj = Objective{name, "RU"}; };
  obj(18, 5, "Ostwalde"); obj(21, 9, "Hill 312"); obj(17, 15, "Furtbach"); obj(24, 12, "Kreuzfeld");
  at(3, 8)->name = "Westheim"; at(18, 4)->name = "Ostwalde"; at(17, 15)->name = "Furtbach"; at(25, 11)->name = "Kreuzfeld"; at(21, 8)->name = "Hill 312"; at(8, 10)->name = "Hof Lindenau";

  // hidden Russian minefields by the crossings
  auto mine = [&](int c, int r) { Mine m; m.side = "RU"; m.known = {"RU"}; at(c, r)->mine = m; };
  mine(16, 4); mine(16, 15); mine(16, 16); mine(15, 11); mine(16, 13);

  auto U = [&](const char* tid, const char* side, int c, int r, int entrench = 0, bool reserve = false) { newUnit(tid, side, idx(c, r), 10, 0, entrench, reserve); };
  // ---- Germany (player) ----
  U("leo2a8", "DE", 3, 5); U("leo2a8", "DE", 2, 6); U("leo2a8", "DE", 3, 11);
  U("puma", "DE", 4, 4); U("puma", "DE", 4, 12);
  U("pzgren", "DE", 5, 6);
  U("fsj", "DE", 6, 9);
  U("fsj", "DE", -1, -1, 0, true);
  U("lrauv", "DE", -1, -1, 0, true);
  U("pio", "DE", 5, 11);
  U("fennek", "DE", 7, 5); U("fennek", "DE", 7, 12);
  U("pzh2000", "DE", 1, 8); U("pzh2000", "DE", 1, 11);
  U("mars2", "DE", 0, 9);
  U("skyranger", "DE", 3, 7);
  U("irist", "DE", 1, 10);
  U("lmteam", "DE", 2, 9);
  U("leguan", "DE", 5, 12);
  U("kodiak", "DE", 4, 13);
  U("farp", "DE", 2, 7); U("farp", "DE", 3, 12);
  U("tiger", "DE", 2, 7); U("tiger", "DE", 3, 12);
  U("lkh", "DE", 1, 6); U("lkh", "DE", 2, 12); U("lkh", "DE", 1, 7);
  U("nh90", "DE", 5, 9); U("nh90", "DE", 2, 11);
  U("luna", "DE", 3, 9);
  // ---- Russia (computer) ----
  U("t90m", "RU", 19, 5, 1); U("t90m", "RU", 21, 9, 2); U("t90m", "RU", 19, 12, 1);
  U("t80bvm", "RU", 23, 10, 1);
  U("bmp3", "RU", 17, 4, 2); U("bmp3", "RU", 18, 14, 1);
  U("btr82a", "RU", 24, 11, 1);
  U("msr", "RU", 18, 5, 2); U("msr", "RU", 17, 15, 2); U("msr", "RU", 20, 8, 2);
  U("sappers", "RU", 16, 5, 1);
  U("sappers", "RU", 15, 12, 1);
  U("msta", "RU", 24, 7); U("msta", "RU", 25, 9);
  U("tornados", "RU", 26, 6);
  U("isdm", "RU", 25, 13);
  U("gmz3", "RU", 21, 13);
  U("pantsir", "RU", 19, 7, 1); U("pantsir", "RU", 22, 13, 1);
  U("torm2", "RU", 23, 8, 1);
  U("farp", "RU", 26, 10);
  U("ka52", "RU", 26, 10);
  U("orlan", "RU", 25, 8);
  U("tigr", "RU", 21, 6, 1);
  U("lancet", "RU", 24, 9);
}

void initScenarios() {
  if (!SCENARIOS.empty()) return;
  auto s = std::make_unique<Scenario>();
  s->id = "bridgehead"; s->title = "Tutorial: Operation Brückenkopf"; s->tutorial = true; s->photo = "data/maps/bridgehead.jpg";
  s->year = 2031; s->W = 28; s->H = 18; s->maxTurn = 16;
  s->player = "DE"; s->first = "DE"; s->attacker = "DE"; s->sides = {"DE", "RU"};
  s->prestige = {{"DE", 300}, {"RU", 200}};
  s->dropEdge = {{"DE", 0}, {"RU", 27}};
  s->briefing =
      "Spring 2031. Russian forces hold the east bank of the Lauter and the ridge behind it. "
      "Your brigade has to cross and take all four objectives – Ostwalde, Hill 312, Furtbach and the city of Kreuzfeld – within 16 turns.\n\n"
      "The enemy will blow the bridges once you come close. Your helicopters are your trump card: Tigers and LKHs with Spike ER2 strike from behind the ridges, "
      "two NH90s can fly infantry across, and a company of Fallschirmjäger waits for a jump and long range attack drones are ready under SPECIALS. "
      "Keep the helicopters fed from your FARPs and keep them out of sight of Pantsir and Tor.";
  s->hints = {
      "Fly low behind hills and forests: air defence only fires at what it can see.",
      "A helicopter may move, fire and move on with the rest of its move.",
      "Land at a FARP to refuel, rearm and repair – it stays on the ground until your next turn.",
      "The LKH carries 2 × 4 Spike ER2: it hits targets up to 4 hexes away that any of your units spots – it does not need to see them itself.",
      "Scout the far bank first – minefields hide next to the bridges and the ford.",
  };
  s->build = buildBridgehead;
  s->ai = {{"RU", {"defend", true, true}}, {"DE", {"attack", false, true}}};
  SCENARIOS.push_back(s.get());
  keep.push_back(std::move(s));
}

/* ======================= the campaigns ======================= */
namespace Campaign {
const std::array<const char*, 4> ARMIES = {"DE", "RU", "US", "CN"};
std::string enemy(const std::string& a) { return a == "DE" ? "RU" : a == "RU" ? "DE" : a == "US" ? "CN" : "US"; }
static const int SIZES[10][2] = {{27, 18}, {28, 18}, {29, 19}, {30, 19}, {31, 20}, {32, 21}, {34, 22}, {36, 23}, {38, 24}, {40, 25}};
const int COUNT = 10;
const int HARD = 8;  // battles from here on are the elite battles: much stronger, dug-in enemies
// difficulty in points 1 … 5 for the battle list
int points(int index) { return index >= HARD ? 5 : 1 + index / 2; }
int mapW(int index) { return SIZES[index][0]; }
int mapH(int index) { return SIZES[index][1]; }
// battle titles and modes; "defend" means the computer attacks
static const std::map<std::string, std::array<Battle, 10>> BATTLES = {
    {"DE", {{{"Border Watch", false}, {"The Mill Valley", true}, {"Hold the Ridge", false}, {"Forest Road", true}, {"Twin Bridges", true}, {"Counterstroke", false}, {"The Long River", true}, {"Gates of the Capital", true}, {"The Iron Wall", false}, {"Operation Thunderstrike", true}}}},
    {"RU", {{{"Recon in Force", true}, {"Marsh Road", true}, {"The Bend", false}, {"Hill Country", true}, {"Night Bridge", true}, {"Rearguard", false}, {"Breakthrough", true}, {"Last Line", true}, {"Steel Tide", false}, {"The Fortress Line", true}}}},
    {"US", {{{"Beachhead Valley", true}, {"Route Iron", true}, {"Hold the Pass", false}, {"River of Hills", true}, {"Air Cavalry", true}, {"Firebase", false}, {"Highland Push", true}, {"The Citadel", true}, {"Typhoon Ridge", false}, {"Operation Trident", true}}}},
    {"CN", {{{"First Contact", true}, {"Terraced Hills", true}, {"Hold the Crossing", false}, {"Valley Thrust", true}, {"Lightning Bridges", true}, {"The Dam Road", false}, {"Mountain Gate", true}, {"Decisive Battle", true}, {"Iron Monsoon", false}, {"Dragon Gate", true}}}},
};
const Battle& battle(const std::string& army, int index) { return BATTLES.at(army)[index]; }
static const std::map<std::string, std::vector<std::string>> NAMES = {
    {"eu", {"Altdorf", "Birkenau", "Dannberg", "Eichhof", "Feldmark", "Grünau", "Hasel", "Immenrode", "Kalkhorst", "Lindow", "Moorbach", "Neuhof", "Oberried", "Pfahl", "Quellen", "Rotwasser", "Sandau", "Tannfeld", "Unterbach", "Vogelsang", "Weidenau", "Zollhaus", "Bärental", "Steinkirch", "Wolfsgrund", "Ostrava", "Belaya", "Krasnoe", "Lesnoy", "Sosnovka"}},
    {"pac", {"Port Arlen", "Kessin", "Maro Bay", "Talun", "Hollis Ridge", "Senja", "Corran", "Ivo Point", "Lakeside", "Varro", "Nessa", "Halden", "Ostrell", "Brightwater", "Kaimo", "Redfern", "Tamsin", "Coldspring", "Mirren", "Westgate", "Sanlo", "Dunmore", "Ashby", "Pinecrest", "Kerrow", "Lomond", "Fairhaven", "Stonebridge", "Elden", "Marrow Hill"}},
};

/* ---------------- progress ---------------- */
bool tutDone() { return Store::getBool("progress.tut", false); }
Army army(const std::string& a) { Army r; r.next = (int)Store::getNum("progress." + a + ".next", 0); r.prestige = (int)Store::getNum("progress." + a + ".prestige", 0); return r; }
// called when a battle ends
void finished(const Scenario& scen, bool won, int prestige) {
  if (scen.tutorial) Store::setBool("progress.tut", true);
  if (scen.campIndex >= 0 && won) {
    Army c = army(scen.campArmy);
    Store::set("progress." + scen.campArmy + ".next", (double)std::max(c.next, scen.campIndex + 1));
    Store::set("progress." + scen.campArmy + ".prestige", std::min(2000.0, jsRound(prestige * 0.5)));
  }
}

/* ---------------- the map generator ---------------- */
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
// cheapest path between two sets of hexes; cost(i) Infinity = impassable
static std::vector<int> path(const std::vector<int>& from, const std::vector<int>& to, const std::function<double(int)>& cost) {
  std::vector<double> dist(N, INFINITY); std::vector<int> prev(N, -1); std::set<int> goal(to.begin(), to.end()); Heap h;
  for (int s : from) { dist[s] = 0; h.push(0, s); }
  while (h.size()) {
    auto [dd, i] = h.pop();
    if (dd > dist[i]) continue;
    if (goal.count(i)) { std::vector<int> p; for (int k = i; k >= 0; k = prev[k]) p.insert(p.begin(), k); return p; }
    for (int j : nb(i)) { double c = cost(j); if (!std::isfinite(c)) continue; double nd = dd + c; if (nd < dist[j]) { dist[j] = nd; prev[j] = i; h.push(nd, j); } }
  }
  return {};
}

struct Gen { std::vector<int> towns, river; };
static Gen generate(const Scenario& sc, State& S, Rnd::Rng& rnd) {
  const int W = sc.W, H = sc.H, N = W * H;
  S.hex.clear(); S.links.clear();
  for (int i = 0; i < N; i++) { Hex h; h.v = (i * 7919) % 13; S.hex.push_back(h); }
  auto& hx = S.hex;
  auto ri = [&](int a, int b) { return a + (int)std::floor(rnd() * (b - a + 1)); };
  // pick() draws its random number even from an empty list (and then gives undefined: −1 here)
  auto pick = [&](const std::vector<int>& arr) { size_t k = (size_t)std::floor(rnd() * arr.size()); return k < arr.size() ? arr[k] : -1; };
  const int area = W * H;
  // heights: overlapping bumps, some stretched into ridges
  std::vector<float> field(N, 0.f);
  int bumps = (int)jsRound(area / 55.0) + 2;
  for (int k = 0; k < bumps; k++) {
    int c0 = ri(0, W - 1); int r0 = ri(0, H - 1); double rad = 1.5 + rnd() * 3.5; double amp = 1.2 + rnd() * 2.4;
    int c1 = c0 + ri(-4, 4); int r1 = r0 + ri(-3, 3);
    for (int i = 0; i < N; i++) {
      double dx0 = col(i) - c0, dy0 = row(i) - r0, dx1 = col(i) - c1, dy1 = row(i) - r1;
      double dd = std::min(jsHypot(dx0, dy0), jsHypot(dx1, dy1));
      field[i] = (float)((double)field[i] + amp * std::exp(-(dd * dd) / (2 * rad * rad)));
    }
  }
  // heights by share of the map: about 35 % low ground, 33 % level 1, 20 % level 2, 12 % hill tops
  std::vector<float> sorted = field; std::sort(sorted.begin(), sorted.end());
  auto q = [&](double f) { return sorted[(size_t)std::floor(f * (N - 1))]; };
  float t1 = q(0.35), t2 = q(0.68), t3 = q(0.88);
  for (int i = 0; i < N; i++) hx[i].e = field[i] >= t3 ? 3 : field[i] >= t2 ? 2 : field[i] >= t1 ? 1 : 0;
  // river from north to south through the middle
  std::vector<int> river;
  if (rnd() < 0.85) {
    int c = ri((int)std::floor(W * 0.42), (int)std::ceil(W * 0.58));
    river.push_back(idx(c, 0));
    while (row(river.back()) < H - 1) {
      int cur = river.back(), cc = col(cur), rr = row(cur);
      std::vector<int> opts;
      if (rr + 1 < H) { opts.push_back(idx(cc, rr + 1)); opts.push_back(idx(cc, rr + 1)); }
      for (int dc : {-1, 1}) {
        int nc = cc + dc;
        if (nc < W * 0.3 || nc > W * 0.7) continue;
        int nr = rr + (cc & 1);
        if (nr < H && nr > rr - 1) opts.push_back(idx(nc, nr));
      }
      std::vector<int> ok;
      for (int j : opts) if (j >= 0 && has(nb(cur), j) && !has(river, j)) ok.push_back(j);
      int nx = pick(ok);
      if (nx < 0) break;
      river.push_back(nx);
      if ((int)river.size() > H * 3) break;
    }
    for (int i : river) { hx[i].river = true; hx[i].e = 0; for (int j : nb(i)) if (!hx[j].river) hx[j].e = std::min(hx[j].e, 1); }
  }
  auto free = [&](int i) { return !hx[i].river && hx[i].t == "clear"; };
  // lake
  if (rnd() < 0.55) {
    static const int corners[4][2] = {{-3, -3}, {-3, 2}, {2, -3}, {3, 2}};  // negative: from the far edge
    int k0 = (int)std::floor(rnd() * 4);
    int cc = corners[k0][0] < 0 ? W + corners[k0][0] : corners[k0][0], cr = corners[k0][1] < 0 ? H + corners[k0][1] : corners[k0][1];
    int i = idx(cc, cr);
    for (int k = 0, n = ri(3, 6); k < n; k++) { if (free(i)) { hx[i].t = "water"; hx[i].e = 0; } i = pick(nb(i)); }
  }
  // forests
  auto blob = [&](const char* t, int n, const std::function<bool(int)>& ok) {
    int i = ri(0, N - 1);
    for (int k = 0; k < n; k++) { if (ok(i)) hx[i].t = t; auto& v = nb(i); i = v[(size_t)std::floor(rnd() * v.size())]; }
  };
  for (int k = 0, n = (int)jsRound(area / 40.0); k < n; k++) { int sz = ri(3, 9); blob("forest", sz, free); }
  // swamp by the river
  if (!river.empty()) for (int k = 0; k < 1 + (area > 500 ? 1 : 0); k++) {
    int s = pick(river);
    for (int j : nb(s)) if (free(j) && rnd() < 0.7) hx[j].t = "swamp";
  }
  // rocky tops: only where the whole neighbourhood is high ground
  for (int i = 0; i < N; i++) {
    if (hx[i].e != 3 || !free(i)) continue;
    bool high = true; for (int j : nb(i)) if (hx[j].e < 2) high = false;
    if (high && rnd() < 0.45) hx[i].t = "mountain";
  }
  // towns, away from each other and from the edges
  std::vector<int> towns;
  int nTowns = (int)jsRound(area / 45.0) + 2;
  for (int tries = 0; (int)towns.size() < nTowns && tries < 400; tries++) {
    int c = ri(1, W - 2); int r = ri(1, H - 2); int i = idx(c, r);
    if (!free(i) && hx[i].t != "forest") continue;
    if (hx[i].river || hx[i].e >= 3) continue;
    bool near = false; for (int t : towns) if (dist(t, i) < 4) near = true;
    if (near) continue;
    towns.push_back(i); hx[i].t = "town"; hx[i].e = std::min(hx[i].e, 1);
    if (rnd() < 0.4) {
      std::vector<int> ok; for (int j : nb(i)) if (!hx[j].river && hx[j].t != "water") ok.push_back(j);
      int j = pick(ok);
      if (j >= 0) { hx[j].t = "town"; hx[j].e = hx[i].e; }
    }
  }
  // a city in the defender's half on the larger maps
  bool defEast = sc.attacker == sc.player;
  if (sc.campIndex >= 3) {
    std::vector<int> cands; for (int t : towns) if (defEast ? col(t) > W * 0.6 : col(t) < W * 0.4) cands.push_back(t);
    if (!cands.empty()) {
      int c = pick(cands); hx[c].t = "city";
      for (int j : nb(c)) if (!hx[j].river && hx[j].t != "water" && rnd() < 0.6) { hx[j].t = "city"; hx[j].e = hx[c].e; }
    }
  }
  // roads: two or three east–west routes through towns, then every town to the network
  auto cost = [&](int j) -> double {
    const Hex& h = hx[j];
    if (h.t == "water" || h.t == "mountain") return INFINITY;
    return (h.river ? 6 : 1) + (h.t == "forest" ? 1.5 : h.t == "swamp" ? 5 : h.t == "town" || h.t == "city" ? 0.2 : 0) + h.e * 0.6 + rnd() * 0.3;
  };
  auto addPath = [&](const std::vector<int>& p) {
    for (size_t k = 0; k < p.size(); k++) { hx[p[k]].road = true; if (k) { int a = p[k - 1], b = p[k]; S.links.insert(a < b ? std::make_pair(a, b) : std::make_pair(b, a)); } }
  };
  int routes = H >= 17 ? 3 : 2;
  for (int k = 0; k < routes; k++) {
    int r0 = (int)jsRound(((k + 0.5) / routes) * (H - 1));
    std::vector<int> west, east;
    for (int r = std::max(0, r0 - 2); r <= std::min(H - 1, r0 + 2); r++) { west.push_back(idx(0, r)); east.push_back(idx(W - 1, r)); }
    // through the nearest town in the middle band
    std::vector<int> band; for (int t : towns) if (std::abs(row(t) - r0) <= 3) band.push_back(t);
    jsSort<int>(band, [&](const int& a, const int& b) { return std::fabs(col(a) - W / 2.0) - std::fabs(col(b) - W / 2.0); });
    if (!band.empty()) { int mid = band[0]; addPath(path(west, {mid}, cost)); addPath(path({mid}, east, cost)); }
    else addPath(path(west, east, cost));
  }
  for (int t : towns) {
    if (hx[t].road) continue;
    std::vector<int> net; for (int i = 0; i < N; i++) if (hx[i].road) net.push_back(i);
    if (!net.empty()) addPath(path({t}, net, cost));
  }
  for (int i = 0; i < N; i++) if (hx[i].river && hx[i].road) { hx[i].bridge = "fixed"; hx[i].bridge0 = true; }
  std::vector<int> fords; for (int i : river) if (hx[i].bridge.empty() && row(i) > 1 && row(i) < H - 2) fords.push_back(i);
  if (!fords.empty()) hx[pick(fords)].ford = true;
  // names
  std::vector<std::string> names = NAMES.at(sc.theme);
  for (int k = (int)names.size() - 1; k > 0; k--) { int j = (int)std::floor(rnd() * (k + 1)); std::swap(names[k], names[j]); }
  auto pop = [&] { if (names.empty()) return std::string(); std::string s = names.back(); names.pop_back(); return s; };
  for (int t : towns) hx[t].name = pop();
  for (int i = 0; i < N; i++) {
    if (hx[i].t != "city") continue;
    bool named = false; for (int j : nb(i)) if (!hx[j].name.empty() && hx[j].t == "city") named = true;
    if (!named && hx[i].name.empty()) hx[i].name = pop();
  }
  return {towns, river};
}

// can tracked vehicles get from the attacker's start zone to (next to) every objective?
static bool connected(const Scenario& sc, const std::function<bool(int)>& startCols, const std::vector<int>& objs) {
  const Type& T = TYPES.at(ROLES.at(sc.attacker).at("mbt"));
  std::vector<uint8_t> seen(N, 0); std::vector<int> q;
  for (int i = 0; i < N; i++) if (startCols(col(i)) && std::isfinite(stepCost(T, -1, i, sc.attacker))) { seen[i] = 1; q.push_back(i); }
  while (!q.empty()) { int i = q.back(); q.pop_back(); for (int j : nb(i)) if (!seen[j] && std::isfinite(stepCost(T, i, j, sc.attacker))) { seen[j] = 1; q.push_back(j); } }
  for (int o : objs) { bool ok = seen[o]; for (int j : nb(o)) if (seen[j]) ok = true; if (!ok) return false; }
  return true;
}

/* ---------------- orders of battle ---------------- */
static void forces(const Scenario& sc, std::vector<std::string>& P, std::vector<std::string>& E) {
  int i = sc.campIndex; bool attack = sc.attacker == sc.player;
  auto n = [](double k) { return std::max(0, (int)jsRound(k)); };
  auto add = [](std::vector<std::string>& v, std::initializer_list<const char*> l) { for (auto s : l) v.push_back(s); };
  // the player's force
  add(P, {"mbt", "mbt", "ifv", "inf", "recon", "recon", "arty", "shorad", "atk", "atk2", "trans", "farp", "eng", "uav", "lrauv*"});
  if (i >= 1) add(P, {"mlrs", "para*"});
  if (i >= 2) add(P, {"inf", "lm", "clear"});
  if (i >= 3) add(P, {"mbt2", "sam", "farp", "atk2", "recon"});
  if (i >= 4) add(P, {"ifv", "apc", "trans"});
  if (i >= 5) add(P, {"mbt2", "atk", "inf"});
  if (i >= 6) add(P, {"mbt", "arty", "shorad", "atk2", "para*"});
  if (i >= 7) add(P, {"ifv", "mlrs", "inf"});
  if (i >= 8) add(P, {"mbt2", "sam", "eng", "recon"});  // the elite battles: a little more, but far less than the enemy gains
  if (i >= 9) add(P, {"atk", "arty"});
  if (attack) add(P, {"bridge"}); else add(P, {"mlayer", "inf"});
  // the enemy's force
  if (attack) {  // enemy defends
    for (int k = 0; k < n(3 + i * 0.6); k++) E.push_back("inf");
    for (int k = 0; k < n(2 + i * 0.5); k++) E.push_back(k % 2 ? "mbt2" : "mbt");
    for (int k = 0; k < n(1 + i * 0.35); k++) E.push_back("ifv");
    for (int k = 0; k < n(0.6 + i * 0.3); k++) E.push_back("arty");
    for (int k = 0; k < n(1 + i * 0.3); k++) E.push_back("shorad");
    add(E, {"atk", "farp", "recon"});  // every battle has helicopters on both sides
    if (i >= 1) add(E, {"apc", "mlayer"});
    if (i >= 2) add(E, {"sam", "mlrs", "lm", "eng"});
    if (i >= 3) add(E, {"rmine", "recon"});
    if (i >= 3) add(E, {"atk"});
    if (i >= 5) add(E, {"sam", "lm"});
    if (i >= 8) add(E, {"mbt", "mbt2", "ifv", "inf", "inf", "sam", "shorad", "shorad", "mlrs", "atk", "atk2", "rmine", "lm"});  // elite defence
    if (i >= 9) add(E, {"mbt", "ifv", "sam", "arty", "atk"});
    add(E, {"uav"});
  } else {  // enemy attacks
    for (int k = 0; k < n(3 + i * 0.6); k++) E.push_back(k % 2 ? "mbt2" : "mbt");
    for (int k = 0; k < n(3 + i * 0.4); k++) E.push_back("ifv");
    for (int k = 0; k < n(2 + i * 0.4); k++) E.push_back("inf");
    add(E, {"apc", "arty", "shorad", "atk", "farp", "uav", "eng", "bridge", "recon"});
    if (i >= 2) add(E, {"mlrs", "lm", "sam", "recon"});
    if (i >= 3) add(E, {"atk"});
    if (i >= 5) add(E, {"mbt", "ifv", "clear", "arty"});
    if (i >= 8) add(E, {"mbt", "mbt2", "mbt", "mbt2", "mbt", "ifv", "ifv", "ifv", "apc", "inf", "inf", "arty", "mlrs", "mlrs", "sam", "shorad", "atk", "atk", "atk2", "recon"});  // elite assault
    if (i >= 9) add(E, {"mbt2", "ifv", "arty", "atk"});
  }
}

/* ---------------- building the battle ---------------- */
static void build(const Scenario& sc, State& S) {
  const int W = sc.W, H = sc.H, N = W * H;
  const std::string me = sc.player, en = enemy(me);
  bool attack = sc.attacker == me;
  uint32_t seed = sc.seed; std::vector<int> objs;
  for (int tries = 0; tries < 30; tries++, seed += 101) {
    Rnd::Rng rnd(seed);
    generate(sc, S, rnd);
    // objectives in the defender's half: towns first, then hills
    auto inDef = [&](int i) { return attack ? col(i) >= (int)std::floor(W * 0.55) : col(i) <= (int)std::ceil(W * 0.45); };
    std::vector<int> cands, hills;
    for (int i = 0; i < N; i++) if (inDef(i) && (S.hex[i].t == "city" || S.hex[i].t == "town") && !S.hex[i].name.empty()) cands.push_back(i);
    for (int i = 0; i < N; i++) if (inDef(i) && S.hex[i].e >= 2 && S.hex[i].t == "clear" && !S.hex[i].river) hills.push_back(i);
    jsSort<int>(cands, [&](const int& a, const int& b) {
      double d = (S.hex[b].t == "city") - (S.hex[a].t == "city");
      return d != 0 ? d : rnd() - 0.5;
    });
    objs.clear();
    std::vector<int> all = cands; all.insert(all.end(), hills.begin(), hills.end());
    for (int c : all) {
      if ((int)objs.size() >= sc.nObj) break;
      bool apart = true; for (int o : objs) if (dist(o, c) < 3) apart = false;
      if (apart) objs.push_back(c);
    }
    if ((int)objs.size() < sc.nObj) continue;
    std::function<bool(int)> attStart = attack ? std::function<bool(int)>([](int c) { return c <= 2; }) : std::function<bool(int)>([W](int c) { return c >= W - 3; });
    if (!connected(sc, attStart, objs)) continue;
    break;
  }
  std::string defender = attack ? en : me;
  int hillN = 1;
  for (int o : objs) {
    Hex& h = S.hex[o];
    if (h.name.empty()) { h.name = "Hill " + std::to_string(200 + 37 * hillN + h.e * 10); hillN++; }
    h.obj = Objective{h.name, defender};
  }
  // deployment
  Rnd::Rng rnd(seed + 7);
  std::set<std::pair<int, bool>> taken;
  // the largest area each running gear can drive around in; units are only placed there, so none is boxed in
  // by forest, rocks, marsh or the map edge
  std::map<std::string, std::set<int>> regions;
  auto region = [&](const Type& T, const std::string& side) -> const std::set<int>& {
    std::string key = T.mob + (T.amph ? "a" : "");
    auto it = regions.find(key);
    if (it != regions.end()) return it->second;
    std::set<int> best; std::vector<uint8_t> done(N, 0);
    for (int s0 = 0; s0 < N; s0++) {
      if (done[s0] || !std::isfinite(stepCost(T, -1, s0, side))) continue;
      std::set<int> seen{s0}; std::vector<int> q{s0};
      while (!q.empty()) { int i = q.back(); q.pop_back(); for (int j : nb(i)) if (!seen.count(j) && std::isfinite(stepCost(T, i, j, side))) { seen.insert(j); q.push_back(j); } }
      for (int i : seen) done[i] = 1;
      if (seen.size() > best.size()) best = seen;
    }
    return regions[key] = best;
  };
  auto okFor = [&](const Type& T, int i, const std::string& side) {
    const Hex& h = S.hex[i];
    if (!T.isAir && !region(T, side).count(i)) return false;
    if (h.river || h.t == "water" || h.t == "mountain") return false;
    if (T.mob == "track" && h.t == "forest" && !h.road) return false;
    if (T.mob == "wheel" && h.t == "swamp") return false;
    return !taken.count({i, T.isAir});
  };
  struct Opt { std::function<double(int)> score; double jitter = 3; int entrench = 0; bool reserve = false; };
  auto place = [&](const std::string& tid, const std::string& side, const std::function<bool(int)>& zone, const Opt& o) -> Unit* {
    const Type& T = TYPES.at(tid);
    if (o.reserve) return newUnit(tid, side, -1, 10, 0, 0, true);
    std::vector<int> c; for (int i = 0; i < N; i++) if (zone(i) && okFor(T, i, side)) c.push_back(i);
    if (c.empty()) return nullptr;
    jsSort<int>(c, [&](const int& a, const int& b) { double s = o.score ? o.score(b) - o.score(a) : 0; return s + (rnd() - 0.5) * o.jitter; });
    int i = c[0];
    taken.insert({i, T.isAir});
    return newUnit(tid, side, i, 10, 0, o.entrench);
  };
  auto roleOf = [](const std::string& side, const std::string& role) { return ROLES.at(side).at(role); };
  std::vector<std::string> P, E; forces(sc, P, E);
  int kz = std::max(3, (int)std::floor(W * 0.2));
  std::function<bool(int)> myZone = attack ? std::function<bool(int)>([kz](int i) { return col(i) <= kz; }) : std::function<bool(int)>([W](int i) { return col(i) <= (int)std::floor(W * 0.45); });
  std::function<bool(int)> enZone = attack ? std::function<bool(int)>([W](int i) { return col(i) >= (int)std::floor(W * 0.5); }) : std::function<bool(int)>([W, kz](int i) { return col(i) >= W - 1 - kz; });
  auto nearObj = [&](int i) { int m = 1 << 30; for (int o : objs) m = std::min(m, dist(o, i)); return -(double)m; };
  // FARPs first (helicopters sit on or next to them)
  std::map<std::string, std::vector<int>> farps;
  auto placeSide = [&](const std::string& side, const std::vector<std::string>& list, const std::function<bool(int)>& zone, bool defending) {
    // the player's force spreads over its zone; the enemy's rear units keep to the rear
    std::function<double(int)> rear = side == me ? std::function<double(int)>([H](int i) { return -col(i) * 0.35 - std::fabs(row(i) - H / 2.0) * 0.1; }) : std::function<double(int)>([](int i) { return (double)col(i); });
    for (auto& r : list) if (r == "farp") { Opt o; o.score = rear; o.jitter = 6; if (Unit* f = place("farp", side, zone, o)) farps[side].push_back(f->idx); }
    for (auto& r0 : list) {
      if (r0 == "farp") continue;
      bool reserve = r0.back() == '*'; std::string r = reserve ? r0.substr(0, r0.size() - 1) : r0;
      std::string tid = roleOf(side, r); const Type& T = TYPES.at(tid);
      if (reserve) { Opt o; o.reserve = true; place(tid, side, zone, o); continue; }
      std::function<double(int)> score = defending ? std::function<double(int)>(nearObj) : rear; double jitter = 4;
      if (T.isAir && T.heli && !farps[side].empty()) { int f = farps[side][(size_t)std::floor(rnd() * farps[side].size())]; score = [f](int i) { return -dist(i, f) * 3.0; }; jitter = 1; }
      else if (T.ind || T.mineRemote || T.aaRange >= 4) score = rear;
      else if (defending && (r == "inf" || r == "eng")) score = [&](int i) { return nearObj(i) * 2 + (isClose(i) ? 2 : 0); };
      Opt o; o.score = score; o.jitter = jitter;
      if (defending && side == en && !T.isAir) o.entrench = sc.hard ? 2 + (int)std::floor(rnd() * 2) : std::min(2, (int)std::floor(sc.difficulty * 2 + rnd()));
      place(tid, side, zone, o);
    }
  };
  placeSide(me, P, myZone, !attack);
  placeSide(en, E, enZone, attack);
  // hidden minefields at the crossings on the defender's side
  if (attack) {
    int want = 1 + sc.campIndex / 2 + (sc.hard ? 2 : 0);
    std::vector<int> spots;
    for (int i = 0; i < N; i++) {
      const Hex& h = S.hex[i];
      if (h.river || h.t == "water" || h.obj || col(i) < W * 0.5) continue;
      if (at(i, false)) continue;
      bool crossing = false; for (int j : nb(i)) if (!S.hex[j].bridge.empty() || S.hex[j].ford) crossing = true;
      if (crossing) spots.push_back(i);
    }
    for (int k = 0; k < want && !spots.empty(); k++) {
      size_t p = (size_t)std::floor(rnd() * spots.size()); int i = spots[p]; spots.erase(spots.begin() + p);
      Mine m; m.side = en; m.known = {en}; S.hex[i].mine = m;
    }
  }
}

/* ---------------- scenario description ---------------- */
const Scenario* scenario(const std::string& army_, int index) {
  std::string en = enemy(army_);
  int W = SIZES[index][0], H = SIZES[index][1];
  const Battle& b = BATTLES.at(army_)[index];
  bool attack = b.attack, hard = index >= HARD;
  double d = std::min(1.0, index / 7.0);  // difficulty 0 … 1 (the elite battles go beyond it in their orders of battle)
  // the elite battles give no more turns than battle 8, on larger maps
  int maxTurn = attack ? 14 + std::min(index, 7) : 12 + (int)jsRound(std::min(index, 7) * 0.6) + (hard ? 4 : 0);
  Army prog = army(army_);
  int armyIdx = 0; for (int k = 0; k < 4; k++) if (army_ == ARMIES[k]) armyIdx = k;
  int nObj = std::min(5, 3 + index / 3);
  auto s = std::make_unique<Scenario>();
  s->id = "camp-" + army_ + "-" + std::to_string(index); s->campArmy = army_; s->campIndex = index; s->title = b.title; s->year = 2031;
  s->photo = "data/maps/camp-" + army_ + "-" + std::to_string(index) + ".jpg";
  s->W = W; s->H = H; s->maxTurn = maxTurn; s->player = army_; s->sides = {army_, en}; s->first = attack ? army_ : en; s->attacker = attack ? army_ : en;
  s->prestige = {{army_, 250 + index * 40 + prog.prestige}, {en, hard ? 300 : 150}};
  s->dropEdge = {{army_, 0}, {en, W - 1}};
  s->ai = {{en, {attack ? "defend" : "attack", true, true}}};
  s->seed = 1000 + armyIdx * 100 + index * 7; s->difficulty = d; s->hard = hard; s->nObj = nObj;
  s->theme = army_ == "US" || army_ == "CN" ? "pac" : "eu";
  const std::string adj = NATIONS.at(en).adj, I = std::to_string(index + 1), C = std::to_string(COUNT), O = std::to_string(nObj), M = std::to_string(maxTurn);
  s->briefing = (attack ? "Battle " + I + " of " + C + ". " + adj + " forces hold the east of the map. Take all " + O + " objectives within " + M + " turns."
                        : "Battle " + I + " of " + C + ". " + adj + " forces are attacking from the east. Hold your " + O + " objectives until the end of turn " + M + " – if the enemy takes them all, the battle is lost.") +
                "\n\nThe map is " + std::to_string(W) + " × " + std::to_string(H) + " hexes. " +
                (index < 3 ? (attack ? "Expect a light screen of infantry and tanks with some air defence." : "Expect a probing attack by tanks and infantry with some air defence and attack helicopters.")
                 : index < 6 ? "The enemy is stronger now: layered air defence, artillery, minefields and attack helicopters."
                 : !hard     ? "This is a major battle against a strong, well-equipped enemy with dense air defence."
                             : "ELITE BATTLE – difficulty 5 of 5. The enemy's best troops, dug in deep behind minefields, with a dense, layered air defence, several attack helicopter squadrons and strong artillery. Expect losses; every helicopter counts.") +
                " Your helicopters are your trump card – keep them out of sight of air defence and keep them fed from your FARPs.";
  s->hints = {
      "Scout first: reconnaissance vehicles and UAVs find hidden units and minefields.",
      "Fly low behind hills and forests – air defence only fires at what it can see.",
      "Tracked vehicles cannot drive through forests, only along forest roads.",
      attack ? "Bridges may be blown – bring a bridge layer, or cross at a ford." : "Dig in on hills and in towns, and keep a mobile reserve.",
  };
  Scenario* sp = s.get();
  s->build = [sp](State& S) { build(*sp, S); };
  keep.push_back(std::move(s));
  return sp;
}
const Scenario* byId(const std::string& id) {
  static const std::regex re("^camp-(\\w\\w)-(\\d)$");
  std::smatch m;
  if (!std::regex_match(id, m, re)) return nullptr;
  std::string a = m[1];
  if (!BATTLES.count(a)) return nullptr;
  return scenario(a, std::stoi(m[2]));
}
}  // namespace Campaign

const Scenario* findScenario(const std::string& id) {
  initScenarios();
  for (auto s : SCENARIOS) if (s->id == id) return s;
  return Campaign::byId(id);
}
}  // namespace AG
