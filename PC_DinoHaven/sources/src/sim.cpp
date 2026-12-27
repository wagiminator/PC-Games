// DINO HAVEN (native): the park simulation (counterpart of js/sim.js), ported function by function.
#include "sim.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <deque>
#include <ctime>
#include <sstream>
#include "core.h"

namespace DH {
namespace Sim {
int N = 48;
static int NN = 48 * 48;
static std::unique_ptr<Park> park;
Park* S() { return park.get(); }
static Park* Sp = nullptr;  // shorthand inside this file
#define S_ (*Sp)
std::function<void(const std::string&, const std::string&)> onNews;
std::function<void(const std::string&, const EventArg&)> onEvent;
std::function<void(const Fin&)> onMonth;

static double rnd() { double v = U::random(); return v < 1 ? v : 0; }  // some standard libraries can return 1 after rounding
static double rand2(double a, double b) { return a + rnd() * (b - a); }
static double clampd(double v, double a, double b) { return v < a ? a : v > b ? b : v; }
static double lerpd(double a, double b, double t) { return a + (b - a) * t; }
static double dist2(double ax, double ay, double bx, double by) { double dx = ax - bx, dy = ay - by; return dx * dx + dy * dy; }
template <class T> static const T& pickv(const std::vector<T>& v) { return v[(size_t)std::floor(rnd() * v.size()) % v.size()]; }
static int toInt(double v) { return (int)v; }  // JS "| 0" (truncates toward zero)

double& Fin::at(const std::string& c) {
  if (c == "entry") return entry; if (c == "shops") return shops; if (c == "rides") return rides; if (c == "build") return build;
  if (c == "upkeep") return upkeep; if (c == "staff") return staff; if (c == "food") return food; return other;
}

/* ---------- data ---------- */
std::vector<Species> SPECIES = {
  {"galli", "Gallimimus", 'h', 1, 2500, 45, 7, 16, {4, 8}, 0.3, 2.4, 3, 1, 0, 0, "Fast, shy runner that lives in big flocks."},
  {"trike", "Triceratops", 'h', 1, 4000, 80, 10, 26, {2, 6}, 0.15, 0.9, 9, 3, 0, 0, "Calm grazer that loves open meadows and a herd."},
  {"stego", "Stegosaurus", 'h', 1, 3500, 70, 9, 24, {2, 5}, 0.45, 0.7, 6, 3, 0, 0, "Gentle giant that likes woodland around it."},
  {"iguano", "Iguanodon", 'h', 1, 3800, 75, 10, 22, {3, 6}, 0.35, 1.0, 7, 2, 0, 0, "Sturdy grazer with a thumb spike like a dagger."},
  {"parasaur", "Parasaurolophus", 'h', 2, 3800, 75, 10, 22, {3, 7}, 0.4, 1.0, 5, 2, 0, 0, "Sociable herbivore that calls with its hollow crest."},
  {"ankylo", "Ankylosaurus", 'h', 2, 5200, 95, 12, 24, {1, 3}, 0.3, 0.6, 15, 4, 0, 0, "Armoured tank – its tail club smashes wooden fences."},
  {"pachy", "Pachycephalosaurus", 'h', 2, 3200, 65, 9, 16, {3, 6}, 0.45, 1.7, 6, 1, 0, 0, "Dome-headed ram – rivals settle quarrels head first."},
  {"dilo", "Dilophosaurus", 'c', 3, 5500, 105, 13, 18, {2, 4}, 0.6, 1.8, 6, 1, 48, 0, "Small crested hunter that loves dense forest."},
  {"raptor", "Velociraptor", 'c', 3, 6500, 120, 16, 16, {3, 5}, 0.5, 2.2, 7, 1, 38, 0, "Clever pack hunter. Tests every fence."},
  {"carno", "Carnotaurus", 'c', 3, 7500, 135, 18, 22, {1, 2}, 0.25, 2.3, 10, 2, 45, 0, "Horned sprinter with tiny arms and a short temper."},
  {"mosch", "Moschops", 'h', 4, 3000, 60, 9, 16, {3, 6}, 0.25, 0.8, 8, 2, 0, 0, "Stocky Permian plant eater with a skull like a battering ram."},
  {"dimetro", "Dimetrodon", 'c', 4, 6200, 110, 15, 20, {1, 3}, 0.2, 0.9, 9, 2, 60, 0, "Sail-backed Permian predator – older than any dinosaur."},
  {"scuto", "Scutosaurus", 'h', 4, 3600, 65, 10, 18, {2, 5}, 0.15, 0.5, 10, 3, 0, 0, "Armoured Permian reptile – a barrel on four pillars."},
  {"estem", "Estemmenosuchus", 'h', 4, 4200, 80, 12, 20, {2, 4}, 0.35, 0.8, 10, 3, 0, 0, "Permian heavyweight with a crown of bony horns."},
  {"gorgo", "Gorgonopsid", 'c', 4, 7000, 125, 17, 20, {1, 3}, 0.35, 1.6, 10, 2, 50, 0, "Sabre-toothed hunter that ruled the Permian world."},
  {"brachio", "Brachiosaurus", 'h', 5, 20000, 300, 30, 60, {2, 4}, 0.5, 0.6, 30, 6, 0, 0, "Gentle giant – guests see its head above the trees."},
  {"diplo", "Diplodocus", 'h', 5, 17000, 260, 27, 60, {2, 5}, 0.3, 0.6, 24, 6, 0, 0, "Endless neck, endless tail – and it cracks like a whip."},
  {"amarga", "Amargasaurus", 'h', 5, 9500, 160, 20, 34, {2, 5}, 0.4, 0.7, 14, 4, 0, 0, "Small long-neck with two rows of spines on its neck."},
  {"spino", "Spinosaurus", 'c', 6, 18000, 280, 31, 55, {1, 2}, 0.25, 1.2, 24, 5, 0, 1, "Huge sail-backed fish hunter – needs a lot of water."},
  {"deino", "Deinocheirus", 'h', 6, 9800, 170, 21, 32, {1, 3}, 0.45, 0.9, 14, 3, 0, 1, "Humpbacked duckbill with giant arms – loves open water."},
  {"allo", "Allosaurus", 'c', 6, 11500, 195, 25, 36, {1, 3}, 0.35, 1.5, 18, 4, 48, 0, "Jurassic hunter with jaws like a hatchet."},
  {"rex", "Tyrannosaurus", 'c', 7, 16000, 260, 34, 50, {1, 1}, 0.2, 1.3, 26, 5, 0, 0, "The star of every park – wants to live alone."},
  {"theri", "Therizinosaurus", 'h', 7, 13500, 220, 27, 36, {1, 2}, 0.6, 0.8, 22, 5, 0, 0, "Gentle plant eater with the longest claws of all time."},
  {"giga", "Giganotosaurus", 'c', 8, 21000, 310, 37, 56, {1, 2}, 0.15, 1.4, 30, 6, 0, 0, "Even longer than T. rex – the biggest hunter of the park."},
};
std::vector<std::string> ITEM_ORDER;
static std::map<std::string, Item> ITEMS;
std::vector<StaffDef> STAFF = {
  {"ranger", "Ranger", 600, "ranger_st", "ranger", "Refills feeders, repairs fences."},
  {"cleaner", "Cleaner", 400, "ranger_st", "cleaner", "Picks up litter from the paths."},
  {"guard", "Security", 800, "ranger_st", "ranger", "Darts escaped dinosaurs."},
  {"vet", "Vet", 900, "vet", "vet", "Cures sick dinosaurs."},
};
// the campaign: eight islands, each unlocks new animals and buildings
const std::vector<Level> LEVELS = {
  {0, "Isla Primera", 64, 1101, 32000, 12, "A small island to start your dream: build paths, an enclosure and hatch your first herbivores.", {{"stars", "2"}, {"species", "3"}, {"guests", "60"}, {"income", "4000"}}},
  {1, "Fern Cove", 68, 2202, 34000, 12, "Pachycephalosaurus, Parasaurolophus and Ankylosaurus join the park – keep them healthy with a vet.", {{"stars", "2"}, {"species", "3"}, {"guests", "80"}}},
  {2, "Raptor Ridge", 72, 3303, 38000, 12, "The first carnivores, from Velociraptor to the horned Carnotaurus. Steel fences and security keep the guests safe.", {{"stars", "2.5"}, {"has", "raptor"}, {"value", "70000"}}},
  {3, "Permian Point", 76, 4404, 40000, 12, "Creatures older than the dinosaurs: Moschops, Scutosaurus and Estemmenosuchus – hunted by Dimetrodon and Gorgonopsid.", {{"stars", "3"}, {"has", "dimetro"}, {"has", "mosch"}, {"money", "40000"}}},
  {4, "Long Neck Lagoon", 80, 5505, 45000, 12, "Bring the giants Brachiosaurus and Diplodocus and open a restaurant for the crowds.", {{"stars", "3.5"}, {"has", "brachio"}, {"guests", "150"}}},
  {5, "Sail Fin Delta", 86, 6606, 50000, 12, "A delta full of water – perfect for the mighty Spinosaurus and the strange Deinocheirus.", {{"stars", "4"}, {"has", "spino"}, {"income", "12000"}}},
  {6, "Tyrant Peak", 92, 7707, 55000, 12, "The king arrives. Can your fences hold a Tyrannosaurus? Therizinosaurus brings claws of its own.", {{"stars", "4.5"}, {"has", "rex"}, {"species", "8"}}},
  {7, "Dino Haven", 100, 8808, 60000, 12, "Everything you have learned, on one big island, with the gigantic Giganotosaurus: build the perfect park.", {{"stars", "5"}, {"species", "12"}, {"guests", "250"}}},
};
const char* DECO[7] = {nullptr, "palm", "jungle", "araucaria", "fern", "bush", "rock"};
static const double TREE[7] = {0, 1, 1, 1, 0.6, 0.4, 0};  // cover value per decoration

static void addItem(Item it) { ITEM_ORDER.push_back(it.key); ITEMS[it.key] = std::move(it); }
static Item obj(const char* key, const char* name, double cost, int lv, int n, const char* info) { Item it; it.key = key; it.name = name; it.cost = cost; it.kind = "obj"; it.lv = lv; it.n = n; it.spr = key; it.info = info; return it; }
static Stage stage(std::vector<std::array<double, 3>> spots, double t, bool pay, bool hide = false, bool view = false, bool direct = false) { Stage s; s.spots = std::move(spots); s.t = t; s.pay = pay; s.hide = hide; s.view = view; s.direct = direct; return s; }
void initData() {
  if (!ITEMS.empty()) return;
  { Item it; it.key = "path"; it.name = "Footpath"; it.cost = 12; it.kind = "path"; it.info = "Guests only walk on paths."; addItem(it); }
  { Item it; it.key = "fence_w"; it.name = "Wooden Fence"; it.cost = 25; it.kind = "fence"; it.ft = 1; it.hp = 100; it.info = "Cheap fence for calm herbivores."; addItem(it); }
  { Item it; it.key = "fence_s"; it.name = "Steel Fence"; it.cost = 75; it.kind = "fence"; it.lv = 3; it.ft = 2; it.hp = 320; it.armor = 0.3; it.info = "Electrified steel – holds back carnivores (weaker in storms)."; addItem(it); }
  { Item it = obj("feed_h", "Plant Feeder", 400, 1, 1, "Holds 12 meals for herbivores. Rangers refill it."); it.feeder = 'h'; it.upkeep = 5; addItem(it); }
  { Item it = obj("feed_c", "Meat Feeder", 600, 3, 1, "Holds 12 meals for carnivores. Rangers refill it."); it.feeder = 'c'; it.upkeep = 5; addItem(it); }
  { Item it = obj("food", "Burger Grill", 1800, 1, 2, "Sells burgers – guests eat at the tables. Must touch a path."); it.shop = "hunger"; it.price = 8; it.upkeep = 30; it.litter = true;
    it.stages = {stage({{0.55, 1.78, 0}, {0.95, 1.8, 0}, {1.35, 1.8, 0}}, 2.5, true), stage({{1.62, 0.55, 0}, {1.72, 1.05, 0}, {1.45, 0.8, 0}, {1.66, 1.45, 0}}, 5, false)}; addItem(it); }
  { Item it = obj("drinks", "Drinks Hut", 1400, 1, 2, "Sells cold drinks. Must touch a path."); it.shop = "thirst"; it.price = 5; it.upkeep = 25; it.litter = true;
    it.stages = {stage({{0.5, 1.78, 0}, {0.9, 1.8, 0}, {1.3, 1.78, 0}}, 2.5, true)}; addItem(it); }
  { Item it = obj("icecream", "Ice Cream Stand", 1200, 2, 2, "Cools guests down and makes them happy. Must touch a path."); it.shop = "thirst"; it.price = 4; it.joy = 6; it.upkeep = 20; it.litter = true;
    it.stages = {stage({{0.6, 1.8, 0}, {1.0, 1.82, 0}, {1.4, 1.8, 0}}, 2.5, true), stage({{0.35, 1.25, 0}, {0.4, 0.8, 0}}, 4, false)}; addItem(it); }
  { Item it = obj("restaurant", "Jungle Restaurant", 6000, 5, 3, "Guests dine on the terrace – more money, happier guests. Must touch a path."); it.shop = "hunger"; it.price = 15; it.joy = 10; it.upkeep = 90;
    it.stages = {stage({{0.7, 2.6, 0}, {1.1, 2.7, 0}, {1.5, 2.65, 0}, {0.6, 2.2, 0}, {1.05, 2.25, 0}}, 8, true)}; addItem(it); }
  { Item it = obj("toilet", "Restrooms", 900, 1, 2, "Guests need them ($1). Must touch a path."); it.shop = "bladder"; it.price = 1; it.upkeep = 20;
    it.stages = {stage({{0.55, 1.85, 0}, {1.3, 1.85, 0}}, 3, true, true)}; addItem(it); }
  { Item it = obj("platform", "Viewing Platform", 1500, 1, 2, "Guests climb up for $3 and see dinosaurs far away. Must touch a path."); it.attr = "view"; it.price = 3; it.upkeep = 10;
    it.stages = {stage({{0.45, 1.75, 0}}, 0.6, false), stage({{0.75, 0.7, 30}, {1.25, 0.65, 30}, {0.7, 1.2, 30}, {1.25, 1.15, 30}}, 6, true, false, true, true)}; addItem(it); }
  { Item it = obj("playground", "Playground", 1600, 2, 2, "Children love it ($2). Must touch a path."); it.attr = "play"; it.price = 2; it.joy = 10; it.kids = true; it.upkeep = 15;
    it.stages = {stage({{0.55, 1.5, 0}, {1.0, 1.55, 0}, {1.5, 1.45, 0}, {1.45, 0.95, 0}, {0.6, 1.1, 0}}, 7, true)}; addItem(it); }
  { Item it = obj("souvenir", "Souvenir Shop", 2500, 3, 2, "Plush dinosaurs and T-shirts – good money. Must touch a path."); it.attr = "shop"; it.price = 14; it.joy = 6; it.upkeep = 35;
    it.stages = {stage({{0.5, 1.8, 0}, {0.9, 1.82, 0}, {1.3, 1.8, 0}}, 3.5, true)}; addItem(it); }
  { Item it = obj("museum", "Fossil Exhibition", 7000, 4, 3, "Real fossils and a giant skeleton ($8). Must touch a path."); it.attr = "museum"; it.price = 8; it.joy = 12; it.upkeep = 80;
    it.stages = {stage({{1.5, 2.85, 0}, {1.2, 2.85, 0}, {1.8, 2.85, 0}}, 7, true, true)}; addItem(it); }
  { Item it = obj("petting", "Petting Zoo", 5000, 5, 3, "Baby herbivores to stroke ($5). Must touch a path."); it.attr = "petting"; it.price = 5; it.joy = 11; it.kids = true; it.upkeep = 75;
    it.stages = {stage({{0.45, 2.6, 0}}, 0.5, false), stage({{1.0, 2.0, 0}, {1.6, 1.9, 0}, {1.25, 1.45, 0}, {0.8, 1.5, 0}, {1.7, 1.3, 0}}, 7, true, false, false, true)}; addItem(it); }
  { Item it = obj("adventure", "Adventure Village", 9000, 6, 3, "Tree huts, rope bridges and a lookout ($10). Must touch a path."); it.attr = "adventure"; it.price = 10; it.joy = 15; it.upkeep = 110;
    it.stages = {stage({{0.8, 2.75, 0}, {1.3, 2.8, 0}, {1.9, 2.7, 0}}, 1, false), stage({{1.2, 2.3, 0}, {1.7, 2.2, 0}, {1.0, 1.8, 0}}, 8, true, true)}; addItem(it); }
  { Item it = obj("hatchery", "Hatchery", 5000, 1, 3, "Needed to hatch dinosaurs. Guests visit it for $6 when it touches a path."); it.attr = "tour"; it.price = 6; it.joy = 9; it.upkeep = 75;
    it.stages = {stage({{1.5, 2.85, 0}, {1.25, 2.85, 0}, {1.75, 2.85, 0}}, 5, true, true)}; addItem(it); }
  { Item it = obj("lab", "Research Lab", 6000, 1, 3, "Sends fossil expeditions that raise the DNA of a species."); it.upkeep = 100; addItem(it); }
  { Item it = obj("ranger_st", "Ranger Station", 3000, 1, 3, "Lets you hire rangers, cleaners and security."); it.upkeep = 40; addItem(it); }
  { Item it = obj("vet", "Vet Clinic", 4000, 2, 2, "Lets you hire vets who cure sick dinosaurs."); it.upkeep = 50; addItem(it); }
  { Item it = obj("bench", "Bench & Bin", 90, 1, 1, "Guests rest here and throw their litter into the bin."); it.aura = 1; addItem(it); }
  { Item it = obj("fountain", "Fountain", 2200, 3, 2, "Guests nearby are much happier."); it.aura = 3; it.upkeep = 10; addItem(it); }
  { Item it = obj("statue", "T. rex Statue", 3500, 6, 2, "A landmark – guests nearby are much happier."); it.aura = 4; it.upkeep = 5; addItem(it); }
  const char* deco[6][3] = {{"palm", "Palm", "60"}, {"jungle", "Jungle Tree", "120"}, {"araucaria", "Araucaria", "90"}, {"fern", "Giant Fern", "30"}, {"bush", "Flower Bush", "30"}, {"rock", "Boulder", "50"}};
  const char* dinfo[6] = {"Plants make guests happy and give dinosaurs cover.", "Plants make guests happy and give dinosaurs cover.", "Plants make guests happy and give dinosaurs cover.",
                          "Plants make guests happy and give dinosaurs cover.", "Plants make guests happy and give dinosaurs a little cover.", "Decoration."};
  for (int i = 0; i < 6; i++) { Item it; it.key = deco[i][0]; it.name = deco[i][1]; it.cost = std::atof(deco[i][2]); it.kind = "deco"; it.d = i + 1; it.info = dinfo[i]; addItem(it); }
  { Item it; it.key = "dig"; it.name = "Dig Water"; it.cost = 40; it.kind = "terra"; it.info = "Dinosaurs need water in their enclosure."; addItem(it); }
  { Item it; it.key = "fill"; it.name = "Raise Land"; it.cost = 60; it.kind = "terra"; it.info = "Turns water into land."; addItem(it); }
  { Item it; it.key = "demolish"; it.name = "Demolish"; it.kind = "demolish"; it.info = "Removes buildings, fences, paths and plants."; addItem(it); }
  { Item it; it.key = "dart"; it.name = "Tranquilizer"; it.cost = 100; it.kind = "dart"; it.info = "Shoot escaped dinosaurs. Each dart costs $100."; addItem(it); }
  for (auto& s : SPECIES) { Item it; it.key = s.key; it.name = s.name; it.cost = s.price; it.kind = "dino"; it.sp = s.key; it.lv = s.lv; it.info = s.info; addItem(it); }
  // the select tool (game.js)
  { Item it; it.key = "select"; it.name = "Select"; it.kind = "select"; it.info = "Click animals, guests, buildings, fences and enclosures to see how they are doing."; addItem(it); }
}
const Species& sp(const std::string& k) { for (auto& s : SPECIES) if (s.key == k) return s; return SPECIES[0]; }
const Item& item(const std::string& k) { auto it = ITEMS.find(k); return it == ITEMS.end() ? ITEMS.at("select") : it->second; }
bool hasItem(const std::string& k) { return ITEMS.count(k) > 0; }
const StaffDef& staff(const std::string& k) { for (auto& s : STAFF) if (s.key == k) return s; return STAFF[0]; }
static const int NB[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
static const char* NEEDS[3] = {"hunger", "thirst", "bladder"};
static const std::vector<std::string> ATTRS = {"view", "tour", "play", "shop", "museum", "petting", "adventure"};

/* ---------- noise ---------- */
struct VNoise {
  int seed;
  double operator()(double x, double y) const {
    double xi = std::floor(x), yi = std::floor(y), fx = x - xi, fy = y - yi;
    auto h = [&](double a, double b) { return U::hash((int)(a * 7919 + b * 104729), seed); };
    double sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
    double a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
    return lerpd(lerpd(a, b, sx), lerpd(c, d, sx), sy);
  }
};

/* ---------- state ---------- */
static long version = 0;
static void news(const std::string& text, double i, double j, const std::string& kind = "info") {
  News n; n.text = text; n.i = i; n.j = j; n.kind = kind;
  S_.news.insert(S_.news.begin(), n);
  if (S_.news.size() > 6) S_.news.resize(6);
  if (onNews) onNews(text, kind);
}
static void pay(double n, const std::string& cat) { S_.money -= n; S_.fin.at(cat) += n; }
static void earn(double n, const std::string& cat) { S_.money += n; S_.fin.at(cat) += n; }
static bool nearWaterDiag(int i, int j) {
  for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) if (inMap(i + a, j + b) && !S_.terr[idx(i + a, j + b)]) return true;
  return false;
}
static int nearWater(int i, int j) {
  int n = 0;
  for (auto& d : NB) if (!inMap(i + d[0], j + d[1]) || !S_.terr[idx(i + d[0], j + d[1])]) n++;
  return n;
}
static bool oceanLike(int i, int j) { return std::hypot(i - (N - 1) / 2.0, j - (N - 1) / 2.0) > N * 0.3; }
static void beaches() {
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    int k = idx(i, j);
    if (!S_.terr[k]) continue;
    bool w = false;
    for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) if (inMap(i + di, j + dj) && !S_.terr[idx(i + di, j + dj)] && oceanLike(i + di, j + dj)) w = true;
    if (w && S_.terr[k] == 1) S_.terr[k] = 2;
  }
}
static BP placeObj(const std::string& type, int i, int j, bool fixed, bool flip = false);

// the gate stands at (ei, ej); from there a pier leads to the ferry
static void setEntrance(int ei, int ej) {
  S_.entrance = {ei, ej, ei - 1, ej, ei + 8, ej};
  Boat& b = S_.boat;
  b.st = "away"; b.t = 3; b.x = ei + 22; b.y = ej + 2.05; b.view = "b"; b.load = 0; b.spawnT = 0;
}
// Land that is not connected with tile (i0, j0) sinks into the sea: there is only the main island. A connection has to be two
// tiles wide, a single tile would vanish in the rounded coastline. So the search moves a square of 2 x 2 tiles over the land.
static void oneIsland(int i0, int j0) {
  std::vector<uint8_t> seen(NN, 0), keep(NN, 0);
  std::vector<int> q{idx(i0, j0)};
  seen[q[0]] = 1;
  for (size_t h = 0; h < q.size(); h++) {
    const int k = q[h], i = k % N, j = k / N;
    keep[k] = keep[k + 1] = keep[k + N] = keep[k + N + 1] = 1;
    for (auto& d : NB) {
      const int x = i + d[0], y = j + d[1];
      if (x < 0 || y < 0 || x > N - 2 || y > N - 2) continue;
      const int n = idx(x, y);
      if (seen[n]) continue;
      seen[n] = 1;
      if (S_.terr[n] && S_.terr[n + 1] && S_.terr[n + N] && S_.terr[n + N + 1]) q.push_back(n);
    }
  }
  for (int k = 0; k < NN; k++) if (!keep[k]) S_.terr[k] = 0;
}
Park* newPark(int seed, Opts opts) {
  initData();
  const Level* L = opts.level >= 0 ? &LEVELS[opts.level] : nullptr;
  if (L) { opts.size = L->size; if (std::isnan(opts.money)) opts.money = L->money; seed = L->seed; }
  if (seed < 0) seed = (int)(rnd() * 1e9);
  N = opts.size ? opts.size : 48; NN = N * N;
  version++;
  if (park) for (auto& b : park->buildings) b->taken.clear();  // guests and the buildings they use hold each other
  park = std::make_unique<Park>();
  Sp = park.get();
  Park& s = *Sp;
  s.N = N;
  s.mapVer = version * 100000;
  s.opts = opts; s.sandbox = opts.sandbox;
  s.seed = seed;
  for (auto* v : {&s.terr, &s.path, &s.fence, &s.deco, &s.pier, &s.fixed, &s.litter}) v->assign(NN, 0);
  s.fhp.assign(NN, 0); s.occ.assign(NN, 0); s.region.assign(NN, -1);
  s.money = !std::isnan(opts.money) ? opts.money : 30000;
  s.level = L ? opts.level : -1; s.campaign = L != nullptr; s.monthsLimit = L ? L->months : 0;
  // DNA: what can be hatched right away; the rest needs fossil expeditions
  for (auto& spc : SPECIES) {
    int lv = spc.lv;
    s.dna[spc.key] = opts.unlock ? 100 : L ? (lv == 1 || lv < L->level + 1 ? 60 : 0) : (lv == 1 ? 60 : 0);
  }
  VNoise nz{seed}, nz2{seed + 17}, nz3{seed + 41};
  double c = (N - 1) / 2.0;
  auto dist = [&](int i, int j) { return std::hypot(i - c, j - c) / (N / 2.0) + (nz(i / 7.0, j / 7.0) - 0.5) * 0.35; };  // the island is where it is below 0.84
  auto onIsland = [&](int i, int j) { return i >= 2 && j >= 2 && i <= N - 3 && j <= N - 3 && dist(i, j) < 0.84; };
  // the entrance stands on the coast in the south-east: how far does the island reach in the rows around it?
  const int ej = std::min(N - 12, (int)std::floor(c + N * 0.29 + 0.5));
  std::vector<int> coast;
  for (int j = ej - 3; j <= ej + 3; j++) { int i = (int)std::floor(c + 0.5); while (onIsland(i + 1, j)) i++; coast.push_back(i); }
  std::sort(coast.begin(), coast.end());
  const int ei = std::min(N - 11, coast[3] - 3);
  setEntrance(ei, ej);
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    double d = dist(i, j), de = std::hypot(i - ei, j - ej);
    bool land = onIsland(i, j) || de < 5;
    if (i >= ei + 4 && std::fabs(j - ej - 0.5) < 4.5) land = false;  // the bay with the boat pier
    int t = land ? 1 : 0;
    const bool road = std::abs(j - ej) < 3 && i <= ei && i > ei - 13;                             // no lake across the first path
    if (land && d < 0.6 && nz2(i / 5.0, j / 5.0) > 0.74 && de > 8 && !road) t = 0;  // inland lakes
    if (t && nz3(i / 6.0, j / 6.0) > 0.62) t = 3;                        // forest soil
    s.terr[idx(i, j)] = (uint8_t)t;
  }
  // no single-tile spits or holes: they would vanish in the rounded coastline
  for (int pass = 0; pass < 2; pass++) {
    std::vector<uint8_t> t0 = s.terr;
    for (int j = 1; j < N - 1; j++) for (int i = 1; i < N - 1; i++) {
      int k = idx(i, j), land = 0;
      for (auto& d : NB) if (t0[idx(i + d[0], j + d[1])]) land++;
      if (t0[k] && land < 2 && std::hypot(i - ei, j - ej) > 3) s.terr[k] = 0;
      else if (!t0[k] && land >= 3 && i > 2 && j > 2 && i < N - 3 && j < N - 3) s.terr[k] = 1;
    }
  }
  oneIsland(ei - 1, ej - 1);
  beaches();
  // vegetation
  U::Rng r((uint32_t)(seed + 5));
  for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) {
    int k = idx(i, j), t = s.terr[k];
    if (!t || std::hypot(i - ei, j - ej) < 7 || nearWaterDiag(i, j)) continue;
    double p = r();
    if (t == 3) { if (p < 0.36) s.deco[k] = (uint8_t)pickv(std::vector<int>{2, 2, 3, 4, 4, 1}); }
    else if (t == 2) { if (p < 0.08) s.deco[k] = 1; }
    else if (p < 0.06) s.deco[k] = (uint8_t)pickv(std::vector<int>{1, 4, 5, 6, 3});
  }
  // entrance gate and the first path
  BP gate = placeObj("entrance", ei, ej - 1, true); gate->flip = true;  // 3x3, the road runs through its middle row
  for (int st = 1; st <= 9; st++) { int k = idx(ei - st, ej); s.path[k] = 1; s.deco[k] = 0; s.terr[k] = s.terr[k] ? s.terr[k] : 1; }
  // through the gate and along the pier to the ferry
  for (int i = ei - 1; i <= ei + 8; i++) {
    int k = idx(i, ej); s.path[k] = 1; s.fixed[k] = 1; s.deco[k] = 0;
    if (i >= ei + 4) { s.terr[k] = 0; s.pier[k] = 1; } else if (i >= ei + 3) s.terr[k] = 2;
  }
  s.camI = ei - 8; s.camJ = ej - 4;
  recalc();
  return Sp;
}

/* ---------- placing ---------- */
Foot footprint(const Item& it, int ci, int cj) { int n = it.n ? it.n : 1, o = (int)std::floor((n - 1) / 2.0); return {ci - o, cj - o, n}; }
static bool tileFree(int i, int j) {
  if (!inMap(i, j)) return false;
  int k = idx(i, j);
  return S_.terr[k] && !S_.path[k] && !S_.fence[k] && !S_.occ[k];
}
static bool dinoNear(int i, int j, double r = 0.75) {
  for (auto& d : S_.dinos) if (d->state != "crate" && !d->dead && std::fabs(d->x - (i + 0.5)) < r && std::fabs(d->y - (j + 0.5)) < r) return true;
  return false;
}
// is the item available on this island?
bool avail(const std::string& key) { if (!S_.campaign || !hasItem(key)) return true; return item(key).lv <= S_.level + 1; }
bool hasBuilding(const std::string& type) { for (auto& b : S_.buildings) if (b->type == type) return true; return false; }
static std::string fmtI(double v) { return U::fmt(v); }
Check check(const std::string& key, int ci, int cj) {
  const Item& it = item(key);
  Check r;
  if (S_.dirty) recalc();
  if (!inMap(ci, cj)) return r;
  if (!avail(key)) { r.why = "Comes with island " + std::to_string(it.lv); return r; }
  int k = idx(ci, cj);
  const std::string& kind = it.kind;
  if (kind == "path") {
    if (S_.path[k]) { r.skip = true; return r; }
    if (!tileFree(ci, cj)) { r.why = "Blocked"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "fence") {
    if (S_.fence[k]) {
      if (S_.fence[k] == it.ft && S_.fhp[k] >= it.hp) { r.skip = true; return r; }
      r.ok = true; r.cost = S_.fence[k] == it.ft ? std::ceil(it.cost * 0.5) : it.cost; r.repair = S_.fence[k] == it.ft; return r;
    }
    if (!tileFree(ci, cj)) { r.why = "Blocked"; return r; }
    if (dinoNear(ci, cj)) { r.why = "A dinosaur is in the way"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "obj") {
    Foot f = footprint(it, ci, cj);
    for (int j = f.j; j < f.j + f.n; j++) for (int i = f.i; i < f.i + f.n; i++) if (!tileFree(i, j) || dinoNear(i, j, 0.9)) { r.why = "Not enough room"; return r; }
    if ((!it.shop.empty() || (!it.attr.empty() && it.attr != "tour")) && accessTiles(f.i, f.j, f.n).empty()) { r.why = "Must touch a path"; return r; }
    if (key == "hatchery" && hasBuilding("hatchery")) { r.why = "You already have a hatchery"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "deco") {
    if (S_.deco[k] == it.d) { r.skip = true; return r; }
    if (!tileFree(ci, cj)) { r.why = "Blocked"; return r; }
    if (nearWater(ci, cj) >= 2) { r.why = "Too close to the water"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "terra") {
    if (key == "dig") {
      if (!tileFree(ci, cj) || dinoNear(ci, cj)) { r.why = "Blocked"; return r; }
      r.ok = true; r.cost = it.cost; return r;
    }
    if (S_.terr[k] || S_.pier[k] || ci < 3 || cj < 3 || ci > N - 4 || cj > N - 4) { r.skip = true; return r; }
    if (std::abs(cj - S_.entrance.pj - 1) < 3 && ci > S_.entrance.i + 2) { r.why = "The ferry needs open water"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "dino") {
    if (!hasBuilding("hatchery")) { r.why = "Build a hatchery first"; return r; }
    if (S_.dna[it.sp] < 50) { r.why = "Needs 50% DNA (" + std::to_string((int)std::floor(S_.dna[it.sp])) + "%) – send an expedition from the lab"; return r; }
    int ri = S_.region[k];
    if (ri < 0 || !S_.regions[ri].encl || !walkable(k)) { r.why = "Place it inside a closed enclosure"; return r; }
    r.ok = true; r.cost = it.cost; return r;
  }
  if (kind == "demolish") {
    if (S_.occ[k]) { BP b = byId(S_.occ[k]); if (b && b->type == "entrance") { r.why = "The entrance stays"; return r; } r.ok = true; return r; }
    if (S_.fixed[k]) { r.why = "The way to the ferry stays"; return r; }
    if (S_.fence[k] || S_.path[k] || S_.deco[k]) { r.ok = true; return r; }
    r.skip = true; return r;
  }
  return r;
}
DP addDino(const std::string& spk, double x, double y);
static void demolish(int i, int j);
Check apply(const std::string& key, int ci, int cj, bool flip) {
  Check c = check(key, ci, cj);
  if (!c.ok) return c;
  if (c.cost > S_.money) { Check r; r.why = "Not enough money"; return r; }
  const Item& it = item(key);
  int k = idx(ci, cj);
  if (it.kind == "path") { S_.path[k] = 1; S_.deco[k] = 0; }
  else if (it.kind == "fence") { S_.fence[k] = (uint8_t)it.ft; S_.fhp[k] = (float)it.hp; S_.deco[k] = 0; }
  else if (it.kind == "obj") { Foot f = footprint(it, ci, cj); placeObj(key, f.i, f.j, false, flip); }
  else if (it.kind == "deco") S_.deco[k] = (uint8_t)it.d;
  else if (it.kind == "terra") {
    if (key == "dig") {
      S_.terr[k] = 0; S_.deco[k] = 0;
      for (auto& d : NB) if (inMap(ci + d[0], cj + d[1]) && S_.deco[idx(ci + d[0], cj + d[1])] && nearWater(ci + d[0], cj + d[1]) >= 2) S_.deco[idx(ci + d[0], cj + d[1])] = 0;  // no trees in the water
    } else S_.terr[k] = 1;
  } else if (it.kind == "dino") addDino(it.sp, ci + 0.5, cj + 0.5);
  else if (it.kind == "demolish") demolish(ci, cj);
  if (c.cost) pay(c.cost, "build");
  if (it.kind != "dino") S_.dirty = true;  // plants change the cover of enclosures too
  S_.mapVer++;
  Check r; r.ok = true; r.cost = c.cost;
  return r;
}
static BP placeObj(const std::string& type, int i, int j, bool fixed, bool flip) {
  int n = type == "entrance" ? 3 : item(type).n;
  auto b = std::make_shared<Building>();
  b->id = S_.nextId++; b->type = type; b->i = i; b->j = j; b->n = n; b->flip = flip; b->fixed = fixed;
  if (type != "entrance" && item(type).feeder) { b->stock = 12; b->hasStock = true; }
  for (int y = j; y < j + n; y++) for (int x = i; x < i + n; x++) { int k = idx(x, y); S_.occ[k] = b->id; S_.deco[k] = 0; S_.terr[k] = S_.terr[k] ? S_.terr[k] : 1; }
  S_.buildings.push_back(b);
  return b;
}
BP byId(int id) { for (auto& b : S_.buildings) if (b->id == id) return b; return nullptr; }
static bool alive(const BP& b) { return b && std::find(S_.buildings.begin(), S_.buildings.end(), b) != S_.buildings.end(); }
static const Item* itemOf(const Building& b) { return b.type == "entrance" ? nullptr : &item(b.type); }
static void endUse(Guest& g);
static void demolish(int i, int j) {
  int k = idx(i, j);
  if (S_.occ[k]) {
    BP b = byId(S_.occ[k]);
    for (int y = b->j; y < b->j + b->n; y++) for (int x = b->i; x < b->i + b->n; x++) S_.occ[idx(x, y)] = 0;
    S_.buildings.erase(std::find(S_.buildings.begin(), S_.buildings.end(), b));
    earn(std::round((itemOf(*b) ? itemOf(*b)->cost : 0) * 0.5), "other");
    for (auto& g : S_.guests) if (g->use && g->use->b == b) endUse(*g);
  } else if (S_.fence[k]) { earn(std::round(item(S_.fence[k] == 2 ? "fence_s" : "fence_w").cost * 0.25), "other"); S_.fence[k] = 0; }
  else if (S_.path[k]) S_.path[k] = 0;
  else S_.deco[k] = 0;
}
std::vector<int> accessTiles(int i0, int j0, int n) {
  std::vector<int> out;
  for (int y = j0 - 1; y <= j0 + n; y++) for (int x = i0 - 1; x <= i0 + n; x++) {
    bool side = (x == i0 - 1 || x == i0 + n) != (y == j0 - 1 || y == j0 + n);  // edge, not corner
    if (side && inMap(x, y) && S_.path[idx(x, y)]) out.push_back(idx(x, y));
  }
  return out;
}
bool walkable(int k) { return S_.terr[k] && !S_.fence[k] && !S_.occ[k]; }

/* ---------- regions (enclosures) and guest routes ---------- */
static void regionStats();
static void fields();
void recalc() {
  S_.dirty = false;
  auto& reg = S_.region;
  std::fill(reg.begin(), reg.end(), -1);
  S_.regions.clear();
  for (int s = 0; s < NN; s++) {
    if (reg[s] != -1 || !S_.terr[s] || S_.fence[s]) continue;
    Region r; r.id = (int)S_.regions.size();
    std::vector<int> q{s}; reg[s] = r.id;
    while (!q.empty()) {
      int k = q.back(); q.pop_back();
      int i = k % N, j = k / N;
      r.tiles.push_back(k);
      if (S_.path[k]) r.paths++;
      if (S_.occ[k]) {
        BP b = byId(S_.occ[k]);
        const Item* it = itemOf(*b);
        if (it && it->feeder) { auto& f = r.feed(it->feeder); if (std::find(f.begin(), f.end(), b) == f.end()) f.push_back(b); }
        else r.shops++;
      } else r.walk.push_back(k);
      r.cover += TREE[S_.deco[k]] + (S_.terr[k] == 3 ? 0.3 : 0);
      for (auto& d : NB) {
        int x = i + d[0], y = j + d[1];
        if (!inMap(x, y)) continue;
        int n = idx(x, y);
        if (!S_.terr[n]) { r.water++; continue; }
        if (S_.fence[n]) { if (walkable(k)) r.fenceAdj.push_back({n, k}); continue; }
        if (reg[n] == -1) { reg[n] = r.id; q.push_back(n); }
      }
    }
    S_.regions.push_back(std::move(r));
  }
  int ent = idx(S_.entrance.si, S_.entrance.sj);
  S_.park = reg[ent];
  for (auto& r : S_.regions) {
    r.forest = std::min(1.0, r.cover / std::max<double>(1, r.tiles.size()));
    r.encl = r.id != S_.park && r.paths == 0 && r.shops == 0 && r.walk.size() >= 6;
  }
  // escapes after a fence broke or was removed
  for (auto& d : S_.dinos) {
    if (d->state == "crate") continue;
    int ri = reg[idx(toInt(d->x), toInt(d->y))];
    Region* r = ri >= 0 ? &S_.regions[ri] : nullptr;
    bool fr = !r || !r->encl;
    if (fr && !d->escaped) {
      d->escaped = true; d->path.reset(); d->state = "idle";
      news(sp(d->sp).name + " escaped!", d->x, d->y, "alarm");
      S_.incidents += 1;
    } else if (!fr) d->escaped = false;
    d->region = r ? r->id : -1;
  }
  regionStats();
  fields();
}
// distance fields over the path network for every guest goal
static void fields() {
  std::vector<std::pair<std::string, std::vector<int>>> goals = {{"exit", {idx(S_.entrance.pi, S_.entrance.pj)}}, {"hunger", {}}, {"thirst", {}}, {"bladder", {}}};
  for (auto& a : ATTRS) goals.push_back({a, {}});
  auto goalOf = [&](const std::string& n) -> std::vector<int>& { for (auto& g : goals) if (g.first == n) return g.second; return goals[0].second; };
  for (auto& b : S_.buildings) {
    const Item* it = itemOf(*b);
    if (!it) continue;
    if (!it->shop.empty()) for (int a : accessTiles(b->i, b->j, b->n)) goalOf(it->shop).push_back(a);
    if (!it->attr.empty()) for (int a : accessTiles(b->i, b->j, b->n)) goalOf(it->attr).push_back(a);
  }
  S_.fields.clear();
  for (auto& [g, list] : goals) {
    std::vector<int16_t> f(NN, -1);
    std::vector<int> q;
    for (int s : list) if (S_.path[s] && f[s] < 0) { f[s] = 0; q.push_back(s); }
    for (size_t h = 0; h < q.size(); h++) {
      int k = q[h], i = k % N, j = k / N;
      for (auto& d : NB) { int x = i + d[0], y = j + d[1]; if (!inMap(x, y)) continue; int n = idx(x, y); if (S_.path[n] && f[n] < 0) { f[n] = f[k] + 1; q.push_back(n); } }
    }
    S_.fields[g] = std::move(f);
  }
  // where guests can stroll: every path tile they can reach, and how far the farthest one is from the ferry
  S_.walks.clear(); S_.extent = 0;
  const auto& out = S_.fields["exit"];
  for (int k = 0; k < NN; k++) if (S_.path[k] && !S_.fixed[k] && out[k] >= 0) { S_.walks.push_back(k); S_.extent = std::max(S_.extent, (int)out[k]); }
}
static const std::vector<int16_t>* field(const std::string& g) { auto it = S_.fields.find(g); return it == S_.fields.end() ? nullptr : &it->second; }

/* ---------- dinosaurs ---------- */
DP addDino(const std::string& spk, double x, double y) {
  auto d = std::make_shared<Dino>();
  d->id = S_.nextId++; d->sp = spk; d->x = x; d->y = y; d->dir = (int)(rnd() * 4); d->state = "idle"; d->t = rand2(1, 3);
  d->region = S_.region[idx(toInt(x), toInt(y))]; d->home[0] = toInt(x); d->home[1] = toInt(y); d->anim = rnd() * 10;
  S_.dinos.push_back(d);
  return d;
}
int countDinos(const std::string& s) { int n = 0; for (auto& d : S_.dinos) if (d->sp == s) n++; return n; }
// BFS over walkable tiles from the dino to the first tile that matches goal(k)
static std::optional<std::vector<int>> route(int fromK, const std::function<bool(int)>& goal, int maxN = 4000) {
  if (goal(fromK)) return std::vector<int>{};
  std::vector<int> prev(NN, -2), q{fromK};
  prev[fromK] = -1;
  for (size_t h = 0; h < q.size() && (int)h < maxN; h++) {
    int k = q[h], i = k % N, j = k / N;
    for (auto& d : NB) {
      int x = i + d[0], y = j + d[1];
      if (!inMap(x, y)) continue;
      int n = idx(x, y);
      if (prev[n] != -2 || !walkable(n)) continue;
      prev[n] = k;
      if (goal(n)) { std::vector<int> p; int c = n; while (c != fromK) { p.push_back(c); c = prev[c]; } std::reverse(p.begin(), p.end()); return p; }
      q.push_back(n);
    }
  }
  return std::nullopt;
}
static int dk(const Dino& d) { return idx((int)clampd(toInt(d.x), 0, N - 1), (int)clampd(toInt(d.y), 0, N - 1)); }
static void regionStats() {
  // dinosaurs per region and species, carnivore presence
  for (auto& r : S_.regions) { r.count.clear(); r.need = 0; r.carn = 0; r.herb = 0; }
  for (auto& d : S_.dinos) {
    if (d->state == "crate" || d->dead) continue;
    if (d->region < 0 || d->region >= (int)S_.regions.size()) continue;
    Region& r = S_.regions[d->region];
    bool found = false;
    for (auto& [k, v] : r.count) if (k == d->sp) { v++; found = true; }
    if (!found) r.count.push_back({d->sp, 1});
    r.need += sp(d->sp).space;
    if (sp(d->sp).diet == 'c') r.carn++; else r.herb++;
  }
}
static Region* regionOf(int id) { return id >= 0 && id < (int)S_.regions.size() ? &S_.regions[id] : nullptr; }
Comfort comfortOf(const Dino& d) {
  const Species& s = sp(d.sp);
  Region* r = regionOf(d.region);
  Comfort c;
  if (!r || d.escaped) return c;
  c.food = r->feed(s.diet).size() ? 1 : 0;
  c.space = std::min(1.0, r->walk.size() / std::max(1.0, r->need));
  c.water = s.water ? std::min(1.0, r->water / 10.0) : r->water > 0 ? 1 : 0;
  c.forest = clampd(1 - std::fabs(r->forest - s.forest) * 1.8, 0, 1);
  int n = r->countOf(d.sp);
  c.social = n < s.group[0] ? 0.35 + 0.65 * ((double)n / s.group[0]) : n > s.group[1] ? std::max(0.2, 1 - (n - s.group[1]) * 0.35) : 1;
  c.danger = s.diet == 'h' && r->carn > 0 ? 0.55 : 1;
  c.total = 100 * (0.25 * c.food + 0.25 * c.space + 0.15 * c.water + 0.15 * c.forest + 0.2 * c.social) * c.danger * (d.sick ? 0.75 : 1);
  return c;
}
static void goTo(Dino& d, std::vector<int> path, const std::string& state) { d.path = std::move(path); d.state = state; d.pi = 0; }
static std::vector<int> ringTiles(const Building& b) {
  std::vector<int> out;
  for (int y = b.j - 1; y <= b.j + b.n; y++) for (int x = b.i - 1; x <= b.i + b.n; x++) if (inMap(x, y) && walkable(idx(x, y))) out.push_back(idx(x, y));
  return out;
}
static void dinoThink(const DP& dp) {
  Dino& d = *dp;
  const Species& s = sp(d.sp);
  int k = dk(d);
  Region* r = regionOf(d.region);
  // hunt: hungry carnivore and prey in reach
  if (s.diet == 'c' && d.hunger < 55 && S_.opts.hunt) {
    DP prey; double best = 1e300;
    for (auto& o : S_.dinos) {
      if (o == dp || o->dead || o->state == "crate" || sp(o->sp).diet != 'h' || !(o->region == d.region || d.escaped)) continue;
      double dd = dist2(o->x, o->y, d.x, d.y);
      if (dd < best) { best = dd; prey = o; }
    }
    if (prey && dist2(prey->x, prey->y, d.x, d.y) < 400) { int pk = dk(*prey); auto p = route(k, [&](int n) { return n == pk; }, 2500); if (p) { d.prey = prey; goTo(d, *p, "hunt"); return; } }
  }
  if (d.escaped) {
    if (s.diet == 'c') {
      GP g; double best = 1e300;
      for (auto& o : S_.guests) { if (o->hidden || o->st == "gone") continue; double dd = dist2(o->x, o->y, d.x, d.y); if (dd < best) { best = dd; g = o; } }
      if (g && dist2(g->x, g->y, d.x, d.y) < 144) {
        int gk = idx(toInt(g->x), toInt(g->y));
        auto p = route(k, [&](int n) { return n == gk; }, 2000);
        if (p) { d.chase = g; std::vector<int> part(p->begin(), p->begin() + std::min<size_t>(4, p->size())); goTo(d, part, "walk"); return; }
      }
    }
    int tx = (int)clampd(toInt(d.x + rand2(-6, 6)), 1, N - 2), ty = (int)clampd(toInt(d.y + rand2(-6, 6)), 1, N - 2), tk = idx(tx, ty);
    auto p = walkable(tk) ? route(k, [&](int n) { return n == tk; }, 1500) : std::nullopt;
    if (p) goTo(d, *p, "walk"); else { d.state = "idle"; d.t = 1; }
    return;
  }
  if (!r) { d.state = "idle"; d.t = 2; return; }
  // eat at a feeder
  std::vector<BP> feeders;
  for (auto& b : r->feed(s.diet)) if (b->stock > 0 || S_.demo) feeders.push_back(b);
  if (d.hunger < 50 && !feeders.empty()) {
    // a free place next to one of the feeders that still has food
    std::vector<int> ring, fr;
    for (auto& b : feeders) for (int a : ringTiles(*b)) ring.push_back(a);
    for (int a : ring) {
      bool taken = false;
      for (auto& o : S_.dinos) if (o != dp && !o->dead && std::fabs(o->x - (a % N) - 0.5) < 0.9 && std::fabs(o->y - (a / N) - 0.5) < 0.9) { taken = true; break; }
      if (!taken) fr.push_back(a);
    }
    const std::vector<int>& from = fr.empty() ? ring : fr;
    if (!from.empty()) {
      int goal = pickv(from);
      auto p = route(k, [&](int n) { return n == goal; });
      if (p) {
        d.feeder = feeders[0];
        for (auto& b : feeders) { auto rt = ringTiles(*b); if (std::find(rt.begin(), rt.end(), goal) != rt.end()) { d.feeder = b; break; } }
        goTo(d, *p, "toFeed");
        return;
      }
    }
  }
  if (d.hunger < 30 && !r->feed(s.diet).empty() && feeders.empty() && (S_.emptyWarn <= 0 || S_.t - S_.emptyWarn > 40)) {
    S_.emptyWarn = S_.t; news("A feeder is empty – hire rangers or refill it yourself.", d.x, d.y, "warn");
  }
  // stressed: go for the fence
  if (S_.opts.escapes && d.stress > (s.angry ? s.angry : 70) && !r->fenceAdj.empty()) {
    std::pair<int, int> best{-1, -1}; double bd = 1e9;
    for (auto& [f, st] : r->fenceAdj) { double dd = dist2(st % N, st / N, d.x, d.y) + rnd() * 20; if (dd < bd) { bd = dd; best = {f, st}; } }
    int goal = best.second;
    auto p = route(k, [&](int n) { return n == goal; });
    if (p) { d.fenceK = best.first; goTo(d, *p, "toFence"); return; }
  }
  // wander
  if (rnd() < 0.35) { d.state = "idle"; d.t = rand2(2, 5); return; }
  int tk = r->walk[(size_t)(rnd() * r->walk.size())];
  auto crowded = [&](int t) { for (auto& o : S_.dinos) if (o != dp && !o->dead && dist2(o->x, o->y, (t % N) + 0.5, (t / N) + 0.5) < 1.2) return true; return false; };
  for (int n = 0; n < 6 && crowded(tk); n++) tk = r->walk[(size_t)(rnd() * r->walk.size())];
  auto p = dist2(tk % N, tk / N, d.x, d.y) < 150 ? route(k, [&](int n) { return n == tk; }) : std::nullopt;
  if (p) goTo(d, *p, "walk"); else { d.state = "idle"; d.t = 1.5; }
}
static double RAD(const std::string& s) {
  static const std::map<std::string, double> R = {{"trike", 0.62}, {"stego", 0.66}, {"rex", 0.8}, {"raptor", 0.32}, {"galli", 0.38}, {"parasaur", 0.6},
                                                 {"ankylo", 0.64}, {"dilo", 0.38}, {"mosch", 0.5}, {"dimetro", 0.55}, {"brachio", 0.95}, {"spino", 0.85},
                                                 {"iguano", 0.6}, {"pachy", 0.42}, {"carno", 0.58}, {"scuto", 0.52}, {"estem", 0.55}, {"gorgo", 0.52}, {"diplo", 0.95},
                                                 {"amarga", 0.72}, {"deino", 0.68}, {"allo", 0.68}, {"theri", 0.66}, {"giga", 0.85}};
  return R.at(s);
}
static bool blocked(const Dino& d, double nx, double ny) {
  // another dinosaur right in front: wait instead of walking into it
  for (auto& o : S_.dinos) {
    if (o.get() == &d || o->dead || o->state == "crate") continue;
    double r = (RAD(d.sp) + RAD(o->sp)) * 0.85, dx = o->x - d.x, dy = o->y - d.y, dd = std::hypot(dx, dy);
    if (dd < r && dx * nx + dy * ny > 0.2 * dd) return true;
  }
  return false;
}
static void nudge(Dino& d, double mx, double my) {
  double nx = d.x + mx, ny = d.y + my;
  int k0 = dk(d), k1 = idx((int)clampd(toInt(nx), 0, N - 1), (int)clampd(toInt(ny), 0, N - 1));
  if (k1 != k0 && (!walkable(k1) || S_.region[k1] != S_.region[k0])) return;
  d.x = nx; d.y = ny;
}
static void separate(double dt) {
  std::vector<Dino*> L;
  for (auto& d : S_.dinos) if (!d->dead && d->state != "crate") L.push_back(d.get());
  for (size_t a = 0; a < L.size(); a++) for (size_t b = a + 1; b < L.size(); b++) {
    Dino &p = *L[a], &q = *L[b];
    double r = (RAD(p.sp) + RAD(q.sp)) * 0.8;
    double dx = q.x - p.x, dy = q.y - p.y, d = std::hypot(dx, dy);
    if (d >= r) continue;
    if (d < 1e-3) { dx = rnd() - 0.5; dy = rnd() - 0.5; d = std::hypot(dx, dy); }
    double push = std::min(r - d, dt * 1.5) / 2, ux = dx / d, uy = dy / d;
    double wp = p.state == "sleep" ? 0 : q.state == "sleep" ? 2 : 1, wq = 2 - wp;  // sleepers do not move
    nudge(p, -ux * push * wp, -uy * push * wp); nudge(q, ux * push * wq, uy * push * wq);
  }
}
static bool stepPath(Dino& d, double dt, double speed) {
  if (!d.path || d.pi >= (int)d.path->size()) return true;
  {
    int k = (*d.path)[d.pi];
    double tx = (k % N) + 0.5 - d.x, ty = (k / N) + 0.5 - d.y, l = std::hypot(tx, ty);
    if (l == 0) l = 1;
    if (d.state != "hunt" && blocked(d, tx / l, ty / l)) {
      d.waitT += dt;
      if (d.waitT > 1.2) { d.waitT = 0; d.path.reset(); return true; }  // give up, think again
      return false;
    }
    d.waitT = 0;
  }
  int k = (*d.path)[d.pi];
  if (!walkable(k)) { d.path.reset(); return true; }
  double tx = (k % N) + 0.5, ty = (k / N) + 0.5, dx = tx - d.x, dy = ty - d.y, l = std::hypot(dx, dy);
  d.moving = true;
  if (std::fabs(dx) + std::fabs(dy) > 0.02) d.dir = dirOf(dx, dy);
  if (l <= speed * dt) { d.x = tx; d.y = ty; d.pi++; return d.pi >= (int)d.path->size(); }
  d.x += (dx / l) * speed * dt; d.y += (dy / l) * speed * dt;
  return false;
}
static void scare(Guest& g, bool hit);
static void dinoUpdate(const DP& dp, double dt) {
  Dino& d = *dp;
  const Species& s = sp(d.sp);
  d.anim += dt; d.moving = false;
  if (d.state == "crate") {
    int hk = idx(d.home[0], d.home[1]);
    Region* r = regionOf(S_.region[hk]);
    if (r && r->encl && walkable(hk)) { d.state = "idle"; d.t = 2; d.x = d.home[0] + 0.5; d.y = d.home[1] + 0.5; d.escaped = false; d.region = r->id; d.stress = 20; d.darts = 0; news(s.name + " is back in its enclosure.", d.x, d.y); }
    return;
  }
  d.age += dt;
  if (d.sick) { d.health -= dt * 0.25; if (d.health <= 0) { d.dead = true; news("A sick " + s.name + " died – vets could have saved it.", d.x, d.y, "alarm"); return; } }
  else d.health = std::min(100.0, d.health + dt * 0.05);
  d.hunger = std::max(0.0, d.hunger - dt * (s.diet == 'c' ? 2.4 : 2.0));
  d.starve = d.hunger <= 0 ? d.starve + dt : 0;
  if (d.starve > DAY * 5) { d.dead = true; news(s.name + " starved – put a feeder into its enclosure!", d.x, d.y, "alarm"); return; }
  if ((d.dartT -= dt) <= 0) d.darts = 0;
  if (d.state == "sleep") {
    d.t -= dt;
    if (d.escaped && d.t < 16) { d.state = "crate"; d.path.reset(); news("Rangers took the " + s.name + " into a transport crate.", d.x, d.y); return; }
    if (d.t <= 0) { d.state = "idle"; d.t = 1; d.darts = 0; }
    return;
  }
  Comfort c = comfortOf(d); d.comfort = c.total; d.cf = c; d.hasCf = true;
  double target = (d.comfort < 60 ? (60 - d.comfort) * 1.7 : 0) + (d.hunger < 15 ? 45 : 0) + (d.escaped ? 50 : 0);
  d.stress += (target - d.stress) * std::min(1.0, dt * 0.06);
  double speed = s.speed * (d.state == "hunt" || d.chase ? 1.8 : 1) * (0.55 + 0.45 * std::min(1.0, d.age / (DAY * 3)));
  if (d.state == "idle") { if ((d.t -= dt) <= 0) dinoThink(dp); }
  else if (d.state == "walk") {
    if (d.chase) {
      GP g = d.chase;
      if (g->st == "gone" || g->hidden) d.chase.reset();
      else if (dist2(g->x, g->y, d.x, d.y) < 0.5) { scare(*g, true); d.chase.reset(); d.state = "idle"; d.t = 3; return; }
    }
    if (stepPath(d, dt, speed)) { d.chase.reset(); d.state = "idle"; d.t = rand2(0.5, 3); }
  } else if (d.state == "hunt") {
    DP p = d.prey;
    if (!p || p->dead || p->state == "crate") { d.state = "idle"; d.t = 1; return; }
    if (dist2(p->x, p->y, d.x, d.y) < 0.8) {
      p->dead = true; d.hunger = 100; d.hunter = true; d.feeder.reset(); d.state = "eat"; d.t = 4; d.dir = dirOf(p->x - d.x, p->y - d.y);
      news("The " + s.name + " hunted a " + sp(p->sp).name + "!", d.x, d.y, "alarm");
      if (onEvent) { EventArg a; a.d = &d; onEvent("roar", a); }
      return;
    }
    if (stepPath(d, dt, speed) || ((d.t -= dt) < -1.2)) { d.t = 0; dinoThink(dp); if (d.state == "hunt") d.t = 0; }
  } else if (d.state == "toFeed") {
    if (stepPath(d, dt, speed)) { d.state = "eat"; d.t = 4; if (d.feeder) { Building& b = *d.feeder; d.dir = dirOf(b.i + b.n / 2.0 - d.x, b.j + b.n / 2.0 - d.y); } }
  } else if (d.state == "eat") {
    if ((d.t -= dt) <= 0) {
      BP fb = d.feeder;
      if (fb && (fb->stock > 0 || S_.demo) && alive(fb)) { if (!S_.demo) fb->stock--; d.hunger = 100; }
      else if (d.hunter) { d.hunger = 100; d.hunter = false; }
      d.state = "idle"; d.t = rand2(1, 3);
    }
  } else if (d.state == "toFence") {
    if (stepPath(d, dt, speed)) { d.state = "attack"; d.t = 0; double fx = (d.fenceK % N) + 0.5, fy = (d.fenceK / N) + 0.5; d.dir = dirOf(fx - d.x, fy - d.y); }
  } else if (d.state == "attack") {
    int f = d.fenceK;
    if (!S_.fence[f] || d.stress < (s.angry ? s.angry : 70) - 28) { d.state = "idle"; d.t = 2; return; }
    d.hitT += dt;
    double armor = S_.fence[f] == 2 ? (!S_.power ? 0.7 : item("fence_s").armor) : 1;
    S_.fhp[f] -= (float)(s.strength * armor * dt);
    if (S_.fenceWarn <= 0 || S_.t - S_.fenceWarn > 25) {
      S_.fenceWarn = S_.t; news("A " + s.name + " is attacking a fence!", f % N, f / N, "warn");
      if (onEvent) { EventArg a; a.d = &d; onEvent("roar", a); }
    }
    if (S_.fhp[f] <= 0) {
      S_.fence[f] = 0; S_.fhp[f] = 0; S_.mapVer++; recalc();
      if (onEvent) { EventArg a; a.d = &d; onEvent("break", a); }
      d.state = "idle"; d.t = 1;
    }
  }
}
bool dart(Dino& d) {
  if (d.state == "crate" || d.dead) return false;
  if (S_.money < item("dart").cost) return false;
  pay(item("dart").cost, "other");
  if (d.state == "sleep") return true;
  d.darts++; d.dartT = 30;
  if (d.darts >= sp(d.sp).darts) { d.state = "sleep"; d.t = 20; d.path.reset(); d.chase.reset(); d.stress = std::max(0.0, d.stress - 35); }
  return true;
}
Check refill(Building& b) {
  double meal = item(b.type).feeder == 'c' ? 35 : 15, c = (12 - b.stock) * meal;
  Check r;
  if (c <= 0) { r.why = "Already full"; return r; }
  if (c > S_.money) { r.why = "Not enough money"; return r; }
  pay(c, "food"); b.stock = 12; r.ok = true; r.cost = c; return r;
}
void sellDino(Dino& d) { d.dead = true; d.sold = true; earn(std::round(sp(d.sp).price * 0.3), "other"); }

/* ---------- guests ---------- */
static std::vector<std::string> shuffled(std::vector<std::string> r) { for (int i = (int)r.size() - 1; i > 0; i--) { int j = (int)(rnd() * (i + 1)); std::swap(r[i], r[j]); } return r; }
static void spawnGuest() {
  const Entrance& e = S_.entrance;
  auto g = std::make_shared<Guest>();
  g->id = S_.nextId++; g->x = e.pi + 0.5; g->y = e.pj + 0.5; g->ti = e.pi; g->tj = e.pj; g->pi = e.pi; g->pj = e.pj; g->fi = e.pi + 1; g->fj = e.pj; g->p = 1;
  g->v = (int)(rnd() * 9); g->side = rand2(-0.24, 0.24); g->speed = rand2(0.9, 1.25);
  g->hunger = rand2(0, 40); g->thirst = rand2(0, 40); g->bladder = rand2(0, 30); g->joy = 60; g->money = rand2(60, 190);
  g->t = 0; g->stay = rand2(DAY * 6, DAY * 11); g->st = "walk"; g->dir = 2; g->ap = rnd() * 4;
  // a big park takes longer to see; its guests get tired of it more slowly
  const double more = std::max(0, S_.extent - 40) * 1.2;
  g->pace = (1 + g->stay / (g->stay + more)) / 2; g->stay += more;
  S_.guests.push_back(g); S_.guestsTotal++;
  earn(S_.fee, "entry");
}
static void think(Guest& g, const std::string& text) {
  g.thought = text; g.thT = 8;
  for (auto& [k, v] : S_.thoughts) if (k == text) { v += 1; return; }
  S_.thoughts.push_back({text, 1});
}
static void scare(Guest& g, bool hit) {
  if (g.st == "flee" || g.st == "gone") return;
  if (g.use) endUse(g);
  if (g.st == "queue") g.queue.reset();
  g.route.clear();
  g.st = "flee"; g.goal = "exit"; g.joy = std::max(0.0, g.joy - (hit ? 60 : 30)); think(g, hit ? "A dinosaur attacked me!" : "Run! A dinosaur is loose!");
  if (hit) {
    pay(800, "other"); S_.incidents += 0.5; news("A guest was injured – $800 compensation", g.x, g.y, "alarm");
    if (onEvent) { EventArg a; a.g = &g; onEvent("scream", a); }
  }
}
// 0 = towards the lower left (front), 1 = lower right (front, mirrored), 2 = upper right (back), 3 = upper left (back, mirrored)
int dirOf(double dx, double dy) { return std::fabs(dx) >= std::fabs(dy) ? (dx > 0 ? 1 : 3) : (dy > 0 ? 0 : 2); }

/* ---------- guests using buildings ---------- */
static std::array<double, 3> spotPos(const Building& b, const std::array<double, 3>& s) {
  double u = b.flip ? s[1] : s[0], v = b.flip ? s[0] : s[1];
  return {b.i + u, b.j + v, s[2]};
}
static int freeSpot(Building& b, int stg) {
  const Stage& st = item(b.type).stages[stg];
  std::vector<int> fr;
  for (int n = 0; n < (int)st.spots.size(); n++) { auto it = b.taken.find(stg * 1000 + n); if (it == b.taken.end() || !it->second) fr.push_back(n); }
  return fr.empty() ? -1 : pickv(fr);
}
static void walkTo(Guest& g, const std::array<double, 3>& p, bool direct = false, const std::array<double, 3>* via = nullptr);
static bool startUse(const GP& gp, const BP& b) {
  Guest& g = *gp;
  int n = freeSpot(*b, 0);
  if (n < 0) return false;
  Use u; u.b = b; u.stage = 0; u.spot = n; u.ph = "in"; u.t = 0; u.ax = g.x; u.ay = g.y; u.k = idx(g.ti, g.tj);
  g.use = u;
  b->taken[0 * 1000 + n] = gp;
  walkTo(g, spotPos(*b, item(b->type).stages[0].spots[n]));
  return true;
}
// a rectangle just outside the plate; guests walk along its edge to reach their spot
struct Rim { double x0, y0, x1, y1; };
static Rim rim(const Building& b) { double m = 0.16; return {b.i - m, b.j - m, b.i + b.n + m, b.j + b.n + m}; }
static std::array<double, 2> rimPoint(const Rim& r, double x, double y) {  // nearest point on the rectangle's edge
  bool inside = x > r.x0 && x < r.x1 && y > r.y0 && y < r.y1;
  if (!inside) return {clampd(x, r.x0, r.x1), clampd(y, r.y0, r.y1)};
  double d[4] = {x - r.x0, r.x1 - x, y - r.y0, r.y1 - y}, m = std::min(std::min(d[0], d[1]), std::min(d[2], d[3]));
  return m == d[0] ? std::array<double, 2>{r.x0, y} : m == d[1] ? std::array<double, 2>{r.x1, y} : m == d[2] ? std::array<double, 2>{x, r.y0} : std::array<double, 2>{x, r.y1};
}
static double rimT(const Rim& r, double x, double y) {
  double w = r.x1 - r.x0, h = r.y1 - r.y0, e = 1e-6;
  if (std::fabs(y - r.y0) < e) return x - r.x0;
  if (std::fabs(x - r.x1) < e) return w + (y - r.y0);
  if (std::fabs(y - r.y1) < e) return w + h + (r.x1 - x);
  return 2 * w + h + (r.y1 - y);
}
static double jsmod(double a, double b) { return std::fmod(a, b); }
static std::vector<std::array<double, 3>> rimRoute(const Rim& r, std::array<double, 2> a, std::array<double, 2> b) {
  double w = r.x1 - r.x0, h = r.y1 - r.y0, L = 2 * (w + h);
  double ta = rimT(r, a[0], a[1]), tb = rimT(r, b[0], b[1]);
  bool fwd = jsmod(tb - ta + L, L) <= L / 2;
  double corners[4][3] = {{0, r.x0, r.y0}, {w, r.x1, r.y0}, {w + h, r.x1, r.y1}, {2 * w + h, r.x0, r.y1}};
  double d = fwd ? jsmod(tb - ta + L, L) : jsmod(ta - tb + L, L);
  std::vector<std::array<double, 3>> list;
  for (auto& c : corners) {
    double q = fwd ? jsmod(c[0] - ta + L, L) : jsmod(ta - c[0] + L, L);
    if (q > 1e-6 && q < d - 1e-6) list.push_back({q, c[1], c[2]});
  }
  std::stable_sort(list.begin(), list.end(), [](auto& p, auto& q) { return p[0] < q[0]; });
  std::vector<std::array<double, 3>> out;
  for (auto& l : list) out.push_back({l[1], l[2], 0});
  return out;
}
// route from where the guest is to p: onto the rim, around it, then onto the plate
static std::vector<std::array<double, 3>> rimPath(const Building& b, double fx, double fy, const std::array<double, 3>& p) {
  Rim r = rim(b);
  auto a = rimPoint(r, fx, fy), e = rimPoint(r, p[0], p[1]);
  std::vector<std::array<double, 3>> out{{a[0], a[1], 0}};
  for (auto& q : rimRoute(r, a, e)) out.push_back(q);
  out.push_back({e[0], e[1], 0});
  out.push_back(p);
  return out;
}
static void walkTo(Guest& g, const std::array<double, 3>& p, bool direct, const std::array<double, 3>* via) {
  Use& u = *g.use;
  std::vector<std::array<double, 3>> wp;
  if (direct) wp = {p};
  else if (via) { wp = {*via}; for (auto& q : rimPath(*u.b, (*via)[0], (*via)[1], p)) wp.push_back(q); }
  else wp = rimPath(*u.b, g.x, g.y, p);
  u.wp = wp; u.wi = 0; u.fz = g.z; u.t = 0;
}
static void release(Guest& g) { if (g.use && g.use->b) g.use->b->taken.erase(g.use->stage * 1000 + g.use->spot); }
static void endUse(Guest& g) {
  std::optional<Use> u = g.use;
  release(g);
  g.use.reset(); g.z = 0; g.hidden = false; g.goal.clear();
  if (u) { int k = u->k; g.ti = g.pi = k % N; g.tj = g.pj = k / N; g.x = g.ti + 0.5; g.y = g.tj + 0.5; }
  g.p = 1;
}
static void lookAround(Guest& g, double r) {
  for (auto& d : S_.dinos) {
    if (d->state == "crate" || d->dead || d->escaped || dist2(d->x, d->y, g.x, g.y) > r * r) continue;
    if (!g.saw(d->sp)) { g.seen.push_back(d->sp); g.joy = std::min(100.0, g.joy + sp(d->sp).attr * 0.9); if (rnd() < 0.5) think(g, "What a view – a " + sp(d->sp).name + "!"); }
  }
}
// litter lands on the path unless there is a bin (bench) close by
static void dropLitter(int k) {
  int i = k % N, j = k / N;
  for (auto& b : S_.buildings) if (b->type == "bench" && std::abs(b->i - i) <= 3 && std::abs(b->j - j) <= 3) return;
  if (S_.path[k] && !S_.pier[k]) S_.litter[k] = (uint8_t)std::min(3, S_.litter[k] + 1);
}
static void goOut(Guest& g) {
  Use& u = *g.use;
  const Building& b = *u.b;
  u.ph = "out";
  if (g.z > 0) { auto s0 = spotPos(b, item(b.type).stages[0].spots[0]); std::array<double, 3> via{s0[0], s0[1], 0}; walkTo(g, {u.ax, u.ay, 0}, false, &via); }  // down the stairs first
  else walkTo(g, {u.ax, u.ay, 0});
}
static void useUpdate(const GP& gp, double dt) {
  Guest& g = *gp;
  Use& u = *g.use;
  BP b = u.b;
  const Item& it = item(b->type);
  const Stage& st = it.stages[u.stage];
  u.t += dt;
  if (u.ph == "in" || u.ph == "out") {
    double left = dt * g.speed * 0.9;
    while (left > 0 && u.wi < u.wp.size()) {
      auto [tx, ty, tz] = u.wp[u.wi];
      double dx = tx - g.x, dy = ty - g.y, l = std::hypot(dx, dy);
      if (l > 1e-4) { g.dir = dirOf(dx, dy); g.moving = true; }
      if (l <= left) { g.x = tx; g.y = ty; g.z = tz; left -= l; u.wi++; u.fz = tz; continue; }
      g.x += (dx / l) * left; g.y += (dy / l) * left;
      g.z = tz + (u.fz - tz) * std::max(0.0, std::min(1.0, (l - left) / std::max(l, 1e-4)));  // height changes along the segment
      left = 0;
    }
    g.ap += dt * g.speed * 4.2;
    if (u.wi < u.wp.size()) return;
    if (u.ph == "out") { endUse(g); return; }
    u.ph = "stay"; u.t = 0;
    // face the building while using it
    g.dir = dirOf(b->i + b->n / 2.0 - g.x, b->j + b->n / 2.0 - g.y);
    if (st.view) g.dir = (int)(rnd() * 4);
    if (st.hide) g.hidden = true;
    if (st.pay) {
      double price = it.price;
      if (g.money < price) { think(g, "I can't afford that."); release(g); g.hidden = false; goOut(g); return; }
      g.money -= price; earn(price, !it.shop.empty() ? "shops" : "rides"); b->served++; b->income += price;
      if (onEvent) { EventArg a; a.x = g.x; a.y = g.y; a.z = g.z; a.v = price; onEvent("coin", a); }
      if (!it.shop.empty()) { g.need(it.shop) = 0; g.joy = std::min(100.0, g.joy + (it.joy ? it.joy : 4)); }
      if (!it.attr.empty()) { g.did.insert(it.attr); g.joy = std::min(100.0, g.joy + (it.joy ? it.joy : 5)); }
      if (st.view) lookAround(g, 11);
    }
    return;
  }
  if (u.ph == "stay" && u.t >= st.t) {
    g.hidden = false;
    if (u.stage + 1 < (int)it.stages.size()) {
      const Stage& next = it.stages[u.stage + 1];
      int n = freeSpot(*b, u.stage + 1);
      if (n >= 0) { release(g); u.stage++; u.spot = n; b->taken[u.stage * 1000 + n] = gp; u.ph = "in"; walkTo(g, spotPos(*b, next.spots[n]), next.direct); return; }
    }
    release(g);
    if (it.litter && rnd() < 0.4) dropLitter(u.k);
    goOut(g);
  }
}
// A guest picks the next part of the park to see. Of some random places on the paths it is the one with the fewest guests around
// or on their way to it, so that they spread over the whole park. g.route holds the tiles up to there, the next one last.
static void stroll(Guest& g, int from) {
  const std::vector<int>& W = S_.walks;
  g.route.clear();
  if (W.size() < 8) return;
  int aim = -1; double best = 1e9;
  for (int n = 0; n < 12; n++) {
    const int k = W[(size_t)(rnd() * W.size())], i = k % N, j = k / N;
    double c = rnd() * 0.5 + (double)(std::abs(i - from % N) + std::abs(j - from / N)) / (S_.extent + 1);
    for (auto& d : S_.dinos) if (!g.saw(d->sp) && d->state != "crate" && !d->dead && !d->escaped && dist2(d->x, d->y, i + 0.5, j + 0.5) < 20) { c -= 2; break; }  // animals they do not know yet
    for (auto& o : S_.guests) {
      if (o.get() == &g || o->st == "leave" || o->st == "wait" || o->st == "gone") continue;
      const int a = o->route.empty() ? idx(o->ti, o->tj) : o->route.front();
      if (std::abs(a % N - i) < 6 && std::abs(a / N - j) < 6) c++;
    }
    if (c < best) { best = c; aim = k; }
  }
  if (aim < 0 || aim == from) return;
  // search from the aim back to the guest; the order of the directions varies, so that not everybody takes the same way
  std::array<int, 4> dirs{0, 1, 2, 3};
  for (int i = 3; i > 0; i--) std::swap(dirs[i], dirs[(int)(rnd() * (i + 1))]);
  std::vector<int> prev(NN, -1), q{aim};
  prev[aim] = aim;
  for (size_t h = 0; h < q.size() && prev[from] < 0; h++) {
    const int k = q[h], i = k % N, j = k / N;
    for (int m : dirs) {
      const int x = i + NB[m][0], y = j + NB[m][1];
      if (!inMap(x, y)) continue;
      const int n = idx(x, y);
      if (S_.path[n] && prev[n] < 0) { prev[n] = k; q.push_back(n); }
    }
  }
  if (prev[from] < 0) return;
  for (int k = from; k != aim;) { k = prev[k]; g.route.push_back(k); }
  std::reverse(g.route.begin(), g.route.end());
}
static void arrive(const GP& gp, int k) {
  Guest& g = *gp;
  int i = k % N, j = k / N;
  // choose goal
  if (g.st != "flee" && g.st != "leave") {
    if (g.t > g.stay || g.joy < 12) { g.st = "leave"; g.goal = "exit"; if (g.joy < 12) think(g, "This park is boring."); }
    else if (g.goal.empty()) {
      std::string worst = NEEDS[0];
      for (int n = 1; n < 3; n++) worst = g.need(worst) > g.need(NEEDS[n]) ? worst : NEEDS[n];
      const char* by = nullptr;  // on the way: saves walking back later
      for (auto* n : NEEDS) if (!by) { const auto* f = field(n); if (g.need(n) > 50 && f && (*f)[k] >= 0 && (*f)[k] < 7) by = n; }
      if (by) g.goal = by;
      else if (g.need(worst) > 65) {
        const auto* f = field(worst);
        if (f && (*f)[k] >= 0) g.goal = worst;
        else if (g.thT <= 0) { think(g, worst == "hunger" ? "I'm hungry – no food here!" : worst == "thirst" ? "I'm so thirsty!" : "Where are the restrooms?"); g.joy -= 4; }
      } else {
        // attractions: once per visit, now and then; children love playgrounds and the petting zoo
        bool kid = g.v == 2 || g.v == 3;
        for (auto& a : shuffled(ATTRS)) {
          const auto* f = field(a);
          if (g.did.count(a) || !f || (*f)[k] < 0) continue;
          const double near1 = (*f)[k] + 1.0, near2 = std::min(1.0, 64 / (near1 * near1));  // mostly what they come across on their way
          if (rnd() < (kid && (a == "play" || a == "petting") ? 0.3 : 0.09) * near2) { g.goal = a; break; }
        }
      }
    }
  }
  const std::vector<int16_t>* f = g.goal.empty() ? nullptr : field(g.goal);
  if (f && (*f)[k] == 0) {
    if (g.goal == "exit") { g.st = "wait"; g.wx = rand2(-0.35, 0.25); g.wy = rand2(-0.3, 0.3); g.x = i + 0.5 + g.wx; g.y = j + 0.5 + g.wy; return; }
    // use the adjacent shop or attraction
    BP use;
    for (auto& b : S_.buildings) {
      const Item* it = itemOf(*b);
      if (!it || !(it->shop == g.goal || it->attr == g.goal)) continue;
      auto ac = accessTiles(b->i, b->j, b->n);
      if (std::find(ac.begin(), ac.end(), k) != ac.end()) { use = b; break; }
    }
    if (use) {
      if (startUse(gp, use)) return;
      g.st = "queue"; g.queue = use; g.qT = 10; return;
    }
    g.goal.clear();
  }
  std::array<int, 2> next{-1, -1};
  bool has = false;
  if (f && (*f)[k] > 0) {
    std::vector<std::array<int, 2>> opts;
    for (auto& d : NB) { int x = i + d[0], y = j + d[1]; if (inMap(x, y) && (*f)[idx(x, y)] == (*f)[k] - 1) opts.push_back({x, y}); }
    if (!opts.empty()) { next = pickv(opts); has = true; }
  }
  if (f) g.route.clear();
  if (!has && g.st == "walk") {
    if (f) g.goal.clear();
    if (g.route.empty() && g.linger-- <= 0) { stroll(g, k); g.linger = 8 + (int)(rnd() * 12); }  // look around there before going on
    if (!g.route.empty()) {
      const int n = g.route.back(), x = n % N, y = n / N;
      g.route.pop_back();
      if (S_.path[n] && std::abs(x - i) + std::abs(y - j) == 1) { next = {x, y}; has = true; } else g.route.clear();
    }
  }
  if (!has) {
    if (f) g.goal.clear();
    std::vector<std::array<int, 2>> opts;
    for (auto& d : NB) { int x = i + d[0], y = j + d[1]; if (inMap(x, y) && S_.path[idx(x, y)]) opts.push_back({x, y}); }
    if (opts.size() > 1) { std::vector<std::array<int, 2>> o2; for (auto& o : opts) if (o[0] != g.fi || o[1] != g.fj) o2.push_back(o); opts = o2; }
    if (opts.empty()) next = {i, j};
    else {
      // prefer going straight on
      int sx = i - g.fi, sy = j - g.fj;
      const std::array<int, 2>* straight = nullptr;
      for (auto& o : opts) if (o[0] - i == sx && o[1] - j == sy) { straight = &o; break; }
      next = straight && rnd() < 0.6 ? *straight : pickv(opts);
    }
  }
  g.fi = i; g.fj = j; g.ti = next[0]; g.tj = next[1];
  if (next[0] == i && next[1] == j) g.p = 0.5;
}
static void guestUpdate(const GP& gp, double dt) {
  Guest& g = *gp;
  g.t += dt; g.thT -= dt;
  g.moving = false;
  if (g.use) { useUpdate(gp, dt); return; }
  if (g.st == "queue") {
    BP b = g.queue;
    if (!alive(b)) { g.st = "walk"; g.queue.reset(); return; }
    if (freeSpot(*b, 0) >= 0) { g.st = "walk"; g.queue.reset(); startUse(gp, b); return; }
    if ((g.qT -= dt) <= 0) {
      const Item* it = itemOf(*b);
      if (it && !it->attr.empty()) g.did.insert(it->attr);  // no second try, there is more to see
      g.st = "walk"; g.queue.reset(); g.goal.clear(); think(g, "The queue is far too long!"); g.joy -= 3; g.p = 1;
    }
    return;
  }
  if (g.st == "wait") {  // waiting at the pier for the ferry home
    if (S_.boat.st == "docked") { g.st = "gone"; S_.sat = lerpd(S_.sat, g.joy, 0.06); }
    return;
  }
  for (int n = 0; n < 3; n++) { double& v = g.need(NEEDS[n]); v = std::min(100.0, v + dt * (n == 1 ? 0.5 : n == 0 ? 0.38 : 0.32)); }
  // movement from tile (pi,pj) to (ti,tj)
  double spd = g.speed * (g.st == "flee" ? 2.4 : !g.route.empty() || !g.goal.empty() ? 1.4 : 1);  // brisk with an aim, else a stroll
  g.p += dt * spd;
  if (g.p >= 1) {
    g.pi = g.ti; g.pj = g.tj; g.p = 0;
    int k = idx(g.ti, g.tj);
    if (!S_.path[k]) { g.st = "gone"; S_.sat = lerpd(S_.sat, g.joy * 0.6, 0.05); return; }  // path removed under the guest
    arrive(gp, k);
    if (g.st == "gone") return;
  }
  double a = g.p, x0 = g.pi + 0.5, y0 = g.pj + 0.5, x1 = g.ti + 0.5, y1 = g.tj + 0.5;
  double dx = x1 - x0, dy = y1 - y0;
  g.x = x0 + dx * a - dy * g.side; g.y = y0 + dy * a + dx * g.side;
  if (dx || dy) { g.dir = dirOf(dx, dy); g.moving = true; g.ap += dt * spd * 4.2; }
}
// guests look at dinosaurs, feel danger, enjoy plants
static void guestSenses(Guest& g) {
  if (g.hidden || g.st == "gone") return;
  double view = g.z > 10 ? 11 : 4.5, fun = 0;
  for (auto& d : S_.dinos) {
    if (d->state == "crate" || d->dead) continue;
    double dd = dist2(d->x, d->y, g.x, g.y);
    if (d->escaped) { if (d->state != "sleep" && dd < (sp(d->sp).diet == 'c' ? 36 : 12)) scare(g, false); continue; }
    if (dd < view * view) {
      double a = sp(d->sp).attr;
      if (!g.saw(d->sp)) { g.seen.push_back(d->sp); g.joy = std::min(100.0, g.joy + a * 0.9); if (rnd() < 0.3) think(g, "Wow, a " + sp(d->sp).name + "!"); }
      fun = std::max(fun, a * 0.03);
    }
  }
  // plants and benches nearby
  double nice = 0, dirt = 0;
  int gi = toInt(g.x), gj = toInt(g.y);
  for (int y = gj - 2; y <= gj + 2; y++) for (int x = gi - 2; x <= gi + 2; x++) if (inMap(x, y)) {
    int k = idx(x, y);
    if (S_.deco[k]) nice += 0.004;
    if (S_.occ[k]) { BP b = byId(S_.occ[k]); const Item* it = b ? itemOf(*b) : nullptr; if (it && it->aura) nice += 0.012 * it->aura; }
    if (std::abs(x - gi) <= 1 && std::abs(y - gj) <= 1) dirt += S_.litter[k];
  }
  if (dirt) { nice -= 0.04 * dirt; if (dirt > 2 && g.thT <= 0 && rnd() < 0.2) think(g, "This park is dirty!"); }
  if (S_.storm > 0) { nice -= 0.05; if (g.thT <= 0 && rnd() < 0.05) think(g, "Oh no, it's pouring!"); }
  double crowd = S_.guests.size() > 60 ? (S_.guests.size() - 60) * 0.0006 : 0;
  g.joy = clampd(g.joy + fun + std::min(0.16, nice) - (0.12 + crowd) * g.pace - (g.hunger > 85 || g.thirst > 85 || g.bladder > 90 ? 0.4 : 0), 0, 100);
  if (g.seen.empty() && g.t > DAY * 2 && g.thT <= 0) think(g, "I came to see dinosaurs!");
}

/* ---------- the park day by day ---------- */
void rating() {
  regionStats();
  double sc = 0;
  std::set<std::string> kinds;
  for (auto& d : S_.dinos) if (!d->dead && d->state != "crate" && !d->escaped) { sc += sp(d->sp).attr * (0.6 + 0.4 * std::min(1.0, d->comfort / 70)); kinds.insert(d->sp); }
  S_.dinoScore = sc * (1 + 0.2 * std::max(0.0, (double)kinds.size() - 1));
  double base = std::min(3.0, S_.dinoScore / 45);
  double satAdj = clampd((S_.sat - 50) / 22, -1.5, 2);
  double safety = std::min(2.5, S_.incidents * 0.6);
  double raw = clampd(base + satAdj - safety, 0, 5);
  S_.starsRaw = raw;
  S_.stars = std::round(raw * 2) / 2;
}
static double parkValue() {
  double v = 0;
  for (auto& b : S_.buildings) v += itemOf(*b) ? itemOf(*b)->cost : 0;
  for (auto& d : S_.dinos) if (!d->dead) v += sp(d->sp).price;
  for (int k = 0; k < NN; k++) { if (S_.fence[k]) v += S_.fence[k] == 2 ? 75 : 25; if (S_.path[k]) v += 12; }
  return v;
}
static void newMonthEvents();
static void endOfMonth() {
  double up = 0;
  for (auto& d : S_.dinos) if (!d->dead) up += sp(d->sp).upkeep;
  for (auto& b : S_.buildings) if (itemOf(*b)) up += itemOf(*b)->upkeep;
  if (S_.opts.upkeep) pay(up, "upkeep");
  double wages = 0; for (auto& p : S_.staff) wages += staff(p.role).wage;
  if (wages) pay(wages, "staff");
  S_.lastFin = S_.fin; S_.lastFin->month = S_.month; S_.fin = Fin();
  S_.month++;
  newMonthEvents();
  if (onMonth) onMonth(*S_.lastFin);
  if (S_.sandbox) return;  // the sandbox never ends
  if (S_.campaign) {
    if (!S_.won && S_.month >= S_.monthsLimit) S_.over = "failed";
    else if (S_.money < -5000) { if (S_.broke) S_.over = "failed"; else { S_.broke = true; news("Your park is deep in debt! Earn money within a month or the island closes.", NAN, NAN, "alarm"); } }
    else S_.broke = false;
    return;
  }
  if (S_.month >= SEASON) { S_.over = "season"; return; }
  if (S_.money < -5000) { if (S_.broke) S_.over = "broke"; else { S_.broke = true; news("Your park is deep in debt! Earn money within a month or the island closes.", NAN, NAN, "alarm"); } }
  else S_.broke = false;
}
static void ferry(double dt, double want);
static void staffUpdate(Staff& p, double dt);
static void research(double dt);
static void events(double dt);
static void newDay();
void update(double dt) {
  if (S_.dirty) recalc();
  S_.t += dt; S_.dayT += dt;
  if (S_.dayT >= DAY) { S_.dayT -= DAY; S_.day++; S_.incidents = std::max(0.0, S_.incidents - 0.25); newDay(); if (S_.day % MONTH_DAYS == 0) endOfMonth(); }
  // once per second: rating, comfort, senses, arrivals
  S_.secT += dt;
  if (S_.secT >= 1) {
    S_.secT -= 1;
    rating();
    S_.value = parkValue();
    for (auto& g : S_.guests) guestSenses(*g);
    if (S_.campaign && !S_.won && S_.over.empty()) {
      auto gs = goals(); S_.goalState = gs; S_.hasGoalState = true;
      bool all = !gs.empty();
      for (auto& g : gs) all &= g.done;
      if (all) { S_.won = true; S_.over = "won"; }
    }
    for (size_t i = 0; i < S_.thoughts.size();) { S_.thoughts[i].second *= 0.985; if (S_.thoughts[i].second < 0.2) S_.thoughts.erase(S_.thoughts.begin() + i); else i++; }
  }
  // arrivals: more stars, more guests; a fair fee keeps them coming
  double fair = 12 + S_.stars * 9, feeF = clampd(1.5 - 0.5 * S_.fee / fair, 0.1, 1.6);
  double want = (10 + S_.stars * 40 + S_.dinoScore * 0.4) * feeF;
  S_.wantGuests = want;
  ferry(dt, want);
  for (size_t i = 0; i < S_.dinos.size(); i++) { DP d = S_.dinos[i]; dinoUpdate(d, dt); }
  separate(dt);
  S_.dinos.erase(std::remove_if(S_.dinos.begin(), S_.dinos.end(), [](const DP& d) { return d->dead; }), S_.dinos.end());
  for (size_t i = 0; i < S_.guests.size(); i++) { GP g = S_.guests[i]; guestUpdate(g, dt); }
  for (size_t i = 0; i < S_.staff.size(); i++) staffUpdate(S_.staff[i], dt);
  S_.staff.erase(std::remove_if(S_.staff.begin(), S_.staff.end(), [](const Staff& p) { return p.gone; }), S_.staff.end());
  research(dt);
  events(dt);
  S_.guests.erase(std::remove_if(S_.guests.begin(), S_.guests.end(), [](const GP& g) { return g->st == "gone"; }), S_.guests.end());
  for (auto& n : S_.news) n.t += dt;
}
// the ferry: arrives, unloads new guests, takes the waiting ones home, sails off
static void ferry(double dt, double want) {
  Boat& b = S_.boat;
  const Entrance& e = S_.entrance;
  double dockX = e.pi - 0.9;
  const double away = std::max(1.0, (N + 4 - dockX) / 18);  // it comes from beyond the map, faster if that is far away
  b.t -= dt; b.moving = 0;
  if (b.st == "away") {
    if (b.t <= 0) {
      b.st = "arrive"; b.x = dockX + 18 * away; b.view = "b";
      b.load = (int)clampd(std::round(want - S_.guests.size()), 0, 16);
      if (want > S_.guests.size() + 1) b.load = std::max(b.load, 3);
    }
  } else if (b.st == "arrive") {
    double d = b.x - dockX, v = std::max(0.5, std::min(3.2 * away, d * 0.6));
    b.x -= v * dt; b.moving = v;
    if (b.x <= dockX + 0.01) { b.x = dockX; b.st = "docked"; b.t = 3.5; b.spawnT = 0.6; if (onEvent) onEvent("horn", EventArg()); }
  } else if (b.st == "docked") {
    if (b.load > 0 && (b.spawnT -= dt) <= 0) { spawnGuest(); b.load--; b.spawnT = 0.3; b.t = std::max(b.t, 1.5); }
    if (b.t <= 0 && b.load <= 0) { b.st = "back"; b.t = 0; }
  } else if (b.st == "back") {  // reverse out of the berth, turn, then sail away
    b.x += 1.2 * dt; b.moving = 1.2;
    if (b.x > dockX + 3) { b.st = "leave"; b.view = "f"; }
  } else if (b.st == "leave") {
    b.x += 3.4 * away * dt; b.moving = 3.4 * away;
    if (b.x > dockX + 22 * away) { b.st = "away"; b.t = rand2(4, 7) / (1 + S_.stars * 0.25); }
  }
}

/* ---------- staff: rangers, cleaners, security, vets ---------- */
static bool staffWalk(int k) { return S_.terr[k] && !S_.occ[k]; }  // staff use service gates in the fences
static std::optional<std::vector<int>> staffRoute(int fromK, const std::function<bool(int)>& goal, int maxN = 20000) {
  if (goal(fromK)) return std::vector<int>{};
  std::vector<int> prev(NN, -2), q{fromK};
  prev[fromK] = -1;
  for (size_t h = 0; h < q.size() && (int)h < maxN; h++) {
    int k = q[h], i = k % N, j = k / N;
    for (auto& d : NB) {
      int x = i + d[0], y = j + d[1];
      if (!inMap(x, y)) continue;
      int n = idx(x, y);
      if (prev[n] != -2 || !staffWalk(n)) continue;
      prev[n] = k;
      if (goal(n)) { std::vector<int> p; int c = n; while (c != fromK) { p.push_back(c); c = prev[c]; } std::reverse(p.begin(), p.end()); return p; }
      q.push_back(n);
    }
  }
  return std::nullopt;
}
static std::vector<int> aroundTiles(const Building& b) {
  std::vector<int> out;
  for (int y = b.j - 1; y <= b.j + b.n; y++) for (int x = b.i - 1; x <= b.i + b.n; x++) if (inMap(x, y) && staffWalk(idx(x, y))) out.push_back(idx(x, y));
  return out;
}
Check hire(const std::string& role) {
  const StaffDef& st = staff(role);
  std::vector<BP> homes;
  for (auto& b : S_.buildings) if (b->type == st.at) homes.push_back(b);
  Check r;
  if (homes.empty()) { r.why = "Build a " + item(st.at).name + " first"; return r; }
  int n = 0; for (auto& p : S_.staff) if (p.role == role) n++;
  if (n >= 4 * (int)homes.size()) { r.why = "Room for 4 per " + item(st.at).name; return r; }
  BP b = pickv(homes);
  auto ring = aroundTiles(*b);
  if (ring.empty()) { r.why = "The station has no free ground around it"; return r; }
  int k = pickv(ring);
  Staff p; p.id = S_.nextId++; p.role = role; p.x = (k % N) + 0.5; p.y = (k / N) + 0.5; p.dir = 0; p.ap = 0; p.home = b->id; p.t = 0.5;
  S_.staff.push_back(p);
  r.ok = true; return r;
}
static void release2(Staff& p) {
  std::optional<Task> t = p.task; p.task.reset();
  if (!t) return;
  if (t->b && t->b->claim == p.id) t->b->claim = 0;
  if (t->d && t->d->claim == p.id) t->d->claim = 0;
  if (t->k >= 0) S_.claims.erase(t->k);
}
void fire(const std::string& role) {
  int last = -1;
  for (int i = 0; i < (int)S_.staff.size(); i++) if (S_.staff[i].role == role) last = i;
  if (last < 0) return;
  release2(S_.staff[last]);
  S_.staff.erase(S_.staff.begin() + last);
}
static void staffGo(Staff& p, std::vector<int> path, std::optional<Task> task) { p.path = std::move(path); p.pi = 0; p.task = std::move(task); }
static void staffThink(Staff& p) {
  int k = idx((int)clampd(toInt(p.x), 0, N - 1), (int)clampd(toInt(p.y), 0, N - 1));
  if (p.role == "ranger") {
    std::vector<BP> feeders;
    for (auto& b : S_.buildings) { const Item* it = itemOf(*b); if (it && it->feeder && b->stock <= 4 && !b->claim) feeders.push_back(b); }
    std::stable_sort(feeders.begin(), feeders.end(), [&](const BP& a, const BP& b) { return dist2(a->i, a->j, p.x, p.y) < dist2(b->i, b->j, p.x, p.y); });
    for (auto& b : feeders) {
      auto ringV = aroundTiles(*b);
      std::set<int> ring(ringV.begin(), ringV.end());
      auto path = staffRoute(k, [&](int n) { return ring.count(n) > 0; });
      if (path) { b->claim = p.id; Task t; t.type = "feed"; t.b = b; staffGo(p, *path, t); return; }
    }
    int best = -1; double bd = 1e9;
    for (int f = 0; f < NN; f++) if (S_.fence[f] && !S_.claims.count(f)) {
      double max = S_.fence[f] == 2 ? item("fence_s").hp : item("fence_w").hp;
      if (S_.fhp[f] < max * 0.6) { double dd = dist2(f % N, f / N, p.x, p.y); if (dd < bd) { bd = dd; best = f; } }
    }
    if (best >= 0) { auto path = staffRoute(k, [&](int n) { return n == best; }); if (path) { S_.claims.insert(best); Task t; t.type = "fence"; t.k = best; staffGo(p, *path, t); return; } }
  } else if (p.role == "cleaner") {
    auto path = staffRoute(k, [&](int n) { return S_.litter[n] > 0 && !S_.claims.count(n); }, 6000);
    if (path) { int t = path->empty() ? k : path->back(); S_.claims.insert(t); Task tk; tk.type = "litter"; tk.k = t; staffGo(p, *path, tk); return; }
  } else if (p.role == "vet") {
    DP d; double bd = 1e300;
    for (auto& o : S_.dinos) if (o->sick && !o->dead && o->state != "crate" && !o->claim) { double dd = dist2(o->x, o->y, p.x, p.y); if (dd < bd) { bd = dd; d = o; } }
    if (d) {
      int dk2 = dk(*d);
      auto path = staffRoute(k, [&](int n) { return std::abs((n % N) - (dk2 % N)) <= 1 && std::abs((n / N) - (dk2 / N)) <= 1; });
      if (path) { d->claim = p.id; Task t; t.type = "vet"; t.d = d; staffGo(p, *path, t); return; }
    }
  } else if (p.role == "guard") {
    DP d; double bd = 1e300;
    for (auto& o : S_.dinos) if (o->escaped && o->state != "crate" && o->state != "sleep" && !o->dead) { double dd = dist2(o->x, o->y, p.x, p.y); if (dd < bd) { bd = dd; d = o; } }
    if (d) {
      if (dist2(d->x, d->y, p.x, p.y) < 14) { Task t; t.type = "dart"; t.d = d; p.task = t; p.work = 1.4; p.dir = dirOf(d->x - p.x, d->y - p.y); return; }
      auto path = staffRoute(k, [&](int n) { return dist2((n % N) + 0.5, (n / N) + 0.5, d->x, d->y) < 9; });
      if (path) { std::vector<int> part(path->begin(), path->begin() + std::min<size_t>(6, path->size())); staffGo(p, part, std::nullopt); return; }
    }
  }
  // nothing to do: stroll near the station
  BP home = byId(p.home);
  if (home && rnd() < 0.5) {
    int tx = (int)clampd(home->i + (int)(rnd() * 9) - 3, 0, N - 1), ty = (int)clampd(home->j + (int)(rnd() * 9) - 3, 0, N - 1), tk = idx(tx, ty);
    if (staffWalk(tk)) { auto path = staffRoute(k, [&](int n) { return n == tk; }, 800); if (path) staffGo(p, *path, std::nullopt); }
  }
  p.t = rand2(1.5, 3.5);
}
static void staffUpdate(Staff& p, double dt) {
  p.moving = false;
  if (!byId(p.home)) {  // the station was demolished: the job ends
    BP other;
    for (auto& b : S_.buildings) if (b->type == staff(p.role).at) { other = b; break; }
    if (other) p.home = other->id; else { release2(p); p.gone = true; return; }
  }
  if (p.work > 0) {
    p.work -= dt;
    if (p.work <= 0 && p.task) {
      Task& t = *p.task;
      if (t.type == "feed" && alive(t.b)) { double meal = item(t.b->type).feeder == 'c' ? 35 : 15; pay((12 - t.b->stock) * meal, "food"); t.b->stock = 12; }
      if (t.type == "fence" && S_.fence[t.k]) { const Item& it = S_.fence[t.k] == 2 ? item("fence_s") : item("fence_w"); pay(std::ceil(it.cost * 0.25), "build"); S_.fhp[t.k] = (float)it.hp; }
      if (t.type == "litter") S_.litter[t.k] = 0;
      if (t.type == "vet" && !t.d->dead && dist2(t.d->x, t.d->y, p.x, p.y) < 4) { t.d->sick = false; t.d->health = std::min(100.0, t.d->health + 30); news("A vet cured the " + sp(t.d->sp).name + ".", t.d->x, t.d->y); }
      if (t.type == "dart" && t.d->escaped && t.d->state != "sleep" && !t.d->dead) { if (dart(*t.d) && onEvent) { EventArg a; a.d = t.d.get(); onEvent("dart", a); } }
      release2(p); p.t = 0.3;
    }
    return;
  }
  if (p.path) {
    if (p.task && p.task->type == "vet" && (p.task->d->dead || !p.task->d->sick)) { release2(p); p.path.reset(); return; }
    double left = dt * (p.role == "guard" ? 2.2 : 1.5);
    while (left > 0 && p.path && p.pi < (int)p.path->size()) {
      int k = (*p.path)[p.pi];
      if (!staffWalk(k)) { p.path.reset(); release2(p); break; }
      double tx = (k % N) + 0.5, ty = (k / N) + 0.5, dx = tx - p.x, dy = ty - p.y, l = std::hypot(dx, dy);
      if (l > 1e-4) { p.dir = dirOf(dx, dy); p.moving = true; }
      if (l <= left) { p.x = tx; p.y = ty; left -= l; p.pi++; } else { p.x += (dx / l) * left; p.y += (dy / l) * left; left = 0; }
    }
    p.ap += dt * 4.6;
    if (p.path && p.pi >= (int)p.path->size()) {
      p.path.reset();
      if (p.task) {
        Task& t = *p.task;
        if (t.type == "vet" && dist2(t.d->x, t.d->y, p.x, p.y) > 4) { release2(p); p.t = 0; return; }  // it walked away
        p.work = t.type == "feed" ? 3 : t.type == "fence" ? 4 : t.type == "vet" ? 4 : 1.5;
        if (t.type == "vet") p.dir = dirOf(t.d->x - p.x, t.d->y - p.y);
      }
    }
    return;
  }
  if ((p.t -= dt) <= 0) staffThink(p);
}

/* ---------- research: fossil expeditions raise the DNA of a species ---------- */
double expCost(const std::string& s) { return std::round((1500 + sp(s).price * 0.12) / 100) * 100; }
Check expedition(const std::string& s) {
  int labs = 0; for (auto& b : S_.buildings) if (b->type == "lab") labs++;
  Check r;
  if (!labs) { r.why = "Build a research lab first"; return r; }
  if (S_.exped) { r.why = "An expedition is already out"; return r; }
  if (!avail(s)) { r.why = "Comes with island " + std::to_string(sp(s).lv); return r; }
  if (S_.dna[s] >= 100) { r.why = "The genome is complete"; return r; }
  double c = expCost(s);
  if (c > S_.money) { r.why = "Not enough money"; return r; }
  pay(c, "other");
  double t = DAY * 3 / std::min(2, labs);
  S_.exped = Exped{s, t, t};
  r.ok = true; r.cost = c; return r;
}
static void research(double dt) {
  if (!S_.exped) return;
  Exped& e = *S_.exped;
  if ((e.t -= dt) > 0) return;
  double gain = std::round(rand2(16, 30));
  S_.dna[e.sp] = std::min(100.0, S_.dna[e.sp] + gain);
  int v = (int)std::floor(S_.dna[e.sp]);
  news("The expedition found " + sp(e.sp).name + " fossils: DNA " + std::to_string(v) + "%" + (S_.dna[e.sp] >= 50 ? " – ready to hatch!" : ""), NAN, NAN, "info");
  S_.exped.reset();
}

/* ---------- events: storms, sickness, a VIP, donations ---------- */
static void events(double dt) {
  if (S_.storm > 0) {
    S_.storm -= dt; S_.power = false;
    S_.stormT -= dt;
    if (S_.stormT <= 0) {
      S_.stormT = 0.5;
      std::vector<int> fences; for (int k = 0; k < NN; k++) if (S_.fence[k]) fences.push_back(k);
      if (!fences.empty() && rnd() < 0.6) {
        int f = pickv(fences); S_.fhp[f] -= (float)rand2(4, 16);
        if (S_.fhp[f] <= 0) { S_.fence[f] = 0; S_.fhp[f] = 0; S_.mapVer++; recalc(); news("The storm broke a fence!", f % N, f / N, "warn"); }
      }
    }
    if (S_.storm <= 0) { S_.power = true; news("The storm is over – the steel fences have power again.", NAN, NAN); }
  }
  if (S_.vip) {
    if ((*S_.vip -= dt) <= 0) {
      if (S_.stars >= 3) { earn(6000, "other"); S_.sat = std::min(100.0, S_.sat + 6); news("The travel writer loved your park: +$6,000 and more visitors!", NAN, NAN, "info"); }
      else { S_.sat = std::max(0.0, S_.sat - 8); news("The travel writer was not impressed – guests are less happy.", NAN, NAN, "warn"); }
      S_.vip.reset();
    }
  }
}
static void newDay() {
  if (S_.demo || !avail("vet")) return;  // no illnesses before the vet clinic is available
  // sickness: low DNA and unhappy animals get sick more often
  for (auto& d : S_.dinos) {
    if (d->sick || d->dead || d->state == "crate") continue;
    double p = 0.006 * (1.6 - S_.dna[d->sp] / 100) * (d->comfort < 50 ? 2 : 1);
    if (rnd() < p) { d->sick = true; news("A " + sp(d->sp).name + " is sick – a vet can cure it.", d->x, d->y, "warn"); }
  }
}
static void newMonthEvents() {
  if (S_.demo || S_.month < 1) return;
  // a storm ends a little below zero
  if (S_.storm <= 0 && rnd() < 0.3) { S_.storm = DAY * 1.5; news("A tropical storm hits the island! Steel fences lose power.", NAN, NAN, "warn"); if (onEvent) onEvent("storm", EventArg()); }
  if (!S_.vip && S_.month >= 2 && rnd() < 0.25) { S_.vip = DAY * 3; news("A famous travel writer visits the park for three days!", NAN, NAN, "info"); }
  if (S_.stars >= 2.5 && rnd() < 0.2) { double v = std::round(rand2(30, 80)) * 100; earn(v, "other"); news("A dinosaur fan donated $" + U::fmt(v) + " to the park!", NAN, NAN, "info"); }
}

/* ---------- campaign goals ---------- */
std::vector<GoalState> goals() {
  std::vector<GoalState> out;
  if (!S_.campaign) return out;
  const Level& L = LEVELS[S_.level];
  std::set<std::string> kinds;
  for (auto& d : S_.dinos) if (!d->dead && d->state != "crate") kinds.insert(d->sp);
  char b[64];
  for (auto& [t, vs] : L.goals) {
    double v = std::atof(vs.c_str());
    if (t == "stars") { std::snprintf(b, sizeof b, "%.1f", S_.stars); out.push_back({"Rating of " + vs + " stars", S_.stars >= v, b}); }
    else if (t == "species") out.push_back({vs + " different species", (double)kinds.size() >= v, std::to_string(kinds.size())});
    else if (t == "guests") out.push_back({vs + " guests in the park", (double)S_.guests.size() >= v, std::to_string(S_.guests.size())});
    else if (t == "has") out.push_back({"Show a " + sp(vs).name, kinds.count(vs) > 0, kinds.count(vs) ? "✔" : "–"});
    else if (t == "value") out.push_back({"Park value $" + U::fmt(v), S_.value >= v, "$" + U::fmt(S_.value)});
    else if (t == "money") out.push_back({"$" + U::fmt(v) + " in the bank", S_.money >= v, "$" + U::fmt(S_.money)});
    else if (t == "income") { double inc = S_.lastFin ? S_.lastFin->entry + S_.lastFin->shops + S_.lastFin->rides : 0; out.push_back({"Monthly income $" + U::fmt(v), inc >= v, "$" + U::fmt(inc)}); }
  }
  return out;
}
long long score() {
  S_.value = parkValue();
  double money = std::isinf(S_.money) ? 0 : S_.money, left = S_.campaign && S_.won ? std::max(0, S_.monthsLimit - S_.month) : 0;
  return (long long)std::max(0.0, std::round(money + S_.value * 0.5 + S_.stars * 10000 + S_.guestsTotal * 10 + left * 5000));
}
void setFee(int f) { S_.fee = (int)clampd(f, 0, 80); }

// a small demo park for the title screen
Park* demo() {
  Opts o;
  newPark(424242, o);
  const Entrance& e = S_.entrance;
  int cx = e.i - 12, cy = e.j - 9;
  for (int j = cy - 7; j <= cy + 7; j++) for (int i = cx - 8; i <= cx + 8; i++) {
    int k = idx(i, j);
    if (!S_.occ[k]) { S_.terr[k] = 1; S_.deco[k] = U::hash(k, 5) < 0.08 ? (uint8_t)pickv(std::vector<int>{1, 4, 5}) : 0; }
  }
  for (int s = 0; s < 6; s++) { int k = idx(e.si - 9, e.sj - s); S_.path[k] = 1; S_.deco[k] = 0; }
  for (int j = cy - 4; j <= cy + 4; j++) for (int i = cx - 5; i <= cx + 5; i++) {
    int k = idx(i, j); S_.deco[k] = 0; S_.terr[k] = S_.terr[k] ? S_.terr[k] : 1;
    if (j == cy - 4 || j == cy + 4 || i == cx - 5 || i == cx + 5) { S_.fence[k] = 1; S_.fhp[k] = 100; S_.path[k] = 0; }
    else S_.path[k] = 0;
  }
  S_.terr[idx(cx + 2, cy - 2)] = 0; S_.terr[idx(cx + 3, cy - 2)] = 0; S_.terr[idx(cx + 2, cy - 1)] = 0;
  S_.deco[idx(cx - 3, cy + 2)] = 2; S_.deco[idx(cx - 4, cy - 2)] = 4; S_.deco[idx(cx + 3, cy + 2)] = 1;
  placeObj("feed_h", cx - 2, cy, false);
  recalc();
  const std::pair<const char*, std::array<int, 2>> herd[4] = {{"trike", {-2, 1}}, {"trike", {1, 2}}, {"stego", {2, 0}}, {"stego", {-1, -2}}};
  for (auto& [s, p] : herd) addDino(s, cx + p[0] + 0.5, cy + p[1] + 0.5);
  S_.camI = cx + 1; S_.camJ = cy + 1;
  S_.demo = true;
  return Sp;
}

/* ---------- saving: the browser version stores JSON in localStorage; here a small text format with the same fields ---------- */
static std::string b64(const std::vector<uint8_t>& d) {
  static const char* T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string o;
  for (size_t i = 0; i < d.size(); i += 3) {
    uint32_t v = d[i] << 16 | (i + 1 < d.size() ? d[i + 1] << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0);
    o += T[v >> 18 & 63]; o += T[v >> 12 & 63]; o += i + 1 < d.size() ? T[v >> 6 & 63] : '='; o += i + 2 < d.size() ? T[v & 63] : '=';
  }
  return o;
}
static std::vector<uint8_t> unb64(const std::string& s) {
  std::vector<uint8_t> o;
  uint32_t v = 0; int bits = 0;
  for (char c : s) {
    int x = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
    if (x < 0) continue;
    v = v << 6 | x; bits += 6;
    if (bits >= 8) { bits -= 8; o.push_back((uint8_t)(v >> bits & 255)); }
  }
  return o;
}
static std::string num(double v) { if (std::isinf(v)) return "inf"; char b[48]; std::snprintf(b, sizeof b, "%.17g", v); return b; }
static double toNum(const std::string& s) { return s == "inf" ? INFINITY : std::atof(s.c_str()); }
static std::string finStr(const Fin& f) { return num(f.entry) + " " + num(f.shops) + " " + num(f.rides) + " " + num(f.build) + " " + num(f.upkeep) + " " + num(f.staff) + " " + num(f.food) + " " + num(f.other) + " " + std::to_string(f.month); }
static Fin finOf(std::istringstream& in) { Fin f; std::string m; in >> f.entry >> f.shops >> f.rides >> f.build >> f.upkeep >> f.staff >> f.food >> f.other >> f.month; return f; }
// "saved" is the time of saving (seconds since 1970) for the menus
std::string serialize() {
  std::ostringstream o;
  const Opts& op = S_.opts;
  o << "v 1\n";
  o << "N " << N << "\nseed " << S_.seed << "\n";
  o << "opts " << op.size << " " << num(op.money) << " " << op.sandbox << " " << op.escapes << " " << op.hunt << " " << op.unlock << " " << op.upkeep << " " << op.level << "\n";
  o << "level " << S_.level << "\nt " << num(S_.t) << "\nday " << S_.day << "\nmonth " << S_.month << "\ndayT " << num(S_.dayT) << "\n";
  o << "money " << num(S_.money) << "\nfee " << S_.fee << "\nsat " << num(S_.sat) << "\nincidents " << num(S_.incidents) << "\nguestsTotal " << S_.guestsTotal << "\nnextId " << S_.nextId << "\n";
  o << "fin " << finStr(S_.fin) << "\n";
  if (S_.lastFin) o << "lastFin " << finStr(*S_.lastFin) << "\n";
  for (auto& [k, v] : S_.thoughts) o << "thought " << num(v) << " " << k << "\n";
  for (auto& [k, v] : S_.dna) o << "dna " << k << " " << num(v) << "\n";
  if (S_.exped) o << "exped " << S_.exped->sp << " " << num(S_.exped->t) << " " << num(S_.exped->total) << "\n";
  o << "stepsDone " << S_.stepsDone << "\nstorm " << num(S_.storm) << "\n";
  if (S_.vip) o << "vip " << num(*S_.vip) << "\n";
  o << "won " << S_.won << "\n";
  std::vector<uint8_t> hp(NN * 2);
  for (int k = 0; k < NN; k++) { int v = std::max(0, (int)std::lround(S_.fhp[k])); hp[k * 2] = (uint8_t)(v & 255); hp[k * 2 + 1] = (uint8_t)(v >> 8); }
  o << "terr " << b64(S_.terr) << "\npath " << b64(S_.path) << "\nfence " << b64(S_.fence) << "\ndeco " << b64(S_.deco) << "\npier " << b64(S_.pier)
    << "\nfixed " << b64(S_.fixed) << "\nlitter " << b64(S_.litter) << "\nfhp " << b64(hp) << "\n";
  for (auto& b : S_.buildings) o << "building " << b->id << " " << b->type << " " << b->i << " " << b->j << " " << b->n << " " << b->flip << " " << b->fixed << " " << b->served << " " << num(b->income) << " " << b->hasStock << " " << b->stock << "\n";
  for (auto& d : S_.dinos) if (!d->dead) {
    std::string st = d->state == "crate" || d->state == "sleep" ? d->state : "idle";
    o << "dino " << d->id << " " << d->sp << " " << num(d->x) << " " << num(d->y) << " " << d->dir << " " << num(d->hunger) << " " << num(d->stress) << " " << num(d->age) << " " << d->home[0] << " " << d->home[1]
      << " " << d->escaped << " " << num(d->health) << " " << d->sick << " " << st << " " << num(d->state == "sleep" ? d->t : 1) << "\n";
  }
  for (auto& p : S_.staff) o << "staff " << p.id << " " << p.role << " " << num(p.x) << " " << num(p.y) << " " << p.home << "\n";
  o << "saved " << (long long)std::time(nullptr) << "\n";
  return o.str();
}
bool load(const std::string& text) {
  std::map<std::string, std::string> kv;
  std::vector<std::string> buildings, dinos, staffs, thoughts, dnas;
  std::istringstream in(text);
  std::string line;
  while (std::getline(in, line)) {
    size_t sp = line.find(' ');
    if (sp == std::string::npos) continue;
    std::string k = line.substr(0, sp), v = line.substr(sp + 1);
    if (k == "building") buildings.push_back(v); else if (k == "dino") dinos.push_back(v); else if (k == "staff") staffs.push_back(v);
    else if (k == "thought") thoughts.push_back(v); else if (k == "dna") dnas.push_back(v); else kv[k] = v;
  }
  if (!kv.count("N") || !kv.count("terr")) return false;
  Opts op;
  { std::istringstream s(kv["opts"]); std::string m; s >> op.size >> m >> op.sandbox >> op.escapes >> op.hunt >> op.unlock >> op.upkeep >> op.level; op.money = toNum(m); }
  newPark(std::atoi(kv["seed"].c_str()), op);
  if (N != std::atoi(kv["N"].c_str())) return false;
  for (auto [name, vec] : std::vector<std::pair<const char*, std::vector<uint8_t>*>>{{"terr", &S_.terr}, {"path", &S_.path}, {"fence", &S_.fence}, {"deco", &S_.deco}, {"pier", &S_.pier}, {"fixed", &S_.fixed}, {"litter", &S_.litter}}) {
    auto d = unb64(kv[name]);
    if ((int)d.size() != NN) return false;
    *vec = d;
  }
  auto hp = unb64(kv["fhp"]);
  for (int k = 0; k < NN && k * 2 + 1 < (int)hp.size(); k++) S_.fhp[k] = (float)(hp[k * 2] | hp[k * 2 + 1] << 8);
  S_.buildings.clear(); std::fill(S_.occ.begin(), S_.occ.end(), 0);
  for (auto& l : buildings) {
    std::istringstream s(l);
    auto b = std::make_shared<Building>();
    std::string inc;
    s >> b->id >> b->type >> b->i >> b->j >> b->n >> b->flip >> b->fixed >> b->served >> inc >> b->hasStock >> b->stock;
    b->income = toNum(inc);
    for (int y = b->j; y < b->j + b->n; y++) for (int x = b->i; x < b->i + b->n; x++) S_.occ[idx(x, y)] = b->id;
    S_.buildings.push_back(b);
  }
  for (auto& b : S_.buildings) if (b->type == "entrance") setEntrance(b->i, b->j + 1);  // parks from older versions have it in the corner of the map
  S_.dinos.clear();
  for (auto& l : dinos) {
    std::istringstream s(l);
    int id, dir, h0, h1; std::string spk, st; double x, y, hunger, stress, age, health, t; bool esc, sick;
    s >> id >> spk >> x >> y >> dir >> hunger >> stress >> age >> h0 >> h1 >> esc >> health >> sick >> st >> t;
    DP d = addDino(spk, x, y);
    d->id = id; d->dir = dir; d->hunger = hunger; d->stress = stress; d->age = age; d->home[0] = h0; d->home[1] = h1; d->escaped = esc; d->health = health; d->sick = sick; d->state = st; d->t = t;
    d->path.reset();
  }
  S_.staff.clear();
  for (auto& l : staffs) { std::istringstream s(l); Staff p; s >> p.id >> p.role >> p.x >> p.y >> p.home; p.t = 1; S_.staff.push_back(p); }
  S_.t = toNum(kv["t"]); S_.day = std::atoi(kv["day"].c_str()); S_.month = std::atoi(kv["month"].c_str()); S_.dayT = toNum(kv["dayT"]);
  S_.money = toNum(kv["money"]); S_.fee = std::atoi(kv["fee"].c_str()); S_.sat = toNum(kv["sat"]); S_.incidents = toNum(kv["incidents"]);
  S_.guestsTotal = std::atoi(kv["guestsTotal"].c_str()); S_.nextId = std::atoi(kv["nextId"].c_str());
  { std::istringstream s(kv["fin"]); S_.fin = finOf(s); }
  if (kv.count("lastFin")) { std::istringstream s(kv["lastFin"]); S_.lastFin = finOf(s); }
  S_.thoughts.clear();
  for (auto& l : thoughts) { size_t sp = l.find(' '); if (sp != std::string::npos) S_.thoughts.push_back({l.substr(sp + 1), toNum(l.substr(0, sp))}); }
  for (auto& l : dnas) { std::istringstream s(l); std::string k, v; s >> k >> v; S_.dna[k] = toNum(v); }
  if (kv.count("exped")) { std::istringstream s(kv["exped"]); Exped e; s >> e.sp >> e.t >> e.total; S_.exped = e; }
  S_.stepsDone = kv["stepsDone"] == "1"; S_.storm = toNum(kv["storm"]);
  if (kv.count("vip")) S_.vip = toNum(kv["vip"]);
  S_.won = kv["won"] == "1";
  S_.mapVer += 7; S_.dirty = true; recalc(); S_.value = parkValue();
  S_.camI = S_.entrance.i - 8; S_.camJ = S_.entrance.j - 4;
  return true;
}
}  // namespace Sim
}  // namespace DH
