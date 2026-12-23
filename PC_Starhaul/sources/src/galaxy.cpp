#include "galaxy.h"
#include <set>

namespace SH {
#include "tables_galaxy.inc"

const Good& good(const std::string& id) { for (auto& g : GOODS) if (g.id == id) return g; return GOODS[0]; }

template <class T> static const T& pickR(const std::vector<T>& v, U::Rng& r) { return v[(size_t)std::floor(r() * v.size())]; }
static std::string replace(std::string s, const std::string& a, const std::string& b) { size_t p = s.find(a); if (p != std::string::npos) s.replace(p, a.size(), b); return s; }
static std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }

static std::string makeName(U::Rng& r) {
  // the second number is drawn only when the first one is not below 0.35
  int n = 2;
  if (!(r() < 0.35)) n = r() < 0.85 ? 3 : 4;
  std::string s;
  for (int i = 0; i < n; i++) s += pickR(SYL, r);
  s = s.substr(0, 9);
  s[0] = (char)(s[0] - 32);
  return s;
}

static void detail(System& s, U::Rng& r) {
  s.gov = (int)std::floor(r() * 8);
  s.econ = (int)std::floor(r() * 8);
  if (s.gov <= 1) s.econ = std::max(s.econ, 2);  // anarchies are never rich
  s.tech = (int)U::clamp(std::floor((7 - s.econ) * 0.9 + s.gov * 0.5 + r() * 4) + 1, 1, 15);
  s.pop = std::floor((s.tech * 4 + s.econ + s.gov + 1 + r() * 4) * 10 + 0.5) / 100;  // billions
  s.prod = std::floor(((7 - s.econ) + 3) * (s.gov + 4) * s.pop * 80 + 0.5);
  s.radius = 2500 + (int)std::floor(r() * 4500);
  if (r() < 0.5) s.species = "Human Colonials";
  else { std::string a = pickR(SPECIES_ADJ, r), n = pickR(SPECIES_NOUN, r); s.species = a + " " + n; }
  auto things = [&] { std::string t = pickR(FOR_THINGS, r); std::string x = pickR(X_WORDS, r); return replace(t, "{X}", x); };
  std::string t1 = things(), t2;
  if (r() < 0.5) t2 = things();
  else { std::string p = pickR(PLAGUE, r), n = lower(pickR(SPECIES_NOUN, r)); t2 = replace(p, "{S}", n); }
  std::string fam = pickR(FAMOUS, r), misc = pickR(MISC, r);
  s.desc = s.name + " is " + fam + " for " + t1 + " and " + (t2 == t1 ? "its friendly people" : t2) + ". " + misc;
  // looks
  static const std::vector<std::string> AGRI = {"terran", "ocean", "jungle", "terran", "ice"}, IND = {"desert", "volcanic", "toxic", "barren", "terran", "ice"};
  s.ptype = pickR(s.econ >= 4 ? AGRI : IND, r);
  s.star = &pickR(STAR_CLASSES, r);
  s.rings = r() < 0.25;
  s.moons = (int)std::floor(r() * 3);
  s.seed = (uint32_t)std::floor(r() * 1e9);
  s.hue = r();
  for (double& n : s.nebula) n = r();
}

// (looks() of planet.js)
static void makeLooks(System& s) {
  static const std::map<std::string, int> MAPS = {{"terran", 2}, {"ocean", 1}, {"desert", 2}, {"ice", 1}, {"jungle", 2}, {"volcanic", 2}, {"toxic", 2}, {"barren", 2}};
  U::Rng r(s.seed + 17);
  Looks& L = s.looks;
  L.map = s.ptype + std::to_string((int)std::floor(r() * MAPS.at(s.ptype)));
  L.turn = r(); L.mirror = r() < 0.5; L.flip = r() < 0.5;
  for (double& t : L.tint) t = 0.9 + r() * 0.2;
  if (s.rings && s.ptype != "terran") L.ring = "ring" + std::to_string((int)std::floor(r() * 3));
  L.rx = U::PI / 2 - 0.35 + (r() - 0.5) * 0.3;
  L.ry = 0.2 + (r() - 0.5) * 0.3;
}

const std::vector<System>& galaxy(int gi) {
  static std::vector<System> cache[GALAXIES];
  auto& list = cache[gi];
  if (!list.empty()) return list;
  U::Rng r(0x51a7 + gi * 7919);
  std::set<std::string> names;
  for (int i = 0; i < SYSTEMS; i++) {
    System s;
    s.gi = gi; s.i = i;
    do s.name = makeName(r); while (names.count(s.name));
    names.insert(s.name);
    // clustered positions: many systems along spiral-like bands, some scattered
    if (r() < 0.7) {
      double arm = std::floor(r() * 3), t = r(), ang = arm * 2.1 + t * 3.2 + gi;
      s.x = CHART_W / 2 + std::cos(ang) * (60 + t * 420) + (r() - 0.5) * 90;
      s.y = CHART_H / 2 + std::sin(ang) * (30 + t * 210) + (r() - 0.5) * 60;
    } else { s.x = 20 + r() * (CHART_W - 40); s.y = 20 + r() * (CHART_H - 40); }
    s.x = U::clamp(s.x, 16, CHART_W - 16); s.y = U::clamp(s.y, 16, CHART_H - 16);
    list.push_back(s);
  }
  // nobody should be stranded: pull isolated systems towards their nearest neighbour
  for (int pass = 0; pass < 3; pass++) for (auto& s : list) {
    System* best = nullptr; double bd = 1e9;
    for (auto& o : list) if (&o != &s) { double d = U::hypot(o.x - s.x, o.y - s.y); if (d < bd) { bd = d; best = &o; } }
    if (bd > 6.2 * LY) { double k = (5 * LY) / bd; s.x = best->x + (s.x - best->x) * k; s.y = best->y + (s.y - best->y) * k; }
  }
  for (auto& s : list) { U::Rng q(0x9e37 + (uint32_t)gi * 100003 + (uint32_t)s.i * 131); detail(s, q); makeLooks(s); }
  return list;
}

double dist(const System& a, const System& b) { return U::hypot(a.x - b.x, a.y - b.y) / LY; }

std::vector<MarketItem> market(const System& s, int fluct) {
  std::vector<MarketItem> out;
  for (auto& g : GOODS) {
    double price = (g.base + (fluct & g.mask) + s.econ * g.grad) * 0.4;
    int qty = g.qbase + (fluct & g.qmask) - s.econ * g.grad;
    if (g.id == "alien") qty = 0;
    if (g.legal >= 2 && s.gov >= 5) qty = 0;  // strict governments don't sell weapons or drugs
    out.push_back({std::max(0.4, price), std::max(0, std::min(63, qty))});
  }
  return out;
}
std::string rankOf(double kp) { std::string r = RANKS[0].second; for (auto& [k, n] : RANKS) if (kp >= k) r = n; return r; }
std::string legalName(double l) { return l >= 50 ? "Fugitive" : l > 0 ? "Offender" : "Clean"; }
}  // namespace SH
