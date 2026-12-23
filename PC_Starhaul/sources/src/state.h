// STARHAUL (native): the commander (career state), markets, money, score, legal status, saving and highscores
// (counterpart of state.js)
#pragma once
#include <string>
#include <utility>
#include <vector>
#include "galaxy.h"
#include "ships.h"

namespace SH {
// goods in the hold, in the order they came aboard
struct Hold {
  std::vector<std::pair<std::string, double>> v;
  double get(const std::string& id) const { for (auto& e : v) if (e.first == id) return e.second; return 0; }
  bool has(const std::string& id) const { for (auto& e : v) if (e.first == id) return true; return false; }
  void set(const std::string& id, double q) { for (auto& e : v) if (e.first == id) { e.second = q; return; } v.push_back({id, q}); }
  void erase(const std::string& id) { for (size_t i = 0; i < v.size(); i++) if (v[i].first == id) { v.erase(v.begin() + i); return; } }
};
struct Fitted { bool bay = false, ecm = false, scoop = false, pod = false, bomb = false, energy = false, shield = false, dock = false, galactic = false; bool* slot(const std::string& id); };
struct Commander {
  std::string name = "JAMESON", ship = "kestrel", laserF = "pulse", laserR;
  double credits = 100, fuel = 7, legal = 0, killPts = 0, score = 0, time = 0, profit = 0;
  int gi = 0, si = 0, target = -1, missiles = 3, kills = 0, trades = 0, deaths = 0;
  Hold cargo, cost;
  Fitted equip;
  std::vector<std::string> visited;
  bool cheated = false;
};
struct Msg { std::string text, color; double t, dur; };

namespace G {
extern bool cheat, autopilot, hasCmdr;
extern Commander cmdr;
extern std::vector<MarketItem> market;
extern std::vector<Msg> msgs;
}  // namespace G

Commander newCommander(const std::string& name);
const System& sys();
const ShipDef& shipDef();
int cargoCap();
int cargoUsed();
int cargoFree();
double fuelMax();
bool pay(double amount);
bool canPay(double amount);
void earn(double amount);
void addScore(double n);
void enterMarket();
int buy(int good, int n);
int sell(int good, int n);
int illegalCargo();
double shipValue();
void msg(const std::string& text, const std::string& color = "#9ad8ff", double dur = 3.5);
void updateMessages(double dt);

void save(const std::string& slot = "career");
bool load(const std::string& slot = "career");
bool hasSave(const std::string& slot = "career");
void dropSave(const std::string& slot);

struct Score { std::string name, rank; double score; };
namespace HS {
std::vector<Score> list();
int rank(double score);      // place in the list, or -1
int add(const Score& e);     // place in the list after sorting, or -1
}  // namespace HS

std::string fix1(double v);  // toFixed(1)
std::string cr(double v);    // 1,234.5
}  // namespace SH
