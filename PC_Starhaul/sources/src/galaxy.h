// STARHAUL (native): the procedural universe - 8 galaxies with 256 star systems each, their economies, governments,
// descriptions, planet looks and markets (counterpart of galaxy.js). Everything is derived from seeds and is the same
// as in the browser version.
#pragma once
#include <map>
#include <string>
#include <vector>
#include "core.h"

namespace SH {
constexpr int GALAXIES = 8, SYSTEMS = 256;
constexpr double CHART_W = 1024, CHART_H = 512, LY = 12;  // chart units per light year

struct Good { std::string id, name, unit; int base, grad, mask, qbase, qmask, legal; };
struct PlanetType { double clouds; uint32_t atmo; bool glow; };
struct StarClass { std::string cls; uint32_t color; double size; };

// what makes the surface of a planet its own: map, turn, mirroring, tint and rings
struct Looks {
  std::string map, ring;
  double turn = 0, tint[3] = {1, 1, 1}, rx = 0, ry = 0;
  bool mirror = false, flip = false;
};
struct System {
  int gi = 0, i = 0;
  std::string name, species, desc, ptype;
  double x = 0, y = 0, pop = 0, prod = 0, hue = 0, nebula[3] = {};
  int gov = 0, econ = 0, tech = 0, radius = 0, moons = 0;
  uint32_t seed = 0;
  bool rings = false;
  const StarClass* star = nullptr;
  Looks looks;
};
struct MarketItem { double price; int qty; };

extern const std::vector<std::string> ECONOMY, GOV, GALAXY_NAMES;
extern const std::vector<Good> GOODS;
extern const std::map<std::string, PlanetType> PLANET_TYPES;
const Good& good(const std::string& id);

const std::vector<System>& galaxy(int gi);
double dist(const System& a, const System& b);  // light years
std::vector<MarketItem> market(const System& s, int fluct);
std::string rankOf(double killPts);
std::string legalName(double legal);
}  // namespace SH
