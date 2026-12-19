// GARDEN SIEGE (native): board geometry, areas, adventure levels, mini-games, puzzles, survival, the wave generator
// and the save game (js/levels.js).
#include <sstream>
#include "game.h"
#include "store.h"

namespace GS {
/* ---------- board geometry ---------- */
const Geo& geoOf(int rows, const Str& area) {
  static std::map<Str, Geo> cache;
  Str key = std::to_string(rows) + area;
  auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  Geo g = rows == 6 ? Geo{255, 142, 100, 95, 0.88f, 0, rows} : Geo{255, 148, 100, 112, 1, 0, rows};
  g.water.assign(rows, false);
  if (area == "pool" || area == "fog") g.water[2] = g.water[3] = true;
  g.roof = area == "roof";
  g.x1 = g.x0 + 9 * g.cw;
  return cache.emplace(key, g).first->second;
}

/* ---------- areas ---------- */
std::map<Str, Area> AREAS = {
  {"day", {"Front Yard", 5, false, true, "day", "mower"}},
  {"night", {"Night Yard", 5, true, false, "night", "mower", true}},
  {"pool", {"Backyard Pool", 6, false, true, "pool", "mower"}},
  {"fog", {"Foggy Pool", 6, true, false, "fog", "mower", false, true}},
  {"roof", {"Rooftop", 5, false, true, "roof", "roof"}},
};
Strs AREA_IDS = {"day", "night", "pool", "fog", "roof"};
Strs AWARDS = {
  "sunbloom", "cherry", "nut", "mine", "frost", "snap", "double",
  "puff", "dawn", "fume", "muncher", "swirl", "shy", "icecap", "doom",
  "lily", "squash", "trio", "kelp", "pepper", "spike", "torch", "tall",
  "sea", "lantern", "cactus", "blover", "split", "star", "pumpkin", "magnet",
  "pot", "cabbage", "corn", "coffee", "garlic", "umbrella", "marigold", "melon",
};
Strs UPGRADES = {"twinsun", "gatling", "gloom", "cattail", "wmelon", "goldmag", "spikerock", "cob"};

// zombies introduced by level index (area*10 + n-1)
static const std::map<int, Str> INTRO = {
  {0, "walker"}, {2, "cone"}, {5, "pole"}, {7, "bucket"}, {9, "flag"},
  {10, "paper"}, {12, "door"}, {15, "football"}, {17, "dancer"},
  {20, "floatie"}, {22, "snorkel"}, {25, "zamboni"}, {26, "bobsled"}, {27, "dolphin"},
  {30, "jack"}, {32, "balloon"}, {35, "miner"}, {37, "pogo"}, {39, "yeti"},
  {40, "bungee"}, {42, "ladder"}, {45, "catapult"}, {47, "giant"},
};
static std::map<Str, Strs> AREA_POOL = {
  {"day", {"walker", "cone", "pole", "bucket"}},
  {"night", {"walker", "cone", "bucket", "paper", "door", "football", "dancer", "pole"}},
  {"pool", {"walker", "cone", "bucket", "pole", "paper", "door", "football", "floatie", "snorkel", "zamboni", "bobsled", "dolphin"}},
  {"fog", {"walker", "cone", "bucket", "football", "dancer", "floatie", "snorkel", "dolphin", "jack", "balloon", "miner", "pogo", "pole", "yeti"}},
  {"roof", {"walker", "cone", "bucket", "pole", "football", "jack", "balloon", "pogo", "bungee", "ladder", "catapult", "giant"}},
};
static Strs without(Strs v, std::initializer_list<const char*> out) {
  Strs o;
  for (auto& s : v) { bool skip = false; for (auto* x : out) skip |= s == x; if (!skip) o.push_back(s); }
  return o;
}

/* ---------- adventure ---------- */
static std::map<Str, Strs> CONVEYOR = {
  {"day", {"pea", "pea", "nut", "cherry", "frost", "double", "mine", "snap"}},
  {"night", {"puff", "puff", "fume", "fume", "muncher", "swirl", "icecap", "doom", "shy", "nut"}},
  {"pool", {"lily", "lily", "pea", "double", "squash", "kelp", "pepper", "torch", "tall", "spike", "trio"}},
  {"fog", {"lily", "lily", "sea", "cactus", "blover", "lantern", "star", "pumpkin", "magnet", "split", "fume"}},
  {"roof", {"pot", "pot", "cabbage", "corn", "melon", "pepper", "icecap", "coffee", "umbrella"}},
};
static const std::map<int, Str> HINTS = {
  {0, "Click the falling sun to collect it. Then pick the Pea Popper packet and click the lawn to plant it."},
  {1, "Sunblooms make extra sun. Plant a row of them on the left early on."},
  {2, "Cherry Blast clears a crowd: plant it right next to the zombies."},
  {3, "Stone Nuts hold zombies back. The shovel removes plants you no longer need."},
  {4, "Click a nut on the conveyor, then click a tile left of the red line to roll it."},
  {10, "Night: no sun falls from the sky. Mushrooms are awake here, and Puffcaps cost nothing."},
  {14, "Whack the zombies with the mallet as they climb out of their graves!"},
  {20, "Plant Lily Rafts on the water first, then put other plants on top of them."},
  {30, "Fog hides the right side of the lawn. Lantern Blooms light it up."},
  {34, "Click the vases to break them. Plant what you find and stop the zombies inside."},
  {40, "Plants on the roof need Clay Pots. Straight shots from the left half hit the slope."},
  {49, "Dr. Zed is here! Freeze his fireballs with Frostcap and melt his iceballs with Fire Pepper."},
};
static Spec advSpec(int L) {
  int ai = L / 10, n = L % 10 + 1;
  const Str& area = AREA_IDS[ai];
  const Area& A = AREAS[area];
  std::set<Str> intro;
  for (auto& [k, z] : INTRO) if (k <= L) intro.insert(z);
  Spec s;
  for (auto& z : AREA_POOL[area]) if (intro.count(z) && z != "flag") s.pool.push_back(z);
  s.key = "adv" + std::to_string(L); s.L = L; s.mode = "adventure"; s.area = area; s.rows = A.rows;
  s.title = "Level " + std::to_string(ai + 1) + "-" + std::to_string(n);
  s.waves = L == 0 ? 4 : L < 3 ? 8 : n <= 3 ? 10 : 20;
  s.k = 0.26f + L * 0.0105f; s.startSun = 50; s.sky = A.sky; s.chooser = true;
  s.firstWave = L < 3 ? 22 : 18; s.mowers = true;
  s.graves = A.graves ? 3 + n / 2 : 0;
  s.fogCols = A.fog ? (n < 5 ? 4 : 5) : 0;
  auto in = INTRO.find(L);
  s.newZombie = in != INTRO.end() ? in->second : "";
  auto h = HINTS.find(L);
  if (h != HINTS.end()) s.hint = h->second;
  if (L == 0) { s.activeRows = {2}; s.chooser = false; s.seeds = {"pea"}; s.hasSeeds = true; s.startSun = 150; }
  if (L == 1 || L == 2) s.activeRows = {1, 2, 3};
  if (area == "roof") s.prePots = 3;
  if (n == 10) s.award = L == 49 ? "trophy" : "note";
  else if (n == 5) s.award = "money";
  else {
    size_t slot = ai * 8 + (n < 5 ? n - 1 : n - 2);
    s.award = slot < AWARDS.size() ? AWARDS[slot] : "money";
  }
  static const std::map<int, std::pair<Str, Str>> SPECIAL = {
    {4, {"bowling", "Nut Bowling"}}, {14, {"whack", "Whack-a-Zombie"}}, {24, {"little", "Little Big Trouble"}}, {34, {"vase", "Vasebreaker"}}, {44, {"bungee", "Bungee Blitz"}}};
  auto sp = SPECIAL.find(L);
  if (sp != SPECIAL.end()) {
    s.special = sp->second.first;
    s.title += " · " + sp->second.second;
    if (s.special == "bowling") { s.chooser = false; s.conveyor = {"nut", "nut", "nut", "nut", "bnut", "bnut", "gnut"}; s.plantCols = 3; s.waves = 12; s.sky = false; s.pool = {"walker", "cone", "pole", "bucket"}; }
    if (s.special == "whack") { s.whack = true; s.chooser = false; s.seeds = {"sunbloom", "cherry", "nut", "puff"}; s.hasSeeds = true; s.waves = 16; s.startSun = 100; s.sky = true; s.graves = 0; s.pool = {"walker", "cone", "bucket"}; }
    if (s.special == "little") { s.tiny = true; s.chooser = false; s.conveyor = CONVEYOR["pool"]; s.waves = 16; }
    if (s.special == "vase") {
      s.chooser = false;
      s.vase = VaseSpec{4, 8, {"pea", "squash", "cherry", "nut", "lily", "sea", "pepper", "magnet", "star"}, {"walker", "cone", "bucket", "pole", "floatie", "football", "jack"}, 12, 18};
      s.mowers = true; s.fogCols = 0; s.waves = 0; s.sky = false; s.startSun = 0;
    }
    if (s.special == "bungee") { s.bungeeDrop = true; s.waves = 18; s.pool = {"walker", "cone", "bucket", "pole", "football", "pogo", "ladder"}; }
  }
  if (n == 10) {
    s.chooser = false; s.conveyor = CONVEYOR[area]; s.title += " · Conveyor";
    if (area == "night") s.graves = 6;
    if (L == 49) { s.boss = true; s.title = "Level 5-10 · Dr. Zed"; s.waves = 0; s.pool = {"walker", "cone", "bucket", "pole", "football", "pogo", "ladder", "jack", "giant"}; }
  }
  return s;
}
std::vector<Spec> ADVENTURE;
std::vector<ListItem> MINIGAMES, PUZZLES, SURVIVAL;

/* ---------- mini-games ---------- */
static ListItem mini(const Str& id, const Str& name, int req, const Str& area, const Str& desc, std::function<void(Spec&)> o) {
  ListItem it;
  it.id = id; it.name = name; it.req = req; it.desc = desc;
  it.spec = [=] {
    const Area& A = AREAS[area];
    Spec s;
    s.key = "mini-" + id; s.mode = "mini"; s.title = name; s.area = area; s.rows = A.rows; s.waves = 20; s.startSun = 50;
    s.sky = A.sky; s.chooser = true; s.firstWave = 15; s.mowers = true; s.k = 0.75f; s.award = "money";
    s.graves = A.graves ? 5 : 0; s.fogCols = A.fog ? 5 : 0; s.prePots = area == "roof" ? 3 : 0;
    s.pool = without(AREA_POOL[area], {"yeti"});
    o(s);
    return s;
  };
  return it;
}

void initLevels() {
  ADVENTURE.clear();
  for (int L = 0; L < 50; L++) ADVENTURE.push_back(advSpec(L));
  MINIGAMES = {
    mini("bowling", "Nut Bowling", 5, "day", "Roll the nuts! Exploding and giant nuts arrive on the conveyor.", [](Spec& s) { s.special = "bowling"; s.chooser = false; s.conveyor = {"nut", "nut", "nut", "bnut", "bnut", "gnut"}; s.plantCols = 3; s.waves = 20; s.sky = false; s.pool = {"walker", "cone", "pole", "bucket", "paper", "door", "football"}; }),
    mini("slots", "Slot Machine", 10, "day", "Pull the lever for plants and collect 2000 sun.", [](Spec& s) { s.slots = true; s.chooser = false; s.waves = 99; s.startSun = 200; s.sky = true; s.sunGoal = 2000; s.k = 0.55f; s.pool = {"walker", "cone", "pole", "bucket", "door"}; }),
    mini("raining", "Raining Seeds", 12, "pool", "Seed packets fall from the sky. Plant them before they wilt.", [](Spec& s) { s.raining = true; s.chooser = false; s.sky = false; s.pool = {"walker", "cone", "bucket", "floatie", "snorkel", "dolphin", "football"}; }),
    mini("whack", "Whack-a-Zombie", 15, "night", "Zombies climb out of their graves. Whack them!", [](Spec& s) { s.whack = true; s.chooser = false; s.seeds = {"dawn", "puff", "cherry", "nut", "icecap"}; s.hasSeeds = true; s.startSun = 150; s.waves = 20; s.graves = 0; s.pool = {"walker", "cone", "bucket"}; }),
    mini("columns", "Column Gardening", 16, "roof", "Every plant fills its whole column.", [](Spec& s) { s.columns = true; s.chooser = false; s.conveyor = {"pot", "cabbage", "corn", "melon", "garlic", "pepper", "coffee", "icecap", "pumpkin", "doom"}; s.prePots = 0; s.pool = {"walker", "cone", "bucket", "football", "pole", "jack"}; }),
    mini("invis", "Invisi-Ghouls", 18, "fog", "The zombies cannot be seen. Only their shadows give them away.", [](Spec& s) { s.invisible = true; s.fogCols = 0; s.chooser = false; s.conveyor = {"lily", "pea", "squash", "star", "fume", "cherry", "nut", "pepper", "pumpkin"}; s.pool = {"walker", "cone", "bucket", "football", "floatie", "snorkel", "pole"}; }),
    mini("nimble", "Nimble Zombies, Quick!", 20, "day", "These zombies are twice as fast.", [](Spec& s) { s.fast = true; s.startSun = 150; }),
    mini("botany", "Zombotany", 22, "pool", "Zombies with plant heads: pea-heads shoot back, nut-heads take a beating.", [](Spec& s) { s.pool = {"walker", "peahead", "nuthead", "cone", "floatie", "bucket"}; }),
    mini("storm", "Dark Stormy Night", 24, "night", "Only the lightning shows what is coming.", [](Spec& s) { s.storm = true; s.chooser = false; s.conveyor = {"puff", "fume", "squash", "nut", "icecap", "pepper", "doom", "swirl"}; s.graves = 4; }),
    mini("gravedanger", "Grave Danger", 26, "night", "New graves keep rising from the ground.", [](Spec& s) { s.graveGrow = true; s.startSun = 150; s.pool = {"walker", "cone", "bucket", "door", "football", "paper"}; }),
    mini("little", "Little Big Trouble", 28, "pool", "Tiny zombies in big numbers.", [](Spec& s) { s.tiny = true; s.chooser = false; s.conveyor = CONVEYOR["pool"]; s.k = 1.1f; }),
    mini("laststand", "Last Stand", 30, "pool", "5000 sun to start, no more sun ever. Survive five flags.", [](Spec& s) { s.laststand = true; s.startSun = 5000; s.sky = false; s.noSunPlants = true; s.waves = 50; s.rounds = 5; s.roundWaves = 10; s.k = 0.5f; }),
    mini("bobsled", "Bobsled Bash", 32, "pool", "Ice resurfacers and bobsled teams on every lane.", [](Spec& s) { s.chooser = false; s.conveyor = {"lily", "spike", "spike", "pea", "frost", "squash", "pepper", "torch", "tall"}; s.pool = {"zamboni", "bobsled", "walker", "cone", "floatie"}; }),
    mini("digit", "Dig It Up", 36, "fog", "Miners dig in from behind your plants.", [](Spec& s) { s.pool = {"miner", "miner", "walker", "cone", "floatie", "balloon"}; }),
    mini("airraid", "Air Raid", 38, "fog", "Balloon zombies fill the sky.", [](Spec& s) { s.pool = {"balloon", "balloon", "walker", "floatie"}; s.startSun = 150; }),
    mini("bungee", "Bungee Blitz", 44, "roof", "Bungee zombies drop zombies right into your garden.", [](Spec& s) { s.bungeeDrop = true; s.pool = {"walker", "cone", "bucket", "pole", "football", "pogo", "ladder"}; }),
    mini("pogo", "Pogo Party", 46, "roof", "Pogo zombies everywhere.", [](Spec& s) { s.chooser = false; s.conveyor = {"pot", "pot", "tall", "melon", "corn", "magnet", "cabbage", "coffee"}; s.pool = {"pogo", "pogo", "walker", "cone"}; }),
    mini("revenge", "Dr. Zed's Revenge", 50, "roof", "The doctor is back and angrier.", [](Spec& s) { s.boss = true; s.bossHp = 60000; s.waves = 0; s.chooser = false; s.conveyor = CONVEYOR["roof"]; s.pool = {"walker", "cone", "bucket", "pole", "football", "pogo", "ladder", "jack", "giant"}; }),
  };

  /* ---------- puzzles ---------- */
  PUZZLES.clear();
  struct VaseDef { Str name; Strs plants, zombies; int pv, zv, c0 = 4; };
  std::vector<VaseDef> VASES = {
    {"Vasebreaker", {"pea", "cherry", "squash", "nut"}, {"walker", "cone", "bucket"}, 10, 14},
    {"Left Turn", {"pea", "double", "squash", "nut", "cherry"}, {"walker", "cone", "bucket", "pole"}, 10, 16, 3},
    {"Third Vase", {"pea", "frost", "squash", "nut", "pepper"}, {"walker", "cone", "bucket", "door", "football"}, 11, 17},
    {"Chain Reaction", {"cherry", "pepper", "squash", "pea", "doom"}, {"walker", "cone", "bucket", "football", "jack"}, 10, 18},
    {"Metal Detector", {"magnet", "pea", "squash", "nut", "star"}, {"bucket", "door", "football", "jack", "cone"}, 11, 17},
    {"Scary Potter", {"pea", "frost", "cherry", "squash", "nut", "pepper"}, {"walker", "cone", "bucket", "giant"}, 12, 16, 3},
    {"Hokey Pokey", {"star", "pea", "squash", "nut", "cherry", "magnet"}, {"walker", "cone", "bucket", "pogo", "football"}, 12, 18},
    {"Another Chain", {"cherry", "pepper", "doom", "pea", "squash"}, {"walker", "cone", "bucket", "football", "jack", "door"}, 11, 20},
    {"Ace of Vase", {"pea", "double", "frost", "squash", "nut", "cherry", "magnet"}, {"walker", "cone", "bucket", "football", "giant", "pole"}, 13, 20, 2},
  };
  for (size_t i = 0; i < VASES.size(); i++) {
    VaseDef v = VASES[i];
    ListItem it;
    it.id = "vase" + std::to_string(i); it.name = v.name; it.req = 20 + (int)i; it.desc = "Break the vases and defeat everything inside.";
    it.spec = [v, i] {
      Spec s;
      s.key = "puz-vase" + std::to_string(i); s.mode = "puzzle"; s.title = v.name; s.area = "night"; s.rows = 5; s.waves = 0; s.chooser = false; s.sky = false;
      s.startSun = 0; s.mowers = true; s.graves = 0; s.vase = VaseSpec{v.c0, 8, v.plants, v.zombies, v.pv, v.zv}; s.award = "money";
      return s;
    };
    PUZZLES.push_back(it);
  }
  {
    ListItem it;
    it.id = "vaseEndless"; it.name = "Vasebreaker Endless"; it.req = 29; it.endless = true; it.desc = "One vase room after the other. How far can you get?";
    it.spec = [] {
      Spec s;
      s.key = "puz-vaseEndless"; s.mode = "puzzle"; s.title = "Vasebreaker Endless"; s.area = "night"; s.rows = 5; s.waves = 0; s.chooser = false; s.sky = false;
      s.startSun = 0; s.mowers = true; s.graves = 0; s.endless = true;
      s.vase = VaseSpec{3, 8, {"pea", "double", "frost", "squash", "nut", "cherry", "magnet", "star", "pepper"}, {"walker", "cone", "bucket", "football", "pole", "jack", "door"}, 12, 18};
      return s;
    };
    PUZZLES.push_back(it);
  }
  // I, Zombie: the player sends zombies against a garden
  struct IZDef { Str name; Strs zombies; int sun; std::vector<std::pair<Str, float>> plants; };
  std::vector<IZDef> IZ = {
    {"I, Zombie", {"walker", "cone", "bucket"}, 150, {{"sunbloom", 2}, {"pea", 1}, {"nut", 0.4f}}},
    {"I'm a Zombie Too", {"walker", "cone", "bucket", "pole"}, 150, {{"sunbloom", 1.6f}, {"pea", 1}, {"frost", 0.4f}, {"nut", 0.3f}}},
    {"Can You Dig It?", {"walker", "cone", "miner", "bucket"}, 150, {{"sunbloom", 1.6f}, {"pea", 1}, {"split", 0.6f}, {"star", 0.3f}}},
    {"Totally Nuts", {"walker", "cone", "ladder", "bucket", "football"}, 200, {{"sunbloom", 1.5f}, {"pea", 1}, {"nut", 0.8f}, {"tall", 0.3f}}},
    {"Dead Zeppelin", {"walker", "balloon", "bucket", "pole"}, 150, {{"sunbloom", 1.5f}, {"pea", 1}, {"cactus", 0.6f}, {"shy", 0.5f}}},
    {"Me Smash!", {"walker", "cone", "giant", "bucket"}, 300, {{"sunbloom", 1.4f}, {"pea", 1}, {"mine", 0.6f}, {"snap", 0.4f}, {"double", 0.4f}}},
    {"Zombogo", {"walker", "pogo", "bucket", "football"}, 200, {{"sunbloom", 1.4f}, {"pea", 1}, {"magnet", 0.4f}, {"tall", 0.3f}, {"frost", 0.4f}}},
    {"Three Hit Wonder", {"walker", "cone", "bucket", "football", "dancer"}, 250, {{"sunbloom", 1.4f}, {"trio", 0.6f}, {"pea", 0.8f}, {"nut", 0.4f}}},
    {"All Your Brainz", {"walker", "cone", "bucket", "football", "giant", "pole", "ladder"}, 300, {{"sunbloom", 1.4f}, {"pea", 1}, {"double", 0.6f}, {"frost", 0.5f}, {"snap", 0.4f}, {"mine", 0.4f}, {"nut", 0.3f}}},
  };
  for (size_t i = 0; i < IZ.size(); i++) {
    IZDef d = IZ[i];
    ListItem it;
    it.id = "iz" + std::to_string(i); it.name = d.name; it.req = 20 + (int)i; it.desc = "Send zombies through the garden and eat the five brains.";
    it.spec = [d, i] {
      Spec s;
      s.key = "puz-iz" + std::to_string(i); s.mode = "puzzle"; s.title = d.name; s.area = "day"; s.rows = 5; s.waves = 0; s.chooser = false; s.sky = false;
      s.startSun = d.sun; s.mowers = false; s.graves = 0; s.izombie = IZSpec{d.zombies, d.plants, 4 + (i > 3 ? 1 : 0)}; s.award = "money";
      return s;
    };
    PUZZLES.push_back(it);
  }
  {
    auto plants8 = IZ[8].plants;
    ListItem it;
    it.id = "izEndless"; it.name = "I, Zombie Endless"; it.req = 29; it.endless = true; it.desc = "Garden after garden. How many can you clear?";
    it.spec = [plants8] {
      Spec s;
      s.key = "puz-izEndless"; s.mode = "puzzle"; s.title = "I, Zombie Endless"; s.area = "day"; s.rows = 5; s.waves = 0; s.chooser = false; s.sky = false;
      s.startSun = 300; s.mowers = false; s.graves = 0; s.endless = true;
      s.izombie = IZSpec{{"walker", "cone", "bucket", "pole", "football", "ladder", "giant", "pogo", "miner", "dancer"}, plants8, 5};
      return s;
    };
    PUZZLES.push_back(it);
  }

  /* ---------- survival ---------- */
  SURVIVAL.clear();
  auto base = [](const Str& area) {
    const Area& A = AREAS[area];
    Spec s;
    s.area = area; s.rows = A.rows; s.mode = "survival"; s.sky = A.sky; s.chooser = true; s.startSun = 50; s.firstWave = 18; s.mowers = true;
    s.graves = A.graves ? 5 : 0; s.fogCols = A.fog ? 5 : 0; s.prePots = area == "roof" ? 3 : 0;
    s.pool = without(AREA_POOL[area], {"yeti", "flag"}); s.roundWaves = 10; s.survival = true; s.award = "money";
    return s;
  };
  for (size_t i = 0; i < AREA_IDS.size(); i++) {
    Str area = AREA_IDS[i];
    ListItem it;
    it.id = "s-" + area; it.name = "Survival: " + AREAS[area].name; it.req = 30 + (int)i * 4;
    it.desc = "Survive 5 flags. Choose new plants after each flag.";
    it.spec = [base, area] { Spec s = base(area); s.key = "surv-" + area; s.title = "Survival: " + AREAS[area].name; s.rounds = 5; return s; };
    SURVIVAL.push_back(it);
  }
  for (size_t i = 0; i < AREA_IDS.size(); i++) {
    Str area = AREA_IDS[i];
    ListItem it;
    it.id = "h-" + area; it.name = "Survival: " + AREAS[area].name + " (Hard)"; it.req = 40 + (int)i * 2; it.needs = "s-" + area;
    it.desc = "Survive 10 flags of tougher zombies.";
    it.spec = [base, area] {
      Spec s = base(area); s.rounds = 5;
      s.key = "survh-" + area; s.title = "Survival: " + AREAS[area].name + " (Hard)"; s.rounds = 10; s.hard = true;
      if (area == "roof") s.pool.push_back("redeye");
      return s;
    };
    SURVIVAL.push_back(it);
  }
  {
    ListItem it;
    it.id = "endless"; it.name = "Survival: Endless"; it.req = 50; it.endless = true;
    it.desc = "The waves never end. Your flags go into the high score table.";
    it.spec = [base] {
      Spec s = base("pool"); s.rounds = 5;
      s.key = "surv-endless"; s.title = "Survival: Endless"; s.rounds = 0; s.endless = true;
      s.pool = AREA_POOL["pool"];
      for (const char* z : {"jack", "balloon", "pogo", "ladder", "catapult", "giant", "redeye", "dancer", "miner"}) s.pool.push_back(z);
      return s;
    };
    SURVIVAL.push_back(it);
  }
}

/* ---------- wave generator ---------- */
std::map<Str, int> ZCOST = {
  {"walker", 1}, {"flag", 1}, {"cone", 2}, {"pole", 2}, {"bucket", 4}, {"paper", 2}, {"door", 4}, {"football", 7}, {"dancer", 5}, {"floatie", 1}, {"snorkel", 3}, {"zamboni", 7}, {"bobsled", 3},
  {"dolphin", 3}, {"jack", 3}, {"balloon", 2}, {"miner", 4}, {"pogo", 4}, {"yeti", 4}, {"bungee", 3}, {"ladder", 4}, {"catapult", 5}, {"giant", 10}, {"redeye", 18}, {"imp", 1}, {"peahead", 3}, {"nuthead", 4}};
static float zw(const Str& z) {
  static const std::map<Str, float> ZW = {{"walker", 4}, {"cone", 3}, {"bucket", 2}, {"floatie", 3}, {"yeti", 0.2f}, {"giant", 0.8f}, {"redeye", 0.5f}, {"zamboni", 0.8f}, {"catapult", 0.8f}};
  auto it = ZW.find(z);
  return it == ZW.end() ? 1.5f : it->second;
}
static int wavePoints(const Spec& spec, int i, int round) {
  if (spec.survival || spec.rounds > 0) {
    int g = round * 10 + i;
    return 2 + (int)std::floor(g * (spec.hard ? 0.7f : 0.5f) + round * round * 0.35f);
  }
  return 1 + (int)std::floor(i * spec.k);
}
Wave makeWave(const Spec& spec, int i, int total, int round) {
  bool flag = (i + 1) % 10 == 0 || i == total - 1;
  int pts = wavePoints(spec, i, round);
  if (flag) pts = (int)std::ceil(pts * 2.2f);
  const Strs& pool = spec.pool;
  Wave w{{}, flag, i == total - 1};
  if (flag && total > 3) w.list.push_back("flag");
  if (!spec.newZombie.empty() && i == std::min(2, total - 1) && U::has(pool, spec.newZombie)) { w.list.push_back(spec.newZombie); pts -= ZCOST[spec.newZombie]; }
  int guard = 0;
  while (pts > 0 && guard++ < 200) {
    Strs opts;
    for (auto& z : pool) if (ZCOST[z] <= pts) opts.push_back(z);
    if (opts.empty()) break;
    float sum = 0;
    for (auto& z : opts) sum += zw(z);
    float r = U::random() * sum;
    Str pick = opts[0];
    for (auto& z : opts) { r -= zw(z); if (r <= 0) { pick = z; break; } }
    w.list.push_back(pick);
    pts -= ZCOST[pick];
  }
  if (w.list.empty()) w.list.push_back(pool.empty() ? "walker" : pool[0]);
  return w;
}

/* ---------- save game ---------- */
namespace Save {
int adv = 0, coins = 0, slotsN = 6;
std::set<Str> owned, mini, puzzle, surv;
std::map<Str, int> best;
bool unlockAll = false;
static std::set<Str> setOf(const Str& s) { std::set<Str> o; std::istringstream in(s); Str w; while (in >> w) o.insert(w); return o; }
static Str strOf(const std::set<Str>& s) { Str o; for (auto& w : s) o += (o.empty() ? "" : " ") + w; return o; }
void load() {
  adv = (int)Store::getNum("save.adv", 0);
  coins = (int)Store::getNum("save.coins", 0);
  slotsN = (int)Store::getNum("save.slots", 6);
  owned = setOf(Store::getStr("save.owned", ""));
  mini = setOf(Store::getStr("save.mini", ""));
  puzzle = setOf(Store::getStr("save.puzzle", ""));
  surv = setOf(Store::getStr("save.surv", ""));
  best.clear();
  std::istringstream in(Store::getStr("save.best", ""));
  Str w;
  while (in >> w) { size_t p = w.find('='); if (p != Str::npos) best[w.substr(0, p)] = std::atoi(w.c_str() + p + 1); }
  unlockAll = Store::getBool("save.unlockAll", false);
}
void save() {
  Store::set("save.adv", (double)adv);
  Store::set("save.coins", (double)coins);
  Store::set("save.slots", (double)slotsN);
  Store::set("save.owned", strOf(owned));
  Store::set("save.mini", strOf(mini));
  Store::set("save.puzzle", strOf(puzzle));
  Store::set("save.surv", strOf(surv));
  Str b;
  for (auto& [k, v] : best) b += (b.empty() ? "" : " ") + k + "=" + std::to_string(v);
  Store::set("save.best", b);
  Store::setBool("save.unlockAll", unlockAll);
}
void reset() { adv = 0; coins = 0; slotsN = 6; owned.clear(); mini.clear(); puzzle.clear(); surv.clear(); best.clear(); unlockAll = false; save(); }
int progress() { return unlockAll ? 50 : adv; }
Strs plants() {
  bool n = unlockAll;
  Strs out = {"pea"};
  for (int L = 0; L < 50; L++) {
    const Str& a = ADVENTURE[L].award;
    if ((L < adv || n) && PLANTS.count(a)) out.push_back(a);
  }
  if (n) for (auto& a : AWARDS) if (!U::has(out, a)) out.push_back(a);
  for (auto& u : UPGRADES) if (owned.count(u) || unlockAll) out.push_back(u);
  return out;
}
int slots() { return unlockAll ? 10 : slotsN; }
void addCoins(int v) { coins = std::min(999990, coins + v); }
bool owns(const Str& item) { return owned.count(item) > 0 || (unlockAll && item != "rake"); }
}  // namespace Save
}  // namespace GS
