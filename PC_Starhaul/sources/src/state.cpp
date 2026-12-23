#include "state.h"
#include <cstdio>
#include <sstream>
#include "store.h"

namespace SH {
namespace G {
bool cheat = false, autopilot = false, hasCmdr = false;
Commander cmdr;
std::vector<MarketItem> market;
std::vector<Msg> msgs;
}  // namespace G

static double round0(double v) { return std::floor(v + 0.5); }
static double round1(double v) { return std::floor(v * 10 + 0.5) / 10; }
std::string fix1(double v) { char b[40]; std::snprintf(b, sizeof b, "%.1f", v); return b; }
std::string cr(double v) {
  double r = round1(v), a = std::fabs(r);
  long long t = (long long)std::floor(a * 10 + 0.5);
  return (r < 0 ? "-" : "") + U::fmt((double)(t / 10)) + "." + std::to_string(t % 10);
}
bool* Fitted::slot(const std::string& id) {
  return id == "bay" ? &bay : id == "ecm" ? &ecm : id == "scoop" ? &scoop : id == "pod" ? &pod : id == "bomb" ? &bomb : id == "energy" ? &energy : id == "shield" ? &shield : id == "dock" ? &dock : id == "galactic" ? &galactic : nullptr;
}

// a friendly, high tech system near the middle of the first galaxy
static const System& startSystem() {
  auto& list = galaxy(0);
  const System* best = &list[0]; double bs = -1e9;
  for (auto& s : list) { double sc = (s.gov >= 5 ? 30 : 0) + s.tech * 2 - U::hypot(s.x - 512, s.y - 256) / 20 + (s.econ >= 2 && s.econ <= 5 ? 10 : 0); if (sc > bs) { bs = sc; best = &s; } }
  return *best;
}
Commander newCommander(const std::string& name) {
  Commander c;
  c.name = name.empty() ? "JAMESON" : name;
  c.si = startSystem().i;
  c.visited = {"0:" + std::to_string(c.si)};
  return c;
}
const System& sys() { return galaxy(G::cmdr.gi)[G::cmdr.si]; }
const ShipDef& shipDef() { return ship(G::cmdr.ship); }
int cargoCap() { return (int)round0(shipDef().cargo * (G::cmdr.equip.bay ? 1.5 : 1)); }
int cargoUsed() { double n = 0; for (auto& [id, q] : G::cmdr.cargo.v) if (good(id).unit == "t") n += q; return (int)n; }
int cargoFree() { return cargoCap() - cargoUsed(); }
double fuelMax() { return shipDef().fuel; }

/* ---------- money (the secret mode never loses money) ---------- */
bool pay(double amount) {
  if (amount <= 0 || G::cheat) return true;
  if (G::cmdr.credits + 1e-6 < amount) return false;
  G::cmdr.credits = round1(G::cmdr.credits - amount);
  return true;
}
bool canPay(double amount) { return G::cheat || G::cmdr.credits + 1e-6 >= amount; }
void earn(double amount) { G::cmdr.credits = round1(G::cmdr.credits + amount); }
void addScore(double n) {
  if (G::cheat) { G::cmdr.cheated = true; return; }
  G::cmdr.score += round0(n);
}

/* ---------- markets ---------- */
void enterMarket() { int fluct = (int)std::floor(U::random() * 256); G::market = market(sys(), fluct); }
int buy(int gi, int n) {
  Commander& c = G::cmdr; MarketItem& m = G::market[gi]; const Good& g = GOODS[gi];
  int done = 0;
  for (int k = 0; k < n; k++) {
    if (m.qty <= 0) break;
    if (g.unit == "t" && cargoFree() <= 0) break;
    if (!pay(m.price)) break;
    double have = c.cargo.get(g.id);
    c.cost.set(g.id, (c.cost.get(g.id) * have + m.price) / (have + 1));
    c.cargo.set(g.id, have + 1); m.qty--; done++;
  }
  return done;
}
int sell(int gi, int n) {
  Commander& c = G::cmdr; MarketItem& m = G::market[gi]; const Good& g = GOODS[gi];
  int done = 0;
  for (int k = 0; k < n; k++) {
    double have = c.cargo.get(g.id);
    if (have <= 0) break;
    earn(m.price);
    double paid = c.cost.get(g.id), profit = m.price - (paid ? paid : m.price * 0.8);
    if (profit > 0) addScore(profit * 2);
    c.profit += profit;
    c.cargo.set(g.id, have - 1); m.qty++; done++;
    if (have - 1 <= 0) { c.cargo.erase(g.id); c.cost.erase(g.id); }
  }
  if (done) c.trades++;
  return done;
}
int illegalCargo() { double n = 0; for (auto& [id, q] : G::cmdr.cargo.v) n += good(id).legal * q; return (int)n; }

/* ---------- ship trade-in value ---------- */
double shipValue() {
  Commander& c = G::cmdr;
  double v = shipDef().price * 0.6;
  for (auto& e : EQUIP) if (bool* on = c.equip.slot(e.id)) if (*on) v += 200;
  if (!c.laserF.empty()) v += laser(c.laserF).price * 0.5;
  if (!c.laserR.empty()) v += laser(c.laserR).price * 0.5;
  return round0(v);
}

/* ---------- messages ---------- */
void msg(const std::string& text, const std::string& color, double dur) {
  G::msgs.push_back({text, color, 0, dur});
  if (G::msgs.size() > 5) G::msgs.erase(G::msgs.begin());
}
void updateMessages(double dt) {
  for (auto& m : G::msgs) m.t += dt;
  G::msgs.erase(std::remove_if(G::msgs.begin(), G::msgs.end(), [](const Msg& m) { return m.t >= m.dur; }), G::msgs.end());
}

/* ---------- saving: one line of "key value" pairs, separated by newlines (the store escapes them) ---------- */
void save(const std::string& slot) {
  if (!G::hasCmdr) return;
  Commander& c = G::cmdr;
  std::ostringstream o;
  o.precision(12);
  o << "name " << c.name << "\nship " << c.ship << "\nlaserF " << c.laserF << "\nlaserR " << c.laserR << "\ncredits " << c.credits << "\nfuel " << c.fuel << "\nlegal " << c.legal << "\nkillPts " << c.killPts
    << "\nscore " << c.score << "\ntime " << c.time << "\nprofit " << c.profit << "\ngi " << c.gi << "\nsi " << c.si << "\ntarget " << c.target << "\nmissiles " << c.missiles << "\nkills " << c.kills
    << "\ntrades " << c.trades << "\ndeaths " << c.deaths << "\ncheated " << c.cheated << "\n";
  for (auto& [id, q] : c.cargo.v) o << "cargo " << id << " " << q << " " << c.cost.get(id) << "\n";
  for (auto& e : EQUIP) if (bool* on = c.equip.slot(e.id)) if (*on) o << "equip " << e.id << "\n";
  o << "visited";
  for (auto& v : c.visited) o << " " << v;
  o << "\n";
  Store::set("save." + slot, o.str());
}
bool load(const std::string& slot) {
  std::string s = Store::getStr("save." + slot, "");
  if (s.empty()) return false;
  Commander c = newCommander("");
  c.visited.clear(); c.laserF.clear();
  std::istringstream in(s);
  std::string line;
  while (std::getline(in, line)) {
    size_t p = line.find(' ');
    std::string k = line.substr(0, p), v = p == std::string::npos ? "" : line.substr(p + 1);
    double n = std::atof(v.c_str());
    if (k == "name") c.name = v; else if (k == "laserF") c.laserF = v; else if (k == "laserR") c.laserR = v;
    else if (k == "ship") { for (auto& id : PLAYER_SHIPS) if (id == v) c.ship = v; }
    else if (k == "credits") c.credits = n; else if (k == "fuel") c.fuel = n; else if (k == "legal") c.legal = n; else if (k == "killPts") c.killPts = n;
    else if (k == "score") c.score = n; else if (k == "time") c.time = n; else if (k == "profit") c.profit = n; else if (k == "cheated") c.cheated = n != 0;
    else if (k == "gi") c.gi = std::max(0, std::min(GALAXIES - 1, (int)n)); else if (k == "si") c.si = std::max(0, std::min(SYSTEMS - 1, (int)n)); else if (k == "target") c.target = std::max(-1, std::min(SYSTEMS - 1, (int)n));
    else if (k == "missiles") c.missiles = (int)n; else if (k == "kills") c.kills = (int)n; else if (k == "trades") c.trades = (int)n; else if (k == "deaths") c.deaths = (int)n;
    else if (k == "cargo") { std::istringstream l(v); std::string id; double q = 0, paid = 0; l >> id >> q >> paid; for (auto& g : GOODS) if (g.id == id && q > 0) { c.cargo.set(id, q); c.cost.set(id, paid); } }
    else if (k == "equip") { if (bool* on = c.equip.slot(v)) *on = true; }
    else if (k == "visited") { std::istringstream l(v); std::string id; while (l >> id) c.visited.push_back(id); }
  }
  G::cmdr = c; G::hasCmdr = true;
  return true;
}
bool hasSave(const std::string& slot) { return !Store::getStr("save." + slot, "").empty(); }
void dropSave(const std::string& slot) { Store::set("save." + slot, std::string()); }

/* ---------- highscores ---------- */
namespace HS {
std::vector<Score> list() {
  std::vector<Score> l;
  std::istringstream in(Store::getStr("scores", ""));
  std::string line;
  while (std::getline(in, line)) {  // score|rank|name
    size_t a = line.find('|'), b = line.find('|', a + 1);
    if (a != std::string::npos && b != std::string::npos) l.push_back({line.substr(b + 1), line.substr(a + 1, b - a - 1), std::atof(line.c_str())});
  }
  if (l.empty()) l = {{"ADA VEX", "Deadly", 60000}, {"KORRIGAN", "Dangerous", 42000}, {"MIRA SOL", "Competent", 30000}, {"T. HAWKE", "Competent", 21000}, {"NULL", "Above Average", 14000},
                      {"OLD JO", "Average", 9000}, {"BIX", "Average", 5500}, {"QUILL", "Poor", 3000}, {"ROOKIE", "Mostly Harmless", 1500}, {"DRIFTER", "Harmless", 600}};
  return l;
}
int rank(double score) { if (score <= 0) return -1; auto l = list(); size_t i = 0; while (i < l.size() && l[i].score >= score) i++; return i < 10 ? (int)i : -1; }
int add(const Score& e) {
  auto l = list();
  size_t i = 0;
  while (i < l.size() && l[i].score >= e.score) i++;
  l.insert(l.begin() + i, e);
  if (l.size() > 10) l.resize(10);
  std::ostringstream o;
  for (auto& s : l) o << (long long)s.score << "|" << s.rank << "|" << s.name << "\n";
  Store::set("scores", o.str());
  return i < 10 ? (int)i : -1;
}
}  // namespace HS
}  // namespace SH
